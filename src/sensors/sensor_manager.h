#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

#include <stdbool.h>
#include <stdint.h>

#include "config/room_config.h"

/* Data collected from one room */
typedef struct {
    room_id_t room_id;
    char device_id[32];

    int64_t timestamp_us;

    /* DHT22 readings */
    float temperature_c;
    float humidity_percent;
    bool dht22_valid;

    /* PIR reading */
    bool motion_detected;
    bool pir_valid;

    /* LDR reading */
    uint16_t light_raw;
    float light_percent;
    bool ldr_valid;

} sensor_reading_t;

/* Generate simulated sensor readings for software testing */
void sensor_manager_read_simulated(sensor_reading_t *reading);

#endif /* SENSOR_MANAGER_H */
