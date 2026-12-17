#include "wifi_manager.h"

#include <string.h>
#include <stdatomic.h>
#include "config/readiness.h"
#include "esp_timer.h"

#include "config/secrets.h"

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

static const char *TAG = "WIFI_MANAGER";

static atomic_bool wifi_connected = false;
static atomic_uint network_generation;

uint32_t wifi_manager_network_generation(void)
{
    return atomic_load(&network_generation);
}
static esp_netif_t *wifi_netif = NULL;

// Only accessed on the default event loop.
static unsigned attempts;
static int64_t offline_since;

static void connect_station(void)
{
    ++attempts;
    if (attempts <= 3 || attempts % 10 == 0)
        ESP_LOGI(TAG, "Wi-Fi connection attempt %u", attempts);
    esp_err_t err = esp_wifi_connect();
    if (err != ESP_OK) ESP_LOGE(TAG, "Connect request failed: %s", esp_err_to_name(err));
}

static void wifi_event_handler(
    void *arg,
    esp_event_base_t event_base,
    int32_t event_id,
    void *event_data
)
{
    if (event_base == WIFI_EVENT &&
        event_id == WIFI_EVENT_STA_START) {

        offline_since = esp_timer_get_time();
        connect_station();

    } else if (event_base == WIFI_EVENT &&
               event_id == WIFI_EVENT_STA_DISCONNECTED) {

        const wifi_event_sta_disconnected_t *lost = event_data;
        if (atomic_exchange(&wifi_connected, false)) offline_since = esp_timer_get_time();
        readiness_set(READY_WIFI, false);
        if (attempts <= 3 || attempts % 10 == 0) {
            ESP_LOGW(TAG, "Wi-Fi disconnected reason=%u offline_ms=%lld; reconnecting",
                     (unsigned)lost->reason, (long long)((esp_timer_get_time() - offline_since) / 1000));
        }
        connect_station();

    } else if (event_base == IP_EVENT &&
               event_id == IP_EVENT_STA_GOT_IP) {

        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;

        atomic_fetch_add(&network_generation, 1);
        bool was_connected = atomic_exchange(&wifi_connected, true);
        ESP_LOGI(TAG, "Station IP=" IPSTR " router=" IPSTR " attempts=%u offline_ms=%lld",
                 IP2STR(&event->ip_info.ip), IP2STR(&event->ip_info.gw), attempts,
                 was_connected ? 0LL : (long long)((esp_timer_get_time() - offline_since) / 1000));
        attempts = 0;
        wifi_ap_record_t ap;
        if (esp_wifi_sta_get_ap_info(&ap) == ESP_OK) ESP_LOGI(TAG, "RSSI=%d dBm", ap.rssi);
        readiness_set(READY_WIFI, true);
    }
}

esp_err_t wifi_manager_init(void)
{
    if (!WIFI_SSID[0]) {
        ESP_LOGE(TAG, "Wi-Fi configuration missing");
        readiness_set(FAULT_CONFIG, true);
        return ESP_ERR_INVALID_STATE;
    }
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

    // USB-powered demo nodes should not wait for a beacon to receive local TCP traffic.
    if (esp_wifi_set_ps(WIFI_PS_NONE) != ESP_OK) ESP_LOGW(TAG, "Power save still active");
    ESP_LOGI(TAG, "Wi-Fi station initialized.");

    return ESP_OK;
}

bool wifi_manager_is_connected(void)
{
    return wifi_connected;
}

bool wifi_manager_is_same_subnet(uint32_t peer_ipv4_address)
{
    if (!wifi_connected || wifi_netif == NULL) {
        return false;
    }

    esp_netif_ip_info_t ip_info;
    esp_err_t result = esp_netif_get_ip_info(wifi_netif, &ip_info);

    if (result != ESP_OK) {
        ESP_LOGE(TAG, "Could not read station IP configuration: %s",
                 esp_err_to_name(result));
        return false;
    }

    return (peer_ipv4_address & ip_info.netmask.addr) ==
        (ip_info.ip.addr & ip_info.netmask.addr);
}
