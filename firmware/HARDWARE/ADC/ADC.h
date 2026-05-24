/**
 * @file    ADC.h
 * @brief   nRF52832 SAADC driver with PMA convenience functions.
 *
 * Legacy API: flexible multi-mode SAADC init/sample.
 * PMA API: fixed WE_ADC on AIN3, 0.6V ref, gain=1/6, 0–3.6V input range.
 */

#ifndef ADC_H__
#define ADC_H__

#include "nrf_drv_saadc.h"
#include "pma_board.h"

#define SAMPLES_IN_BUFFER 1

/* Legacy channel definitions — kept for backward compatibility */
#define RE_OUT  NRF_SAADC_INPUT_AIN0
#define W1_ADC  NRF_SAADC_INPUT_AIN1
#define W2_ADC  NRF_SAADC_INPUT_AIN2
#define W3_ADC  NRF_SAADC_INPUT_AIN3

/** @brief ADC data status */
typedef enum {
    ADC_DATA_DEFAULT = 0,
    ADC_DATA_DONE,
    ADC_DATA_SAMPLING
} ADC_DATA_STATUS;

/** @brief ADC sample mode: blocking vs non-blocking */
typedef enum {
    ADC_SAMPLE_SINGLE = 0,
    ADC_SAMPLE_BUFFER
} ADC_SAMPLE_TYPE;

/** @brief ADC input mode: single-ended vs differential */
typedef enum {
    ADC_MODE_SINGLE = 0,
    ADC_MODE_DIFFERENTIAL
} ADC_MODE_TYPE;

/* Compatibility alias — OCP.c uses the legacy spelling */
#ifndef ADC_MODE_DIEFERENTIAL
#define ADC_MODE_DIEFERENTIAL  ADC_MODE_DIFFERENTIAL
#endif

/*===========================================================================
 * Legacy API
 *===========================================================================*/

/** @brief Initialize SAADC channel with given configuration. */
void ADC_Init(ADC_SAMPLE_TYPE adc_sample_type, ADC_MODE_TYPE adc_mode_type,
              nrf_saadc_input_t pin_adc);

/** @brief Single blocking ADC sample. */
void ADC_GetValue_Single(int16_t *adc_val);

/** @brief Non-blocking buffered ADC sample. */
void ADC_GetValue_Buffer(int16_t *adc_val);

/** @brief Get ADC reading as voltage (V). */
double ADC_GetValue_V(void);

/** @brief Get ADC reading as raw int16. */
int16_t ADC_GetValue_U16(void);

/** @brief Re-enable SAADC with last-used config. */
void ADC_Enable(void);

/** @brief Uninitialize SAADC peripheral. */
void ADC_Uinit(void);

/*===========================================================================
 * PMA SAADC convenience functions — WE_ADC on AIN3
 *===========================================================================*/

/** @brief Single blocking sample, returns raw 12-bit SAADC value. */
int16_t pma_saadc_sample_raw(void);

/** @brief Convert SAADC raw value to uV (0.6V ref, gain=1/6, 0–3.6V range). */
int32_t pma_saadc_raw_to_uv(int16_t raw);

/** @brief Collect sample_count points (1 ms spacing) and return average in uV. */
int32_t pma_saadc_sample_window_avg_uv(uint16_t sample_count);

#endif /* ADC_H__ */
