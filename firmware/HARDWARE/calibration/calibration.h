/**
 * @file    calibration.h
 * @brief   PMA-Sensor calibration parameter management
 *
 * Stores and provides access to calibration parameters including V_REF,
 * DAC gain/offset, per-electrode feedback resistors, and current sign.
 * Default values are defined in pma_board.h.
 */

#ifndef CALIBRATION_H__
#define CALIBRATION_H__

#include <stdint.h>
#include "pma_board.h"

/** @brief Initialize calibration with default values from pma_board.h */
void pma_calibration_init(void);

/** @brief Get pointer to the current calibration struct (read/write) */
pma_calibration_t *pma_calibration_get(void);

/** @brief Overwrite all calibration parameters */
void pma_calibration_set(const pma_calibration_t *calib);

/** @brief Get the feedback resistance for a specific electrode */
uint32_t pma_calibration_get_rf(pma_electrode_t electrode);

/** @brief Log calibration values over UART for debugging */
void pma_calibration_log(void);

#endif /* CALIBRATION_H__ */
