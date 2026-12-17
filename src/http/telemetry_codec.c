#include "telemetry_codec.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "cJSON.h"

#include "config/gateway_settings.h"

const char *telemetry_expected_device_id(int room_id)
{
    switch (room_id) {
        case ROOM_KITCHEN:
            return "esp32-kitchen-01";
        case ROOM_BATHROOM:
            return "esp32-bathroom-01";
        case ROOM_BEDROOM:
            return "esp32s3-bedroom-01";
        case ROOM_LIVING_ROOM:
            return "esp32s3-livingroom-01";
        default:
            return NULL;
    }
}

bool telemetry_identity_is_valid(const sensor_reading_t *reading)
{
    if (reading == NULL) {
        return false;
    }

    const char *expected = telemetry_expected_device_id(reading->room_id);
    return expected != NULL &&
        strcmp(reading->device_id, expected) == 0;
}

const char *telemetry_auth_token_for_room(int room_id)
{
    switch (room_id) {
#if ROOM_ID == 4
        case ROOM_KITCHEN:
            return SMART_HOME_GATEWAY_TOKEN_KITCHEN;
        case ROOM_BATHROOM:
            return SMART_HOME_GATEWAY_TOKEN_BATHROOM;
        case ROOM_BEDROOM:
            return SMART_HOME_GATEWAY_TOKEN_BEDROOM;
#elif ROOM_ID == 1
        case ROOM_KITCHEN:
            return SMART_HOME_GATEWAY_TOKEN_KITCHEN;
#elif ROOM_ID == 2
        case ROOM_BATHROOM:
            return SMART_HOME_GATEWAY_TOKEN_BATHROOM;
#elif ROOM_ID == 3
        case ROOM_BEDROOM:
            return SMART_HOME_GATEWAY_TOKEN_BEDROOM;
#endif
        default:
            return NULL;
    }
}

bool telemetry_auth_token_is_configured(int room_id)
{
    const char *token = telemetry_auth_token_for_room(room_id);

    return token != NULL &&
        strlen(token) >= 32 &&
        strlen(token) < 128;
}

esp_err_t telemetry_json_encode(
    const sensor_reading_t *reading,
    char *json,
    size_t json_size,
    size_t *json_length
)
{
    if (reading == NULL || json == NULL || json_length == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (!telemetry_identity_is_valid(reading)) {
        return ESP_ERR_INVALID_ARG;
    }

    if (reading->timestamp_us < 0 ||
        !isfinite(reading->temperature_c) ||
        reading->temperature_c < -40.0f ||
        reading->temperature_c > 125.0f ||
        !isfinite(reading->humidity_percent) ||
        reading->humidity_percent < 0.0f ||
        reading->humidity_percent > 100.0f ||
        reading->light_raw > 4095 ||
        !isfinite(reading->light_percent) ||
        reading->light_percent < 0.0f ||
        reading->light_percent > 100.0f ||
        (!reading->pir_valid && reading->motion_detected)) {
        return ESP_ERR_INVALID_ARG;
    }

    int written = snprintf(
        json,
        json_size,
        "{"
            "\"room_id\":%d,"
            "\"device_id\":\"%s\","
            "\"timestamp_us\":%lld,\"boot_id\":%lu,\"sample_seq\":%lu,\"pir_edge\":%s,"
            "\"temperature_c\":%.1f,"
            "\"humidity_percent\":%.1f,"
            "\"dht11_valid\":%s,"
            "\"motion_detected\":%s,"
            "\"pir_valid\":%s,"
            "\"light_raw\":%u,"
            "\"light_percent\":%.2f,"
            "\"ldr_valid\":%s"
        "}",
        (int)reading->room_id,
        reading->device_id,
        (long long)reading->timestamp_us,
        (unsigned long)reading->boot_id, (unsigned long)reading->sequence,
        reading->pir_edge ? "true" : "false",
        reading->temperature_c,
        reading->humidity_percent,
        reading->dht11_valid ? "true" : "false",
        reading->motion_detected ? "true" : "false",
        reading->pir_valid ? "true" : "false",
        (unsigned int)reading->light_raw,
        reading->light_percent,
        reading->ldr_valid ? "true" : "false"
    );

    if (written < 0 || (size_t)written >= json_size) {
        return ESP_ERR_INVALID_SIZE;
    }

    *json_length = (size_t)written;
    return ESP_OK;
}

static bool read_number(
    const cJSON *object,
    const char *name,
    double *value
)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, name);

    if (!cJSON_IsNumber(item) || !isfinite(item->valuedouble)) {
        return false;
    }

    *value = item->valuedouble;
    return true;
}

