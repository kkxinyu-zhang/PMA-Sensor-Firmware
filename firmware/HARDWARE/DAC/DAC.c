/**
 * @file    DAC.c
 * @brief   MCP4725 12-bit DAC driver implementation via I2C/TWI.
 */

#include "DAC.h"
#include "nrf_drv_twi.h"

static const nrf_drv_twi_t m_twi = NRF_DRV_TWI_INSTANCE(0);
static volatile bool m_xfer_done = false;

void DAC_twi_handler(nrf_drv_twi_evt_t const *p_event, void *p_context)
{
    (void)p_context;
    if (p_event->type == NRF_DRV_TWI_EVT_DONE)
    {
        m_xfer_done = true;
    }
}

void DAC_init(void)
{
    ret_code_t err_code;
    const nrf_drv_twi_config_t twi_config = {
        .scl                = TWI_SCL_M,
        .sda                = TWI_SDA_M,
        .frequency          = NRF_DRV_TWI_FREQ_100K,
        .interrupt_priority = APP_IRQ_PRIORITY_HIGH,
        .clear_bus_init     = true
    };
    err_code = nrf_drv_twi_init(&m_twi, &twi_config, DAC_twi_handler, NULL);
    APP_ERROR_CHECK(err_code);
}

void DAC_twi_enable(void)
{
    nrf_drv_twi_enable(&m_twi);
}

void DAC_twi_disable(void)
{
    /* Send power-down command to DAC; keep TWI peripheral enabled */
    DAC_twi_output(DAC_OFF);
}

bool DAC_twi_output(uint16_t value)
{
    ret_code_t err_code;
    uint8_t tx_buf[DAC_DATA_LEN];

    tx_buf[0] = (uint8_t)((value >> 8) & 0xFF);
    tx_buf[1] = (uint8_t)(value & 0xFF);

    m_xfer_done = false;
    err_code = nrf_drv_twi_tx(&m_twi, DAC_ADDRESS, tx_buf, DAC_DATA_LEN, false);

    /* Spin-wait for TWI transfer completion (interrupt-driven) */
    while (m_xfer_done == false)
    {
    }

    return (err_code == NRF_SUCCESS);
}

uint16_t DAC_Volt_to_HEX(double volt)
{
    return (uint16_t)((volt + 1.5) * 4095 / 3.30);
}

double DAC_HEX_to_Volt(uint16_t HEX)
{
    return ((double)HEX) * 3.30 / 4095.00;
}

uint16_t pma_potential_mv_to_dac_code(int32_t e_target_mv)
{
    int32_t v_dac_mv = PMA_E_TARGET_TO_DAC_MV(e_target_mv);

    if (v_dac_mv <= 0)
    {
        return 0;
    }
    if (v_dac_mv >= (int32_t)PMA_DAC_VDD_MV)
    {
        return PMA_DAC_MAX_CODE;
    }

    return PMA_DAC_CODE_FROM_V_MV((uint32_t)v_dac_mv);
}
