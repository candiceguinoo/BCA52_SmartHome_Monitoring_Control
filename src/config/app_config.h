#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "driver/gpio.h"

/* Sensor sampling interval */
#define SENSOR_SAMPLE_INTERVAL_MS       5000

/* MQTT publishing interval */
#define MQTT_PUBLISH_INTERVAL_MS        10000

/* Wi-Fi and MQTT reconnection interval */
#define NETWORK_RECONNECT_INTERVAL_MS   5000

/* MQTT connection settings */
#define MQTT_KEEPALIVE_SECONDS          60

/* Sensor data queue capacity */
#define SENSOR_QUEUE_LENGTH             10

/* DHT11 DATA pin */
#define DHT11_GPIO                      GPIO_NUM_4

/* PIR motion sensor DATA pin */
#define PIR_GPIO                        GPIO_NUM_18

/* LDR analog input pin */
#if defined(CONFIG_IDF_TARGET_ESP32S3)
#define LDR_GPIO                        GPIO_NUM_1
#else
#define LDR_GPIO                        GPIO_NUM_34
#endif

/* SG90 Servo PWM pin */
#define SERVO_GPIO                      GPIO_NUM_5

#endif /* APP_CONFIG_H */
