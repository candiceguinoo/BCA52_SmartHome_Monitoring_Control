
#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_err.h"

#include "config/app_config.h"
#include "config/room_config.h"

#include "network/wifi_manager.h"
#include "mqtt/mqtt_manager.h"

#include "tasks/sensor_task.h"
#include "tasks/mqtt_task.h"

#if ROOM_ID == 4
#include "actuators/servo.h"
#endif

static const char *TAG = "SMART_HOME";

/* =========================================================
 * APPLICATION ENTRY POINT
 * ========================================================= */

void app_main(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "Smart Home Monitoring System Started");
    ESP_LOGI(TAG, "Device ID: %s", DEVICE_ID);
    ESP_LOGI(TAG, "Room ID: %d", ROOM_ID);
    ESP_LOGI(TAG, "DHT11 DATA GPIO: %d", DHT11_GPIO);
    ESP_LOGI(TAG, "PIR DATA GPIO: %d", PIR_GPIO);
    ESP_LOGI(TAG, "LDR ADC GPIO: %d", LDR_GPIO);
    ESP_LOGI(TAG, "Sensor interval: %d ms",
             SENSOR_SAMPLE_INTERVAL_MS);
    ESP_LOGI(TAG, "MQTT publish interval: %d ms",
             MQTT_PUBLISH_INTERVAL_MS);
    ESP_LOGI(TAG, "========================================");

    /* =====================================================
     * 1. INITIALIZE LIVING ROOM SERVO
     * ===================================================== */

#if ROOM_ID == 4
    ESP_LOGI(TAG, "Initializing Living Room SG90 servo");

    esp_err_t servo_result = servo_init();

    if (servo_result == ESP_OK) {
        ESP_LOGI(TAG, "SG90 servo initialized successfully");
    } else {
        ESP_LOGE(TAG, "Servo initialization failed: %s",
                 esp_err_to_name(servo_result));
    }
#endif

    /* =====================================================
     * 2. INITIALIZE WI-FI
     * ===================================================== */

    ESP_LOGI(TAG, "Initializing Wi-Fi station");

    esp_err_t wifi_result = wifi_manager_init();

    if (wifi_result == ESP_OK) {
        ESP_LOGI(TAG, "Wi-Fi initialization successful");
    } else {
        ESP_LOGE(TAG, "Wi-Fi initialization failed: %s",
                 esp_err_to_name(wifi_result));
    }

    /* =====================================================
     * 3. INITIALIZE MQTT
     * ===================================================== */

    if (wifi_result == ESP_OK) {

        ESP_LOGI(TAG, "Initializing MQTT client");

        esp_err_t mqtt_result = mqtt_manager_init();

        if (mqtt_result == ESP_OK) {
            ESP_LOGI(TAG, "MQTT client initialized successfully");
        } else {
            ESP_LOGE(TAG, "MQTT initialization failed: %s",
                     esp_err_to_name(mqtt_result));
        }

    } else {
        ESP_LOGW(TAG,
                 "MQTT initialization skipped because Wi-Fi setup failed");
    }

    /* =====================================================
     * 4. INITIALIZE SENSOR QUEUE AND ACQUISITION TASK
     * ===================================================== */

    ESP_LOGI(TAG, "Initializing sensor acquisition");

    esp_err_t sensor_result = sensor_task_init();

    if (sensor_result != ESP_OK) {
        ESP_LOGE(TAG, "Sensor task initialization failed: %s",
                 esp_err_to_name(sensor_result));

        ESP_LOGE(TAG, "Application startup cannot continue");
        return;
    }

    ESP_LOGI(TAG, "Sensor acquisition started");

    /* =====================================================
     * 5. INITIALIZE MQTT PUBLISHING TASK
     * ===================================================== */

    ESP_LOGI(TAG, "Initializing MQTT publishing task");

    esp_err_t mqtt_task_result = mqtt_task_init();

    if (mqtt_task_result != ESP_OK) {
        ESP_LOGE(TAG, "MQTT task initialization failed: %s",
                 esp_err_to_name(mqtt_task_result));

        ESP_LOGW(TAG,
                 "Sensor acquisition will continue without MQTT publishing");
    } else {
        ESP_LOGI(TAG, "MQTT publishing task started");
    }

    /* =====================================================
     * 6. APPLICATION STARTUP COMPLETE
     * ===================================================== */

    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "Smart Home application startup complete");
    ESP_LOGI(TAG, "Sensor and MQTT tasks are running independently");
    ESP_LOGI(TAG, "========================================");
}
