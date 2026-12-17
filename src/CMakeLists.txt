# Collect all application C source files.
FILE(GLOB_RECURSE app_sources
    "${CMAKE_CURRENT_LIST_DIR}/*.c"
)

idf_component_register(
    SRCS ${app_sources}
    INCLUDE_DIRS "."
    EMBED_TXTFILES "certs/emqxsl-ca.crt"
    REQUIRES
        app_update
        esp_app_format
        esp_timer
        mqtt
        esp_driver_gpio
        esp_driver_ledc
        esp_adc
        esp_netif
        esp_wifi
        esp_event
        nvs_flash
        esp_http_client
        esp_http_server
        mdns
        cjson
)
