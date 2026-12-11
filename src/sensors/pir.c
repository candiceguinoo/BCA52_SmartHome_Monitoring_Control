#include "pir.h"

esp_err_t pir_init(gpio_num_t pin)
{
    if (!GPIO_IS_VALID_GPIO(pin)) {
        return ESP_ERR_INVALID_ARG;
    }

    gpio_config_t config = {
        .pin_bit_mask = (1ULL << pin),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    return gpio_config(&config);
}

esp_err_t pir_read(gpio_num_t pin, bool *motion_detected)
{
    if (motion_detected == NULL || !GPIO_IS_VALID_GPIO(pin)) {
        return ESP_ERR_INVALID_ARG;
    }

    *motion_detected = (gpio_get_level(pin) == 1);

    return ESP_OK;
}