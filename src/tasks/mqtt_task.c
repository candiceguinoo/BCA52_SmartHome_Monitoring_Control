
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

    sensor_reading_t latest_reading;
    bool reading_available = false;

    TickType_t last_publish_tick = xTaskGetTickCount();

    ESP_LOGI(TAG, "MQTT publishing task started");

    while (1) {

        sensor_reading_t received_reading;

        /* Receive sensor data without blocking indefinitely. */
        if (xQueueReceive(
                sensor_queue,
                &received_reading,
                pdMS_TO_TICKS(100)
            ) == pdPASS) {

            latest_reading = received_reading;
            reading_available = true;
        }

        TickType_t current_tick = xTaskGetTickCount();

        /* Publish at the configured interval. */
        if ((current_tick - last_publish_tick) >=
            pdMS_TO_TICKS(MQTT_PUBLISH_INTERVAL_MS)) {

            last_publish_tick = current_tick;

            if (!reading_available) {
                ESP_LOGW(TAG, "No sensor reading available");
                continue;
            }

            if (!mqtt_manager_is_connected()) {
                ESP_LOGW(TAG, "MQTT disconnected; publishing skipped");
                continue;
            }

            ESP_LOGI(TAG, "Publishing latest sensor reading");

            esp_err_t result = mqtt_manager_publish(&latest_reading);

            if (result != ESP_OK) {
                ESP_LOGE(TAG, "MQTT publishing failed: %s",
                         esp_err_to_name(result));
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
