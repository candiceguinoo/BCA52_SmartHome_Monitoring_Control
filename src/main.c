
#include "freertos/FreeRTOS.h"

#include "esp_log.h"
#include "esp_err.h"

#include "config/app_config.h"
#include "config/room_config.h"

#include "network/wifi_manager.h"
#include "mqtt/mqtt_manager.h"

#include "tasks/sensor_task.h"
#include "tasks/mqtt_task.h"

#if ROOM_ID == 4
#include "tasks/servo_task.h"
#endif

static const char *TAG = "SMART_HOME";

void app_main(void)
{
    ESP_LOGI(TAG, "====================================");
    ESP_LOGI(TAG, "SMART HOME MONITORING AND CONTROL");
    ESP_LOGI(TAG, "Room ID: %d", ROOM_ID);
    ESP_LOGI(TAG, "Device ID: %s", DEVICE_ID);
    ESP_LOGI(TAG, "====================================");

#if ROOM_ID == 4
    ESP_LOGI(TAG, "Initializing Living Room servo task");

    esp_err_t servo_result = servo_task_init();

    if (servo_result != ESP_OK) {
        ESP_LOGE(TAG, "Servo task initialization failed: %s",
                 esp_err_to_name(servo_result));
    }
#endif

    ESP_LOGI(TAG, "Initializing Wi-Fi");

    esp_err_t wifi_result = wifi_manager_init();

    if (wifi_result == ESP_OK) {
        ESP_LOGI(TAG, "Wi-Fi manager initialized");

        esp_err_t mqtt_result = mqtt_manager_init();

        if (mqtt_result != ESP_OK) {
            ESP_LOGE(TAG, "MQTT initialization failed: %s",
                     esp_err_to_name(mqtt_result));
        }
    } else {
        ESP_LOGE(TAG, "Wi-Fi initialization failed: %s",
                 esp_err_to_name(wifi_result));
    }

    ESP_LOGI(TAG, "Initializing sensor acquisition task");

    esp_err_t sensor_result = sensor_task_init();

    if (sensor_result != ESP_OK) {
        ESP_LOGE(TAG, "Sensor task initialization failed: %s",
                 esp_err_to_name(sensor_result));
        return;
    }

    ESP_LOGI(TAG, "Initializing MQTT publishing task");

    esp_err_t mqtt_task_result = mqtt_task_init();

    if (mqtt_task_result != ESP_OK) {
        ESP_LOGE(TAG, "MQTT publishing task initialization failed: %s",
                 esp_err_to_name(mqtt_task_result));
    }

    ESP_LOGI(TAG, "System initialization complete");
}
