/**
 * @file    DAC.h
 * @brief   MCP4725 12-bit DAC driver via I2C/TWI.
 *
 * Transfer function: V_DAC = E_target + 1.5 V
 * DAC_Code = V_DAC(mV) / 3300 * 4095
 */

#ifndef DAC_H__
#define DAC_H__

#include "nrf_drv_twi.h"
#include <stdint.h>
#include <stdbool.h>
#include "pma_board.h"

/* Legacy pin aliases — new code should use DAC_SCL_PIN / DAC_SDA_PIN from pma_board.h */
#define TWI_SCL_M            DAC_SCL_PIN   /* P0.25 */
#define TWI_SDA_M            DAC_SDA_PIN   /* P0.26 */
#define DAC_ADDRESS          (0xc0 >> 1)   /* MCP4725 7-bit I2C address */
#define DAC_DATA_LEN         2             /* MCP4725 fast-mode write data length (2 bytes) */
#define DAC_OFF              0x0180        /* MCP4725 power-down command */

/*===========================================================================
 * Legacy API — kept for backward compatibility with CV, SWV, NPV, etc.
 *===========================================================================*/

/** @brief TWI transfer-complete callback (internal use). */
void DAC_twi_handler(nrf_drv_twi_evt_t const *p_event, void *p_context);

/** @brief Initialize TWI0 for MCP4725 communication (100 kHz). */
void DAC_init(void);

/** @brief Enable TWI peripheral. */
void DAC_twi_enable(void);

/** @brief Send power-down command to DAC; TWI peripheral stays enabled. */
void DAC_twi_disable(void);

/** @brief Write a 12-bit DAC code via TWI. Blocks until transfer completes. */
bool DAC_twi_output(uint16_t value);

/** @brief Convert DAC output voltage (V) to 12-bit code (legacy). */
uint16_t DAC_Volt_to_HEX(double volt);

/** @brief Convert 12-bit code to DAC output voltage (V) (legacy). */
double DAC_HEX_to_Volt(uint16_t HEX);

/*===========================================================================
 * PMA DPV API
 *===========================================================================*/

/**
 * @brief Convert target electrode potential to MCP4725 DAC code.
 *        V_DAC = E_target + 1.5 V, then scaled to 0–4095 range.
 * @param e_target_mv  Target electrode potential in mV (e.g. -200 for -0.2 V).
 * @return 12-bit DAC code, clamped to [0, 4095].
 */
uint16_t pma_potential_mv_to_dac_code(int32_t e_target_mv);

#endif /* DAC_H__ */
