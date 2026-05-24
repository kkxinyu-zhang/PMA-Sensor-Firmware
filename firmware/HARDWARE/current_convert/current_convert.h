/**
 * @file    current_convert.h
 * @brief   PMA-Sensor TIA current conversion
 *
 * Converts SAADC voltage readings to current using:
 *   I = current_sign × (V_ADC - V_REF) / Rf
 *
 * Supports nA and uA output. V_REF and current_sign come from the
 * calibration module; Rf is determined by the active electrode.
 */

#ifndef CURRENT_CONVERT_H__
#define CURRENT_CONVERT_H__

#include <stdint.h>

/**
 * @brief Convert ADC voltage (uV) to current in nA
 * @param v_adc_uv   ADC reading in microvolts
 * @param rf_ohm     TIA feedback resistance in ohms
 * @return Current in nanoamperes (signed)
 */
int32_t pma_uv_to_na(int32_t v_adc_uv, uint32_t rf_ohm);

/**
 * @brief Convert ADC voltage (uV) to current in uA
 * @param v_adc_uv   ADC reading in microvolts
 * @param rf_ohm     TIA feedback resistance in ohms
 * @return Current in microamperes (floating point, signed)
 */
float pma_uv_to_ua(int32_t v_adc_uv, uint32_t rf_ohm);

#endif /* CURRENT_CONVERT_H__ */
