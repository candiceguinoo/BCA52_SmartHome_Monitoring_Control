#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

#include <stdbool.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "esp_err.h"
#include "config/room_config.h"

/* Data collected from one room */
typedef struct {
    room_id_t room_id;
    char device_id[32];

    int64_t timestamp_us;

    /* DHT11 readings */
    float temperature_c;
    float humidity_percent;
    bool dht11_valid;

    /* PIR reading */
    bool motion_detected;
    bool pir_valid;

    /* LDR reading */
    uint16_t light_raw;
    float light_percent;
    bool ldr_valid;

} sensor_reading_t;

/* Generate simulated sensor readings for software testing */
void sensor_manager_read_simulated(sensor_reading_t *reading);

/* Read actual temperature and humidity using DHT11 */
esp_err_t sensor_manager_read_dht11(
    sensor_reading_t *reading,
    gpio_num_t dht11_pin
);

/* Initialize the PIR motion sensor */
esp_err_t sensor_manager_init_pir(gpio_num_t pir_pin);

/* Read actual motion status using the PIR sensor */
esp_err_t sensor_manager_read_pir(
    sensor_reading_t *reading,
    gpio_num_t pir_pin
);

/* Initialize the LDR analog input */
esp_err_t sensor_manager_init_ldr(gpio_num_t ldr_pin);

/* Read actual light level using the LDR sensor */
esp_err_t sensor_manager_read_ldr(sensor_reading_t *reading);

#endif /* SENSOR_MANAGER_H */
