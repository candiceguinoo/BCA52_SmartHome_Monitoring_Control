# Collect all application C source files.
FILE(GLOB_RECURSE app_sources
    "${CMAKE_CURRENT_LIST_DIR}/*.c"
)

# Register application sources and required ESP-IDF components.
idf_component_register(
    SRCS ${app_sources}
    INCLUDE_DIRS "."
    EMBED_TXTFILES "certs/emqxsl-ca.crt"
    REQUIRES
        mqtt
        esp_driver_gpio
        esp_adc
        esp_netif
        esp_wifi
        esp_event
        nvs_flash
)
