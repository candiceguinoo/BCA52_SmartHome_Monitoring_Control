#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

/* Initialize Wi-Fi in station mode and begin connecting. */
esp_err_t wifi_manager_init(void);

/* Check whether Wi-Fi has obtained an IP address. */
bool wifi_manager_is_connected(void);
uint32_t wifi_manager_network_generation(void);

/* Check whether an IPv4 peer is on the station's configured subnet. */
bool wifi_manager_is_same_subnet(uint32_t peer_ipv4_address);

#endif /* WIFI_MANAGER_H */
