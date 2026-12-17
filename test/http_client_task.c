#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include "esp_err.h"
#include "http_client_task.h"
#include "http/http_gateway_client.h"
#include "http/telemetry_codec.h"
#include "tasks/sensor_task.h"
#include "config/app_config.h"
#include "config/room_config.h"
#include "freertos/task.h"

static int checks = 0;
static int queue_available = 0;
static int gateway_configured = 1;
static int task_creation_result = pdPASS;
static int task_create_calls = 0;

static TaskFunction_t captured_task = NULL;
static const char *captured_name = NULL;
static uint32_t captured_stack_size = 0;
static UBaseType_t captured_priority = 0;

static QueueHandle_t fake_queue = (QueueHandle_t)0x1234;

#define CHECK(condition) do { \
    checks++; \
    if (!(condition)) { \
        fprintf(stderr, "FAIL: %s (line %d)\n", #condition, __LINE__); \
        return 1; \
    } \
} while (0)

QueueHandle_t sensor_task_get_queue(void)
{
    return queue_available ? fake_queue : NULL;
}

bool http_gateway_client_is_configured(void)
{
    return gateway_configured != 0;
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
    (void)parameters;
    (void)task_handle;

    task_create_calls++;
    captured_task = task;
    captured_name = name;
    captured_stack_size = stack_size;
    captured_priority = priority;

    return task_creation_result;
}

/* Stubs for dependencies referenced by the production task function. */
BaseType_t xQueueReceive(
    QueueHandle_t queue,
    void *item,
    TickType_t wait
)
{
    (void)queue;
    (void)item;
    (void)wait;
    return pdFAIL;
}

TickType_t xTaskGetTickCount(void)
{
    return 0;
}

void vTaskDelay(TickType_t ticks)
{
    (void)ticks;
}

UBaseType_t uxTaskGetStackHighWaterMark(void *task)
{
    (void)task;
    return 0;
}


UBaseType_t uxQueueMessagesWaiting(QueueHandle_t queue)
{
    (void)queue;
    return 0;
}
int64_t esp_timer_get_time(void)
{
    return 0;
}

bool telemetry_identity_is_valid(const sensor_reading_t *reading)
{
    (void)reading;
    return true;
}

bool wifi_manager_is_connected(void)
{
    return false;
}

esp_err_t http_gateway_client_post(
    const sensor_reading_t *reading,
    uint32_t boot_id,
    uint32_t sequence,
    int *http_status
)
{
    (void)reading;
    (void)boot_id;
    (void)sequence;
    (void)http_status;
    return ESP_OK;
}

void readiness_set(unsigned flags, bool active)
{
    (void)flags;
    (void)active;
}

int main(void)
{
#if ROOM_ID == 4

    CHECK(http_client_task_init() == ESP_ERR_NOT_SUPPORTED);
    CHECK(task_create_calls == 0);

#else

    /* Missing sensor queue. */
    queue_available = 0;
    CHECK(http_client_task_init() == ESP_ERR_INVALID_STATE);
    CHECK(task_create_calls == 0);

    /* Gateway configuration unavailable. */
    queue_available = 1;
    gateway_configured = 0;
    CHECK(http_client_task_init() == ESP_ERR_INVALID_STATE);
    CHECK(task_create_calls == 0);

    /* FreeRTOS task creation failure. */
    gateway_configured = 1;
    task_creation_result = pdFAIL;
    CHECK(http_client_task_init() == ESP_ERR_NO_MEM);
    CHECK(task_create_calls == 1);

    /* Successful task creation. */
    task_creation_result = pdPASS;
    CHECK(http_client_task_init() == ESP_OK);
    CHECK(task_create_calls == 2);

    /* Verify task configuration. */
    CHECK(captured_task != NULL);
    CHECK(captured_name != NULL);
    CHECK(strcmp(captured_name, "http_telemetry") == 0);
    CHECK(captured_stack_size == HTTP_CLIENT_TASK_STACK);
    CHECK(captured_priority == HTTP_CLIENT_TASK_PRIORITY);

#endif

    printf("HTTP Client Task tests passed: %d checks (ROOM_ID=%d)\n",
           checks, ROOM_ID);
    return 0;
}

