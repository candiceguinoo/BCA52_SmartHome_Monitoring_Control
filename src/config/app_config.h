
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* Sensor sampling interval */
#define SENSOR_SAMPLE_INTERVAL_MS       5000

/* MQTT publishing interval */
#define MQTT_PUBLISH_INTERVAL_MS       10000

/* Wi-Fi and MQTT reconnection interval */
#define NETWORK_RECONNECT_INTERVAL_MS   5000

/* MQTT connection settings */
#define MQTT_KEEPALIVE_SECONDS          60

/* Sensor data queue capacity */
#define SENSOR_QUEUE_LENGTH             10

#endif /* APP_CONFIG_H */
