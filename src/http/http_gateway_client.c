#include "http_gateway_client.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "esp_http_client.h"

#include "config/app_config.h"
#include "config/gateway_settings.h"
#include "config/room_config.h"
#include "http/telemetry_codec.h"

#if ROOM_ID != 4
#include "mdns.h"
#include "lwip/inet.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "network/wifi_manager.h"

// Owned by the HTTP worker only. Sensor acquisition runs independently.
static esp_http_client_handle_t connection;
static char connected_host[16];
static int64_t connect_us, headers_us, status_us;
static esp_err_t timing(esp_http_client_event_t *e)
{
    int64_t now = esp_timer_get_time();
    if (e->event_id == HTTP_EVENT_ON_CONNECTED) connect_us = now;
    if (e->event_id == HTTP_EVENT_HEADERS_SENT) headers_us = now;
    if (e->event_id == HTTP_EVENT_ON_STATUS_CODE) status_us = now;
    return ESP_OK;
}

static void close_client(void)
{
    if (connection) esp_http_client_cleanup(connection);
    connection = NULL;
}

static char resolved[16];
static int64_t retry_at;
static unsigned failures;

static const char *gateway_address(void)
{
    static bool started;
    static uint32_t generation;
    uint32_t current = wifi_manager_network_generation();
    if (current != generation) {
        generation = current;
        close_client();
        resolved[0] = 0;
        retry_at = 0;
        failures = 0;
    }
    if (resolved[0]) return resolved;
    if (esp_timer_get_time() >= retry_at) {
        if (!started) started = mdns_init() == ESP_OK;
        esp_ip4_addr_t ip = {0};
        if (started && mdns_query_a(SMART_HOME_MDNS_NAME, 1500, &ip) == ESP_OK &&
            ip.addr && wifi_manager_is_same_subnet(ip.addr) &&
            inet_ntop(AF_INET, &ip.addr, resolved, sizeof(resolved))) {
            ESP_LOGI("DISCOVERY", "mDNS resolved %s", resolved);
            return resolved;
        }
        retry_at = esp_timer_get_time() + 5000000;
        ESP_LOGW("DISCOVERY", "mDNS miss, checking configured fallback");
    }
    struct in_addr fallback;
    return inet_pton(AF_INET, SMART_HOME_GATEWAY_HOST, &fallback) == 1 &&
           wifi_manager_is_same_subnet(fallback.s_addr) ? SMART_HOME_GATEWAY_HOST : NULL;
}
#endif

bool http_gateway_client_is_configured(void)
{
    return SMART_HOME_GATEWAY_PORT > 0 &&
        SMART_HOME_GATEWAY_PORT <= 65535 &&
        telemetry_auth_token_is_configured(ROOM_ID);
}

esp_err_t http_gateway_client_post(
    const sensor_reading_t *reading,
    uint32_t boot_id,
    uint32_t sequence,
    int *http_status
)
{
    if (reading == NULL || http_status == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    *http_status = 0;

#if ROOM_ID == 4
    return ESP_ERR_NOT_SUPPORTED;
#else
    if (!http_gateway_client_is_configured() ||
        !telemetry_identity_is_valid(reading) ||
        reading->room_id != ROOM_ID) {
        return ESP_ERR_INVALID_STATE;
    }

    const char *token = telemetry_auth_token_for_room(ROOM_ID);
    char url[192];
    char payload[TELEMETRY_JSON_BUFFER_SIZE];
    char boot_header[9];
    char sequence_header[11];
    size_t payload_length = 0;

    int64_t started = esp_timer_get_time();
    const char *host = gateway_address();
    int64_t ready = esp_timer_get_time();
    connect_us = headers_us = status_us = 0;
    if (!host) return ESP_ERR_NOT_FOUND;
    int url_length = snprintf(
        url,
        sizeof(url),
        "http://%s:%u/api/v1/telemetry",
        host,
        (unsigned int)SMART_HOME_GATEWAY_PORT
    );

    if (url_length < 0 || (size_t)url_length >= sizeof(url)) {
        return ESP_ERR_INVALID_SIZE;
    }

    esp_err_t result = telemetry_json_encode(
        reading,
        payload,
        sizeof(payload),
        &payload_length
    );

    if (result != ESP_OK) {
        return result;
    }

    snprintf(boot_header, sizeof(boot_header), "%08" PRIx32, boot_id);
    snprintf(sequence_header, sizeof(sequence_header), "%" PRIu32, sequence);

    const esp_http_client_config_t client_config = {
        .url = url,
        .event_handler = timing,
        .method = HTTP_METHOD_POST,
        .disable_auto_redirect = true,
        .timeout_ms = HTTP_GATEWAY_REQUEST_TIMEOUT_MS,
        .buffer_size = 512,
        .buffer_size_tx = 512,
        .keep_alive_enable = true
    };

    if (connection && strcmp(host, connected_host)) close_client();
    if (!connection) {
        connection = esp_http_client_init(&client_config);
        if (!connection) return ESP_ERR_NO_MEM;
        strlcpy(connected_host, host, sizeof(connected_host));
    }
    esp_http_client_handle_t client = connection;
    result = esp_http_client_set_header(
        client,
        "Content-Type",
        "application/json"
    );

    if (result == ESP_OK) {
        result = esp_http_client_set_header(
            client,
            "X-SmartHome-Token",
            token
        );
    }

    if (result == ESP_OK) {
        result = esp_http_client_set_header(
            client,
            "X-SmartHome-Boot",
            boot_header
        );
    }

    if (result == ESP_OK) {
        result = esp_http_client_set_header(
            client,
            "X-SmartHome-Sequence",
            sequence_header
        );
    }

    if (result == ESP_OK) {
        result = esp_http_client_set_post_field(
            client,
            payload,
            (int)payload_length
        );
    }

    if (result == ESP_OK) {
        result = esp_http_client_perform(client);
    }

    if (result == ESP_OK) {
        *http_status = esp_http_client_get_status_code(client);

        if (*http_status != 200 && *http_status != 202) {
            result = ESP_FAIL;
        }
    }

    // The request body is on this worker's stack. Never retain it across calls.
    esp_http_client_set_post_field(client, NULL, 0);
    ESP_LOGI("HTTP", "TIMING %u %u %u %u",
             (unsigned)(ready - started), connect_us ? (unsigned)(connect_us - ready) : 0,
             headers_us ? (unsigned)(headers_us - (connect_us ? connect_us : ready)) : 0,
             status_us && headers_us ? (unsigned)(status_us - headers_us) : 0);
    if (result != ESP_OK) close_client();
    if (result == ESP_OK) {
        failures = 0;
    } else if (resolved[0] && ++failures >= 2) {
        resolved[0] = 0;
        retry_at = 0;
        failures = 0;
        ESP_LOGW("DISCOVERY", "Gateway unavailable, resolving again");
    }
    return result;
#endif
}
