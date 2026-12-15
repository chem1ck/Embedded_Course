#include <stdio.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_log.h"

#define BUTTON_PIN       GPIO_NUM_4
#define DEBOUNCE_TIME_MS 50

static const char *TAG = "TASK2_TIME";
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

    ESP_LOGI(TAG, "Started: time-based debounce (%d ms)", DEBOUNCE_TIME_MS);

    uint32_t press_count = 0;
    int64_t last_valid_ms = -DEBOUNCE_TIME_MS;

    while (1) {
        if (xSemaphoreTake(btn_sem, portMAX_DELAY) == pdTRUE) {
            int64_t now_ms = esp_timer_get_time() / 1000;
            if (now_ms - last_valid_ms >= DEBOUNCE_TIME_MS) {
                last_valid_ms = now_ms;
                press_count++;
                ESP_LOGI(TAG, "Press count: %" PRIu32, press_count);
            }
        }
    }
}