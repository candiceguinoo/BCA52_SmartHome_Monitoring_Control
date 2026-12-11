#include "sensor_manager.h"

#include <stdio.h>
#include <string.h>

#include "esp_timer.h"
#include "esp_random.h"

/* Generate simulated sensor readings for software testing */
void sensor_manager_read_simulated(sensor_reading_t *reading)
{
    if (reading == NULL) {
        return;
    }

    memset(reading, 0, sizeof(*reading));

    reading->room_id = ROOM_ID;
    snprintf(reading->device_id, sizeof(reading->device_id), "%s", DEVICE_ID);

    reading->timestamp_us = esp_timer_get_time();

    /* Simulated DHT22 readings */
    reading->temperature_c =
        20.0f + (float)(esp_random() % 1500) / 100.0f;

    reading->humidity_percent =
        40.0f + (float)(esp_random() % 4000) / 100.0f;

    reading->dht22_valid = true;

    /* Simulated PIR reading */
    reading->motion_detected = (esp_random() % 2) != 0;
    reading->pir_valid = true;

    /* Simulated LDR reading */
    reading->light_raw = (uint16_t)(esp_random() % 4096);

    reading->light_percent =
        ((float)reading->light_raw / 4095.0f) * 100.0f;

    reading->ldr_valid = true;
}
