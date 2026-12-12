
#include "dht11.h"

#include <stdint.h>
#include <stdbool.h>

#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "esp_log.h"

#define DHT11_START_LOW_US          20000
#define DHT11_RESPONSE_TIMEOUT_US   150
#define DHT11_BIT_THRESHOLD_US      50

static const char *TAG = "DHT11";

static bool wait_for_level(
    gpio_num_t pin,
    int level,
    uint32_t timeout_us
)
{
    int64_t start = esp_timer_get_time();

    while (gpio_get_level(pin) != level) {
        if ((esp_timer_get_time() - start) >= timeout_us) {
            return false;
        }
    }

    return true;
}

esp_err_t dht11_read(
    gpio_num_t pin,
    float *temperature_c,
    float *humidity_percent
)
{
    if (temperature_c == NULL || humidity_percent == NULL ||
        !GPIO_IS_VALID_GPIO(pin) ||
        !GPIO_IS_VALID_OUTPUT_GPIO(pin)) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t data[5] = {0};

    gpio_config_t config = {
        .pin_bit_mask = (1ULL << pin),
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    esp_err_t result = gpio_config(&config);

    if (result != ESP_OK) {
        return result;
    }

    /* Send the DHT11 start signal. */
    gpio_set_level(pin, 0);
    esp_rom_delay_us(DHT11_START_LOW_US);

    /* Release the DATA line. */
    gpio_set_level(pin, 1);
    esp_rom_delay_us(30);

    /* Check each stage of the sensor response. */
    if (!wait_for_level(pin, 0, DHT11_RESPONSE_TIMEOUT_US)) {
        ESP_LOGW(TAG, "Timeout: waiting for response LOW");
        return ESP_ERR_TIMEOUT;
    }

    if (!wait_for_level(pin, 1, DHT11_RESPONSE_TIMEOUT_US)) {
        ESP_LOGW(TAG, "Timeout: waiting for response HIGH");
        return ESP_ERR_TIMEOUT;
    }

    if (!wait_for_level(pin, 0, DHT11_RESPONSE_TIMEOUT_US)) {
        ESP_LOGW(TAG, "Timeout: waiting for response DATA LOW");
        return ESP_ERR_TIMEOUT;
    }

    /* Read the 40-bit sensor response. */
    for (int bit = 0; bit < 40; bit++) {

        if (!wait_for_level(pin, 1, DHT11_RESPONSE_TIMEOUT_US)) {
            ESP_LOGW(TAG, "Timeout: waiting for bit %d HIGH", bit);
            return ESP_ERR_TIMEOUT;
        }

        int64_t pulse_start = esp_timer_get_time();

        if (!wait_for_level(pin, 0, DHT11_RESPONSE_TIMEOUT_US)) {
            ESP_LOGW(TAG, "Timeout: waiting for bit %d LOW", bit);
            return ESP_ERR_TIMEOUT;
        }

        int64_t pulse_duration = esp_timer_get_time() - pulse_start;

        data[bit / 8] <<= 1;

        if (pulse_duration >= DHT11_BIT_THRESHOLD_US) {
            data[bit / 8] |= 1;
        }
    }

    /* Verify the checksum. */
    uint8_t checksum =
        (uint8_t)(data[0] + data[1] + data[2] + data[3]);

    if (checksum != data[4]) {
        ESP_LOGW(TAG, "Checksum mismatch");
        return ESP_ERR_INVALID_CRC;
    }

    /* Extract humidity. */
    *humidity_percent =
        (float)data[0] + ((float)data[1] / 10.0f);

    /* Extract temperature, including the sign bit. */
    if (data[2] & 0x80) {
        *temperature_c =
            -((float)(data[2] & 0x7F) + ((float)data[3] / 10.0f));
    } else {
        *temperature_c =
            (float)data[2] + ((float)data[3] / 10.0f);
    }

    return ESP_OK;
}
