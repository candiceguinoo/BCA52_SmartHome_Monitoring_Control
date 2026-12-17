#include <math.h>
#include <string.h>
#include <unity.h>

#include "sensors/sensor_manager.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "sensors/dht11.h"
#include "sensors/pir.h"
#include "sensors/ldr.h"

/* Compile the actual production implementation. */
#include "../../src/sensors/sensor_manager.c"

static unsigned int random_index = 0;

static const uint32_t random_values[] = {
    500, 2000, 1, 4095,
    1499, 3999, 0, 0
};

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

/* Hardware driver stubs. */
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

void setUp(void)
{
    random_index = 0;
}

void tearDown(void) {}

void test_init_reading(void)
{
    sensor_reading_t reading;
    memset(&reading, 0xFF, sizeof(reading));

    sensor_manager_init_reading(&reading);

    TEST_ASSERT_EQUAL(ROOM_ID, reading.room_id);
    TEST_ASSERT_EQUAL_STRING(DEVICE_ID, reading.device_id);
    TEST_ASSERT_EQUAL(1234567, reading.timestamp_us);

    TEST_ASSERT_EQUAL(0, reading.boot_id);
    TEST_ASSERT_EQUAL(0, reading.sequence);
    TEST_ASSERT_FALSE(reading.pir_edge);

    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, reading.temperature_c);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, reading.humidity_percent);
    TEST_ASSERT_FALSE(reading.dht11_valid);

    TEST_ASSERT_FALSE(reading.motion_detected);
    TEST_ASSERT_FALSE(reading.pir_valid);

    TEST_ASSERT_EQUAL(0, reading.light_raw);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, reading.light_percent);
    TEST_ASSERT_FALSE(reading.ldr_valid);
}

void test_init_null(void)
{
    sensor_manager_init_reading(NULL);
    TEST_PASS();
}

void test_simulated_reading(void)
{
    sensor_reading_t reading;

    sensor_manager_read_simulated(&reading);

    TEST_ASSERT_EQUAL(ROOM_ID, reading.room_id);
    TEST_ASSERT_EQUAL_STRING(DEVICE_ID, reading.device_id);
    TEST_ASSERT_EQUAL(1234567, reading.timestamp_us);

    TEST_ASSERT_TRUE(reading.temperature_c >= 20.0f);
    TEST_ASSERT_TRUE(reading.temperature_c < 35.0f);

    TEST_ASSERT_TRUE(reading.humidity_percent >= 40.0f);
    TEST_ASSERT_TRUE(reading.humidity_percent < 80.0f);

    TEST_ASSERT_TRUE(reading.dht11_valid);

    TEST_ASSERT_TRUE(reading.motion_detected);
    TEST_ASSERT_TRUE(reading.pir_valid);

    TEST_ASSERT_EQUAL(4095, reading.light_raw);
    TEST_ASSERT_TRUE(reading.light_percent >= 0.0f);
    TEST_ASSERT_TRUE(reading.light_percent <= 100.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 100.0f, reading.light_percent);
    TEST_ASSERT_TRUE(reading.ldr_valid);
}

void test_simulated_null(void)
{
    sensor_manager_read_simulated(NULL);
    TEST_PASS();
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_init_reading);
    RUN_TEST(test_init_null);
    RUN_TEST(test_simulated_reading);
    RUN_TEST(test_simulated_null);

    return UNITY_END();
}
