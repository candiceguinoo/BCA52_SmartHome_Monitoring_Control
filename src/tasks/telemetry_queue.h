#ifndef TELEMETRY_QUEUE_H
#define TELEMETRY_QUEUE_H

#include "freertos/FreeRTOS.h"

#include "sensors/sensor_manager.h"

typedef struct {
    sensor_reading_t reading;
    TickType_t queued_at;
} telemetry_queue_item_t;

#endif
