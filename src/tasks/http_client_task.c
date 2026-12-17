#include "http_client_task.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "config/gateway_settings.h"

#include "config/app_config.h"
#include "config/readiness.h"
#include "config/room_config.h"
#include "http/http_gateway_client.h"
#include "http/telemetry_codec.h"
#include "network/wifi_manager.h"
#include "tasks/sensor_task.h"

static const char *TAG = "HTTP_CLIENT_TASK";

typedef struct {
    sensor_reading_t reading;
    TickType_t received_at;
    bool attempted;
    TickType_t queued_at;
} pending_telemetry_t;

#if ROOM_ID != 4

static void http_client_task(void *pvParameters)
{
    (void)pvParameters;

    QueueHandle_t sensor_queue = sensor_task_get_queue();
    static pending_telemetry_t backlog[HTTP_CLIENT_BACKLOG_LENGTH];
    size_t backlog_head = 0;
    size_t backlog_count = 0;
    unsigned coalesced = 0, expired = 0, high = 0;
    uint32_t retry_delay_ms = HTTP_GATEWAY_RETRY_INITIAL_MS;
    TickType_t next_attempt_tick = 0;
    bool backlog_full_logged = false;

    unsigned rejected = 0;
    while (1) {
        while (backlog_count < HTTP_CLIENT_BACKLOG_LENGTH) {
            telemetry_queue_item_t queue_item;

            if (xQueueReceive(sensor_queue, &queue_item, 0) != pdPASS) {
                break;
            }

            sensor_reading_t *reading = &queue_item.reading;
            if (!telemetry_identity_is_valid(reading) ||
                reading->room_id != ROOM_ID) {
                ESP_LOGE(TAG, "Rejected local reading with invalid identity");
                continue;
            }

            size_t tail =
                (backlog_head + backlog_count) %
                HTTP_CLIENT_BACKLOG_LENGTH;

            // Only replace an unsent periodic tail. An attempted ID is immutable.
            if (backlog_count) {
                size_t prev = (tail + HTTP_CLIENT_BACKLOG_LENGTH - 1) % HTTP_CLIENT_BACKLOG_LENGTH;
                if (!backlog[prev].attempted && !backlog[prev].reading.pir_edge) {
                    tail = prev;
                    --backlog_count;
                    ESP_LOGI(TAG, "Coalesced seq=%lu count=%u",
                             (unsigned long)backlog[prev].reading.sequence, ++coalesced);
                }
            }
            backlog[tail] = (pending_telemetry_t){
                .reading = *reading, .queued_at = queue_item.queued_at,
                .received_at = xTaskGetTickCount()
            };
            if (++backlog_count > high) high = backlog_count;
        }

        if (backlog_count == HTTP_CLIENT_BACKLOG_LENGTH) {
            if (!backlog_full_logged) {
                ESP_LOGW(TAG,
                         "HTTP backlog full; retaining queued readings");
                backlog_full_logged = true;
            }
        } else {
            backlog_full_logged = false;
        }

        TickType_t current_tick = xTaskGetTickCount();

        while (backlog_count > 0) {
            pending_telemetry_t *pending = &backlog[backlog_head];
            TickType_t queued_age = current_tick - pending->queued_at;

            if (queued_age > pdMS_TO_TICKS(HTTP_CLIENT_MAX_AGE_MS)) {
                backlog_head =
                    (backlog_head + 1) %
                    HTTP_CLIENT_BACKLOG_LENGTH;
                backlog_count--;
                retry_delay_ms = HTTP_GATEWAY_RETRY_INITIAL_MS;
                next_attempt_tick = current_tick;
                ESP_LOGW(TAG, "Expired seq=%lu edge=%d count=%u",
                         (unsigned long)pending->reading.sequence, pending->reading.pir_edge, ++expired);
            } else break;
        }

        if (backlog_count > 0 &&
            (int32_t)(current_tick - next_attempt_tick) >= 0) {
            esp_err_t result = ESP_ERR_INVALID_STATE;
            int http_status = 0;

            if (wifi_manager_is_connected()) {
                pending_telemetry_t *pending = &backlog[backlog_head];
                pending->attempted = true;
                int64_t started_us = esp_timer_get_time();
                result = http_gateway_client_post(
                    &pending->reading,
                    pending->reading.boot_id,
                    pending->reading.sequence,
                    &http_status
                );
                int64_t elapsed_us = esp_timer_get_time() - started_us;
                // Snapshot before removing the in-flight reading from the backlog.
                ESP_LOGI(TAG, "HTTP status=%d seq=%lu sample_us=%lld request_us=%lld queue=%u backlog=%u wait=%u/%u peak=%u stack=%u",
                         http_status, (unsigned long)pending->reading.sequence,
                         (long long)pending->reading.timestamp_us, (long long)elapsed_us,
                         (unsigned)uxQueueMessagesWaiting(sensor_queue), (unsigned)backlog_count,
                         (unsigned)((pending->received_at - pending->queued_at) * portTICK_PERIOD_MS),
                         (unsigned)((current_tick - pending->received_at) * portTICK_PERIOD_MS),
                         high, (unsigned)uxTaskGetStackHighWaterMark(NULL));
            }

            bool permanent = http_status >= 400 && http_status < 500 &&
                             http_status != 408 && http_status != 429;
            readiness_set(READY_HTTP, result == ESP_OK);
            if (result == ESP_OK || permanent) {
                if (permanent) ESP_LOGE(TAG, "Permanent HTTP rejection %d count=%u", http_status, ++rejected);
                readiness_set(FAULT_REJECTED, permanent);
                backlog_head =
                    (backlog_head + 1) %
                    HTTP_CLIENT_BACKLOG_LENGTH;
                backlog_count--;
                retry_delay_ms = HTTP_GATEWAY_RETRY_INITIAL_MS;
                next_attempt_tick = xTaskGetTickCount();
            } else {
                if (http_status != 0) {
                    ESP_LOGW(TAG,
                             "Gateway returned HTTP %d; retrying",
                             http_status);
                } else {
                    ESP_LOGW(TAG,
                             "Gateway request failed; retrying");
                }

                next_attempt_tick =
                    xTaskGetTickCount() +
                    pdMS_TO_TICKS(retry_delay_ms);

                if (retry_delay_ms <
                    HTTP_GATEWAY_RETRY_MAX_MS / 2) {
                    retry_delay_ms *= 2;
                } else {
                    retry_delay_ms = HTTP_GATEWAY_RETRY_MAX_MS;
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

#endif

esp_err_t http_client_task_init(void)
{
#if ROOM_ID == 4
    ESP_LOGE(TAG, "HTTP telemetry client is not used by Living Room");
    return ESP_ERR_NOT_SUPPORTED;
#else
    QueueHandle_t sensor_queue = sensor_task_get_queue();

    if (sensor_queue == NULL) {
        ESP_LOGE(TAG, "Sensor queue is unavailable");
        return ESP_ERR_INVALID_STATE;
    }

    if (!http_gateway_client_is_configured()) {
        ESP_LOGE(TAG,
                 "Gateway address or this device's token is not configured");
        return ESP_ERR_INVALID_STATE;
    }

    BaseType_t result = xTaskCreate(
        http_client_task,
        "http_telemetry",
        HTTP_CLIENT_TASK_STACK,
        NULL,
        HTTP_CLIENT_TASK_PRIORITY,
        NULL
    );

    if (result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create HTTP telemetry client task");
        return ESP_ERR_NO_MEM;
    }

    return ESP_OK;
#endif
}
