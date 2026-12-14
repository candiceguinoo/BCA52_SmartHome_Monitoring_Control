
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "driver/gpio.h"

/* =========================================================
 * SENSOR CONFIGURATION
 * ========================================================= */

/* Sensor acquisition interval: 5 seconds. */
#define SENSOR_SAMPLE_INTERVAL_MS       5000

/* MQTT publishing interval: 10 seconds. */
#define MQTT_PUBLISH_INTERVAL_MS        10000

/* Wi-Fi and MQTT reconnection interval. */
#define NETWORK_RECONNECT_INTERVAL_MS   5000

/* MQTT connection settings. */
#define MQTT_KEEPALIVE_SECONDS          60

/* Sensor data queue capacity. */
#define SENSOR_QUEUE_LENGTH             10

/* =========================================================
 * FREERTOS TASK CONFIGURATION
 * ========================================================= */

/* Sensor acquisition task. */
#define SENSOR_TASK_STACK_SIZE          4096
#define SENSOR_TASK_PRIORITY            5

/* MQTT publishing task. */
#define MQTT_TASK_STACK_SIZE            4096
#define MQTT_TASK_PRIORITY              4

/* =========================================================
 * HARDWARE PIN CONFIGURATION
 * ========================================================= */

/* DHT11 DATA pin. */
#define DHT11_GPIO                      GPIO_NUM_4

/* PIR motion sensor DATA pin. */
#define PIR_GPIO                        GPIO_NUM_18

/* LDR analog input pin. */
#if defined(CONFIG_IDF_TARGET_ESP32S3)
#define LDR_GPIO                        GPIO_NUM_1
#else
#define LDR_GPIO                        GPIO_NUM_34
#endif

/* SG90 servo PWM pin. */
#define SERVO_GPIO                      GPIO_NUM_5

#endif /* APP_CONFIG_H */
