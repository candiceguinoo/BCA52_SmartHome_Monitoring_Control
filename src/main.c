#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"

#include "config/app_config.h"
#include "config/room_config.h"
#include "sensors/sensor_manager.h"

static const char *TAG = "SMART_HOME";

void app_main(void)
{
    sensor_reading_t reading;

    ESP_LOGI(TAG, "Smart Home Monitoring System Started");
    ESP_LOGI(TAG, "Device ID: %s", DEVICE_ID);
    ESP_LOGI(TAG, "Room ID: %d", ROOM_ID);
    ESP_LOGI(TAG, "DHT11 DATA GPIO: %d", DHT11_GPIO);

    while (1) {
        /* Generate simulated PIR and LDR readings. */
        sensor_manager_read_simulated(&reading);

        /* Replace simulated temperature and humidity with DHT11 data. */
        esp_err_t dht_result = sensor_manager_read_dht11(
            &reading,
            DHT11_GPIO
        );

        ESP_LOGI(TAG, "========== SENSOR READINGS ==========");

        ESP_LOGI(TAG, "Room ID: %d", reading.room_id);
        ESP_LOGI(TAG, "Device ID: %s", reading.device_id);

        if (dht_result == ESP_OK && reading.dht11_valid) {
            ESP_LOGI(TAG, "Temperature: %.1f C",
                     reading.temperature_c);

            ESP_LOGI(TAG, "Humidity: %.1f%%",
                     reading.humidity_percent);
        } else {
            ESP_LOGE(TAG, "DHT11 reading failed: %s",
                     esp_err_to_name(dht_result));
        }

        ESP_LOGI(TAG, "Motion (simulated): %s",
                 reading.motion_detected ? "DETECTED" : "NONE");

        ESP_LOGI(TAG, "Light Raw (simulated): %u",
                 (unsigned int)reading.light_raw);

        ESP_LOGI(TAG, "Light Level (simulated): %.2f%%",
                 reading.light_percent);

        ESP_LOGI(TAG, "=====================================");

        vTaskDelay(pdMS_TO_TICKS(SENSOR_SAMPLE_INTERVAL_MS));
    }
}