#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "unity.h"
#include "esp_err.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "tasks/sensor_task.h"
#include "config/app_config.h"
#include "config/readiness.h"

static int queue_create_fail;
static int task_create_fail;
static esp_err_t pir_init_result;
static esp_err_t ldr_init_result;

static int queue_create_calls;
static int queue_delete_calls;
static int task_create_calls;
static int pir_init_calls;
static int ldr_init_calls;
static int readiness_calls;

static unsigned readiness_flags;
static bool readiness_active;

static int fake_queue_object;
static QueueHandle_t fake_queue = &fake_queue_object;

const char *esp_err_to_name(esp_err_t err)
{
    (void)err;
    return "TEST_ERROR";
}

QueueHandle_t xQueueCreate(UBaseType_t length, UBaseType_t item_size)
{
    queue_create_calls++;

    if (length != SENSOR_QUEUE_LENGTH ||
        item_size != sizeof(telemetry_queue_item_t)) {
        return NULL;
    }

    return queue_create_fail ? NULL : fake_queue;
}

void vQueueDelete(QueueHandle_t queue)
{
    if (queue == fake_queue) {
        queue_delete_calls++;
    }
}

BaseType_t xQueueSend(QueueHandle_t queue, const void *item, TickType_t wait)
{
    (void)queue;
    (void)item;
    (void)wait;
    return pdPASS;
}

BaseType_t xQueueReceive(QueueHandle_t queue, void *item, TickType_t wait)
{
    (void)queue;
    (void)item;
    (void)wait;
    return pdFAIL;
}

UBaseType_t uxQueueMessagesWaiting(QueueHandle_t queue)
{
    (void)queue;
    return 0;
}

BaseType_t xTaskCreate(
    TaskFunction_t task,
    const char *name,
    uint32_t stack_size,
    void *parameters,
    UBaseType_t priority,
    void *task_handle)
{
    (void)task_handle;
    task_create_calls++;

    if (task == NULL || name == NULL || parameters != NULL ||
        stack_size != SENSOR_TASK_STACK_SIZE ||
        priority != SENSOR_TASK_PRIORITY) {
        return pdFAIL;
    }

    return task_create_fail ? pdFAIL : pdPASS;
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

uint32_t esp_random(void)
{
    return 12345;
}

int64_t esp_timer_get_time(void)
{
    return 1000;
}

uint32_t esp_get_free_heap_size(void)
{
    return 100000;
}

void readiness_set(unsigned flags, bool active)
{
    readiness_calls++;
    readiness_flags = flags;
    readiness_active = active;
}

void sensor_manager_init_reading(sensor_reading_t *reading)
{
    memset(reading, 0, sizeof(*reading));
}

esp_err_t sensor_manager_init_pir(gpio_num_t pin)
{
    (void)pin;
    pir_init_calls++;
    return pir_init_result;
}

esp_err_t sensor_manager_init_ldr(gpio_num_t pin)
{
    (void)pin;
    ldr_init_calls++;
    return ldr_init_result;
}

esp_err_t sensor_manager_read_dht11(sensor_reading_t *reading, gpio_num_t pin)
{
    (void)reading;
    (void)pin;
    return ESP_OK;
}

esp_err_t sensor_manager_read_pir(sensor_reading_t *reading, gpio_num_t pin)
{
    (void)reading;
    (void)pin;
    return ESP_OK;
}

esp_err_t sensor_manager_read_ldr(sensor_reading_t *reading)
{
    (void)reading;
    return ESP_OK;
}

/* Test the actual production Sensor Task implementation. */
#include "../../src/tasks/sensor_task.c"

static void test_sensor_task_initialization_paths(void)
{
    pir_init_result = ESP_OK;
    ldr_init_result = ESP_OK;

    /* Queue is unavailable before initialization. */
    TEST_ASSERT_NULL(sensor_task_get_queue());

    /* Queue creation failure. */
    queue_create_fail = 1;
    TEST_ASSERT_EQUAL(ESP_ERR_NO_MEM, sensor_task_init());
    TEST_ASSERT_NULL(sensor_task_get_queue());
    TEST_ASSERT_EQUAL_INT(1, queue_create_calls);

    /* Task creation failure must delete the created queue. */
    queue_create_fail = 0;
    task_create_fail = 1;

    TEST_ASSERT_EQUAL(ESP_ERR_NO_MEM, sensor_task_init());
    TEST_ASSERT_NULL(sensor_task_get_queue());
    TEST_ASSERT_EQUAL_INT(1, queue_delete_calls);

    /* PIR initialization failure activates the sensor fault. */
    pir_init_result = ESP_FAIL;
    ldr_init_result = ESP_OK;

    TEST_ASSERT_EQUAL(ESP_ERR_NO_MEM, sensor_task_init());
    TEST_ASSERT_NULL(sensor_task_get_queue());
    TEST_ASSERT_EQUAL_UINT(FAULT_SENSOR, readiness_flags);
    TEST_ASSERT_TRUE(readiness_active);

    /* LDR initialization failure also activates the sensor fault. */
    pir_init_result = ESP_OK;
    ldr_init_result = ESP_FAIL;

    TEST_ASSERT_EQUAL(ESP_ERR_NO_MEM, sensor_task_init());
    TEST_ASSERT_NULL(sensor_task_get_queue());
    TEST_ASSERT_EQUAL_UINT(FAULT_SENSOR, readiness_flags);
    TEST_ASSERT_TRUE(readiness_active);

    /* Successful initialization with both sensors working. */
    task_create_fail = 0;
    pir_init_result = ESP_OK;
    ldr_init_result = ESP_OK;

    TEST_ASSERT_EQUAL(ESP_OK, sensor_task_init());
    TEST_ASSERT_EQUAL_PTR(fake_queue, sensor_task_get_queue());
    TEST_ASSERT_EQUAL_INT(4, readiness_calls);
    TEST_ASSERT_EQUAL_UINT(FAULT_SENSOR, readiness_flags);
    TEST_ASSERT_FALSE(readiness_active);

    /* Repeated initialization must not create another queue or task. */
    int queues_before = queue_create_calls;
    int tasks_before = task_create_calls;

    TEST_ASSERT_EQUAL(ESP_OK, sensor_task_init());
    TEST_ASSERT_EQUAL_INT(queues_before, queue_create_calls);
    TEST_ASSERT_EQUAL_INT(tasks_before, task_create_calls);

    TEST_ASSERT_EQUAL_INT(4, pir_init_calls);
    TEST_ASSERT_EQUAL_INT(4, ldr_init_calls);
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_sensor_task_initialization_paths);

    return UNITY_END();
}
