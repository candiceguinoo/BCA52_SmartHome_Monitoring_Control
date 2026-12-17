#ifndef MDNS_H
#define MDNS_H

#include "esp_err.h"

esp_err_t mdns_init(void);
esp_err_t mdns_hostname_set(const char *hostname);

#endif
