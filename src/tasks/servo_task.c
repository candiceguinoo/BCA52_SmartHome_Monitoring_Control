
#include "servo_task.h"

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "esp_log.h"

#include "config/app_config.h"
#include "actuators/servo.h"

static const char *TAG = "SERVO_TASK";

static QueueHandle_t servo_command_queue = NULL;

static void servo_control_task(void *pvParameters)
{
    (void)pvParameters;

    servo_command_t command;
    bool is_unlocked = false;
    TickType_t unlock_tick = 0;

    ESP_LOGI(TAG, "Servo control task started");

    while (1) {
        TickType_t wait_ticks = portMAX_DELAY;

        if (is_unlocked) {
            TickType_t elapsed =
                xTaskGetTickCount() - unlock_tick;

            TickType_t unlock_duration =
                pdMS_TO_TICKS(SERVO_AUTO_LOCK_MS);

            if (elapsed >= unlock_duration) {
                ESP_LOGI(TAG, "Automatic door relock triggered");

                if (servo_set_angle(0) == ESP_OK) {
                    ESP_LOGI(TAG, "Door automatically locked");
                } else {
                    ESP_LOGE(TAG, "Automatic door relock failed");
                }

                is_unlocked = false;
                continue;
            }

            wait_ticks = unlock_duration - elapsed;
        }

        if (xQueueReceive(
                servo_command_queue,
                &command,
                wait_ticks
            ) == pdPASS) {

            switch (command) {
                case SERVO_COMMAND_LOCK:
                    ESP_LOGI(TAG, "Processing LOCK command");

                    if (servo_set_angle(0) == ESP_OK) {
                        is_unlocked = false;
                        ESP_LOGI(TAG, "Door locked successfully");
                    } else {
                        ESP_LOGE(TAG, "Door lock command failed");
                    }
                    break;

                case SERVO_COMMAND_UNLOCK:
                    ESP_LOGI(TAG, "Processing UNLOCK command");

                    if (servo_set_angle(90) == ESP_OK) {
                        is_unlocked = true;
                        unlock_tick = xTaskGetTickCount();

                        ESP_LOGI(
                            TAG,
                            "Door unlocked. Auto-lock in %d ms",
                            SERVO_AUTO_LOCK_MS
                        );
                    } else {
                        ESP_LOGE(TAG, "Door unlock command failed");
                    }
                    break;

                default:
                    ESP_LOGW(TAG, "Invalid servo command");
                    break;
            }
        } else if (is_unlocked) {
            ESP_LOGI(TAG, "Automatic door relock timeout");

            if (servo_set_angle(0) == ESP_OK) {
                ESP_LOGI(TAG, "Door automatically locked");
            } else {
                ESP_LOGE(TAG, "Automatic door relock failed");
            }

            is_unlocked = false;
        }
    }
}

esp_err_t servo_task_init(void)
{
    if (servo_command_queue != NULL) {
        ESP_LOGW(TAG, "Servo task is already initialized");
        return ESP_OK;
    }

    esp_err_t result = servo_init();

    if (result != ESP_OK) {
        ESP_LOGE(TAG, "Servo initialization failed: %s",
                 esp_err_to_name(result));
        return result;
    }

    servo_command_queue = xQueueCreate(
        SERVO_QUEUE_LENGTH,
        sizeof(servo_command_t)
    );

    if (servo_command_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create servo command queue");
        return ESP_ERR_NO_MEM;
    }

    BaseType_t task_result = xTaskCreate(
        servo_control_task,
        "servo_control",
        SERVO_TASK_STACK_SIZE,
        NULL,
        SERVO_TASK_PRIORITY,
        NULL
    );

    if (task_result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create servo control task");

        vQueueDelete(servo_command_queue);
        servo_command_queue = NULL;

        return ESP_ERR_NO_MEM;
    }

    ESP_LOGI(TAG, "Servo task initialized successfully");

    return ESP_OK;
}

esp_err_t servo_task_send_command(servo_command_t command)
{
    if (servo_command_queue == NULL) {
        ESP_LOGE(TAG, "Cannot send command: servo task not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    if (command != SERVO_COMMAND_LOCK &&
        command != SERVO_COMMAND_UNLOCK) {
        return ESP_ERR_INVALID_ARG;
    }

    if (xQueueSend(servo_command_queue, &command, 0) != pdPASS) {
        ESP_LOGW(TAG, "Servo command queue is full");
        return ESP_ERR_TIMEOUT;
    }

    ESP_LOGI(TAG, "Servo command queued: %s",
             command == SERVO_COMMAND_LOCK ? "LOCK" : "UNLOCK");

    return ESP_OK;
}
