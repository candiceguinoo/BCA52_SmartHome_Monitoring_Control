
#include "sensor_manager.h"

#include <stdio.h>
#include <string.h>

#include "esp_timer.h"
#include "esp_random.h"

#include "dht11.h"
#include "pir.h"
#include "ldr.h"

/* =========================================================
 * SENSOR READING INITIALIZATION
 * ========================================================= */

/**
 * Initialize common information for a sensor reading.
 *
 * Clears the structure and assigns the current room ID,
 * device ID, and device uptime timestamp.
 */
void sensor_manager_init_reading(sensor_reading_t *reading)
{
    if (reading == NULL) {
        return;
    }

    memset(reading, 0, sizeof(*reading));

    reading->room_id = ROOM_ID;

    snprintf(
        reading->device_id,
        sizeof(reading->device_id),
        "%s",
        DEVICE_ID
    );

    /* Device uptime in microseconds, not Unix epoch time. */
    reading->timestamp_us = esp_timer_get_time();
}

/* =========================================================
 * SIMULATED SENSOR READINGS
 * ========================================================= */

/**
 * Generate simulated readings for software testing.
 *
 * This function is retained for testing purposes.
 * Normal hardware operation must use actual sensor readings.
 */
void sensor_manager_read_simulated(sensor_reading_t *reading)
{
    if (reading == NULL) {
        return;
    }

    sensor_manager_init_reading(reading);

    /* Simulated DHT11 readings. */
    reading->temperature_c =
        20.0f + (float)(esp_random() % 1500) / 100.0f;

    reading->humidity_percent =
        40.0f + (float)(esp_random() % 4000) / 100.0f;

    reading->dht11_valid = true;

    /* Simulated PIR reading. */
    reading->motion_detected =
        (esp_random() % 2) != 0;

    reading->pir_valid = true;

    /* Simulated LDR reading. */
    reading->light_raw =
        (uint16_t)(esp_random() % 4096);

    reading->light_percent =
        ((float)reading->light_raw / 4095.0f) * 100.0f;

    reading->ldr_valid = true;
}

/* =========================================================
 * DHT11 TEMPERATURE AND HUMIDITY
 * ========================================================= */

/**
 * Read actual temperature and humidity using DHT11.
 */
esp_err_t sensor_manager_read_dht11(
    sensor_reading_t *reading,
    gpio_num_t dht11_pin
)
{
    if (reading == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    /* Reset previous sensor values before reading. */
    reading->temperature_c = 0.0f;
    reading->humidity_percent = 0.0f;
    reading->dht11_valid = false;

    esp_err_t result = dht11_read(
        dht11_pin,
        &reading->temperature_c,
        &reading->humidity_percent
    );

    reading->dht11_valid = (result == ESP_OK);

    return result;
}

/* =========================================================
 * PIR MOTION SENSOR
 * ========================================================= */

/**
 * Initialize the PIR motion sensor.
 */
esp_err_t sensor_manager_init_pir(gpio_num_t pir_pin)
{
    return pir_init(pir_pin);
}

/**
 * Read actual motion status using the PIR sensor.
 */
esp_err_t sensor_manager_read_pir(
    sensor_reading_t *reading,
    gpio_num_t pir_pin
)
{
    if (reading == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    reading->motion_detected = false;
    reading->pir_valid = false;

    esp_err_t result = pir_read(
        pir_pin,
        &reading->motion_detected
    );

    reading->pir_valid = (result == ESP_OK);

    return result;
}

/* =========================================================
 * LDR LIGHT SENSOR
 * ========================================================= */

/**
 * Initialize the LDR analog input.
 */
esp_err_t sensor_manager_init_ldr(gpio_num_t ldr_pin)
{
    return ldr_init(ldr_pin);
}

/**
 * Read actual light level using the LDR sensor.
 */
esp_err_t sensor_manager_read_ldr(sensor_reading_t *reading)
{
    if (reading == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    reading->light_raw = 0;
    reading->light_percent = 0.0f;
    reading->ldr_valid = false;

    esp_err_t result = ldr_read(
        &reading->light_raw,
        &reading->light_percent
    );

    reading->ldr_valid = (result == ESP_OK);

    return result;
}
