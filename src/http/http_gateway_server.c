#include "http_gateway_server.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "lwip/sockets.h"

#include "config/app_config.h"
#include "config/readiness.h"
#include "config/gateway_settings.h"
#include "config/room_config.h"
#include "http/telemetry_codec.h"
#include "network/wifi_manager.h"
#include "tasks/sensor_task.h"

static const char *TAG = "HTTP_GATEWAY";

#if ROOM_ID == 4
#include "gateway_peer.h"
#include "mdns.h"
#include "mqtt/mqtt_manager.h"

#define TOKEN_HEADER_BUFFER_SIZE  128
#define BOOT_HEADER_BUFFER_SIZE    16
#define SEQUENCE_HEADER_BUFFER_SIZE 16

typedef struct {
    bool initialized;
    uint32_t retired[4];
    unsigned retired_count;
    uint32_t boot_id;
    uint32_t sequence;
} request_sequence_t;

static request_sequence_t last_request[ROOM_LIVING_ROOM];
static httpd_handle_t gateway_server = NULL;

static bool is_local_subnet_request(httpd_req_t *request)
{
    struct sockaddr_storage peer_address = {0};
    uint32_t ipv4 = 0;
    socklen_t address_length = sizeof(peer_address);
    int socket_fd = httpd_req_to_sockfd(request);

    if (socket_fd < 0 ||
        getpeername(
            socket_fd,
            (struct sockaddr *)&peer_address,
            &address_length
        ) != 0) {
        return false;
    }

    bool allowed = gateway_peer_allowed(&peer_address, address_length, &ipv4,
                                         wifi_manager_is_same_subnet);
    static uint32_t last_peer;
    if (ipv4 && ipv4 != last_peer) {
        const unsigned char *ip = (const unsigned char *)&ipv4;
        ESP_LOGI(TAG, "Peer family=%d len=%u address=%s%u.%u.%u.%u subnet=%s",
                 (int)peer_address.ss_family, (unsigned)address_length,
                 peer_address.ss_family == AF_INET6 ? "::ffff:" : "",
                 ip[0], ip[1], ip[2], ip[3], allowed ? "local" : "denied");
        last_peer = ipv4;
    }
    return allowed;
}

static esp_err_t send_response(
    httpd_req_t *request,
    const char *status,
    const char *message
)
{
    esp_err_t result = httpd_resp_set_status(request, status);

    if (result == ESP_OK) {
        result = httpd_resp_set_type(request, "text/plain");
    }

    if (result == ESP_OK) {
        result = httpd_resp_sendstr(request, message);
    }

    if (result != ESP_OK) {
        ESP_LOGW(TAG, "Failed to send HTTP response: %s",
                 esp_err_to_name(result));
    }

    return result;
}

static bool parse_u32_header(
    const char *text,
    int base,
    uint32_t *value
)
{
    if (text == NULL || text[0] == '\0' || value == NULL) {
        return false;
    }

    errno = 0;
    char *end = NULL;
    unsigned long parsed = strtoul(text, &end, base);

    if (errno != 0 ||
        end == text ||
        *end != '\0' ||
        parsed > UINT32_MAX) {
        return false;
    }

    *value = (uint32_t)parsed;
    return true;
}

