#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "sensor_manager.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "dht11.h"
#include "pir.h"
#include "ldr.h"

static int checks = 0;
static unsigned int random_index = 0;

static const uint32_t random_values[] = {
    500, 2000, 1, 4095,
    1499, 3999, 0, 0
};

#define CHECK(condition) do { \
    checks++; \
    if (!(condition)) { \
        fprintf(stderr, "FAIL: %s (line %d)\n", #condition, __LINE__); \
        return 1; \
    } \
} while (0)

/* Deterministic ESP-IDF host stubs. */
int64_t esp_timer_get_time(void)
{
    return 1234567;
}

uint32_t esp_random(void)
{
    uint32_t value =
        random_values[random_index %
        (sizeof(random_values) / sizeof(random_values[0]))];

    random_index++;
    return value;
}

/* Hardware driver stubs: not used by these tests. */
esp_err_t dht11_read(gpio_num_t pin, float *temperature, float *humidity)
{
    (void)pin;
    (void)temperature;
    (void)humidity;
    return ESP_OK;
}

esp_err_t pir_init(gpio_num_t pin)
{
    (void)pin;
    return ESP_OK;
}

esp_err_t pir_read(gpio_num_t pin, bool *motion)
{
    (void)pin;
    (void)motion;
    return ESP_OK;
}

esp_err_t ldr_init(gpio_num_t pin)
{
    (void)pin;
    return ESP_OK;
}

esp_err_t ldr_read(uint16_t *raw, float *percent)
{
    (void)raw;
    (void)percent;
    return ESP_OK;
}

static int test_init_reading(void)
{
    sensor_reading_t reading;
    memset(&reading, 0xFF, sizeof(reading));

    sensor_manager_init_reading(&reading);

    CHECK(reading.room_id == ROOM_ID);
    CHECK(strcmp(reading.device_id, DEVICE_ID) == 0);
    CHECK(reading.timestamp_us == 1234567);

    CHECK(reading.boot_id == 0);
    CHECK(reading.sequence == 0);
    CHECK(reading.pir_edge == false);

    CHECK(reading.temperature_c == 0.0f);
    CHECK(reading.humidity_percent == 0.0f);
    CHECK(reading.dht11_valid == false);

    CHECK(reading.motion_detected == false);
    CHECK(reading.pir_valid == false);

    CHECK(reading.light_raw == 0);
    CHECK(reading.light_percent == 0.0f);
    CHECK(reading.ldr_valid == false);

    return 0;
}

static int test_init_null(void)
{
    sensor_manager_init_reading(NULL);
    CHECK(true);
    return 0;
}

static int test_simulated_reading(void)
{
    sensor_reading_t reading;
    random_index = 0;

    sensor_manager_read_simulated(&reading);

    CHECK(reading.room_id == ROOM_ID);
    CHECK(strcmp(reading.device_id, DEVICE_ID) == 0);
    CHECK(reading.timestamp_us == 1234567);

    CHECK(reading.temperature_c >= 20.0f);
    CHECK(reading.temperature_c < 35.0f);

    CHECK(reading.humidity_percent >= 40.0f);
    CHECK(reading.humidity_percent < 80.0f);

    CHECK(reading.dht11_valid == true);

    CHECK(reading.motion_detected == true);
    CHECK(reading.pir_valid == true);

    CHECK(reading.light_raw == 4095);
    CHECK(reading.light_percent >= 0.0f);
    CHECK(reading.light_percent <= 100.0f);
    CHECK(fabsf(reading.light_percent - 100.0f) < 0.01f);
    CHECK(reading.ldr_valid == true);

    return 0;
}

static int test_simulated_null(void)
{
    sensor_manager_read_simulated(NULL);
    CHECK(true);
    return 0;
}

int main(void)
{
    if (test_init_reading() != 0) return 1;
    if (test_init_null() != 0) return 1;
    if (test_simulated_reading() != 0) return 1;
    if (test_simulated_null() != 0) return 1;

    printf("Sensor Manager tests passed: %d checks\n", checks);
    return 0;
}