static bool read_boolean(
    const cJSON *object,
    const char *name,
    bool *value
)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, name);

    if (!cJSON_IsBool(item)) {
        return false;
    }

    *value = cJSON_IsTrue(item);
    return true;
}

esp_err_t telemetry_json_decode(
    const char *json,
    size_t json_length,
    sensor_reading_t *reading
)
{
    if (json == NULL || json_length == 0 || reading == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    const char *parse_end = NULL;
    cJSON *root = cJSON_ParseWithLengthOpts(
        json,
        json_length,
        &parse_end,
        0
    );

    if (root == NULL || !cJSON_IsObject(root) || parse_end == NULL) {
        cJSON_Delete(root);
        return ESP_ERR_INVALID_ARG;
    }

    const char *json_end = json + json_length;
    while (parse_end < json_end &&
           (*parse_end == ' ' || *parse_end == '\t' ||
            *parse_end == '\r' || *parse_end == '\n')) {
        parse_end++;
    }

    if (parse_end != json_end) {
        cJSON_Delete(root);
        return ESP_ERR_INVALID_ARG;
    }

    double room_id;
    double timestamp_us;
    double temperature_c;
    double humidity_percent;
    double light_raw;
    double light_percent;
    const cJSON *device_id =
        cJSON_GetObjectItemCaseSensitive(root, "device_id");

    sensor_reading_t parsed = {0};
    // Older clients supply event identity in authenticated request headers only.
    bool valid_fields =
        (!cJSON_HasObjectItem(root, "pir_edge") || read_boolean(root, "pir_edge", &parsed.pir_edge)) &&
        read_number(root, "room_id", &room_id) &&
        read_number(root, "timestamp_us", &timestamp_us) &&
        read_number(root, "temperature_c", &temperature_c) &&
        read_number(root, "humidity_percent", &humidity_percent) &&
        read_number(root, "light_raw", &light_raw) &&
        read_number(root, "light_percent", &light_percent) &&
        read_boolean(root, "dht11_valid", &parsed.dht11_valid) &&
        read_boolean(root, "motion_detected", &parsed.motion_detected) &&
        read_boolean(root, "pir_valid", &parsed.pir_valid) &&
        read_boolean(root, "ldr_valid", &parsed.ldr_valid) &&
        cJSON_IsString(device_id) &&
        device_id->valuestring != NULL;

    if (!valid_fields ||
        room_id < ROOM_KITCHEN ||
        room_id > ROOM_LIVING_ROOM ||
        room_id != (int)room_id ||
        timestamp_us < 0.0 ||
        timestamp_us > 9007199254740991.0 ||
        timestamp_us != (int64_t)timestamp_us ||
        temperature_c < -40.0 ||
        temperature_c > 125.0 ||
        humidity_percent < 0.0 ||
        humidity_percent > 100.0 ||
        light_raw < 0.0 ||
        light_raw > 4095.0 ||
        light_raw != (int)light_raw ||
        light_percent < 0.0 ||
        light_percent > 100.0 ||
        (!parsed.pir_valid && parsed.motion_detected) ||
        strlen(device_id->valuestring) >= sizeof(parsed.device_id)) {
        cJSON_Delete(root);
        return ESP_ERR_INVALID_ARG;
    }

    parsed.room_id = (room_id_t)(int)room_id;
    parsed.timestamp_us = (int64_t)timestamp_us;
    parsed.temperature_c = (float)temperature_c;
    parsed.humidity_percent = (float)humidity_percent;
    parsed.light_raw = (uint16_t)light_raw;
    parsed.light_percent = (float)light_percent;
    memcpy(
        parsed.device_id,
        device_id->valuestring,
        strlen(device_id->valuestring) + 1
    );

    cJSON_Delete(root);

    if (!telemetry_identity_is_valid(&parsed)) {
        return ESP_ERR_INVALID_ARG;
    }

    *reading = parsed;
    return ESP_OK;
}
