
#include "freertos/FreeRTOS.h"

#include "esp_log.h"
#include "esp_err.h"
#include "esp_app_desc.h"
#include "esp_ota_ops.h"
#include <stdatomic.h>
#include "config/readiness.h"
#if __has_include("bca_build.h")
#include "bca_build.h"
#else
#define BCA_SOURCE "base=unknown tree=unknown"
#endif

#include "config/app_config.h"
#include "config/room_config.h"

#include "network/wifi_manager.h"

#include "tasks/sensor_task.h"

#if ROOM_ID == 4
#define ROLE "HTTP-to-MQTT gateway"
#define REQUIRED (READY_WIFI | READY_HTTP | READY_MQTT | READY_SUB)
#include "mqtt/mqtt_manager.h"
#include "tasks/mqtt_task.h"
#include "http/http_gateway_server.h"
#include "tasks/servo_task.h"
#else
#define ROLE "HTTP client"
#define REQUIRED (READY_WIFI | READY_HTTP)
#include "http/http_gateway_client.h"
#include "tasks/http_client_task.h"
#endif

static const char *TAG = "SMART_HOME";

void readiness_set(unsigned flags, bool active)
{
    static atomic_uint status;
    unsigned old = atomic_load(&status);
    unsigned next;
    do {
        next = active ? old | flags : old & ~flags;
        if (!(next & READY_WIFI)) {
#if ROOM_ID == 4
            next &= ~(READY_MQTT | READY_SUB);
#else
            next &= ~READY_HTTP;
#endif
        }
        if (old == next) return;
    } while (!atomic_compare_exchange_weak(&status, &old, next));
    if (!(next & READY_INIT)) return;

    const char *state =
        (next & FAULT_CONFIG) ? "CONFIGURATION MISSING" :
        (next & (FAULT_INIT | FAULT_HTTP | FAULT_SENSOR | FAULT_SUB | FAULT_REJECTED)) ? "DEGRADED" :
        !(next & READY_WIFI) ? "WAITING FOR NETWORK" :
        (next & REQUIRED) != REQUIRED ? "WAITING FOR SERVICES" :
        "FULLY OPERATIONAL";
    ESP_LOGI(TAG, "Local readiness: %s (flags=0x%x)", state, next);
}

void app_main(void)
{
    const esp_app_desc_t *app = esp_app_get_description();
    const esp_partition_t *partition = esp_ota_get_running_partition();
    ESP_LOGI(TAG, "Project=BCA52_SmartHome_Monitoring_Control HTTP_MQTT_GATEWAY_V1 role=%s target=%s",
             ROLE, CONFIG_IDF_TARGET);
    ESP_LOGI(TAG, BCA_SOURCE " ELF SHA256 prefix=%02x%02x%02x%02x%02x%02x%02x%02x",
             app->app_elf_sha256[0], app->app_elf_sha256[1], app->app_elf_sha256[2],
             app->app_elf_sha256[3], app->app_elf_sha256[4], app->app_elf_sha256[5],
             app->app_elf_sha256[6], app->app_elf_sha256[7]);
    ESP_LOGI(TAG, "IDF=%s app metadata date/time=%s %s partition=%s bytes=%lu",
             app->idf_ver, app->date, app->time, partition->label, (unsigned long)partition->size);
    ESP_LOGI(TAG, "====================================");
    ESP_LOGI(TAG, "SMART HOME MONITORING AND CONTROL");
    ESP_LOGI(TAG, "Room ID: %d", ROOM_ID);
    ESP_LOGI(TAG, "Device ID: %s", DEVICE_ID);
    ESP_LOGI(TAG, "====================================");

#if ROOM_ID == 4
    ESP_LOGI(TAG, "Initializing Living Room servo task");

    esp_err_t servo_result = servo_task_init();

    if (servo_result != ESP_OK) {
        readiness_set(FAULT_INIT, true);
        ESP_LOGE(TAG, "Servo task initialization failed: %s",
                 esp_err_to_name(servo_result));
    } else ESP_LOGI(TAG, "Servo task ready");
#endif

    esp_err_t wifi_result = wifi_manager_init();
    if (wifi_result != ESP_OK) {
        readiness_set(FAULT_INIT, true);
        ESP_LOGE(TAG, "Wi-Fi initialization failed: %s",
                 esp_err_to_name(wifi_result));
    } else {
        ESP_LOGI(TAG, "Wi-Fi manager initialized");
    }

    ESP_LOGI(TAG, "Initializing sensor acquisition task");

    esp_err_t sensor_result = sensor_task_init();

    if (sensor_result != ESP_OK) {
        ESP_LOGE(TAG, "INITIALIZATION FAILED: sensor acquisition: %s",
                 esp_err_to_name(sensor_result));
        return;
    }

    ESP_LOGI(TAG, "Sensor acquisition task ready");
#if ROOM_ID == 4
    if (wifi_result == ESP_OK) {
        esp_err_t mqtt_result = mqtt_manager_init();
        if (mqtt_result != ESP_OK) {
            readiness_set(mqtt_result == ESP_ERR_INVALID_STATE ? FAULT_CONFIG : FAULT_INIT, true);
            ESP_LOGE(TAG, "MQTT initialization failed: %s",
                     esp_err_to_name(mqtt_result));
        } else ESP_LOGI(TAG, "MQTT client started; broker readiness via events");
    } else ESP_LOGE(TAG, "MQTT client skipped: Wi-Fi initialization failed");

    ESP_LOGI(TAG, "Initializing gateway MQTT publishing task");
    esp_err_t mqtt_task_result = mqtt_task_init();
    if (mqtt_task_result != ESP_OK) {
        readiness_set(FAULT_INIT, true);
        ESP_LOGE(TAG, "Gateway MQTT task initialization failed: %s",
                 esp_err_to_name(mqtt_task_result));
    }

    ESP_LOGI(TAG, "Initializing HTTP telemetry gateway");
    esp_err_t gateway_result = http_gateway_server_init();
    if (gateway_result != ESP_OK) {
        readiness_set(gateway_result == ESP_ERR_INVALID_STATE || gateway_result == ESP_ERR_INVALID_ARG
                      ? FAULT_CONFIG : FAULT_INIT, true);
        ESP_LOGE(TAG, "HTTP gateway initialization failed: %s",
                 esp_err_to_name(gateway_result));
    }
#else
    ESP_LOGI(TAG, "Initializing HTTP telemetry client");
    esp_err_t http_result = http_client_task_init();
    if (http_result != ESP_OK) {
        readiness_set(http_gateway_client_is_configured() ? FAULT_INIT : FAULT_CONFIG, true);
        ESP_LOGE(TAG, "HTTP client initialization failed: %s",
                 esp_err_to_name(http_result));
    } else ESP_LOGI(TAG, "HTTP client started, awaiting gateway acceptance");
#endif

    readiness_set(READY_INIT, true);
}
