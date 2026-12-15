#include <stdio.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "esp_log.h"

#define BUTTON_PIN       GPIO_NUM_4
#define DEBOUNCE_TIME_MS 50

static const char *TAG = "TASK3_STATE";
static SemaphoreHandle_t btn_sem = NULL;

static void IRAM_ATTR button_isr_handler(void *arg) {
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(btn_sem, &xHigherPriorityTaskWoken);
    if (xHigherPriorityTaskWoken) {
        portYIELD_FROM_ISR();
    }
}

void app_main(void) {
    btn_sem = xSemaphoreCreateBinary();

    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BUTTON_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE,
    };
    gpio_config(&io_conf);

    gpio_install_isr_service(0);
    gpio_isr_handler_add(BUTTON_PIN, button_isr_handler, NULL);

    ESP_LOGI(TAG, "Started: state-based debounce");

    uint32_t press_count = 0;

    while (1) {
        if (xSemaphoreTake(btn_sem, portMAX_DELAY) == pdTRUE) {
            // Ждём завершения дребезга контактов
            vTaskDelay(pdMS_TO_TICKS(DEBOUNCE_TIME_MS));

            // Сбрасываем повторный сигнал, если за эти 50 мс были отскоки
            xSemaphoreTake(btn_sem, 0);

            // Засчитываем событие только если кнопка всё ещё нажата (LOW)
            if (gpio_get_level(BUTTON_PIN) == 0) {
                press_count++;
                ESP_LOGI(TAG, "Valid press: %" PRIu32, press_count);
            }
        }
    }
}