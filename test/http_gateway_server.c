#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_err.h"
#include "http/http_gateway_server.h"
#include "freertos/FreeRTOS.h"

static int checks = 0;
static int task_create_calls = 0;
static BaseType_t task_create_result = pdPASS;

#define CHECK(condition, message) do { \
    checks++; \
    if (!(condition)) { \
        fprintf(stderr, "FAIL: %s\n", message); \
        return 1; \
    } \
} while (0)

BaseType_t xTaskCreate(
    TaskFunction_t task,
    const char *name,
    uint32_t stack_size,
    void *parameters,
    UBaseType_t priority,
    void *task_handle
)
{
    (void)task;
    (void)name;
    (void)stack_size;
    (void)parameters;
    (void)priority;
    (void)task_handle;
    task_create_calls++;
    return task_create_result;
}

const char *esp_err_to_name(esp_err_t err)
{
    (void)err;
    return "TEST_ERROR";
}

#if ROOM_ID == 4
int main(void)
{
    task_create_result = pdFAIL;
    CHECK(http_gateway_server_init() == ESP_ERR_NO_MEM,
          "Task creation failure should return ESP_ERR_NO_MEM");
    CHECK(task_create_calls == 1,
          "Task creation should be attempted once");

    task_create_result = pdPASS;
    CHECK(http_gateway_server_init() == ESP_OK,
          "Successful task creation should return ESP_OK");
    CHECK(task_create_calls == 2,
          "Successful initialization should create one task");

    printf("HTTP Gateway Server tests passed: %d checks (ROOM_ID=%d)\n",
           checks, ROOM_ID);
    return 0;
}
#else
int main(void)
{
    CHECK(http_gateway_server_init() == ESP_ERR_NOT_SUPPORTED,
          "Non-gateway rooms should return ESP_ERR_NOT_SUPPORTED");
    CHECK(task_create_calls == 0,
          "Non-gateway rooms must not create a server task");

    printf("HTTP Gateway Server tests passed: %d checks (ROOM_ID=%d)\n",
           checks, ROOM_ID);
    return 0;
}
#endif
