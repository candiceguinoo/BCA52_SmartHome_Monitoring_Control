#include <string.h>

#include "esp_err.h"
#include "esp_http_server.h"
#include "esp_timer.h"
#include "mdns.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "config/readiness.h"
#include "network/wifi_manager.h"
#include "mqtt/mqtt_manager.h"
#include "tasks/sensor_task.h"

int httpd_req_to_sockfd(httpd_req_t *request)
{
    (void)request;
    return -1;
}

int httpd_req_recv(httpd_req_t *request, char *buffer, size_t length)
{
    (void)request;
    (void)buffer;
    (void)length;
    return -1;
}

esp_err_t httpd_resp_set_status(httpd_req_t *request, const char *status)
{
    (void)request;
    (void)status;
    return ESP_OK;
}

esp_err_t httpd_resp_set_type(httpd_req_t *request, const char *type)
{
    (void)request;
    (void)type;
    return ESP_OK;
}

esp_err_t httpd_resp_sendstr(httpd_req_t *request, const char *message)
{
    (void)request;
    (void)message;
    return ESP_OK;
}

esp_err_t httpd_req_get_hdr_value_str(
    httpd_req_t *request,
    const char *field,
    char *value,
    size_t value_size
)
{
    (void)request;
    (void)field;
    (void)value;
    (void)value_size;
    return ESP_FAIL;
}

esp_err_t httpd_start(httpd_handle_t *handle, const httpd_config_t *config)
{
    (void)config;
    *handle = (void *)1;
    return ESP_OK;
}

esp_err_t httpd_register_uri_handler(
    httpd_handle_t handle,
    const httpd_uri_t *uri
)
{
    (void)handle;
    (void)uri;
    return ESP_OK;
}

esp_err_t httpd_stop(httpd_handle_t handle)
{
    (void)handle;
    return ESP_OK;
}

esp_err_t mdns_init(void)
{
    return ESP_OK;
}

esp_err_t mdns_hostname_set(const char *hostname)
{
    (void)hostname;
    return ESP_OK;
}

int64_t esp_timer_get_time(void)
{
    return 0;
}

bool wifi_manager_is_connected(void)
{
    return true;
}

bool wifi_manager_is_same_subnet(uint32_t address)
{
    (void)address;
    return true;
}

bool mqtt_manager_is_connected(void)
{
    return true;
}

QueueHandle_t sensor_task_get_queue(void)
{
    return (QueueHandle_t)1;
}

BaseType_t xQueueSend(QueueHandle_t queue, const void *item, TickType_t wait)
{
    (void)queue;
    (void)item;
    (void)wait;
    return pdPASS;
}

UBaseType_t uxQueueMessagesWaiting(QueueHandle_t queue)
{
    (void)queue;
    return 0;
}

UBaseType_t uxQueueSpacesAvailable(QueueHandle_t queue)
{
    (void)queue;
    return 32;
}

void readiness_set(unsigned flags, bool active)
{
    (void)flags;
    (void)active;
}

void vTaskDelay(TickType_t ticks)
{
    (void)ticks;
}

void vTaskDelete(void *task)
{
    (void)task;
}

bool telemetry_identity_is_valid(const sensor_reading_t *reading)
{
    (void)reading;
    return true;
}

const char *telemetry_auth_token_for_room(int room_id)
{
    (void)room_id;
    return "HOST_TEST_TOKEN";
}

bool telemetry_auth_token_is_configured(int room_id)
{
    return room_id >= ROOM_KITCHEN && room_id <= ROOM_BEDROOM;
}

esp_err_t telemetry_json_decode(
    const char *json,
    size_t json_length,
    sensor_reading_t *reading
)
{
    (void)json;
    (void)json_length;
    (void)reading;
    return ESP_OK;
}

TickType_t xTaskGetTickCount(void)
{
    return 0;
}
