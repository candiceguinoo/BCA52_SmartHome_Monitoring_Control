#include "esp_timer.h"

#include "mqtt_manager.h"
#include "config/room_config.h"
#include "esp_log.h"

#if ROOM_ID == 4

#include <stdio.h>
#include <stdbool.h>
#include <stdatomic.h>
#include <stdint.h>
#include <string.h>

#include "freertos/FreeRTOS.h"

#include "mqtt_client.h"

#include "config/app_config.h"
#include "config/readiness.h"
#include "config/secrets.h"
#include "http/telemetry_codec.h"

#if ROOM_ID == 4
#include "tasks/servo_task.h"
#endif

static const char *TAG = "MQTT_MANAGER";

#define MQTT_BROKER_URI \
    "mqtts://n5f70f1f.ala.asia-southeast1.emqxsl.com:8883"

#define MQTT_TOPIC_BUFFER_SIZE       128

extern const uint8_t _binary_emqxsl_ca_crt_start[];
extern const uint8_t _binary_emqxsl_ca_crt_end[];

static esp_mqtt_client_handle_t mqtt_client = NULL;
static atomic_bool mqtt_connected = false;

#if ROOM_ID == 4

static char servo_command_topic[MQTT_TOPIC_BUFFER_SIZE];

static void handle_servo_command(
    const char *data,
    int data_length
)
{
    if (data == NULL || data_length <= 0) {
        ESP_LOGW(TAG, "Rejected empty servo command");
        return;
    }

    servo_command_t command;

    if (data_length == 4 &&
        memcmp(data, "LOCK", 4) == 0) {

        command = SERVO_COMMAND_LOCK;

    } else if (data_length == 6 &&
               memcmp(data, "UNLOCK", 6) == 0) {

        command = SERVO_COMMAND_UNLOCK;

    } else {
        ESP_LOGW(TAG, "Rejected invalid servo command");
        return;
    }

    esp_err_t result = servo_task_send_command(command);

    if (result != ESP_OK) {
        ESP_LOGE(TAG, "Failed to queue servo command: %s",
                 esp_err_to_name(result));
        return;
    }

    ESP_LOGI(TAG, "Servo command accepted and queued");
}

#endif

/* =========================================================
 * MQTT EVENT HANDLER
 * ========================================================= */

static void mqtt_event_handler(
    void *handler_args,
    esp_event_base_t base,
    int32_t event_id,
    void *event_data
)
{
    (void)handler_args;
    (void)base;

    esp_mqtt_event_handle_t event =
        (esp_mqtt_event_handle_t)event_data;

    switch ((esp_mqtt_event_id_t)event_id) {

        case MQTT_EVENT_CONNECTED:
            mqtt_connected = true;
            readiness_set(READY_MQTT, true);

            ESP_LOGI(TAG, "Connected securely to EMQX broker");

#if ROOM_ID == 4
            {
                int message_id = esp_mqtt_client_subscribe(
                    mqtt_client,
                    servo_command_topic,
                    1
                );

                if (message_id < 0) {
                    readiness_set(FAULT_SUB, true);
                    ESP_LOGE(TAG,
                             "Failed to subscribe to servo commands");
                } else {
                    ESP_LOGI(TAG,
                             "Requested subscription to servo topic: %s",
                             servo_command_topic);
                }
            }
#endif
            break;

        case MQTT_EVENT_SUBSCRIBED: {
            bool granted = event->data && event->data_len == 1 && (uint8_t)event->data[0] <= 2;
            readiness_set(FAULT_SUB, !granted);
            readiness_set(READY_SUB, granted);
            ESP_LOGI(TAG, "Servo subscription: %s", granted ? "confirmed" : "unconfirmed");
            break;
        }

        case MQTT_EVENT_DISCONNECTED:
            mqtt_connected = false;
            readiness_set(READY_MQTT | READY_SUB, false);

            ESP_LOGW(TAG, "Disconnected from EMQX broker");
            break;

        case MQTT_EVENT_DATA:

#if ROOM_ID == 4
            if (event != NULL &&
                !event->retain && event->current_data_offset == 0 &&
                event->total_data_len == event->data_len &&
                event->topic != NULL &&
                event->data != NULL &&
                event->topic_len > 0 &&
                event->data_len > 0 &&
                (size_t)event->topic_len ==
                    strlen(servo_command_topic) &&
                memcmp(
                    event->topic,
                    servo_command_topic,
                    event->topic_len
                ) == 0) {

                handle_servo_command(
                    event->data,
                    event->data_len
                );
            }
#endif
            break;

        case MQTT_EVENT_ERROR:
            ESP_LOGE(TAG, "MQTT error type=%d", event->error_handle ?
                     (int)event->error_handle->error_type : -1);
            break;

        case MQTT_EVENT_PUBLISHED:
            ESP_LOGI(TAG, "ACK %d %lld", event->msg_id, esp_timer_get_time());
            break;

        default:
            break;
    }
}

/* =========================================================
 * MQTT INITIALIZATION
 * ========================================================= */