static esp_err_t telemetry_post_handler(httpd_req_t *request)
{
    int64_t start = esp_timer_get_time();
    if (!is_local_subnet_request(request)) {
        ESP_LOGW(TAG, "Rejected telemetry request outside the local subnet");
        return send_response(
            request,
            "403 Forbidden",
            "Client is not on the gateway subnet"
        );
    }

    if (request->content_len == 0 ||
        request->content_len > HTTP_GATEWAY_MAX_BODY_BYTES) {
        return send_response(
            request,
            request->content_len == 0
                ? "400 Bad Request"
                : "413 Payload Too Large",
            "Invalid telemetry body size"
        );
    }

    char body[HTTP_GATEWAY_MAX_BODY_BYTES + 1];
    size_t received = 0;

    while (received < request->content_len) {
        int result = httpd_req_recv(
            request,
            body + received,
            request->content_len - received
        );

        if (result == HTTPD_SOCK_ERR_TIMEOUT) {
            return send_response(
                request,
                "408 Request Timeout",
                "Request body timed out"
            );
        }

        if (result <= 0) {
            return send_response(
                request,
                "400 Bad Request",
                "Could not read request body"
            );
        }

        received += (size_t)result;
    }
    body[received] = '\0';

    sensor_reading_t reading;
    if (telemetry_json_decode(body, received, &reading) != ESP_OK) {
        return send_response(
            request,
            "400 Bad Request",
            "Malformed telemetry or invalid fields"
        );
    }

    if (reading.room_id == ROOM_LIVING_ROOM ||
        !telemetry_identity_is_valid(&reading)) {
        return send_response(
            request,
            "403 Forbidden",
            "Room identity is not authorized"
        );
    }

    char token[TOKEN_HEADER_BUFFER_SIZE];
    const char *expected_token =
        telemetry_auth_token_for_room(reading.room_id);

    if (expected_token == NULL ||
        expected_token[0] == '\0' ||
        httpd_req_get_hdr_value_str(
            request,
            "X-SmartHome-Token",
            token,
            sizeof(token)
        ) != ESP_OK ||
        strcmp(token, expected_token) != 0) {
        return send_response(
            request,
            "401 Unauthorized",
            "Invalid device token"
        );
    }

    char boot_header[BOOT_HEADER_BUFFER_SIZE];
    char sequence_header[SEQUENCE_HEADER_BUFFER_SIZE];
    uint32_t boot_id;
    uint32_t sequence;

    if (httpd_req_get_hdr_value_str(
            request,
            "X-SmartHome-Boot",
            boot_header,
            sizeof(boot_header)
        ) != ESP_OK ||
        httpd_req_get_hdr_value_str(
            request,
            "X-SmartHome-Sequence",
            sequence_header,
            sizeof(sequence_header)
        ) != ESP_OK ||
        !parse_u32_header(boot_header, 16, &boot_id) ||
        !parse_u32_header(sequence_header, 10, &sequence)) {
        return send_response(
            request,
            "400 Bad Request",
            "Missing or invalid request sequence headers"
        );
    }

    request_sequence_t *room_sequence =
        &last_request[(int)reading.room_id - 1];

    reading.boot_id = boot_id;
    reading.sequence = sequence;
    for (unsigned i = 0; i < room_sequence->retired_count && i < 4; ++i) {
        if (room_sequence->retired[i] == boot_id)
            return send_response(request, "409 Conflict", "Retired session");
    }
    if (room_sequence->initialized &&
        room_sequence->boot_id == boot_id) {
        int32_t sequence_difference =
            (int32_t)(sequence - room_sequence->sequence);

        if (sequence_difference == 0) {
            ESP_LOGI(TAG, "Duplicate room=%d seq=%lu", reading.room_id, (unsigned long)sequence);
            return send_response(
                request,
                "200 OK",
                "Duplicate already accepted"
            );
        }

        if (sequence_difference < 0) {
            return send_response(
                request,
                "409 Conflict",
                "Stale request sequence"
            );
        }
    }

    QueueHandle_t telemetry_queue = sensor_task_get_queue();
    telemetry_queue_item_t queue_item = {
        .reading = reading,
        .queued_at = xTaskGetTickCount()
    };

    // During broker recovery the three clients can retry from their own
    // backlogs. Keep most of the shared FIFO available to local PIR events.
    if (telemetry_queue == NULL ||
        (!mqtt_manager_is_connected() &&
         uxQueueMessagesWaiting(telemetry_queue) >= SENSOR_QUEUE_LENGTH / 4) ||
        uxQueueSpacesAvailable(telemetry_queue) <= 1 ||
        xQueueSend(telemetry_queue, &queue_item, 0) != pdPASS) {
        return send_response(
            request,
            "503 Service Unavailable",
            "Gateway busy, retry later"
        );
    }

    if (room_sequence->initialized && room_sequence->boot_id != boot_id) {
        room_sequence->retired[room_sequence->retired_count++ % 4] = room_sequence->boot_id;
    }
    room_sequence->initialized = true;
    room_sequence->boot_id = boot_id;
    room_sequence->sequence = sequence;

    int64_t accepted = esp_timer_get_time();
    esp_err_t response = send_response(request, "202 Accepted", "Telemetry queued");
    ESP_LOGI(TAG, "RX %d %lu %lu %u %u %u", reading.room_id, (unsigned long)boot_id,
             (unsigned long)sequence, (unsigned)uxQueueMessagesWaiting(telemetry_queue),
             (unsigned)(accepted - start), (unsigned)(esp_timer_get_time() - accepted));
    return response;
}

