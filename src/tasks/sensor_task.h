
#ifndef SENSOR_TASK_H
#define SENSOR_TASK_H

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "esp_err.h"
#include "sensors/sensor_manager.h"
#include "tasks/telemetry_queue.h"

/**
 * @brief Initialize the sensor task and its FreeRTOS queue.
 *
 * Creates the queue used to transfer sensor readings
 * from the sensor acquisition task to other tasks.
 */
esp_err_t sensor_task_init(void);

/**
 * @brief Get the sensor reading queue.
 *
 * Other tasks can receive sensor readings from this queue.
 */
QueueHandle_t sensor_task_get_queue(void);

/**
 * @brief FreeRTOS task responsible for sensor acquisition.
 */
void sensor_task(void *pvParameters);

#endif /* SENSOR_TASK_H */
