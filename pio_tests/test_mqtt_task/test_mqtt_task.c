#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <unity.h>

#include "esp_err.h"
#include "tasks/mqtt_task.h"
#include "tasks/sensor_task.h"
#include "config/app_config.h"
#include "freertos/task.h"

/* Compile the actual production implementation. */
#include "../../src/tasks/mqtt_task.c"

static int queue_available;
static BaseType_t task_creation_result;
static int task_create_calls;

static TaskFunction_t captured_task;
static const char *captured_name;
static uint32_t captured_stack_size;
static UBaseType_t captured_priority;

static QueueHandle_t fake_queue = (QueueHandle_t)0x1234;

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

/* FreeRTOS host stubs required by the production task. */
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

void setUp(void)
{
    queue_available = 1;
    task_creation_result = pdPASS;
    task_create_calls = 0;

    captured_task = NULL;
    captured_name = NULL;
    captured_stack_size = 0;
    captured_priority = 0;
}

void tearDown(void) {}

void test_missing_sensor_queue(void)
{
    queue_available = 0;

    TEST_ASSERT_EQUAL(
        ESP_ERR_INVALID_STATE,
        mqtt_task_init()
    );

    TEST_ASSERT_EQUAL(0, task_create_calls);
}

void test_task_creation_failure(void)
{
    task_creation_result = pdFAIL;

    TEST_ASSERT_EQUAL(
        ESP_ERR_NO_MEM,
        mqtt_task_init()
    );

    TEST_ASSERT_EQUAL(1, task_create_calls);
}

void test_successful_task_creation(void)
{
    TEST_ASSERT_EQUAL(ESP_OK, mqtt_task_init());

    TEST_ASSERT_EQUAL(1, task_create_calls);
    TEST_ASSERT_NOT_NULL(captured_task);
    TEST_ASSERT_NOT_NULL(captured_name);
    TEST_ASSERT_EQUAL_STRING("mqtt_publish", captured_name);

    TEST_ASSERT_EQUAL(
        MQTT_TASK_STACK_SIZE,
        captured_stack_size
    );

    TEST_ASSERT_EQUAL(
        MQTT_TASK_PRIORITY,
        captured_priority
    );
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_missing_sensor_queue);
    RUN_TEST(test_task_creation_failure);
    RUN_TEST(test_successful_task_creation);

    return UNITY_END();
}
