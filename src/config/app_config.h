
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "driver/gpio.h"

/* =========================================================
 * SENSOR CONFIGURATION
 * ========================================================= */

#define SENSOR_SAMPLE_INTERVAL_MS       5000
#define MQTT_PUBLISH_INTERVAL_MS         10000
#define NETWORK_RECONNECT_INTERVAL_MS   5000
#define MQTT_KEEPALIVE_SECONDS          60
#define SENSOR_QUEUE_LENGTH             10

/* =========================================================
 * FREERTOS TASK CONFIGURATION
 * ========================================================= */

#define SENSOR_TASK_STACK_SIZE          4096
#define SENSOR_TASK_PRIORITY             5

#define MQTT_TASK_STACK_SIZE             4096
#define MQTT_TASK_PRIORITY               4

/* =========================================================
 * SERVO TASK CONFIGURATION
 * ========================================================= */

#define SERVO_TASK_STACK_SIZE            3072
#define SERVO_TASK_PRIORITY              4
#define SERVO_QUEUE_LENGTH               5

/* Automatically lock the door after 10 seconds. */
#define SERVO_AUTO_LOCK_MS               10000

/* =========================================================
 * HARDWARE PIN CONFIGURATION
 * ========================================================= */

#define DHT11_GPIO                       GPIO_NUM_4
#define PIR_GPIO                         GPIO_NUM_18

#if defined(CONFIG_IDF_TARGET_ESP32S3)
#define LDR_GPIO                         GPIO_NUM_1
#else
#define LDR_GPIO                         GPIO_NUM_34
#endif

#define SERVO_GPIO                       GPIO_NUM_5

#endif /* APP_CONFIG_H */
