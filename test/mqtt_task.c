#include <stdio.h>
#include <string.h>

#include "esp_err.h"
#include "mqtt_task.h"
#include "tasks/sensor_task.h"
#include "config/app_config.h"
#include "freertos/task.h"

static int checks = 0;
static int queue_available = 0;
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

const char *esp_err_to_name(esp_err_t err)
{
    (void)err;
    return "TEST_ERROR";
}

QueueHandle_t sensor_task_get_queue(void)
{
    return queue_available ? fake_queue : NULL;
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

TickType_t xTaskGetTickCount(void)
{
    return 0;
}

void vTaskDelay(TickType_t ticks)
{
    (void)ticks;
}

void vTaskDelete(void *task)
{
    (void)task;
}

UBaseType_t uxTaskGetStackHighWaterMark(void *task)
{
    (void)task;
    return 0;
}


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

bool mqtt_manager_is_connected(void)
{
    return false;
}

esp_err_t mqtt_manager_publish(const sensor_reading_t *reading)
{
    (void)reading;
    return ESP_OK;
}
int main(void)
{
    /* No sensor queue: initialization must fail. */
    queue_available = 0;
    CHECK(mqtt_task_init() == ESP_ERR_INVALID_STATE);
    CHECK(task_create_calls == 0);

    /* Queue exists, but FreeRTOS task creation fails. */
    queue_available = 1;
    task_creation_result = pdFAIL;

    CHECK(mqtt_task_init() == ESP_ERR_NO_MEM);
    CHECK(task_create_calls == 1);

    /* Successful task creation. */
    task_creation_result = pdPASS;

    CHECK(mqtt_task_init() == ESP_OK);
    CHECK(task_create_calls == 2);

    /* Verify the task configuration. */
    CHECK(captured_task != NULL);
    CHECK(captured_name != NULL);
    CHECK(strcmp(captured_name, "mqtt_publish") == 0);
    CHECK(captured_stack_size == MQTT_TASK_STACK_SIZE);
    CHECK(captured_priority == MQTT_TASK_PRIORITY);

    printf("MQTT Task tests passed: %d checks\n", checks);
    return 0;
}
