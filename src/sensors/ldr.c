#include "ldr.h"

#include <stdbool.h>
#include <stddef.h>

#include "esp_adc/adc_oneshot.h"

static adc_oneshot_unit_handle_t adc1_handle;
static bool adc_initialized = false;

#if defined(CONFIG_IDF_TARGET_ESP32S3)
#define LDR_ADC_CHANNEL ADC_CHANNEL_0
#define LDR_EXPECTED_GPIO GPIO_NUM_1
#else
#define LDR_ADC_CHANNEL ADC_CHANNEL_6
#define LDR_EXPECTED_GPIO GPIO_NUM_34
#endif

#define LDR_ADC_MAX_VALUE 4095.0f

/* Initialize the LDR ADC input. */
esp_err_t ldr_init(gpio_num_t pin)
{
    if (!GPIO_IS_VALID_GPIO(pin) || pin != LDR_EXPECTED_GPIO) {
        return ESP_ERR_INVALID_ARG;
    }

    if (adc_initialized) {
        return ESP_OK;
    }

    adc_oneshot_unit_init_cfg_t unit_config = {
        .unit_id = ADC_UNIT_1,
        .ulp_mode = ADC_ULP_MODE_DISABLE
    };

    esp_err_t result = adc_oneshot_new_unit(
        &unit_config,
        &adc1_handle
    );

    if (result != ESP_OK) {
        return result;
    }

    adc_oneshot_chan_cfg_t channel_config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN_DB_12
    };

    result = adc_oneshot_config_channel(
        adc1_handle,
        LDR_ADC_CHANNEL,
        &channel_config
    );

    if (result != ESP_OK) {
        adc_oneshot_del_unit(adc1_handle);
        adc1_handle = NULL;
        return result;
    }

    adc_initialized = true;

    return ESP_OK;
}

/* Read the raw ADC value and normalized percentage. */
esp_err_t ldr_read(
    uint16_t *raw_value,
    float *light_percent
)
{
    if (raw_value == NULL || light_percent == NULL ||
        !adc_initialized) {
        return ESP_ERR_INVALID_ARG;
    }

    int adc_value = 0;

    esp_err_t result = adc_oneshot_read(
        adc1_handle,
        LDR_ADC_CHANNEL,
        &adc_value
    );

    if (result != ESP_OK) {
        return result;
    }

    *raw_value = (uint16_t)adc_value;

    *light_percent =
        ((float)adc_value / LDR_ADC_MAX_VALUE) * 100.0f;

    return ESP_OK;
}
