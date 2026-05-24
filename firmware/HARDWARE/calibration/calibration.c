/**
 * @file    calibration.c
 * @brief   PMA-Sensor calibration parameter management implementation
 */

#include "calibration.h"
#include <stdio.h>

static pma_calibration_t g_calib;

void pma_calibration_init(void)
{
    g_calib.vref_actual_uv   = PMA_CALIB_VREF_UV;
    g_calib.adc_offset_uv    = PMA_CALIB_ADC_OFFSET_UV;
    g_calib.dac_gain         = PMA_CALIB_DAC_GAIN;
    g_calib.dac_offset_mv    = PMA_CALIB_DAC_OFFSET_MV;
    g_calib.rf_w1_actual_ohm = PMA_CALIB_RF_W1_OHM;
    g_calib.rf_w2_actual_ohm = PMA_CALIB_RF_W2_OHM;
    g_calib.rf_w3_actual_ohm = PMA_CALIB_RF_W3_OHM;
    g_calib.current_sign     = PMA_CALIB_CURRENT_SIGN;
}

pma_calibration_t *pma_calibration_get(void)
{
    return &g_calib;
}

void pma_calibration_set(const pma_calibration_t *calib)
{
    if (calib != NULL)
    {
        g_calib = *calib;
    }
}

uint32_t pma_calibration_get_rf(pma_electrode_t electrode)
{
    switch (electrode)
    {
    case PMA_ELECTRODE_PIR651:
        return g_calib.rf_w1_actual_ohm;
    case PMA_ELECTRODE_PIR17458:
        return g_calib.rf_w2_actual_ohm;
    case PMA_ELECTRODE_PIR20485:
        return g_calib.rf_w3_actual_ohm;
    default:
        return 0;
    }
}

void pma_calibration_log(void)
{
    printf("--- PMA Calibration ---\r\n");
    printf("VREF_UV:    %ld\r\n", (long)g_calib.vref_actual_uv);
    printf("ADC_OFF_UV: %ld\r\n", (long)g_calib.adc_offset_uv);
    printf("DAC_GAIN:   %d.%03d\r\n",
           (int)g_calib.dac_gain,
           (int)((g_calib.dac_gain - (int)g_calib.dac_gain) * 1000));
    printf("DAC_OFF_MV: %ld\r\n", (long)g_calib.dac_offset_mv);
    printf("RF_W1_OHM:  %lu\r\n", (unsigned long)g_calib.rf_w1_actual_ohm);
    printf("RF_W2_OHM:  %lu\r\n", (unsigned long)g_calib.rf_w2_actual_ohm);
    printf("RF_W3_OHM:  %lu\r\n", (unsigned long)g_calib.rf_w3_actual_ohm);
    printf("CURR_SIGN:  %d\r\n", (int)g_calib.current_sign);
    printf("------------------------\r\n");
}
