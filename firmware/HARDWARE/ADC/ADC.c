/**
 * @file    ADC.c
 * @brief   nRF52832 SAADC driver implementation.
 */

#include "ADC.h"
#include "uart.h"
#include "nrf_delay.h"

struct ADC_STRUCT
{
    ADC_SAMPLE_TYPE  adc_sample_type;
    ADC_MODE_TYPE    adc_mode_type;
    ADC_DATA_STATUS  adc_data_status;
    nrf_saadc_value_t m_buffer_pool[SAMPLES_IN_BUFFER];
    uint8_t          pin_type;
} adc_struct;

void ADC_Handle_Single(nrf_drv_saadc_done_evt_t const *p_event)
{
    (void)p_event;
    /* Single-sample mode: handler intentionally minimal -- data read in blocking call */
}

void ADC_Handle_Buffer(nrf_drv_saadc_evt_t const *p_event)
{
    ret_code_t err_code;

    if (p_event->type == NRF_DRV_SAADC_EVT_DONE)
    {
        err_code = nrf_drv_saadc_buffer_convert(p_event->data.done.p_buffer,
                                                SAMPLES_IN_BUFFER);
        APP_ERROR_CHECK(err_code);
        adc_struct.adc_data_status = ADC_DATA_DONE;
    }
}

void ADC_Init(ADC_SAMPLE_TYPE adc_sample_type, ADC_MODE_TYPE adc_mode_type,
              nrf_saadc_input_t pin_adc)
{
    ret_code_t err_code;
    nrf_saadc_channel_config_t adc_cfg;

    adc_struct.adc_sample_type = adc_sample_type;
    adc_struct.adc_mode_type   = adc_mode_type;
    adc_struct.adc_data_status = ADC_DATA_DEFAULT;
    adc_struct.pin_type        = (uint8_t)pin_adc;

    adc_cfg.resistor_p = NRF_SAADC_RESISTOR_DISABLED;
    adc_cfg.resistor_n = NRF_SAADC_RESISTOR_DISABLED;
    adc_cfg.gain       = NRF_SAADC_GAIN1_6;
    adc_cfg.reference  = NRF_SAADC_REFERENCE_INTERNAL;
    adc_cfg.acq_time   = NRF_SAADC_ACQTIME_40US;
    adc_cfg.burst      = NRF_SAADC_BURST_DISABLED;

    if (adc_mode_type == ADC_MODE_SINGLE)
    {
        adc_cfg.mode   = NRF_SAADC_MODE_SINGLE_ENDED;
        adc_cfg.pin_p  = pin_adc;
        adc_cfg.pin_n  = NRF_SAADC_INPUT_DISABLED;
    }
    else if (adc_mode_type == ADC_MODE_DIFFERENTIAL)
    {
        adc_cfg.mode   = NRF_SAADC_MODE_DIFFERENTIAL;
        adc_cfg.pin_p  = W2_ADC;
        adc_cfg.pin_n  = pin_adc;
    }
    else
    {
        APP_ERROR_CHECK(NRF_ERROR_INVALID_PARAM);
    }

    if (adc_sample_type == ADC_SAMPLE_SINGLE)
    {
        err_code = nrf_drv_saadc_init(NULL, ADC_Handle_Single);
        APP_ERROR_CHECK(err_code);
        err_code = nrf_drv_saadc_channel_init(0, &adc_cfg);
        APP_ERROR_CHECK(err_code);
    }
    else if (adc_sample_type == ADC_SAMPLE_BUFFER)
    {
        err_code = nrf_drv_saadc_init(NULL, ADC_Handle_Buffer);
        APP_ERROR_CHECK(err_code);
        err_code = nrf_drv_saadc_channel_init(0, &adc_cfg);
        APP_ERROR_CHECK(err_code);
        err_code = nrf_drv_saadc_buffer_convert(adc_struct.m_buffer_pool, SAMPLES_IN_BUFFER);
        APP_ERROR_CHECK(err_code);
    }
    else
    {
        APP_ERROR_CHECK(NRF_ERROR_INVALID_PARAM);
    }
}

void ADC_GetValue_Single(int16_t *adc_val)
{
    nrf_drv_saadc_sample_convert(0, adc_val);
}

void ADC_GetValue_Buffer(int16_t *adc_val)
{
    ret_code_t err_code;
    uint32_t i = 0;

    adc_struct.adc_data_status = ADC_DATA_SAMPLING;
    err_code = nrf_drv_saadc_sample();
    APP_ERROR_CHECK(err_code);

    while (adc_struct.adc_data_status != ADC_DATA_DONE)
    {
        i++;
        if (i > 3200)
        {
            break;
        }
    }

    *adc_val = adc_struct.m_buffer_pool[0];
}

int16_t ADC_GetValue_U16(void)
{
    int16_t data_u16 = 0;

    if (adc_struct.adc_sample_type == ADC_SAMPLE_SINGLE)
    {
        ADC_GetValue_Single(&data_u16);
    }
    else if (adc_struct.adc_sample_type == ADC_SAMPLE_BUFFER)
    {
        ADC_GetValue_Buffer(&data_u16);
    }
    return data_u16;
}

double ADC_GetValue_V(void)
{
    int16_t data_u16 = ADC_GetValue_U16();
    int32_t divisor = (adc_struct.adc_mode_type == ADC_MODE_DIFFERENTIAL) ? 256 : 1024;
    return (double)data_u16 * 3.6 / divisor;
}

void ADC_Enable(void)
{
    ADC_Init(adc_struct.adc_sample_type, adc_struct.adc_mode_type,
             (nrf_saadc_input_t)adc_struct.pin_type);
}

void ADC_Uinit(void)
{
    nrfx_saadc_uninit();
}

/*===========================================================================
 * PMA SAADC convenience functions -- WE_ADC on AIN3
 *===========================================================================*/

int16_t pma_saadc_sample_raw(void)
{
    int16_t raw = 0;
    ADC_GetValue_Single(&raw);
    return raw;
}

int32_t pma_saadc_raw_to_uv(int16_t raw)
{
    /* Signed: preserves negative raw values (noise near 0V or differential mode) */
    return (int32_t)((int64_t)raw * PMA_SAADC_FULL_SCALE_UV / PMA_SAADC_MAX_CODE);
}

int32_t pma_saadc_sample_window_avg_uv(uint16_t sample_count)
{
    int64_t sum = 0;
    int16_t raw = 0;

    if (sample_count == 0)
    {
        return 0;
    }

    for (uint16_t i = 0; i < sample_count; i++)
    {
        ADC_GetValue_Single(&raw);
        sum += raw;
    }

    int16_t avg_raw = (int16_t)(sum / sample_count);
    return pma_saadc_raw_to_uv(avg_raw);
}