static void gateway_server_task(void *pvParameters)
{
    (void)pvParameters;

    while (!wifi_manager_is_connected()) {
        vTaskDelay(pdMS_TO_TICKS(250));
    }

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.lru_purge_enable = true;
    config.server_port = SMART_HOME_GATEWAY_PORT;
    config.max_open_sockets = HTTP_GATEWAY_SERVER_MAX_SOCKETS;
    config.recv_wait_timeout = 2;
    config.send_wait_timeout = 2;
    config.stack_size = HTTP_GATEWAY_SERVER_TASK_STACK;
    config.task_priority = HTTP_GATEWAY_SERVER_TASK_PRIORITY;

    httpd_uri_t telemetry_uri = {
        .uri = "/api/v1/telemetry",
        .method = HTTP_POST,
        .handler = telemetry_post_handler,
        .user_ctx = NULL
    };

    for (;;) {
        esp_err_t result = httpd_start(&gateway_server, &config);
        if (result == ESP_OK) {
            result = httpd_register_uri_handler(
                gateway_server,
                &telemetry_uri
            );

            if (result == ESP_OK) {
                ESP_LOGI(TAG, "HTTP telemetry endpoint listening on port %u", (unsigned)config.server_port);
                readiness_set(FAULT_HTTP, false);
                readiness_set(READY_HTTP, true);
                // mDNS tracks station link and IP changes through ESP-IDF events.
                esp_err_t discovery = mdns_init();
                if (discovery == ESP_OK) {
                    discovery = mdns_hostname_set(SMART_HOME_MDNS_NAME);
                }
                if (discovery == ESP_OK) {
                    ESP_LOGI(TAG, "mDNS ready " SMART_HOME_MDNS_NAME ".local");
                } else {
                    ESP_LOGW(TAG, "mDNS unavailable: %s", esp_err_to_name(discovery));
                }
                break;
            }

            ESP_LOGE(TAG, "Could not register telemetry endpoint: %s",
                     esp_err_to_name(result));
            httpd_stop(gateway_server);
            gateway_server = NULL;
        } else {
            ESP_LOGE(TAG, "Could not start HTTP server: %s",
                     esp_err_to_name(result));
        }

        readiness_set(FAULT_HTTP, true);
        vTaskDelay(pdMS_TO_TICKS(NETWORK_RECONNECT_INTERVAL_MS));
    }

    vTaskDelete(NULL);
}

esp_err_t http_gateway_server_init(void)
{
    for (int room = ROOM_KITCHEN; room <= ROOM_BEDROOM; room++) {
        if (!telemetry_auth_token_is_configured(room)) {
            ESP_LOGE(TAG, "Gateway token configuration is incomplete");
            return ESP_ERR_INVALID_STATE;
        }
    }

    if (SMART_HOME_GATEWAY_PORT == 0 ||
        SMART_HOME_GATEWAY_PORT > 65535) {
        ESP_LOGE(TAG, "Gateway HTTP port is invalid");
        return ESP_ERR_INVALID_ARG;
    }

    BaseType_t result = xTaskCreate(
        gateway_server_task,
        "http_gateway",
        HTTP_GATEWAY_SERVER_TASK_STACK,
        NULL,
        HTTP_GATEWAY_SERVER_TASK_PRIORITY,
        NULL
    );

    if (result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create HTTP gateway task");
        return ESP_ERR_NO_MEM;
    }

    return ESP_OK;
}

#else

esp_err_t http_gateway_server_init(void)
{
    ESP_LOGE(TAG, "HTTP gateway server is only available in Living Room");
    return ESP_ERR_NOT_SUPPORTED;
}

#endif
