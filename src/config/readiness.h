#pragma once

#include <stdbool.h>

// Local subsystem readiness only. No database delivery guarantee.
enum {
    READY_INIT = 1u,
    READY_WIFI = 2u,
    READY_HTTP = 4u,
    READY_MQTT = 8u,
    READY_SUB = 16u,
    FAULT_CONFIG = 32u,
    FAULT_INIT = 64u,
    FAULT_HTTP = 128u,
    FAULT_SENSOR = 256u,
    FAULT_SUB = 512u,
    FAULT_REJECTED = 1024u
};

void readiness_set(unsigned flags, bool active);
