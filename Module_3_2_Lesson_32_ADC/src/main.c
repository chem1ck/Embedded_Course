#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_cali.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"

static const uint32_t READ_INTERVAL_MS = 100;
static const adc_channel_t POT_ADC_CHANNEL = ADC_CHANNEL_4;
static const adc_unit_t ADC_UNIT = ADC_UNIT_1;
static const adc_atten_t ADC_ATTEN = ADC_ATTEN_DB_12;
static const adc_bitwidth_t ADC_BITWIDTH = ADC_BITWIDTH_12;
static const float ADC_MAX_RAW = 4095.0f;
static const float ADC_VREF_MV = 3300.0f;

void app_main(void)
{
    adc_oneshot_unit_handle_t adc_block_handle = NULL;
    adc_cali_handle_t adc_cali_handle = NULL;

    adc_oneshot_unit_init_cfg_t settings = {
        .unit_id = ADC_UNIT};

    adc_oneshot_chan_cfg_t config_channel = {
        .atten = ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH};

    adc_cali_curve_fitting_config_t cali_cfg = {
        .unit_id = ADC_UNIT,
        .chan = POT_ADC_CHANNEL,
        .atten = ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH};

    ESP_ERROR_CHECK(adc_oneshot_new_unit(&settings, &adc_block_handle));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_block_handle, POT_ADC_CHANNEL, &config_channel));
    ESP_ERROR_CHECK(adc_cali_create_scheme_curve_fitting(&cali_cfg, &adc_cali_handle));

    printf("ADC CONFIG: 12-bit, Atten: 12 dB, Vref: %.0f mV, Max RAW: %.0f\n", ADC_VREF_MV, ADC_MAX_RAW);
    printf("RAW    U_manual(mV)   U_cali(mV)    Error(%%)\n-------------------------------------------\n");

    while (1)
    {
        int raw = 0;
        int u_cali_mv = 0;

        ESP_ERROR_CHECK(adc_oneshot_read(adc_block_handle, POT_ADC_CHANNEL, &raw));
        ESP_ERROR_CHECK(adc_cali_raw_to_voltage(adc_cali_handle, raw, &u_cali_mv));

        float u_manual = raw * ADC_VREF_MV / ADC_MAX_RAW;
        float error_pct = 0.0f;

        if (u_cali_mv > 0)
        {

            error_pct = fabsf(u_manual - u_cali_mv) / (float)u_cali_mv * 100.0f;
        }

        printf("%4d     %10.1f      %4d     %9.2f\n", raw, u_manual, u_cali_mv, error_pct);

        vTaskDelay(pdMS_TO_TICKS(READ_INTERVAL_MS));
    }
}