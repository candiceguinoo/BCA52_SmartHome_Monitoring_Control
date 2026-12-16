#ifndef SERVO_H
#define SERVO_H

#include "esp_err.h"

/**
 * Initialize the SG90 servo using LEDC PWM.
 */
esp_err_t servo_init(void);

/**
 * Move the servo to an angle from 0 to 180 degrees.
 */
esp_err_t servo_set_angle(int angle);

#endif /* SERVO_H */