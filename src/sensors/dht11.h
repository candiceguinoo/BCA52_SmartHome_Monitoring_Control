#ifndef DHT11_H
#define DHT11_H

#include "driver/gpio.h"
#include "esp_err.h"

/*
 * Read temperature and humidity from a DHT11 sensor.
 *
 * Parameters:
 *   pin              GPIO connected to the DHT11 DATA pin
 *   temperature_c    Pointer to store temperature in Celsius
 *   humidity_percent Pointer to store relative humidity
 *
 * Returns:
 *   ESP_OK if the reading and checksum are valid.
 *   An ESP error code otherwise.
 */
esp_err_t dht11_read(
    gpio_num_t pin,
    float *temperature_c,
    float *humidity_percent
);

#endif /* DHT11_H */
