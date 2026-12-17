#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#ifdef ESP_PLATFORM
#include "lwip/sockets.h"
#elif defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <netinet/in.h>
#endif

// Keep the four address bytes in network order for the station netmask check.
static inline bool gateway_peer_allowed(const struct sockaddr_storage *peer,
                                        size_t length, uint32_t *address,
                                        bool (*same_subnet)(uint32_t))
{
    if (!peer || !address || !same_subnet || length < sizeof(struct sockaddr_in) ||
        length > sizeof(*peer)) {
        return false;
    }
#ifdef ESP_PLATFORM
    if (peer->s2_len != length) {
        return false;
    }
#endif
    uint8_t ip[4];
    if (peer->ss_family == AF_INET && length == sizeof(struct sockaddr_in)) {
        struct sockaddr_in v4;
        memcpy(&v4, peer, sizeof(v4));
        memcpy(ip, &v4.sin_addr, sizeof(ip));
    } else if (peer->ss_family == AF_INET6 && length == sizeof(struct sockaddr_in6)) {
        static const uint8_t mapped[12] = {0,0,0,0,0,0,0,0,0,0,0xff,0xff};
        struct sockaddr_in6 v6;
        memcpy(&v6, peer, sizeof(v6));
        if (memcmp(v6.sin6_addr.s6_addr, mapped, sizeof(mapped)) != 0) {
            return false;
        }
        memcpy(ip, v6.sin6_addr.s6_addr + sizeof(mapped), sizeof(ip));
    } else {
        return false;
    }
    if (ip[0] == 0 || ip[0] == 127 || ip[0] >= 224) {
        return false;
    }
    memcpy(address, ip, sizeof(ip));
    return same_subnet(*address);
}
