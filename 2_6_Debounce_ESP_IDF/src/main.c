#include <stdio.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"

#define BUTTON_PIN GPIO_NUM_4

static const char *TAG = "TASK1_RAW";
static volatile uint32_t interrupt_count = 0;

static void IRAM_ATTR button_isr_handler(void *arg) {
    interrupt_count++;
}

void app_main(void) {
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BUTTON_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE, // FALLING
    };
    gpio_config(&io_conf);

    gpio_install_isr_service(0);
    gpio_isr_handler_add(BUTTON_PIN, button_isr_handler, NULL);

    ESP_LOGI(TAG, "Started: basic GPIO interrupt (no debounce)");

    uint32_t last_printed = 0;
    while (1) {
        uint32_t current = interrupt_count;
        if (current != last_printed) {
            ESP_LOGI(TAG, "Interrupt count: %" PRIu32, current);
            last_printed = current;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}