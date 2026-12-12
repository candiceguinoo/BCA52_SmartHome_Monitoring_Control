#ifndef MQTT_MANAGER_H
#define MQTT_MANAGER_H

#include <stdbool.h>

#include "esp_err.h"
#include "sensors/sensor_manager.h"

/**
 * @brief Initialize and start the MQTT client.
 */
esp_err_t mqtt_manager_init(void);

/**
 * @brief Check whether the MQTT client is connected.
 */
bool mqtt_manager_is_connected(void);

/**
 * @brief Publish a sensor reading to the room-specific MQTT topic.
 */
esp_err_t mqtt_manager_publish(const sensor_reading_t *reading);

#endif /* MQTT_MANAGER_H */
