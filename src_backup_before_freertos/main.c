#include <stdio.h>
#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"

#include "config/app_config.h"
#include "config/room_config.h"
#include "network/wifi_manager.h"
#include "sensors/sensor_manager.h"
#include "mqtt/mqtt_manager.h"

#if ROOM_ID == 4
#include "actuators/servo.h"
#endif

static const char *TAG = "SMART_HOME";

void app_main(void)
{
    sensor_reading_t reading;

    bool previous_wifi_state = false;
    bool previous_mqtt_state = false;

    TickType_t last_mqtt_publish_tick = 0;

    ESP_LOGI(TAG, "Smart Home Monitoring System Started");
    ESP_LOGI(TAG, "Device ID: %s", DEVICE_ID);
    ESP_LOGI(TAG, "Room ID: %d", ROOM_ID);
    ESP_LOGI(TAG, "DHT11 DATA GPIO: %d", DHT11_GPIO);
    ESP_LOGI(TAG, "PIR DATA GPIO: %d", PIR_GPIO);
    ESP_LOGI(TAG, "LDR ADC GPIO: %d", LDR_GPIO);

#if ROOM_ID == 4
    ESP_LOGI(TAG, "SG90 Servo GPIO: %d", SERVO_GPIO);

    /* Initialize the Living Room SG90 servo. */
    esp_err_t servo_result = servo_init();

    if (servo_result == ESP_OK) {
        ESP_LOGI(TAG, "SG90 servo initialized successfully");
    } else {
        ESP_LOGE(TAG, "Servo initialization failed: %s",
                 esp_err_to_name(servo_result));
    }
#endif

    /* Initialize Wi-Fi station. */
    esp_err_t wifi_result = wifi_manager_init();

    if (wifi_result == ESP_OK) {
        ESP_LOGI(TAG, "Wi-Fi initialization successful");
    } else {
        ESP_LOGE(TAG, "Wi-Fi initialization failed: %s",
                 esp_err_to_name(wifi_result));
    }

    /* Initialize the MQTT client after Wi-Fi setup. */
    if (wifi_result == ESP_OK) {
        esp_err_t mqtt_result = mqtt_manager_init();

        if (mqtt_result == ESP_OK) {
            ESP_LOGI(TAG, "MQTT initialization successful");
        } else {
            ESP_LOGE(TAG, "MQTT initialization failed: %s",
                     esp_err_to_name(mqtt_result));
        }
    }

    /* Initialize the PIR motion sensor. */
    esp_err_t pir_init_result = sensor_manager_init_pir(PIR_GPIO);

    if (pir_init_result == ESP_OK) {
        ESP_LOGI(TAG, "PIR sensor initialized successfully");
    } else {
        ESP_LOGE(TAG, "PIR initialization failed: %s",
                 esp_err_to_name(pir_init_result));
    }

    /* Initialize the LDR analog input. */
    esp_err_t ldr_init_result = sensor_manager_init_ldr(LDR_GPIO);

    if (ldr_init_result == ESP_OK) {
        ESP_LOGI(TAG, "LDR sensor initialized successfully");
    } else {
        ESP_LOGE(TAG, "LDR initialization failed: %s",
                 esp_err_to_name(ldr_init_result));
    }

    last_mqtt_publish_tick = xTaskGetTickCount();

    while (1) {
        bool current_wifi_state = wifi_manager_is_connected();

        if (current_wifi_state != previous_wifi_state) {
            ESP_LOGI(TAG, "Wi-Fi status: %s",
                     current_wifi_state ? "CONNECTED" : "DISCONNECTED");

            previous_wifi_state = current_wifi_state;
        }

        bool current_mqtt_state = mqtt_manager_is_connected();

        if (current_mqtt_state != previous_mqtt_state) {
            ESP_LOGI(TAG, "MQTT status: %s",
                     current_mqtt_state ? "CONNECTED" : "DISCONNECTED");

            previous_mqtt_state = current_mqtt_state;
        }

        sensor_manager_read_simulated(&reading);

        esp_err_t dht_result = sensor_manager_read_dht11(
            &reading,
            DHT11_GPIO
        );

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

        esp_err_t ldr_result = ESP_FAIL;

        if (ldr_init_result == ESP_OK) {
            ldr_result = sensor_manager_read_ldr(&reading);
        } else {
            reading.light_raw = 0;
            reading.light_percent = 0.0f;
            reading.ldr_valid = false;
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

        if (ldr_result == ESP_OK && reading.ldr_valid) {
            ESP_LOGI(TAG, "Light Raw: %u",
                     (unsigned int)reading.light_raw);

            ESP_LOGI(TAG, "Light Level (normalized): %.2f%%",
                     reading.light_percent);
        } else {
            ESP_LOGE(TAG, "LDR reading failed: %s",
                     esp_err_to_name(ldr_result));
        }

        ESP_LOGI(TAG, "=====================================");

        TickType_t current_tick = xTaskGetTickCount();

        if ((current_tick - last_mqtt_publish_tick) >=
            pdMS_TO_TICKS(MQTT_PUBLISH_INTERVAL_MS)) {

            last_mqtt_publish_tick = current_tick;

            if (wifi_manager_is_connected() &&
                mqtt_manager_is_connected()) {

                ESP_LOGI(TAG, "Publishing sensor readings to MQTT");

                esp_err_t publish_result =
                    mqtt_manager_publish(&reading);

                if (publish_result != ESP_OK) {
                    ESP_LOGE(TAG, "MQTT publishing failed: %s",
                             esp_err_to_name(publish_result));
                }

            } else {
                ESP_LOGW(TAG,
                         "MQTT publishing skipped: network unavailable");
            }
        }

        vTaskDelay(pdMS_TO_TICKS(SENSOR_SAMPLE_INTERVAL_MS));
    }
}