#include "http/gateway_peer.h"
#include <assert.h>
#include <stdio.h>

static bool hotspot(uint32_t address)
{
    const uint8_t subnet[] = {192, 168, 137};
    return memcmp(&address, subnet, sizeof(subnet)) == 0;
}

void app_main(void)
{
    struct sockaddr_storage peer = {0};
    struct sockaddr_in v4 = {0};
    struct sockaddr_in6 v6 = {0};
    uint32_t result;
    const uint8_t kitchen[] = {192, 168, 137, 144};
    const uint8_t remote[] = {192, 168, 1, 144};
    v4.sin_family = AF_INET;
    memcpy(&v4.sin_addr, kitchen, 4);
    memcpy(&peer, &v4, sizeof(v4));
    assert(gateway_peer_allowed(&peer, sizeof(v4), &result, hotspot));
    assert(memcmp(&result, kitchen, 4) == 0);
    assert(!gateway_peer_allowed(&peer, sizeof(v4)-1, &result, hotspot));
    memcpy(&v4.sin_addr, remote, 4);
    memcpy(&peer, &v4, sizeof(v4));
    assert(!gateway_peer_allowed(&peer, sizeof(v4), &result, hotspot));

    v6.sin6_family = AF_INET6;
    uint8_t *bytes = v6.sin6_addr.s6_addr;
    bytes[10] = bytes[11] = 255;
    memcpy(bytes+12, kitchen, 4);
    memcpy(&peer, &v6, sizeof(v6));
    assert(gateway_peer_allowed(&peer, sizeof(v6), &result, hotspot));
    assert(memcmp(&result, kitchen, 4) == 0);
    assert(!gateway_peer_allowed(&peer, sizeof(v6)-1, &result, hotspot));
    assert(!gateway_peer_allowed(&peer, sizeof(v6)+1, &result, hotspot));
    memcpy(bytes+12, remote, 4);
    memcpy(&peer, &v6, sizeof(v6));
    assert(!gateway_peer_allowed(&peer, sizeof(v6), &result, hotspot));
    memcpy(bytes+12, kitchen, 4);
    bytes[0] = 0x20;
    memcpy(&peer, &v6, sizeof(v6));
    assert(!gateway_peer_allowed(&peer, sizeof(v6), &result, hotspot));
    bytes[0] = bytes[10] = bytes[11] = 0;
    memcpy(&peer, &v6, sizeof(v6));
    assert(!gateway_peer_allowed(&peer, sizeof(v6), &result, hotspot));
    peer.ss_family = AF_UNSPEC;
    assert(!gateway_peer_allowed(&peer, sizeof(v6), &result, hotspot));
    assert(!gateway_peer_allowed(NULL, 0, &result, hotspot));
    puts("Gateway peer validation passed");
}
