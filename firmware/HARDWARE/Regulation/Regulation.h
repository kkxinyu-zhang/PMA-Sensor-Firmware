/**
 * @file    Regulation.h
 * @brief   Analog multiplexer control — legacy range-selection MUX and TMUX1209.
 *
 * Legacy MUX (pins 11–21): used by CV, SWV, NPV, OCP, i-t modules.
 * TMUX1209 (P0.06–P0.08): used by PMA DPV three-electrode flow.
 */

#ifndef REGULATION_H__
#define REGULATION_H__

#include "nrf52.h"
#include "pma_board.h"

/*===========================================================================
 * Legacy MUX pin definitions — not used by PMA DPV flow
 *===========================================================================*/

#define W2_EN   11
#define W2_A0   12
#define W2_A1   13
#define W2_A2   14
#define W1_EN   15
#define W1_A0   16
#define W1_A1   17
#define W1_A2   18
#define WS_EN   19
#define WS_A0   20
#define WS_A1   21

#define S_off   0x00
#define S1      0x08
#define S2      0x09
#define S3      0x0A
#define S4      0x0B
#define S5      0x0C
#define S6      0x0D
#define S7      0x0E
#define S8      0x0F

#define WEtoW1  0x04
#define WEtoW2  0x05

/*===========================================================================
 * Legacy MUX API
 *===========================================================================*/

/** @brief Initialize legacy MUX GPIO pins as outputs. */
void Regulation_init(void);

/** @brief Select range on W2 MUX. */
void W2_Selection(uint16_t range);

/** @brief Select range on W1 MUX. */
void W1_Selection(uint16_t range);

/** @brief Select working electrode on WS MUX. */
void WS_Selection(uint16_t range);

/*===========================================================================
 * TMUX1209 PMA board electrode selection
 *===========================================================================*/

/** @brief Initialize TMUX1209 control pins (P0.06–P0.08); disable all channels. */
void tmux_init(void);

/** @brief Enable TMUX1209 (EN=1), preserving current A1/A0 state. */
void tmux_enable(void);

/** @brief Disable TMUX1209 (EN=0), all channels off. */
void tmux_disable(void);

/** @brief Select electrode and connect corresponding TIA feedback resistor.
 *         Break-before-make: EN goes low before address lines change.
 *  @param electrode  PMA_ELECTRODE_PIR651, _PIR17458, or _PIR20485
 */
void tmux_select_electrode(pma_electrode_t electrode);

/** @brief Get TIA feedback resistance for currently selected electrode.
 *  @return Resistance in ohms, or 0 if no electrode selected.
 */
uint32_t tmux_get_current_rf_ohm(void);

/** @brief Get name string of currently selected electrode.
 *  @return Electrode name, or "NONE" if none selected.
 */
const char *tmux_get_current_electrode_name(void);

#endif /* REGULATION_H__ */
