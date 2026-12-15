#include <stdio.h>
#include <stdbool.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_log.h"

#define BUTTON_PIN       GPIO_NUM_4
#define POLL_INTERVAL_MS 10
#define DEBOUNCE_TIME_MS 50

static const char *TAG = "TASK4_POLLING";

typedef enum {
    STATE_RELEASED,
    STATE_DEBOUNCE_PRESS,
    STATE_PRESSED,
    STATE_DEBOUNCE_RELEASE
} button_state_t;

void app_main(void) {
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BUTTON_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);

    ESP_LOGI(TAG, "Started: polling (%d ms) + FSM", POLL_INTERVAL_MS);

    button_state_t state = STATE_RELEASED;
    int64_t state_enter_ms = 0;
    uint32_t press_count = 0;

    while (1) {
        bool is_pressed = (gpio_get_level(BUTTON_PIN) == 0);
        int64_t now_ms = esp_timer_get_time() / 1000;

        switch (state) {
            case STATE_RELEASED:
                if (is_pressed) {
                    state = STATE_DEBOUNCE_PRESS;
                    state_enter_ms = now_ms;
                }
                break;

            case STATE_DEBOUNCE_PRESS:
                if (!is_pressed) {
                    state = STATE_RELEASED;
                } else if (now_ms - state_enter_ms >= DEBOUNCE_TIME_MS) {
                    state = STATE_PRESSED;
                    press_count++;
                    ESP_LOGI(TAG, "Confirmed press: %" PRIu32, press_count);
                }
                break;

            case STATE_PRESSED:
                if (!is_pressed) {
                    state = STATE_DEBOUNCE_RELEASE;
                    state_enter_ms = now_ms;
                }
                break;

            case STATE_DEBOUNCE_RELEASE:
                if (is_pressed) {
                    state = STATE_PRESSED;
                } else if (now_ms - state_enter_ms >= DEBOUNCE_TIME_MS) {
                    state = STATE_RELEASED;
                }
                break;
        }

        vTaskDelay(pdMS_TO_TICKS(POLL_INTERVAL_MS));
    }
}