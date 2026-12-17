#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_err.h"
#include "servo_task.h"
#include "actuators/servo.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

typedef struct {
    unsigned int length;
    unsigned int item_size;
    unsigned int count;
    unsigned char *data;
} fake_queue_t;

static int checks = 0;
static esp_err_t fake_servo_init_result = ESP_OK;
static int fail_queue_creation = 0;
static int fail_task_creation = 0;
static int servo_init_calls = 0;
static int queue_delete_calls = 0;
static unsigned int created_queue_length = 0;
static unsigned int created_item_size = 0;

#define CHECK(condition) do { \
    checks++; \
    if (!(condition)) { \
        fprintf(stderr, "FAIL: %s (line %d)\n", #condition, __LINE__); \
        return 1; \
    } \
} while (0)

/* Simulated servo driver. */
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

/* Simulated FreeRTOS queue. */
QueueHandle_t xQueueCreate(UBaseType_t length, UBaseType_t item_size)
{
    if (fail_queue_creation) {
        return NULL;
    }

    fake_queue_t *queue = calloc(1, sizeof(fake_queue_t));

    if (queue == NULL) {
        return NULL;
    }

    queue->data = calloc(length, item_size);

    if (queue->data == NULL) {
        free(queue);
        return NULL;
    }

    queue->length = length;
    queue->item_size = item_size;

    created_queue_length = length;
    created_item_size = item_size;

    return queue;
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
    fake_queue_t *queue = handle;

    if (queue != NULL) {
        free(queue->data);
        free(queue);
        queue_delete_calls++;
    }
}

/* Simulated FreeRTOS task functions. */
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

int main(void)
{
    /* Command before initialization. */
    CHECK(
        servo_task_send_command(SERVO_COMMAND_LOCK)
        == ESP_ERR_INVALID_STATE
    );

    /* Servo hardware initialization failure. */
    fake_servo_init_result = ESP_FAIL;

    CHECK(servo_task_init() == ESP_FAIL);
    CHECK(servo_init_calls == 1);

    /* Queue creation failure. */
    fake_servo_init_result = ESP_OK;
    fail_queue_creation = 1;

    CHECK(servo_task_init() == ESP_ERR_NO_MEM);

    fail_queue_creation = 0;

    /* Task creation failure must clean up its queue. */
    fail_task_creation = 1;

    CHECK(servo_task_init() == ESP_ERR_NO_MEM);
    CHECK(queue_delete_calls == 1);

    fail_task_creation = 0;

    /* Successful initialization. */
    CHECK(servo_task_init() == ESP_OK);
    CHECK(created_queue_length == 5);
    CHECK(created_item_size == sizeof(servo_command_t));

    /* Repeated initialization must not create another queue. */
    int previous_init_calls = servo_init_calls;

    CHECK(servo_task_init() == ESP_OK);
    CHECK(servo_init_calls == previous_init_calls);

    /* Invalid command after initialization. */
    CHECK(servo_task_send_command((servo_command_t)99)
          == ESP_ERR_INVALID_ARG);

    /* Valid LOCK and UNLOCK commands. */
    CHECK(servo_task_send_command(SERVO_COMMAND_LOCK) == ESP_OK);
    CHECK(servo_task_send_command(SERVO_COMMAND_UNLOCK) == ESP_OK);

    /* Fill the remaining queue slots. */
    CHECK(servo_task_send_command(SERVO_COMMAND_LOCK) == ESP_OK);
    CHECK(servo_task_send_command(SERVO_COMMAND_UNLOCK) == ESP_OK);
    CHECK(servo_task_send_command(SERVO_COMMAND_LOCK) == ESP_OK);

    /* Sixth command must fail because the queue has five slots. */
    CHECK(servo_task_send_command(SERVO_COMMAND_UNLOCK)
          == ESP_ERR_TIMEOUT);

    printf("Servo Task tests passed: %d checks\n", checks);
    return 0;
}
