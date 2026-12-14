
#ifndef MQTT_TASK_H
#define MQTT_TASK_H

#include "esp_err.h"

/**
 * @brief Start the MQTT publishing task.
 *
 * The task receives sensor readings from the sensor queue
 * and publishes them to the MQTT broker.
 */
esp_err_t mqtt_task_init(void);

#endif /* MQTT_TASK_H */
