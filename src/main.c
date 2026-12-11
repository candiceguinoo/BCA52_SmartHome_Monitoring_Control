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
    ESP_LOGI(TAG, "PIR DATA GPIO: %d", PIR_GPIO);

    /* Initialize the PIR motion sensor. */
    esp_err_t pir_init_result = sensor_manager_init_pir(PIR_GPIO);

    if (pir_init_result == ESP_OK) {
        ESP_LOGI(TAG, "PIR sensor initialized successfully");
    } else {
        ESP_LOGE(TAG, "PIR initialization failed: %s",
                 esp_err_to_name(pir_init_result));
    }

    while (1) {
        /* Generate simulated LDR readings and initialize sensor data. */
        sensor_manager_read_simulated(&reading);

        /* Read actual temperature and humidity using DHT11. */
        esp_err_t dht_result = sensor_manager_read_dht11(
            &reading,
            DHT11_GPIO
        );

        /* Read actual motion status using PIR. */
        esp_err_t pir_result = ESP_FAIL;

        if (pir_init_result == ESP_OK) {
            pir_result = sensor_manager_read_pir(
                &reading,
                PIR_GPIO
            );
        } else {
            reading.motion_detected = false;
            reading.pir_valid = false;
        }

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

        if (pir_result == ESP_OK && reading.pir_valid) {
            ESP_LOGI(TAG, "Motion: %s",
                     reading.motion_detected ? "DETECTED" : "NONE");
        } else {
            ESP_LOGE(TAG, "PIR reading failed: %s",
                     esp_err_to_name(pir_result));
        }

        ESP_LOGI(TAG, "Light Raw (simulated): %u",
                 (unsigned int)reading.light_raw);

        ESP_LOGI(TAG, "Light Level (simulated): %.2f%%",
                 reading.light_percent);

        ESP_LOGI(TAG, "=====================================");

        vTaskDelay(pdMS_TO_TICKS(SENSOR_SAMPLE_INTERVAL_MS));
    }
}