#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "unity.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "tasks/servo_task.h"
#include "actuators/servo.h"
#include "config/app_config.h"

typedef struct {
    unsigned int length;
    unsigned int item_size;
    unsigned int count;
    unsigned char data[5 * sizeof(servo_command_t)];
} fake_queue_t;

static fake_queue_t fake_queue;

static int fail_queue_creation;
static int fail_task_creation;
static esp_err_t fake_servo_init_result;
static int servo_init_calls;
static int queue_delete_calls;
static int task_create_calls;
static unsigned int created_queue_length;
static unsigned int created_item_size;

const char *esp_err_to_name(esp_err_t err)
{
    (void)err;
    return "TEST_ERROR";
}

esp_err_t servo_init(void)
{
    servo_init_calls++;
    return fake_servo_init_result;
}

esp_err_t servo_set_angle(int angle)
{
    (void)angle;
    return ESP_OK;
}

QueueHandle_t xQueueCreate(UBaseType_t length, UBaseType_t item_size)
{
    if (fail_queue_creation ||
        length > 5 ||
        length * item_size > sizeof(fake_queue.data)) {
        return NULL;
    }

    memset(&fake_queue, 0, sizeof(fake_queue));

    fake_queue.length = length;
    fake_queue.item_size = item_size;

    created_queue_length = length;
    created_item_size = item_size;

    return &fake_queue;
}

BaseType_t xQueueSend(
    QueueHandle_t handle,
    const void *item,
    TickType_t wait
)
{
    (void)wait;

    fake_queue_t *queue = handle;

    if (queue == NULL || item == NULL ||
        queue->count >= queue->length) {
        return pdFAIL;
    }

    memcpy(
        queue->data + (queue->count * queue->item_size),
        item,
        queue->item_size
    );

    queue->count++;
    return pdPASS;
}

BaseType_t xQueueReceive(
    QueueHandle_t handle,
    void *item,
    TickType_t wait
)
{
    (void)handle;
    (void)item;
    (void)wait;
    return pdFAIL;
}

void vQueueDelete(QueueHandle_t handle)
{
    if (handle == &fake_queue) {
        memset(&fake_queue, 0, sizeof(fake_queue));
        queue_delete_calls++;
    }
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

    if (task == NULL || name == NULL ||
        parameters != NULL ||
        stack_size != SERVO_TASK_STACK_SIZE ||
        priority != SERVO_TASK_PRIORITY) {
        return pdFAIL;
    }

    return fail_task_creation ? pdFAIL : pdPASS;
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

/* Include the actual production implementation. */
#include "../../src/tasks/servo_task.c"

static void test_servo_task_initialization_and_commands(void)
{
    fake_servo_init_result = ESP_OK;

    /* Commands must be rejected before initialization. */
    TEST_ASSERT_EQUAL(
        ESP_ERR_INVALID_STATE,
        servo_task_send_command(SERVO_COMMAND_LOCK)
    );

    /* Servo hardware initialization failure. */
    fake_servo_init_result = ESP_FAIL;

    TEST_ASSERT_EQUAL(ESP_FAIL, servo_task_init());
    TEST_ASSERT_EQUAL_INT(1, servo_init_calls);

    /* Queue creation failure. */
    fake_servo_init_result = ESP_OK;
    fail_queue_creation = 1;

    TEST_ASSERT_EQUAL(ESP_ERR_NO_MEM, servo_task_init());

    fail_queue_creation = 0;

    /* Task creation failure must delete its queue. */
    fail_task_creation = 1;

    TEST_ASSERT_EQUAL(ESP_ERR_NO_MEM, servo_task_init());
    TEST_ASSERT_EQUAL_INT(1, queue_delete_calls);

    fail_task_creation = 0;

    /* Successful initialization. */
    TEST_ASSERT_EQUAL(ESP_OK, servo_task_init());
    TEST_ASSERT_EQUAL_UINT(SERVO_QUEUE_LENGTH, created_queue_length);
    TEST_ASSERT_EQUAL_UINT(
        sizeof(servo_command_t),
        created_item_size
    );

    /* Repeated initialization must not initialize hardware again. */
    int previous_init_calls = servo_init_calls;
    int previous_task_calls = task_create_calls;

    TEST_ASSERT_EQUAL(ESP_OK, servo_task_init());
    TEST_ASSERT_EQUAL_INT(previous_init_calls, servo_init_calls);
    TEST_ASSERT_EQUAL_INT(previous_task_calls, task_create_calls);

    /* Invalid command after initialization. */
    TEST_ASSERT_EQUAL(
        ESP_ERR_INVALID_ARG,
        servo_task_send_command((servo_command_t)99)
    );

    /* Valid LOCK and UNLOCK commands. */
    TEST_ASSERT_EQUAL(
        ESP_OK,
        servo_task_send_command(SERVO_COMMAND_LOCK)
    );

    TEST_ASSERT_EQUAL(
        ESP_OK,
        servo_task_send_command(SERVO_COMMAND_UNLOCK)
    );

    /* Fill the remaining queue slots. */
    TEST_ASSERT_EQUAL(
        ESP_OK,
        servo_task_send_command(SERVO_COMMAND_LOCK)
    );

    TEST_ASSERT_EQUAL(
        ESP_OK,
        servo_task_send_command(SERVO_COMMAND_UNLOCK)
    );

    TEST_ASSERT_EQUAL(
        ESP_OK,
        servo_task_send_command(SERVO_COMMAND_LOCK)
    );

    /* Sixth command must fail because the queue is full. */
    TEST_ASSERT_EQUAL(
        ESP_ERR_TIMEOUT,
        servo_task_send_command(SERVO_COMMAND_UNLOCK)
    );
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_servo_task_initialization_and_commands);

    return UNITY_END();
}
