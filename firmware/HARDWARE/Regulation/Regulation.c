/**
 * @file    Regulation.c
 * @brief   Analog multiplexer control implementation.
 */

#include "nrf52.h"
#include "nrf_gpio.h"
#include "Regulation.h"
#include "calibration.h"

/*===========================================================================
 * Legacy MUX -- GPIO pins 11-21, used by CV/SWV/NPV/OCP/i-t
 *===========================================================================*/

void Regulation_init(void)
{
    nrf_gpio_cfg_output(W2_EN);
    nrf_gpio_cfg_output(W2_A0);
    nrf_gpio_cfg_output(W2_A1);
    nrf_gpio_cfg_output(W2_A2);
    nrf_gpio_cfg_output(W1_EN);
    nrf_gpio_cfg_output(W1_A0);
    nrf_gpio_cfg_output(W1_A1);
    nrf_gpio_cfg_output(W1_A2);
    nrf_gpio_cfg_output(WS_EN);
    nrf_gpio_cfg_output(WS_A0);
    nrf_gpio_cfg_output(WS_A1);
}

void W2_Selection(uint16_t range)
{
    nrf_gpio_pin_write(W2_EN, (range >> 3) & 0x01);
    nrf_gpio_pin_write(W2_A2, (range >> 2) & 0x01);
    nrf_gpio_pin_write(W2_A1, (range >> 1) & 0x01);
    nrf_gpio_pin_write(W2_A0, range & 0x01);
}

void W1_Selection(uint16_t range)
{
    nrf_gpio_pin_write(W1_EN, (range >> 3) & 0x01);
    nrf_gpio_pin_write(W1_A2, (range >> 2) & 0x01);
    nrf_gpio_pin_write(W1_A1, (range >> 1) & 0x01);
    nrf_gpio_pin_write(W1_A0, range & 0x01);
}

void WS_Selection(uint16_t range)
{
    nrf_gpio_pin_write(WS_EN, (range >> 2) & 0x01);
    nrf_gpio_pin_clear(WS_A1);
    nrf_gpio_pin_write(WS_A0, 0);
}

/*===========================================================================
 * TMUX1209 -- PMA DPV three-electrode selection
 *===========================================================================*/

static const pma_electrode_config_t g_electrodes[PMA_ELECTRODE_COUNT] = {
    {PMA_ELECTRODE_PIR651,   "piR651",   0, 0, PMA_CALIB_RF_W1_OHM},
    {PMA_ELECTRODE_PIR17458, "piR17458", 0, 1, PMA_CALIB_RF_W2_OHM},
    {PMA_ELECTRODE_PIR20485, "piR20485", 1, 0, PMA_CALIB_RF_W3_OHM},
};

static pma_electrode_t g_current_electrode = PMA_ELECTRODE_COUNT;

void tmux_init(void)
{
    nrf_gpio_cfg_output(TMUX_A0_PIN);
    nrf_gpio_cfg_output(TMUX_EN_PIN);
    nrf_gpio_cfg_output(TMUX_A1_PIN);
    tmux_disable();
}

void tmux_enable(void)
{
    nrf_gpio_pin_set(TMUX_EN_PIN);
}

void tmux_disable(void)
{
    nrf_gpio_pin_clear(TMUX_EN_PIN);
    nrf_gpio_pin_clear(TMUX_A0_PIN);
    nrf_gpio_pin_clear(TMUX_A1_PIN);
    g_current_electrode = PMA_ELECTRODE_COUNT;
}

void tmux_select_electrode(pma_electrode_t electrode)
{
    if (electrode >= PMA_ELECTRODE_COUNT)
    {
        tmux_disable();
        return;
    }

    /* Break-before-make: disable before changing address lines */
    tmux_disable();

    const pma_electrode_config_t *cfg = &g_electrodes[electrode];

    if (cfg->mux_a0)
    {
        nrf_gpio_pin_set(TMUX_A0_PIN);
    }
    else
    {
        nrf_gpio_pin_clear(TMUX_A0_PIN);
    }

    if (cfg->mux_a1)
    {
        nrf_gpio_pin_set(TMUX_A1_PIN);
    }
    else
    {
        nrf_gpio_pin_clear(TMUX_A1_PIN);
    }

    g_current_electrode = electrode;
    tmux_enable();
}

uint32_t tmux_get_current_rf_ohm(void)
{
    if (g_current_electrode >= PMA_ELECTRODE_COUNT)
    {
        return 0;
    }
    /* Use calibration module for runtime-configurable Rf per electrode */
    return pma_calibration_get_rf(g_current_electrode);
}

const char *tmux_get_current_electrode_name(void)
{
    if (g_current_electrode >= PMA_ELECTRODE_COUNT)
    {
        return "NONE";
    }
    return g_electrodes[g_current_electrode].name;
}
