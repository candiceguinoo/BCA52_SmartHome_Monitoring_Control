#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "http/telemetry_codec.h"

static int tests_run = 0;

#define CHECK(condition) do { \
    tests_run++; \
    if (!(condition)) { \
        fprintf(stderr, "FAIL: %s (line %d)\n", #condition, __LINE__); \
        return 1; \
    } \
} while (0)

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

int main(void)
{
    sensor_reading_t reading = valid_reading();
    sensor_reading_t decoded = {0};
    char json[TELEMETRY_JSON_BUFFER_SIZE];
    size_t json_length = 0;

    /* Expected device IDs */
    CHECK(strcmp(telemetry_expected_device_id(ROOM_KITCHEN),
                 "esp32-kitchen-01") == 0);
    CHECK(strcmp(telemetry_expected_device_id(ROOM_BATHROOM),
                 "esp32-bathroom-01") == 0);
    CHECK(strcmp(telemetry_expected_device_id(ROOM_BEDROOM),
                 "esp32s3-bedroom-01") == 0);
    CHECK(strcmp(telemetry_expected_device_id(ROOM_LIVING_ROOM),
                 "esp32s3-livingroom-01") == 0);
    CHECK(telemetry_expected_device_id(0) == NULL);

    /* Identity validation */
    CHECK(telemetry_identity_is_valid(&reading));
    CHECK(!telemetry_identity_is_valid(NULL));

    reading.device_id[0] = 'X';
    CHECK(!telemetry_identity_is_valid(&reading));
    reading = valid_reading();

    /* Gateway token configuration using dummy test tokens */
#if ROOM_ID == 4
    CHECK(telemetry_auth_token_is_configured(ROOM_KITCHEN));
    CHECK(telemetry_auth_token_is_configured(ROOM_BATHROOM));
    CHECK(telemetry_auth_token_is_configured(ROOM_BEDROOM));
#elif ROOM_ID == 1
    CHECK(telemetry_auth_token_is_configured(ROOM_KITCHEN));
    CHECK(!telemetry_auth_token_is_configured(ROOM_BATHROOM));
    CHECK(!telemetry_auth_token_is_configured(ROOM_BEDROOM));
#elif ROOM_ID == 2
    CHECK(!telemetry_auth_token_is_configured(ROOM_KITCHEN));
    CHECK(telemetry_auth_token_is_configured(ROOM_BATHROOM));
    CHECK(!telemetry_auth_token_is_configured(ROOM_BEDROOM));
#elif ROOM_ID == 3
    CHECK(!telemetry_auth_token_is_configured(ROOM_KITCHEN));
    CHECK(!telemetry_auth_token_is_configured(ROOM_BATHROOM));
    CHECK(telemetry_auth_token_is_configured(ROOM_BEDROOM));
#endif
    CHECK(!telemetry_auth_token_is_configured(ROOM_LIVING_ROOM));
    CHECK(!telemetry_auth_token_is_configured(0));

    /* Valid JSON encoding */
    CHECK(telemetry_json_encode(
        &reading, json, sizeof(json), &json_length) == ESP_OK);
    CHECK(json_length > 0);
    CHECK(json_length < sizeof(json));
    CHECK(strstr(json, "\"room_id\":1") != NULL);

    /* JSON decoding and round-trip values */
    CHECK(telemetry_json_decode(json, json_length, &decoded) == ESP_OK);
    CHECK(decoded.room_id == reading.room_id);
    CHECK(strcmp(decoded.device_id, reading.device_id) == 0);
    CHECK(decoded.timestamp_us == reading.timestamp_us);
    CHECK(fabsf(decoded.temperature_c - reading.temperature_c) < 0.01f);
    CHECK(fabsf(decoded.humidity_percent - reading.humidity_percent) < 0.01f);
    CHECK(decoded.motion_detected == reading.motion_detected);
    CHECK(decoded.pir_valid == reading.pir_valid);
    CHECK(decoded.light_raw == reading.light_raw);
    CHECK(fabsf(decoded.light_percent - reading.light_percent) < 0.01f);

    /* Invalid encoding arguments */
    CHECK(telemetry_json_encode(NULL, json, sizeof(json), &json_length)
          == ESP_ERR_INVALID_ARG);
    CHECK(telemetry_json_encode(&reading, NULL, sizeof(json), &json_length)
          == ESP_ERR_INVALID_ARG);
    CHECK(telemetry_json_encode(&reading, json, sizeof(json), NULL)
          == ESP_ERR_INVALID_ARG);

    /* Insufficient output buffer */
    CHECK(telemetry_json_encode(&reading, json, 2, &json_length)
          == ESP_ERR_INVALID_SIZE);

    /* Invalid sensor values */
    reading = valid_reading();
    reading.temperature_c = NAN;
    CHECK(telemetry_json_encode(&reading, json, sizeof(json), &json_length)
          == ESP_ERR_INVALID_ARG);

    reading = valid_reading();
    reading.humidity_percent = 101.0f;
    CHECK(telemetry_json_encode(&reading, json, sizeof(json), &json_length)
          == ESP_ERR_INVALID_ARG);

    reading = valid_reading();
    reading.light_raw = 4096;
    CHECK(telemetry_json_encode(&reading, json, sizeof(json), &json_length)
          == ESP_ERR_INVALID_ARG);

    reading = valid_reading();
    reading.motion_detected = true;
    reading.pir_valid = false;
    CHECK(telemetry_json_encode(&reading, json, sizeof(json), &json_length)
          == ESP_ERR_INVALID_ARG);

    reading = valid_reading();
    reading.timestamp_us = -1;
    CHECK(telemetry_json_encode(&reading, json, sizeof(json), &json_length)
          == ESP_ERR_INVALID_ARG);

    /* Invalid decoding arguments and malformed input */
    CHECK(telemetry_json_decode(NULL, 1, &decoded) == ESP_ERR_INVALID_ARG);
    CHECK(telemetry_json_decode("{}", 0, &decoded) == ESP_ERR_INVALID_ARG);
    CHECK(telemetry_json_decode("{}", 2, NULL) == ESP_ERR_INVALID_ARG);
    CHECK(telemetry_json_decode("{bad", 4, &decoded) == ESP_ERR_INVALID_ARG);
    CHECK(telemetry_json_decode("{} trailing", 11, &decoded)
          == ESP_ERR_INVALID_ARG);

    /* Wrong device identity */
    {
        const char wrong_id[] =
            "{\"room_id\":1,\"device_id\":\"wrong-device\","
            "\"timestamp_us\":1,\"temperature_c\":25,"
            "\"humidity_percent\":50,\"light_raw\":100,"
            "\"light_percent\":50,\"dht11_valid\":true,"
            "\"motion_detected\":false,\"pir_valid\":true,"
            "\"ldr_valid\":true}";

        CHECK(telemetry_json_decode(
            wrong_id, sizeof(wrong_id) - 1, &decoded)
            == ESP_ERR_INVALID_ARG);
    }

    printf("Telemetry Codec tests passed: %d checks\n", tests_run);
    return 0;
}

