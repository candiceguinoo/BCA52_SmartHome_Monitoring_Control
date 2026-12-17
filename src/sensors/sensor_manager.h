
#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

#include <stdbool.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "esp_err.h"
#include "config/room_config.h"

/* Data collected from one room. */
typedef struct {
    room_id_t room_id;
    char device_id[32];

    /* Timestamp in microseconds since device startup. */
    int64_t timestamp_us;
    uint32_t boot_id;
    uint32_t sequence;
    bool pir_edge;

    /* DHT11 temperature and humidity readings. */
    float temperature_c;
    float humidity_percent;
    bool dht11_valid;

    /* PIR motion sensor reading. */
    bool motion_detected;
    bool pir_valid;

    /* LDR light sensor reading. */
    uint16_t light_raw;
    float light_percent;
    bool ldr_valid;

} sensor_reading_t;

/**
 * @brief Initialize a sensor reading structure.
 *
 * Clears previous values and assigns the current room ID,
 * device ID, and device uptime timestamp.
 */
void sensor_manager_init_reading(sensor_reading_t *reading);

/**
 * @brief Generate simulated sensor readings for software testing.
 *
 * This function is retained for testing only. Normal hardware
 * operation should use the actual sensor reading functions.
 */
void sensor_manager_read_simulated(sensor_reading_t *reading);

/**
 * @brief Read actual temperature and humidity using DHT11.
 */
esp_err_t sensor_manager_read_dht11(
    sensor_reading_t *reading,
    gpio_num_t dht11_pin
);

/**
 * @brief Initialize the PIR motion sensor.
 */
esp_err_t sensor_manager_init_pir(gpio_num_t pir_pin);

/**
 * @brief Read actual motion status using the PIR sensor.
 */
esp_err_t sensor_manager_read_pir(
    sensor_reading_t *reading,
    gpio_num_t pir_pin
);

/**
 * @brief Initialize the LDR analog input.
 */
esp_err_t sensor_manager_init_ldr(gpio_num_t ldr_pin);

/**
 * @brief Read actual light level using the LDR sensor.
 */
esp_err_t sensor_manager_read_ldr(sensor_reading_t *reading);

#endif /* SENSOR_MANAGER_H */
