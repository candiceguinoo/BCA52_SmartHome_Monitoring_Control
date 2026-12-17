#include <stdbool.h>
#include <stdint.h>

#include "unity.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "config/room_config.h"
#include "config/app_config.h"

static int task_create_calls;
static BaseType_t task_create_result = pdPASS;
static int task_arguments_valid;

const char *esp_err_to_name(esp_err_t err)
{
    (void)err;
    return "TEST_ERROR";
}

BaseType_t xTaskCreate(
    TaskFunction_t task,
    const char *name,
    uint32_t stack_size,
    void *parameters,
    UBaseType_t priority,
    void *task_handle
)
{
    (void)task_handle;

    task_create_calls++;

    task_arguments_valid =
        task != NULL &&
        name != NULL &&
        stack_size == HTTP_GATEWAY_SERVER_TASK_STACK &&
        parameters == NULL &&
        priority == HTTP_GATEWAY_SERVER_TASK_PRIORITY;

    return task_create_result;
}

/* Reuse the existing host implementations. */
#include "../../test/http_gateway_server_stubs.c"

/* Compile the actual production implementation. */
#include "../../src/http/http_gateway_server.c"

#if ROOM_ID == 4

static void test_livingroom_gateway_task_creation_failure(void)
{
    task_create_calls = 0;
    task_create_result = pdFAIL;

    TEST_ASSERT_EQUAL(
        ESP_ERR_NO_MEM,
        http_gateway_server_init()
    );

    TEST_ASSERT_EQUAL_INT(1, task_create_calls);
    TEST_ASSERT_TRUE(task_arguments_valid);
}

static void test_livingroom_gateway_successful_initialization(void)
{
    task_create_calls = 0;
    task_create_result = pdPASS;

    TEST_ASSERT_EQUAL(
        ESP_OK,
        http_gateway_server_init()
    );

    TEST_ASSERT_EQUAL_INT(1, task_create_calls);
    TEST_ASSERT_TRUE(task_arguments_valid);
}

#else

static void test_non_gateway_room_not_supported(void)
{
    task_create_calls = 0;

    TEST_ASSERT_EQUAL(
        ESP_ERR_NOT_SUPPORTED,
        http_gateway_server_init()
    );

    TEST_ASSERT_EQUAL_INT(0, task_create_calls);
}

#endif

int main(void)
{
    UNITY_BEGIN();

#if ROOM_ID == 4
    RUN_TEST(test_livingroom_gateway_task_creation_failure);
    RUN_TEST(test_livingroom_gateway_successful_initialization);
#else
    RUN_TEST(test_non_gateway_room_not_supported);
#endif

    return UNITY_END();
}
