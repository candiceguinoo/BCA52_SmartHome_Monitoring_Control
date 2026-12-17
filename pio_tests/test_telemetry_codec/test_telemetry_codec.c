#include <math.h>
#include <string.h>
#include <unity.h>

#include "http/telemetry_codec.h"

/* Compile the actual production implementation and cJSON. */
#include "../../src/http/telemetry_codec.c"
#include "../../managed_components/espressif__cjson/cJSON/cJSON.c"

static sensor_reading_t valid_reading(void)
{
    sensor_reading_t reading = {0};

    reading.room_id = ROOM_KITCHEN;
    strcpy(reading.device_id, "esp32-kitchen-01");
    reading.timestamp_us = 123456;
    reading.boot_id = 10;
    reading.sequence = 20;
    reading.pir_edge = true;
    reading.temperature_c = 25.5f;
    reading.humidity_percent = 60.0f;
    reading.dht11_valid = true;
    reading.motion_detected = true;
    reading.pir_valid = true;
    reading.light_raw = 2048;
    reading.light_percent = 50.0f;
    reading.ldr_valid = true;

    return reading;
}

void setUp(void) {}
void tearDown(void) {}

void test_expected_device_ids(void)
{
    TEST_ASSERT_EQUAL_STRING("esp32-kitchen-01",
        telemetry_expected_device_id(ROOM_KITCHEN));
    TEST_ASSERT_EQUAL_STRING("esp32-bathroom-01",
        telemetry_expected_device_id(ROOM_BATHROOM));
    TEST_ASSERT_EQUAL_STRING("esp32s3-bedroom-01",
        telemetry_expected_device_id(ROOM_BEDROOM));
    TEST_ASSERT_EQUAL_STRING("esp32s3-livingroom-01",
        telemetry_expected_device_id(ROOM_LIVING_ROOM));
    TEST_ASSERT_NULL(telemetry_expected_device_id(0));
}

void test_identity_validation(void)
{
    sensor_reading_t reading = valid_reading();

    TEST_ASSERT_TRUE(telemetry_identity_is_valid(&reading));
    TEST_ASSERT_FALSE(telemetry_identity_is_valid(NULL));

    reading.device_id[0] = 'X';
    TEST_ASSERT_FALSE(telemetry_identity_is_valid(&reading));
}

void test_gateway_token_configuration(void)
{
    TEST_ASSERT_TRUE(telemetry_auth_token_is_configured(ROOM_KITCHEN));
    TEST_ASSERT_FALSE(telemetry_auth_token_is_configured(ROOM_BATHROOM));
    TEST_ASSERT_FALSE(telemetry_auth_token_is_configured(ROOM_BEDROOM));
    TEST_ASSERT_FALSE(telemetry_auth_token_is_configured(ROOM_LIVING_ROOM));
    TEST_ASSERT_FALSE(telemetry_auth_token_is_configured(0));
}

void test_valid_json_encoding_and_round_trip(void)
{
    sensor_reading_t reading = valid_reading();
    sensor_reading_t decoded = {0};
    char json[TELEMETRY_JSON_BUFFER_SIZE];
    size_t json_length = 0;

    TEST_ASSERT_EQUAL(ESP_OK,
        telemetry_json_encode(&reading, json, sizeof(json), &json_length));

    TEST_ASSERT_GREATER_THAN(0, json_length);
    TEST_ASSERT_LESS_THAN(sizeof(json), json_length);
    TEST_ASSERT_NOT_NULL(strstr(json, "\"room_id\":1"));

    TEST_ASSERT_EQUAL(ESP_OK,
        telemetry_json_decode(json, json_length, &decoded));

    TEST_ASSERT_EQUAL(reading.room_id, decoded.room_id);
    TEST_ASSERT_EQUAL_STRING(reading.device_id, decoded.device_id);
    TEST_ASSERT_EQUAL(reading.timestamp_us, decoded.timestamp_us);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, reading.temperature_c, decoded.temperature_c);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, reading.humidity_percent, decoded.humidity_percent);
    TEST_ASSERT_EQUAL(reading.motion_detected, decoded.motion_detected);
    TEST_ASSERT_EQUAL(reading.pir_valid, decoded.pir_valid);
    TEST_ASSERT_EQUAL(reading.light_raw, decoded.light_raw);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, reading.light_percent, decoded.light_percent);
}

void test_invalid_encoding_arguments(void)
{
    sensor_reading_t reading = valid_reading();
    char json[TELEMETRY_JSON_BUFFER_SIZE];
    size_t json_length = 0;

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG,
        telemetry_json_encode(NULL, json, sizeof(json), &json_length));

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG,
        telemetry_json_encode(&reading, NULL, sizeof(json), &json_length));

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG,
        telemetry_json_encode(&reading, json, sizeof(json), NULL));

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_SIZE,
        telemetry_json_encode(&reading, json, 2, &json_length));
}

void test_invalid_sensor_values(void)
{
    sensor_reading_t reading = valid_reading();
    char json[TELEMETRY_JSON_BUFFER_SIZE];
    size_t json_length = 0;

    reading.temperature_c = NAN;
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG,
        telemetry_json_encode(&reading, json, sizeof(json), &json_length));

    reading = valid_reading();
    reading.humidity_percent = 101.0f;
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG,
        telemetry_json_encode(&reading, json, sizeof(json), &json_length));

    reading = valid_reading();
    reading.light_raw = 4096;
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG,
        telemetry_json_encode(&reading, json, sizeof(json), &json_length));

    reading = valid_reading();
    reading.motion_detected = true;
    reading.pir_valid = false;
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG,
        telemetry_json_encode(&reading, json, sizeof(json), &json_length));

    reading = valid_reading();
    reading.timestamp_us = -1;
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG,
        telemetry_json_encode(&reading, json, sizeof(json), &json_length));
}

void test_invalid_json_decoding_arguments(void)
{
    sensor_reading_t decoded = {0};

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG,
        telemetry_json_decode(NULL, 1, &decoded));

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG,
        telemetry_json_decode("{}", 0, &decoded));

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG,
        telemetry_json_decode("{}", 2, NULL));

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG,
        telemetry_json_decode("{bad", 4, &decoded));

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG,
        telemetry_json_decode("{} trailing", 11, &decoded));
}

void test_wrong_device_identity_is_rejected(void)
{
    const char wrong_id[] =
        "{\"room_id\":1,\"device_id\":\"wrong-device\","
        "\"timestamp_us\":1,\"temperature_c\":25,"
        "\"humidity_percent\":50,\"light_raw\":100,"
        "\"light_percent\":50,\"dht11_valid\":true,"
        "\"motion_detected\":false,\"pir_valid\":true,"
        "\"ldr_valid\":true}";

    sensor_reading_t decoded = {0};

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG,
        telemetry_json_decode(wrong_id, sizeof(wrong_id) - 1, &decoded));
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_expected_device_ids);
    RUN_TEST(test_identity_validation);
    RUN_TEST(test_gateway_token_configuration);
    RUN_TEST(test_valid_json_encoding_and_round_trip);
    RUN_TEST(test_invalid_encoding_arguments);
    RUN_TEST(test_invalid_sensor_values);
    RUN_TEST(test_invalid_json_decoding_arguments);
    RUN_TEST(test_wrong_device_identity_is_rejected);

    return UNITY_END();
}
