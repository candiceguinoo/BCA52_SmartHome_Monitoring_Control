
#ifndef SERVO_TASK_H
#define SERVO_TASK_H

#include "esp_err.h"

typedef enum {
    SERVO_COMMAND_LOCK = 0,
    SERVO_COMMAND_UNLOCK
} servo_command_t;

/**
 * @brief Initialize the servo and start its dedicated FreeRTOS task.
 */
esp_err_t servo_task_init(void);

/**
 * @brief Send a servo command to the task without blocking.
 */
esp_err_t servo_task_send_command(servo_command_t command);

#endif /* SERVO_TASK_H */
