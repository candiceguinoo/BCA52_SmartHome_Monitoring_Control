#include <stdint.h>
#include <stdbool.h>

#include "driver/ledc.h"
#include "esp_log.h"

#include "config/app_config.h"
#include "servo.h"

static const char *TAG = "SERVO";

#define SERVO_LEDC_MODE          LEDC_LOW_SPEED_MODE
#define SERVO_LEDC_TIMER         LEDC_TIMER_0
#define SERVO_LEDC_CHANNEL       LEDC_CHANNEL_0
#define SERVO_PWM_FREQUENCY      50
#define SERVO_DUTY_RESOLUTION    LEDC_TIMER_13_BIT

#define SERVO_PERIOD_US          20000
#define SERVO_MIN_PULSE_US       500
#define SERVO_MAX_PULSE_US       2500
#define SERVO_MAX_DUTY           ((1U << 13) - 1U)

static bool servo_initialized = false;

esp_err_t servo_init(void)
{
    if (servo_initialized) {
        return ESP_OK;
    }

    ledc_timer_config_t timer_config = {
        .speed_mode = SERVO_LEDC_MODE,
        .duty_resolution = SERVO_DUTY_RESOLUTION,
        .timer_num = SERVO_LEDC_TIMER,
        .freq_hz = SERVO_PWM_FREQUENCY,
        .clk_cfg = LEDC_AUTO_CLK
    };

    esp_err_t result = ledc_timer_config(&timer_config);

    if (result != ESP_OK) {
        ESP_LOGE(TAG, "LEDC timer initialization failed: %s",
                 esp_err_to_name(result));
        return result;
    }

    ledc_channel_config_t channel_config = {
        .gpio_num = SERVO_GPIO,
        .speed_mode = SERVO_LEDC_MODE,
        .channel = SERVO_LEDC_CHANNEL,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = SERVO_LEDC_TIMER,
        .duty = 0,
        .hpoint = 0
    };

    result = ledc_channel_config(&channel_config);

    if (result != ESP_OK) {
        ESP_LOGE(TAG, "LEDC channel initialization failed: %s",
                 esp_err_to_name(result));
        return result;
    }

    servo_initialized = true;

    ESP_LOGI(TAG, "SG90 initialized on GPIO%d", SERVO_GPIO);

    return servo_set_angle(0);
}

esp_err_t servo_set_angle(int angle)
{
    if (!servo_initialized) {
        ESP_LOGE(TAG, "Servo is not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    if (angle < 0 || angle > 180) {
        ESP_LOGE(TAG, "Invalid servo angle: %d", angle);
        return ESP_ERR_INVALID_ARG;
    }

    uint32_t pulse_us =
        SERVO_MIN_PULSE_US +
        ((uint32_t)angle *
         (SERVO_MAX_PULSE_US - SERVO_MIN_PULSE_US)) / 180U;

    uint32_t duty =
        (pulse_us * SERVO_MAX_DUTY) / SERVO_PERIOD_US;

    esp_err_t result = ledc_set_duty(
        SERVO_LEDC_MODE,
        SERVO_LEDC_CHANNEL,
        duty
    );

    if (result != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set servo duty");
        return result;
    }

    result = ledc_update_duty(
        SERVO_LEDC_MODE,
        SERVO_LEDC_CHANNEL
    );

    if (result != ESP_OK) {
        ESP_LOGE(TAG, "Failed to update servo duty");
        return result;
    }

    ESP_LOGI(TAG, "Servo moved to %d degrees", angle);

    return ESP_OK;
}