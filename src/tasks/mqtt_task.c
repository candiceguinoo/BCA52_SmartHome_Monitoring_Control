
#include "mqtt_task.h"

#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "esp_log.h"

#include "config/app_config.h"
#include "mqtt/mqtt_manager.h"
#include "tasks/sensor_task.h"
#include "sensors/sensor_manager.h"

static const char *TAG = "MQTT_TASK";

/* =========================================================
 * MQTT PUBLISHING TASK
 * ========================================================= */

static void mqtt_publishing_task(void *pvParameters)
{
    (void)pvParameters;

    QueueHandle_t sensor_queue = sensor_task_get_queue();

    if (sensor_queue == NULL) {
        ESP_LOGE(TAG, "Sensor queue is unavailable");
        vTaskDelete(NULL);
        return;
    }

    telemetry_queue_item_t pending_item = {0};
    bool pending_available = false;
    uint32_t retry_delay_ms = MQTT_PUBLISH_RETRY_INITIAL_MS;

    ESP_LOGI(TAG, "MQTT publishing task started");

    while (1) {
        if (!pending_available) {
            pending_available =
                xQueueReceive(
                    sensor_queue,
                    &pending_item,
                    pdMS_TO_TICKS(100)
                ) == pdPASS;
        }

        if (!pending_available) {
            continue;
        }

        TickType_t current_tick = xTaskGetTickCount();
        TickType_t item_age = current_tick - pending_item.queued_at;

        if (item_age > pdMS_TO_TICKS(MQTT_QUEUE_MAX_AGE_MS)) {
            ESP_LOGW(
                TAG,
                "Dropped stale seq=%lu room=%d", (unsigned long)pending_item.reading.sequence,
                (int)pending_item.reading.room_id
            );
            pending_available = false;
            retry_delay_ms = MQTT_PUBLISH_RETRY_INITIAL_MS;
            continue;
        }

        if (!mqtt_manager_is_connected()) {
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        ESP_LOGI(TAG, "MQWAIT %u %u", (unsigned)(item_age * portTICK_PERIOD_MS),
                 (unsigned)uxTaskGetStackHighWaterMark(NULL));
        esp_err_t result =
            mqtt_manager_publish(&pending_item.reading);

        if (result == ESP_OK) {
            pending_available = false;
            retry_delay_ms = MQTT_PUBLISH_RETRY_INITIAL_MS;
        } else {
            ESP_LOGE(TAG, "MQTT publish failed; retaining queued reading: %s",
                     esp_err_to_name(result));
            vTaskDelay(pdMS_TO_TICKS(retry_delay_ms));

            if (retry_delay_ms < MQTT_PUBLISH_RETRY_MAX_MS / 2) {
                retry_delay_ms *= 2;
            } else {
                retry_delay_ms = MQTT_PUBLISH_RETRY_MAX_MS;
            }
        }
    }
}

/* =========================================================
 * MQTT TASK INITIALIZATION
 * ========================================================= */

esp_err_t mqtt_task_init(void)
{
    if (sensor_task_get_queue() == NULL) {
        ESP_LOGE(TAG, "Sensor queue must be initialized first");
        return ESP_ERR_INVALID_STATE;
    }

    BaseType_t result = xTaskCreate(
        mqtt_publishing_task,
        "mqtt_publish",
        MQTT_TASK_STACK_SIZE,
        NULL,
        MQTT_TASK_PRIORITY,
        NULL
    );

    if (result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create MQTT publishing task");
        return ESP_ERR_NO_MEM;
    }

    ESP_LOGI(TAG, "MQTT publishing task created successfully");

    return ESP_OK;
}
