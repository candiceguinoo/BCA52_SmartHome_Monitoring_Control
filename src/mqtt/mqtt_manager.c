
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "freertos/FreeRTOS.h"

#include "esp_log.h"
#include "mqtt_client.h"

#include "config/app_config.h"
#include "config/room_config.h"
#include "config/secrets.h"
#include "mqtt_manager.h"

#if ROOM_ID == 4
#include "tasks/servo_task.h"
#endif

static const char *TAG = "MQTT_MANAGER";

#define MQTT_BROKER_URI \
    "mqtts://n5f70f1f.ala.asia-southeast1.emqxsl.com:8883"

#define MQTT_TOPIC_BUFFER_SIZE       128
#define MQTT_PAYLOAD_BUFFER_SIZE     384

extern const uint8_t _binary_emqxsl_ca_crt_start[];
extern const uint8_t _binary_emqxsl_ca_crt_end[];

static esp_mqtt_client_handle_t mqtt_client = NULL;
static volatile bool mqtt_connected = false;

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

            ESP_LOGI(TAG, "Connected securely to EMQX broker");

#if ROOM_ID == 4
            {
                int message_id = esp_mqtt_client_subscribe(
                    mqtt_client,
                    servo_command_topic,
                    1
                );

                if (message_id < 0) {
                    ESP_LOGE(TAG,
                             "Failed to subscribe to servo commands");
                } else {
                    ESP_LOGI(TAG,
                             "Subscribed to servo topic: %s",
                             servo_command_topic);
                }
            }
#endif
            break;

        case MQTT_EVENT_DISCONNECTED:
            mqtt_connected = false;

            ESP_LOGW(TAG, "Disconnected from EMQX broker");
            break;

        case MQTT_EVENT_DATA:

#if ROOM_ID == 4
            if (event != NULL &&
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
            ESP_LOGE(TAG, "MQTT connection error");
            break;

        case MQTT_EVENT_PUBLISHED:
            ESP_LOGI(TAG, "MQTT message published successfully");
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
                    _binary_emqxsl_ca_crt_end -
                    _binary_emqxsl_ca_crt_start
            }
        },

        .credentials = {
            .username = MQTT_USERNAME,
            .client_id = DEVICE_ID,

            .authentication = {
                .password = MQTT_PASSWORD
            }
        },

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

    char topic[MQTT_TOPIC_BUFFER_SIZE];
    char payload[MQTT_PAYLOAD_BUFFER_SIZE];

    ESP_LOGI(TAG, "========== MQTT DATA CHECK ==========");
    ESP_LOGI(TAG, "Room ID: %d", reading->room_id);
    ESP_LOGI(TAG, "Device ID: %s", reading->device_id);
    ESP_LOGI(TAG, "Timestamp: %lld",
             (long long)reading->timestamp_us);
    ESP_LOGI(TAG, "Temperature: %.1f C", reading->temperature_c);
    ESP_LOGI(TAG, "Humidity: %.1f%%", reading->humidity_percent);
    ESP_LOGI(TAG, "DHT11 Valid: %s",
             reading->dht11_valid ? "true" : "false");
    ESP_LOGI(TAG, "Motion: %s",
             reading->motion_detected ? "DETECTED" : "NONE");
    ESP_LOGI(TAG, "PIR Valid: %s",
             reading->pir_valid ? "true" : "false");
    ESP_LOGI(TAG, "Light Raw: %u",
             (unsigned int)reading->light_raw);
    ESP_LOGI(TAG, "Light Percent: %.2f%%",
             reading->light_percent);
    ESP_LOGI(TAG, "LDR Valid: %s",
             reading->ldr_valid ? "true" : "false");
    ESP_LOGI(TAG, "=====================================");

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

    int payload_length = snprintf(
        payload,
        sizeof(payload),
        "{"
            "\"room_id\":%d,"
            "\"device_id\":\"%s\","
            "\"timestamp_us\":%lld,"
            "\"temperature_c\":%.1f,"
            "\"humidity_percent\":%.1f,"
            "\"dht11_valid\":%s,"
            "\"motion_detected\":%s,"
            "\"pir_valid\":%s,"
            "\"light_raw\":%u,"
            "\"light_percent\":%.2f,"
            "\"ldr_valid\":%s"
        "}",

        reading->room_id,
        reading->device_id,
        (long long)reading->timestamp_us,
        reading->temperature_c,
        reading->humidity_percent,
        reading->dht11_valid ? "true" : "false",
        reading->motion_detected ? "true" : "false",
        reading->pir_valid ? "true" : "false",
        (unsigned int)reading->light_raw,
        reading->light_percent,
        reading->ldr_valid ? "true" : "false"
    );

    if (payload_length < 0 ||
        payload_length >= sizeof(payload)) {

        ESP_LOGE(TAG, "MQTT payload buffer is too small");
        return ESP_ERR_INVALID_SIZE;
    }

    ESP_LOGI(TAG, "========== MQTT JSON PAYLOAD ==========");
    ESP_LOGI(TAG, "%s", payload);
    ESP_LOGI(TAG, "========================================");

    int message_id = esp_mqtt_client_publish(
        mqtt_client,
        topic,
        payload,
        payload_length,
        1,
        0
    );

    if (message_id < 0) {
        ESP_LOGE(TAG, "Failed to publish MQTT message");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG,
             "Published sensor data. Message ID: %d",
             message_id);

    ESP_LOGI(TAG, "Topic: %s", topic);

    return ESP_OK;
}
