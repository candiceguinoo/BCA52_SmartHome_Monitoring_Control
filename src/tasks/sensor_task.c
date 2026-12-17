
#include "sensor_task.h"

#include <stdbool.h>

#include "freertos/task.h"

#include "esp_log.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "esp_system.h"

#include "config/app_config.h"
#include "config/readiness.h"

static const char *TAG = "SENSOR_TASK";

static QueueHandle_t sensor_queue = NULL;

static bool pir_initialized = false;
static bool ldr_initialized = false;

/* =========================================================
 * SENSOR ACQUISITION TASK
 * ========================================================= */

void sensor_task(void *pvParameters)
{
    (void)pvParameters;

    sensor_reading_t reading;
    sensor_manager_init_reading(&reading);
    reading.boot_id = esp_random();
    unsigned edges = 0, lost = 0, high = 0, bad_crc = 0, timeouts = 0;
    TickType_t report = xTaskGetTickCount();

    TickType_t last_sensor_sample_tick = xTaskGetTickCount();
    bool initial_sensor_sample = true;

    ESP_LOGI(TAG, "Sensor acquisition task started");

    while (1) {
        TickType_t current_tick = xTaskGetTickCount();
        bool sample_sensors = initial_sensor_sample ||
            (current_tick - last_sensor_sample_tick) >=
                pdMS_TO_TICKS(SENSOR_SAMPLE_INTERVAL_MS);
        bool pir_state_changed = false;

        if (sample_sensors) {
            initial_sensor_sample = false;

            /* Read slower sensors at their configured interval. */
            esp_err_t dht_result = sensor_manager_read_dht11(
                &reading,
                DHT11_GPIO
            );

            if (dht_result != ESP_OK) {
                bad_crc += dht_result == ESP_ERR_INVALID_CRC;
                timeouts += dht_result == ESP_ERR_TIMEOUT;
                ESP_LOGW(TAG, "DHT11 reading failed: %s",
                         esp_err_to_name(dht_result));
            }

            if (ldr_initialized) {
                esp_err_t ldr_result =
                    sensor_manager_read_ldr(&reading);

                if (ldr_result != ESP_OK) {
                    ESP_LOGW(TAG, "LDR reading failed: %s",
                             esp_err_to_name(ldr_result));
                }
            }

            last_sensor_sample_tick = xTaskGetTickCount();
        }

        if (pir_initialized) {
            bool previous_pir_valid = reading.pir_valid;
            bool previous_motion = reading.motion_detected;

            esp_err_t pir_result = sensor_manager_read_pir(
                &reading,
                PIR_GPIO
            );

            if (pir_result != ESP_OK &&
                (previous_pir_valid || sample_sensors)) {
                ESP_LOGW(TAG, "PIR reading failed: %s",
                         esp_err_to_name(pir_result));
            }

            pir_state_changed =
                (reading.pir_valid != previous_pir_valid) ||
                (reading.pir_valid &&
                 previous_pir_valid &&
                 reading.motion_detected != previous_motion);
        }

        if (sample_sensors || pir_state_changed) {
            reading.timestamp_us = esp_timer_get_time();

            reading.pir_edge = pir_state_changed;
            edges += pir_state_changed;
            ++reading.sequence;
            ESP_LOGI(TAG, "GEN %lu %lu %d %d %d %u %d",
                     (unsigned long)reading.boot_id, (unsigned long)reading.sequence,
                     reading.motion_detected, reading.pir_valid, pir_state_changed,
                     (unsigned)reading.light_raw, reading.dht11_valid);

            telemetry_queue_item_t queue_item = {
                .reading = reading,
                .queued_at = xTaskGetTickCount()
            };

            if (xQueueSend(sensor_queue, &queue_item, 0) != pdPASS) {
                ESP_LOGW(TAG, "Queue full lost=%u edge=%d", ++lost, pir_state_changed);
            }
            unsigned used = uxQueueMessagesWaiting(sensor_queue);
            if (used > high) high = used;
            if (current_tick - report >= pdMS_TO_TICKS(30000)) {
                report = current_tick;
                ESP_LOGI(TAG, "HEALTH %lu %u %u %u %u %u %u %u",
                         (unsigned long)reading.sequence, edges, lost, high, bad_crc, timeouts,
                         (unsigned)esp_get_free_heap_size(), (unsigned)uxTaskGetStackHighWaterMark(NULL));
            }
        }

        vTaskDelay(pdMS_TO_TICKS(PIR_POLL_INTERVAL_MS));
    }
}

/* =========================================================
 * SENSOR TASK INITIALIZATION
 * ========================================================= */

esp_err_t sensor_task_init(void)
{
    if (sensor_queue != NULL) {
        ESP_LOGW(TAG, "Sensor task already initialized");
        return ESP_OK;
    }

    /* Create the sensor data queue. */
    sensor_queue = xQueueCreate(
        SENSOR_QUEUE_LENGTH,
        sizeof(telemetry_queue_item_t)
    );

    if (sensor_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create sensor queue");
        return ESP_ERR_NO_MEM;
    }

    /* Initialize PIR sensor. */
    esp_err_t pir_result = sensor_manager_init_pir(PIR_GPIO);
    pir_initialized = (pir_result == ESP_OK);

    if (pir_initialized) {
        ESP_LOGI(TAG, "PIR initialized successfully");
    } else {
        ESP_LOGE(TAG, "PIR initialization failed: %s",
                 esp_err_to_name(pir_result));
    }

    /* Initialize LDR sensor. */
    esp_err_t ldr_result = sensor_manager_init_ldr(LDR_GPIO);
    ldr_initialized = (ldr_result == ESP_OK);

    if (ldr_initialized) {
        ESP_LOGI(TAG, "LDR initialized successfully");
    } else {
        ESP_LOGE(TAG, "LDR initialization failed: %s",
                 esp_err_to_name(ldr_result));
    }

    readiness_set(FAULT_SENSOR, !pir_initialized || !ldr_initialized);

    /* Start the sensor acquisition task. */
    BaseType_t task_result = xTaskCreate(
        sensor_task,
        "sensor_acquisition",
        SENSOR_TASK_STACK_SIZE,
        NULL,
        SENSOR_TASK_PRIORITY,
        NULL
    );

    if (task_result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create sensor acquisition task");

        vQueueDelete(sensor_queue);
        sensor_queue = NULL;

        return ESP_ERR_NO_MEM;
    }

    ESP_LOGI(TAG, "Sensor queue created");
    ESP_LOGI(TAG, "Sensor acquisition task created");

    return ESP_OK;
}

/* =========================================================
 * SENSOR QUEUE ACCESS
 * ========================================================= */

QueueHandle_t sensor_task_get_queue(void)
{
    return sensor_queue;
}