esp_err_t mqtt_manager_init(void)
{
    if (mqtt_client != NULL) {
        ESP_LOGW(TAG, "MQTT client is already initialized");
        return ESP_OK;
    }

    if (MQTT_USERNAME[0] == '\0' ||
        MQTT_PASSWORD[0] == '\0') {

        ESP_LOGE(TAG, "MQTT credentials are missing");
        return ESP_ERR_INVALID_STATE;
    }

#if ROOM_ID == 4
    int servo_topic_length = snprintf(
        servo_command_topic,
        sizeof(servo_command_topic),
        "smarthome/rooms/%d/devices/%s/servo/set",
        ROOM_ID,
        DEVICE_ID
    );

    if (servo_topic_length < 0 ||
        servo_topic_length >= sizeof(servo_command_topic)) {

        ESP_LOGE(TAG, "Servo topic buffer is too small");
        return ESP_ERR_INVALID_SIZE;
    }

    ESP_LOGI(TAG, "Servo command topic: %s",
             servo_command_topic);
#endif

    const esp_mqtt_client_config_t mqtt_config = {
        .broker = {
            .address = {
                .uri = MQTT_BROKER_URI
            },
            .verification = {
                .certificate =
                    (const char *)_binary_emqxsl_ca_crt_start,

                .certificate_len =
                    (uintptr_t)_binary_emqxsl_ca_crt_end - (uintptr_t)_binary_emqxsl_ca_crt_start
            }
        },

        .credentials = {
            .username = MQTT_USERNAME,
            .client_id = DEVICE_ID,

            .authentication = {
                .password = MQTT_PASSWORD
            }
        },

        .outbox.limit = 16384,
        .session = {
            .keepalive = MQTT_KEEPALIVE_SECONDS
        }
    };

    mqtt_client = esp_mqtt_client_init(&mqtt_config);

    if (mqtt_client == NULL) {
        ESP_LOGE(TAG, "Failed to initialize MQTT client");
        return ESP_FAIL;
    }

    esp_err_t result = esp_mqtt_client_register_event(
        mqtt_client,
        MQTT_EVENT_ANY,
        mqtt_event_handler,
        NULL
    );

    if (result != ESP_OK) {
        ESP_LOGE(TAG,
                 "Failed to register MQTT event handler: %s",
                 esp_err_to_name(result));

        return result;
    }

    result = esp_mqtt_client_start(mqtt_client);

    if (result != ESP_OK) {
        ESP_LOGE(TAG,
                 "Failed to start MQTT client: %s",
                 esp_err_to_name(result));

        return result;
    }

    ESP_LOGI(TAG, "MQTT client started");
    ESP_LOGI(TAG, "Broker: %s", MQTT_BROKER_URI);

    return ESP_OK;
}

/* =========================================================
 * MQTT CONNECTION STATUS
 * ========================================================= */

bool mqtt_manager_is_connected(void)
{
    return mqtt_connected;
}

/* =========================================================
 * MQTT SENSOR DATA PUBLISHING
 * ========================================================= */

esp_err_t mqtt_manager_publish(const sensor_reading_t *reading)
{
    if (reading == NULL) {
        ESP_LOGE(TAG, "Cannot publish: sensor reading is NULL");
        return ESP_ERR_INVALID_ARG;
    }

    if (mqtt_client == NULL || !mqtt_connected) {
        ESP_LOGW(TAG, "Cannot publish: MQTT is disconnected");
        return ESP_ERR_INVALID_STATE;
    }

    if (!telemetry_identity_is_valid(reading)) {
        ESP_LOGE(TAG, "Cannot publish: room/device identity is invalid");
        return ESP_ERR_INVALID_ARG;
    }

    char topic[MQTT_TOPIC_BUFFER_SIZE];
    char payload[TELEMETRY_JSON_BUFFER_SIZE];
    size_t payload_length = 0;

    int topic_length = snprintf(
        topic,
        sizeof(topic),
        "smarthome/rooms/%d/devices/%s/telemetry",
        reading->room_id,
        reading->device_id
    );

    if (topic_length < 0 ||
        topic_length >= sizeof(topic)) {

        ESP_LOGE(TAG, "MQTT topic buffer is too small");
        return ESP_ERR_INVALID_SIZE;
    }

    esp_err_t encode_result = telemetry_json_encode(
        reading,
        payload,
        sizeof(payload),
        &payload_length
    );

    if (encode_result != ESP_OK) {
        ESP_LOGE(TAG, "Failed to serialize telemetry: %s",
                 esp_err_to_name(encode_result));
        return encode_result;
    }

    int64_t start = esp_timer_get_time();
    int message_id = esp_mqtt_client_publish(
        mqtt_client,
        topic,
        payload,
        (int)payload_length,
        1,
        0
    );

    if (message_id < 0) {
        ESP_LOGE(TAG, "Failed to publish MQTT message");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "PUB %d %lu %lu %d %lld %u %d", reading->room_id,
             (unsigned long)reading->boot_id, (unsigned long)reading->sequence,
             message_id, start, (unsigned)(esp_timer_get_time() - start),
             esp_mqtt_client_get_outbox_size(mqtt_client));

    return ESP_OK;
}

#else

static const char *TAG = "MQTT_MANAGER";

esp_err_t mqtt_manager_init(void)
{
    ESP_LOGE(TAG, "MQTT is disabled for this room");
    return ESP_ERR_NOT_SUPPORTED;
}

bool mqtt_manager_is_connected(void)
{
    return false;
}

esp_err_t mqtt_manager_publish(const sensor_reading_t *reading)
{
    return reading == NULL
        ? ESP_ERR_INVALID_ARG
        : ESP_ERR_NOT_SUPPORTED;
}

#endif
