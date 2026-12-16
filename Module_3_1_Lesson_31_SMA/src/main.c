#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_idf_version.h"
#include "esp_log.h"

#define LDR_ADC_UNIT       ADC_UNIT_1
#define LDR_ADC_CHANNEL    ADC_CHANNEL_3
#define LED_PIN            GPIO_NUM_5

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 2, 0)
    #define LDR_ADC_ATTEN  ADC_ATTEN_DB_12
#else
    #define LDR_ADC_ATTEN  ADC_ATTEN_DB_11
#endif

#define SMA_WINDOW_SIZE    16
#define SAMPLE_PERIOD_MS   100

#define THRESHOLD_DARK     1200  
#define THRESHOLD_LIGHT    1700  

static const char *TAG = "LDR_SMA";

typedef struct {
    int buffer[SMA_WINDOW_SIZE];
    int index;
    int count;
    int32_t sum;
} sma_filter_t;

static int sma_update(sma_filter_t *filter, int new_sample) {
    if (filter->count < SMA_WINDOW_SIZE) {
        filter->count++;
    } else {
        filter->sum -= filter->buffer[filter->index];
    }

    filter->buffer[filter->index] = new_sample;
    filter->sum += new_sample;
    filter->index = (filter->index + 1) % SMA_WINDOW_SIZE;

    return (int)(filter->sum / filter->count);
}

static void init_led(void) {
    gpio_config_t led_conf = {
        .pin_bit_mask = (1ULL << LED_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&led_conf));
    gpio_set_level(LED_PIN, 0);
}

static adc_oneshot_unit_handle_t init_adc_oneshot(void) {
    adc_oneshot_unit_handle_t handle = NULL;

    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id = LDR_ADC_UNIT,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit_cfg, &handle));

    adc_oneshot_chan_cfg_t chan_cfg = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,  
        .atten = LDR_ADC_ATTEN,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(handle, LDR_ADC_CHANNEL, &chan_cfg));

    return handle;
}

void app_main(void) {
    init_led();
    adc_oneshot_unit_handle_t adc_handle = init_adc_oneshot();

    sma_filter_t sma = {0};
    bool led_on = false;

    ESP_LOGI(TAG, "Started: ADC1 oneshot + SMA(%d) + hysteresis [%d .. %d]",
             SMA_WINDOW_SIZE, THRESHOLD_DARK, THRESHOLD_LIGHT);

    while (1) {
        int raw_adc = 0;
        ESP_ERROR_CHECK(adc_oneshot_read(adc_handle, LDR_ADC_CHANNEL, &raw_adc));

        int filtered_adc = sma_update(&sma, raw_adc);

        if (!led_on && filtered_adc < THRESHOLD_DARK) {
            led_on = true;
            gpio_set_level(LED_PIN, 1);
            ESP_LOGI(TAG, "Dark detected -> LED ON (SMA=%d)", filtered_adc);
        } else if (led_on && filtered_adc > THRESHOLD_LIGHT) {
            led_on = false;
            gpio_set_level(LED_PIN, 0);
            ESP_LOGI(TAG, "Light detected -> LED OFF (SMA=%d)", filtered_adc);
        }

        ESP_LOGI(TAG, "Raw: %4d | SMA: %4d | LED: %s",
                 raw_adc, filtered_adc, led_on ? "ON" : "OFF");

        vTaskDelay(pdMS_TO_TICKS(SAMPLE_PERIOD_MS));
    }
}