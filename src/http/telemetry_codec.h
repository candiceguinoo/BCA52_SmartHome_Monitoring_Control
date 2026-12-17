#ifndef TELEMETRY_CODEC_H
#define TELEMETRY_CODEC_H

#include <stdbool.h>
#include <stddef.h>

#include "esp_err.h"
#include "sensors/sensor_manager.h"

#define TELEMETRY_JSON_BUFFER_SIZE 384

bool telemetry_identity_is_valid(const sensor_reading_t *reading);
const char *telemetry_expected_device_id(int room_id);
const char *telemetry_auth_token_for_room(int room_id);
bool telemetry_auth_token_is_configured(int room_id);

esp_err_t telemetry_json_encode(
    const sensor_reading_t *reading,
    char *json,
    size_t json_size,
    size_t *json_length
);

esp_err_t telemetry_json_decode(
    const char *json,
    size_t json_length,
    sensor_reading_t *reading
);

#endif
