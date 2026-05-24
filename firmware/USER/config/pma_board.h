/**
 * @file    pma_board.h
 * @brief   PMA-Sensor unified board-level hardware configuration.
 *
 * All pin definitions, electrode config, DPV parameters, DAC parameters,
 * and calibration defaults are centralized here. Every module should
 * include this header rather than hard-coding values locally.
 */

#ifndef PMA_BOARD_H__
#define PMA_BOARD_H__

#include <stdint.h>
#include "nrf_saadc.h"

/*===========================================================================
 * 1. MCU pin definitions
 *===========================================================================*/

#define TMUX_A0_PIN         6   /* P0.06 — TMUX1209 address bit A0 */
#define TMUX_EN_PIN         7   /* P0.07 — TMUX1209 enable */
#define TMUX_A1_PIN         8   /* P0.08 — TMUX1209 address bit A1 */

#define DAC_SCL_PIN         25  /* P0.25 — MCP4725 I2C SCL */
#define DAC_SDA_PIN         26  /* P0.26 — MCP4725 I2C SDA */

#define WE_ADC_PIN          5   /* P0.05 — working electrode ADC input (AIN3) */

#define UART_RXD_PIN        9   /* P0.09 — UART RX */
#define UART_TXD_PIN        10  /* P0.10 — UART TX */

/*===========================================================================
 * 2. SAADC channel
 *===========================================================================*/

#define WE_ADC_INPUT        NRF_SAADC_INPUT_AIN3  /* P0.05 maps to nRF52832 AIN3 */

/*
 * With 0.6 V internal reference and gain = 1/6:
 *   Full-scale input range = 0.6 V / (1/6) = 3.6 V
 *   12-bit resolution → LSB = 3.6 V / 4096 ≈ 0.879 mV
 */
#define PMA_SAADC_FULL_SCALE_UV       (3600000)
#define PMA_SAADC_MAX_CODE            (4096)

/*===========================================================================
 * 3. Electrode enum and configuration
 *===========================================================================*/

/** @brief Electrode enum, ordered by scan sequence. */
typedef enum {
    PMA_ELECTRODE_PIR651 = 0,
    PMA_ELECTRODE_PIR17458,
    PMA_ELECTRODE_PIR20485,
    PMA_ELECTRODE_COUNT
} pma_electrode_t;

/** @brief Per-electrode hardware configuration. */
typedef struct {
    pma_electrode_t electrode;  /* Electrode enum value */
    const char     *name;       /* Name string for BLE output */
    uint8_t         mux_a1;     /* TMUX1209 A1 bit */
    uint8_t         mux_a0;     /* TMUX1209 A0 bit */
    uint32_t        rf_ohm;     /* TIA feedback resistor in ohms */
} pma_electrode_config_t;

/*
 * Fixed scan order: piR651 → piR17458 → piR20485
 *
 * TMUX1209 truth table mapping:
 *   EN=1, A1=0, A0=0 → piR651  (W1_OUT, Rf=15 kΩ)
 *   EN=1, A1=0, A0=1 → piR17458 (W2_OUT, Rf=150 kΩ)
 *   EN=1, A1=1, A0=0 → piR20485 (W3_OUT, Rf=1.5 MΩ)
 *   EN=1, A1=1, A0=1 → reserved (unused)
 *   EN=0             → all channels off
 */

/* TMUX1209 control word (EN=1, A1, A0) per electrode */
#define TMUX_CH_PIR651      0x04  /* 0b100 */
#define TMUX_CH_PIR17458    0x05  /* 0b101 */
#define TMUX_CH_PIR20485    0x06  /* 0b110 */
#define TMUX_CH_OFF         0x00  /* 0b000 — all channels off */

/*===========================================================================
 * 4. DPV fixed detection parameters
 *===========================================================================*/

#define PMA_DPV_START_MV               (-200)
#define PMA_DPV_END_MV                 (600)
#define PMA_DPV_STEP_MV                (4)
#define PMA_DPV_PULSE_AMP_MV           (50)

#define PMA_DPV_PULSE_PERIOD_MS        (500)
#define PMA_DPV_PULSE_WIDTH_MS         (200)
#define PMA_DPV_QUIET_TIME_MS          (20000)

#define PMA_DPV_SAMPLE_WINDOW_MS       (20)
#define PMA_DPV_SAMPLE_RATE_HZ         (1000)
#define PMA_DPV_SAMPLES_PER_WINDOW     (20)

/* Scan points: (600 - (-200)) / 4 + 1 = 201 */
#define PMA_DPV_POINT_COUNT            (201)

/*===========================================================================
 * 5. DAC parameters
 *===========================================================================*/

/*
 * DAC transfer function: V_DAC = E_target + 1.5 V
 *
 * Example:
 *   E_target = -0.2 V → V_DAC = 1.3 V
 *   E_target =  0.0 V → V_DAC = 1.5 V
 *   E_target =  0.6 V → V_DAC = 2.1 V
 *   E_target =  0.65V → V_DAC = 2.15 V (max pulse potential)
 */

#define PMA_VIRTUAL_GROUND_MV          (1500)   /* 1.5 V virtual ground / reference */
#define PMA_DAC_VDD_MV                 (3300)   /* DAC supply voltage (3.3 V) */
#define PMA_DAC_MAX_CODE               (4095)   /* 12-bit DAC max code */

/* DAC_Code = V_DAC(mV) / 3300 * 4095 */
#define PMA_DAC_CODE_FROM_V_MV(v_mv)   ((uint16_t)((uint32_t)(v_mv) * PMA_DAC_MAX_CODE / PMA_DAC_VDD_MV))

/*===========================================================================
 * 6. Calibration defaults
 *===========================================================================*/

/** @brief Calibration parameter struct — all values are runtime-configurable. */
typedef struct {
    int32_t  vref_actual_uv;       /* Measured 1.5V_REF in uV, default 1500000 */
    int32_t  adc_offset_uv;        /* ADC zero offset in uV, default 0 */
    float    dac_gain;             /* DAC gain factor, default 1.0 */
    int32_t  dac_offset_mv;        /* DAC offset in mV, default 0 */
    uint32_t rf_w1_actual_ohm;     /* W1 measured feedback R in ohm, default 15000 */
    uint32_t rf_w2_actual_ohm;     /* W2 measured feedback R in ohm, default 150000 */
    uint32_t rf_w3_actual_ohm;     /* W3 measured feedback R in ohm, default 1500000 */
    int8_t   current_sign;         /* Current polarity: +1 or -1, default +1 */
} pma_calibration_t;

/* Calibration default values */
#define PMA_CALIB_VREF_UV             (1500000)
#define PMA_CALIB_ADC_OFFSET_UV       (0)
#define PMA_CALIB_DAC_GAIN            (1.0f)
#define PMA_CALIB_DAC_OFFSET_MV       (0)
#define PMA_CALIB_RF_W1_OHM           (15000UL)
#define PMA_CALIB_RF_W2_OHM           (150000UL)
#define PMA_CALIB_RF_W3_OHM           (1500000UL)
#define PMA_CALIB_CURRENT_SIGN        (1)

/*===========================================================================
 * 7. Utility macros
 *===========================================================================*/

/** @brief Convert target electrode potential (mV) to DAC output voltage (mV).
 *         V_DAC = E_target + 1.5 V */
#define PMA_E_TARGET_TO_DAC_MV(e_mv)  ((e_mv) + PMA_VIRTUAL_GROUND_MV)

#endif /* PMA_BOARD_H__ */
