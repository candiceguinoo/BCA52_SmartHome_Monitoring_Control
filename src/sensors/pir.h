#ifndef PIR_H
#define PIR_H

#include <stdbool.h>

#include "driver/gpio.h"
#include "esp_err.h"

/*
 * Initialize the PIR motion sensor.
 *
 * Parameters:
 *   pin - GPIO connected to the PIR OUT pin.
 *
 * Returns:
 *   ESP_OK if initialization succeeds.
 */
esp_err_t pir_init(gpio_num_t pin);

/*
 * Read the PIR motion sensor.
 *
 * Parameters:
 *   pin - GPIO connected to the PIR OUT pin.
 *   motion_detected - Pointer to store the motion state.
 *
 * Returns:
 *   ESP_OK if reading succeeds.
 */
esp_err_t pir_read(gpio_num_t pin, bool *motion_detected);

#endif /* PIR_H */