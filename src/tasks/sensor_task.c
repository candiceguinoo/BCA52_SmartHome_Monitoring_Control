
#include "sensor_task.h"

#include <stdbool.h>

#include "freertos/task.h"

#include "esp_log.h"

#include "config/app_config.h"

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

    ESP_LOGI(TAG, "Sensor acquisition task started");

    while (1) {

        /* Initialize a fresh sensor reading. */
        sensor_manager_init_reading(&reading);

        /* Read actual DHT11 data. */
        esp_err_t dht_result = sensor_manager_read_dht11(
            &reading,
            DHT11_GPIO
        );

        if (dht_result != ESP_OK) {
            ESP_LOGW(TAG, "DHT11 reading failed: %s",
                     esp_err_to_name(dht_result));
        }

        /* Read PIR motion sensor. */
        if (pir_initialized) {
            esp_err_t pir_result = sensor_manager_read_pir(
                &reading,
                PIR_GPIO
            );

            if (pir_result != ESP_OK) {
                ESP_LOGW(TAG, "PIR reading failed: %s",
                         esp_err_to_name(pir_result));
            }
        }

        /* Read LDR light sensor. */
        if (ldr_initialized) {
            esp_err_t ldr_result =
                sensor_manager_read_ldr(&reading);

            if (ldr_result != ESP_OK) {
                ESP_LOGW(TAG, "LDR reading failed: %s",
                         esp_err_to_name(ldr_result));
            }
        }

        /* Display sensor readings. */
        ESP_LOGI(TAG, "========== SENSOR READINGS ==========");
        ESP_LOGI(TAG, "Room ID: %d", reading.room_id);
        ESP_LOGI(TAG, "Device ID: %s", reading.device_id);

        if (reading.dht11_valid) {
            ESP_LOGI(TAG, "Temperature: %.1f C",
                     reading.temperature_c);
            ESP_LOGI(TAG, "Humidity: %.1f%%",
                     reading.humidity_percent);
        } else {
            ESP_LOGW(TAG, "DHT11 data invalid");
        }

        if (reading.pir_valid) {
            ESP_LOGI(TAG, "Motion: %s",
                     reading.motion_detected ? "DETECTED" : "NONE");
        } else {
            ESP_LOGW(TAG, "PIR data invalid");
        }

        if (reading.ldr_valid) {
            ESP_LOGI(TAG, "Light Raw: %u",
                     (unsigned int)reading.light_raw);
            ESP_LOGI(TAG, "Light Level: %.2f%%",
                     reading.light_percent);
        } else {
            ESP_LOGW(TAG, "LDR data invalid");
        }

        ESP_LOGI(TAG, "=====================================");

        /*
         * Send the reading to the queue.
         * If full, discard the oldest reading to retain fresh data.
         */
        if (xQueueSend(sensor_queue, &reading, 0) != pdPASS) {

            sensor_reading_t discarded_reading;

            if (xQueueReceive(
                    sensor_queue,
                    &discarded_reading,
                    0
                ) == pdPASS) {

                ESP_LOGW(TAG,
                         "Queue full; discarded oldest sensor reading");

                if (xQueueSend(
                        sensor_queue,
                        &reading,
                        0
                    ) != pdPASS) {

                    ESP_LOGE(TAG,
                             "Unable to enqueue latest sensor reading");
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(SENSOR_SAMPLE_INTERVAL_MS));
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
        sizeof(sensor_reading_t)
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
