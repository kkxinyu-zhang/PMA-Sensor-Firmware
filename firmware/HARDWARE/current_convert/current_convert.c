/**
 * @file    current_convert.c
 * @brief   PMA-Sensor TIA current conversion implementation
 *
 * Formula: I_uA = current_sign × (V_ADC_uV - V_REF_uV) / Rf_ohm
 *
 * Unit analysis:
 *   uV / ohm = 1e-6 V / ohm = 1e-6 A = 1 uA
 *   So the result is directly in uA.
 *   nA = uA × 1000
 */

#include "current_convert.h"
#include "calibration.h"

int32_t pma_uv_to_na(int32_t v_adc_uv, uint32_t rf_ohm)
{
    if (rf_ohm == 0)
    {
        return 0;
    }

    pma_calibration_t *calib = pma_calibration_get();

    int32_t v_ref_uv  = calib->vref_actual_uv;
    int32_t delta_uv  = v_adc_uv - v_ref_uv - calib->adc_offset_uv;

    /*
     * I_nA = current_sign × delta_uV × 1000 / Rf
     * Using int64 to avoid overflow with large Rf values (1.5 MΩ)
     */
    int64_t num = (int64_t)calib->current_sign * (int64_t)delta_uv * 1000LL;
    int32_t current_na = (int32_t)(num / (int64_t)rf_ohm);

    return current_na;
}

float pma_uv_to_ua(int32_t v_adc_uv, uint32_t rf_ohm)
{
    int32_t current_na = pma_uv_to_na(v_adc_uv, rf_ohm);
    return (float)current_na / 1000.0f;
}
