#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#include <unity.h>
#include "http/gateway_peer.h"

static bool hotspot(uint32_t address)
{
    const uint8_t subnet[] = {192, 168, 137};
    return memcmp(&address, subnet, sizeof(subnet)) == 0;
}

static struct sockaddr_storage peer;
static struct sockaddr_in v4;
static struct sockaddr_in6 v6;
static uint32_t result;

static const uint8_t kitchen[] = {192, 168, 137, 144};
static const uint8_t remote[] = {192, 168, 1, 144};

void setUp(void)
{
    memset(&peer, 0, sizeof(peer));
    memset(&v4, 0, sizeof(v4));
    memset(&v6, 0, sizeof(v6));
    result = 0;
}

void tearDown(void) {}

void test_accepts_allowed_ipv4(void)
{
    v4.sin_family = AF_INET;
    memcpy(&v4.sin_addr, kitchen, 4);
    memcpy(&peer, &v4, sizeof(v4));

    TEST_ASSERT_TRUE(
        gateway_peer_allowed(&peer, sizeof(v4), &result, hotspot)
    );
    TEST_ASSERT_EQUAL_MEMORY(kitchen, &result, 4);
}

void test_rejects_wrong_ipv4_subnet(void)
{
    v4.sin_family = AF_INET;
    memcpy(&v4.sin_addr, remote, 4);
    memcpy(&peer, &v4, sizeof(v4));

    TEST_ASSERT_FALSE(
        gateway_peer_allowed(&peer, sizeof(v4), &result, hotspot)
    );
}

void test_rejects_invalid_ipv4_length(void)
{
    v4.sin_family = AF_INET;
    memcpy(&v4.sin_addr, kitchen, 4);
    memcpy(&peer, &v4, sizeof(v4));

    TEST_ASSERT_FALSE(
        gateway_peer_allowed(&peer, sizeof(v4) - 1, &result, hotspot)
    );
}

void test_accepts_ipv4_mapped_ipv6(void)
{
    v6.sin6_family = AF_INET6;
    v6.sin6_addr.s6_addr[10] = 255;
    v6.sin6_addr.s6_addr[11] = 255;
    memcpy(v6.sin6_addr.s6_addr + 12, kitchen, 4);
    memcpy(&peer, &v6, sizeof(v6));

    TEST_ASSERT_TRUE(
        gateway_peer_allowed(&peer, sizeof(v6), &result, hotspot)
    );
    TEST_ASSERT_EQUAL_MEMORY(kitchen, &result, 4);
}

void test_rejects_non_mapped_ipv6(void)
{
    v6.sin6_family = AF_INET6;
    v6.sin6_addr.s6_addr[0] = 0x20;
    memcpy(v6.sin6_addr.s6_addr + 12, kitchen, 4);
    memcpy(&peer, &v6, sizeof(v6));

    TEST_ASSERT_FALSE(
        gateway_peer_allowed(&peer, sizeof(v6), &result, hotspot)
    );
}

void test_rejects_unsupported_address_family(void)
{
    peer.ss_family = AF_UNSPEC;

    TEST_ASSERT_FALSE(
        gateway_peer_allowed(&peer, sizeof(peer), &result, hotspot)
    );
}

void test_rejects_null_arguments(void)
{
    TEST_ASSERT_FALSE(
        gateway_peer_allowed(NULL, 0, &result, hotspot)
    );
    TEST_ASSERT_FALSE(
        gateway_peer_allowed(&peer, sizeof(peer), NULL, hotspot)
    );
    TEST_ASSERT_FALSE(
        gateway_peer_allowed(&peer, sizeof(peer), &result, NULL)
    );
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_accepts_allowed_ipv4);
    RUN_TEST(test_rejects_wrong_ipv4_subnet);
    RUN_TEST(test_rejects_invalid_ipv4_length);
    RUN_TEST(test_accepts_ipv4_mapped_ipv6);
    RUN_TEST(test_rejects_non_mapped_ipv6);
    RUN_TEST(test_rejects_unsupported_address_family);
    RUN_TEST(test_rejects_null_arguments);

    return UNITY_END();
}
