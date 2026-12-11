#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"

#include "config/app_config.h"
#include "sensors/sensor_manager.h"

static const char *TAG = "SMART_HOME";

void app_main(void)
{
    sensor_reading_t reading;

    ESP_LOGI(TAG, "Smart Home Monitoring System Started");
    ESP_LOGI(TAG, "Device ID: %s", DEVICE_ID);
    ESP_LOGI(TAG, "Room ID: %d", ROOM_ID);

    while (1) {
        sensor_manager_read_simulated(&reading);

        ESP_LOGI(TAG, "========== SENSOR READINGS ==========");

        ESP_LOGI(TAG, "Room ID: %d", reading.room_id);
        ESP_LOGI(TAG, "Device ID: %s", reading.device_id);

        ESP_LOGI(TAG, "Temperature: %.2f C",
                 reading.temperature_c);

        ESP_LOGI(TAG, "Humidity: %.2f%%",
                 reading.humidity_percent);

        ESP_LOGI(TAG, "Motion: %s",
                 reading.motion_detected ? "DETECTED" : "NONE");

        ESP_LOGI(TAG, "Light Raw: %u",
                 (unsigned int)reading.light_raw);

        ESP_LOGI(TAG, "Light Level: %.2f%%",
                 reading.light_percent);

        ESP_LOGI(TAG, "=====================================");

        vTaskDelay(pdMS_TO_TICKS(SENSOR_SAMPLE_INTERVAL_MS));
    }
}
