#ifndef LDR_H
#define LDR_H

#include <stdint.h>

#include "esp_err.h"
#include "driver/gpio.h"

/* Initialize the LDR analog input. */
esp_err_t ldr_init(gpio_num_t pin);

/* Read the raw ADC value and light percentage. */
esp_err_t ldr_read(
    uint16_t *raw_value,
    float *light_percent
);

#endif /* LDR_H */
