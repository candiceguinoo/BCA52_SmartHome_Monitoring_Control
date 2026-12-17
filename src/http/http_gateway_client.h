#ifndef HTTP_GATEWAY_CLIENT_H
#define HTTP_GATEWAY_CLIENT_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "sensors/sensor_manager.h"

bool http_gateway_client_is_configured(void);

esp_err_t http_gateway_client_post(
    const sensor_reading_t *reading,
    uint32_t boot_id,
    uint32_t sequence,
    int *http_status
);

#endif
