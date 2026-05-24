/**
 * @file    DPV.h
 * @brief   DPV (Differential Pulse Voltammetry) experiment control.
 *
 * Contains two API layers:
 *  - Legacy API: `DPV_experiment_init()` — used by CV, SWV, NPV, etc.
 *  - PMA DPV API: `pma_dpv_*()` — three-electrode sequential DPV scan.
 */

#ifndef DPV_H__
#define DPV_H__

#include "nrf_delay.h"
#include "ADC.h"
#include "DAC.h"
#include "timer.h"
#include "experiment_frame.h"
#include "uart.h"
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

#include "pma_board.h"

/*===========================================================================
 * Legacy API — kept for backward compatibility
 *===========================================================================*/

/** @brief Initialize legacy DPV experiment using frame-based timer. */
void DPV_experiment_init(void);

/*===========================================================================
 * PMA DPV API — three-electrode sequential DPV scan
 *===========================================================================*/

/** @brief Initialize SAADC for PMA DPV (AIN3, single-ended, blocking mode). */
void pma_dpv_init(void);

/** @brief Run full three-electrode DPV scan. Blocks ~6 minutes.
 *         Scan order: piR651 → piR17458 → piR20485.
 *         Stores peak currents for later retrieval via BLE. */
void pma_dpv_run_all_electrodes(void);

/** @brief Get peak current in uA for a specific electrode.
 *  @param electrode  PMA_ELECTRODE_PIR651 / _PIR17458 / _PIR20485
 *  @return Peak current in uA, or 0.0 if not yet scanned.
 */
float pma_dpv_get_peak_ua(pma_electrode_t electrode);

/** @brief Get formatted result string for BLE upload.
 *         Format: "electrode_name,peak_current_ua" with 6 decimal places.
 *  @param index  0=piR651, 1=piR17458, 2=piR20485
 *  @return Static result string, or NULL if index out of range.
 */
const char *pma_dpv_get_result_string(uint8_t index);

/** @brief Check whether the three-electrode scan has completed.
 *  @return true if all three electrodes have been scanned.
 */
bool pma_dpv_is_scan_complete(void);

#endif /* DPV_H__ */
