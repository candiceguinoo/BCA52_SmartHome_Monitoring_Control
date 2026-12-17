#ifndef GATEWAY_SETTINGS_H
#define GATEWAY_SETTINGS_H
#define SMART_HOME_MDNS_NAME "smarthome-gateway"

#if defined(__has_include)
#if __has_include("config/gateway_local.h")
#include "config/gateway_local.h"
#else
#include "config/gateway_config.example.h"
#endif
#else
#include "config/gateway_config.example.h"
#endif

#endif
