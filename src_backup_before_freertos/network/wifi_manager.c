#include "wifi_manager.h"

#include <string.h>

#include "config/secrets.h"

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

static const char *TAG = "WIFI_MANAGER";

static bool wifi_connected = false;
static esp_netif_t *wifi_netif = NULL;

static void wifi_event_handler(
    void *arg,
    esp_event_base_t event_base,
    int32_t event_id,
    void *event_data
)
{
    if (event_base == WIFI_EVENT &&
        event_id == WIFI_EVENT_STA_START) {

        ESP_LOGI(TAG, "Wi-Fi started. Connecting...");
        esp_wifi_connect();

    } else if (event_base == WIFI_EVENT &&
               event_id == WIFI_EVENT_STA_DISCONNECTED) {

        wifi_connected = false;

        ESP_LOGW(TAG, "Wi-Fi disconnected. Reconnecting...");
        esp_wifi_connect();

    } else if (event_base == IP_EVENT &&
               event_id == IP_EVENT_STA_GOT_IP) {

        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;

        wifi_connected = true;

        ESP_LOGI(TAG, "Wi-Fi connected. IP: " IPSTR,
                 IP2STR(&event->ip_info.ip));
    }
}

esp_err_t wifi_manager_init(void)
{
    esp_err_t result = nvs_flash_init();

    if (result == ESP_ERR_NVS_NO_FREE_PAGES ||
        result == ESP_ERR_NVS_NEW_VERSION_FOUND) {

        ESP_LOGW(TAG, "NVS needs reinitialization.");

        result = nvs_flash_erase();

        if (result != ESP_OK) {
            return result;
        }

        result = nvs_flash_init();
    }

    if (result != ESP_OK) {
        ESP_LOGE(TAG, "NVS initialization failed: %s",
                 esp_err_to_name(result));
        return result;
    }

    result = esp_netif_init();

    if (result != ESP_OK) {
        ESP_LOGE(TAG, "Network interface initialization failed: %s",
                 esp_err_to_name(result));
        return result;
    }

    result = esp_event_loop_create_default();

    if (result != ESP_OK) {
        ESP_LOGE(TAG, "Event loop initialization failed: %s",
                 esp_err_to_name(result));
        return result;
    }

    wifi_netif = esp_netif_create_default_wifi_sta();

    if (wifi_netif == NULL) {
        return ESP_FAIL;
    }

    wifi_init_config_t wifi_config = WIFI_INIT_CONFIG_DEFAULT();

    result = esp_wifi_init(&wifi_config);

    if (result != ESP_OK) {
        return result;
    }

    result = esp_event_handler_register(
        WIFI_EVENT,
        ESP_EVENT_ANY_ID,
        wifi_event_handler,
        NULL
    );

    if (result != ESP_OK) {
        return result;
    }

    result = esp_event_handler_register(
        IP_EVENT,
        IP_EVENT_STA_GOT_IP,
        wifi_event_handler,
        NULL
    );

    if (result != ESP_OK) {
        return result;
    }

    wifi_config_t station_config = {0};

    strncpy(
        (char *)station_config.sta.ssid,
        WIFI_SSID,
        sizeof(station_config.sta.ssid) - 1
    );

    strncpy(
        (char *)station_config.sta.password,
        WIFI_PASSWORD,
        sizeof(station_config.sta.password) - 1
    );

    station_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;

    result = esp_wifi_set_mode(WIFI_MODE_STA);

    if (result != ESP_OK) {
        return result;
    }

    result = esp_wifi_set_config(
        WIFI_IF_STA,
        &station_config
    );

    if (result != ESP_OK) {
        return result;
    }

    result = esp_wifi_start();

    if (result != ESP_OK) {
        return result;
    }

    ESP_LOGI(TAG, "Wi-Fi station initialized.");

    return ESP_OK;
}

bool wifi_manager_is_connected(void)
{
    return wifi_connected;
}
