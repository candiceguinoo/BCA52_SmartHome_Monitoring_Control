
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "driver/gpio.h"

/* =========================================================
 * SENSOR CONFIGURATION
 * ========================================================= */

#define SENSOR_SAMPLE_INTERVAL_MS       2000
#define PIR_POLL_INTERVAL_MS             100
#define NETWORK_RECONNECT_INTERVAL_MS   5000
#define MQTT_KEEPALIVE_SECONDS          60
#define SENSOR_QUEUE_LENGTH             32

#define HTTP_CLIENT_BACKLOG_LENGTH       32
#define HTTP_GATEWAY_REQUEST_TIMEOUT_MS  3000
#define HTTP_GATEWAY_RETRY_INITIAL_MS    500
#define HTTP_GATEWAY_RETRY_MAX_MS        5000
#define HTTP_CLIENT_MAX_AGE_MS           30000
#define MQTT_PUBLISH_RETRY_INITIAL_MS    250
#define MQTT_PUBLISH_RETRY_MAX_MS        2000
#define HTTP_GATEWAY_MAX_BODY_BYTES      512
#define MQTT_QUEUE_MAX_AGE_MS            30000
#define HTTP_GATEWAY_SERVER_TASK_STACK   4096
#define HTTP_GATEWAY_SERVER_TASK_PRIORITY 3
#define HTTP_CLIENT_TASK_STACK           6144
#define HTTP_CLIENT_TASK_PRIORITY        3
#define HTTP_GATEWAY_SERVER_MAX_SOCKETS  4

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
