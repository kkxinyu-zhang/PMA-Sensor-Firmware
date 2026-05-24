/**
 * @file    ble_result_upload.c
 * @brief   PMA-Sensor BLE result upload implementation
 *
 * Uses the Nordic UART Service (NUS) to send DPV peak current results
 * as three separate Notify transmissions.
 */

#include "ble_result_upload.h"
#include "DPV.h"
#include "app_error.h"
#include "nrf_delay.h"
#include <stdio.h>
#include <string.h>

bool pma_ble_send_string(ble_nus_t *p_nus, uint16_t conn_handle, const char *str)
{
    if (p_nus == NULL || str == NULL)
    {
        return false;
    }

    if (conn_handle == 0xFFFF)  /* BLE_CONN_HANDLE_INVALID */
    {
        return false;
    }

    uint16_t length = (uint16_t)strlen(str);
    if (length == 0)
    {
        return false;
    }

    uint32_t err_code;
    uint32_t retry = 0;

    do
    {
        err_code = ble_nus_data_send(p_nus, (uint8_t *)str, &length, conn_handle);
        if ((err_code != NRF_ERROR_INVALID_STATE) &&
            (err_code != NRF_ERROR_RESOURCES) &&
            (err_code != NRF_ERROR_NOT_FOUND))
        {
            APP_ERROR_CHECK(err_code);
        }
        retry++;
    } while (err_code == NRF_ERROR_RESOURCES && retry < 1000);

    return (err_code == NRF_SUCCESS);
}

void pma_ble_upload_results(ble_nus_t *p_nus, uint16_t conn_handle)
{
    printf("\r\n--- BLE Result Upload ---\r\n");

    for (uint8_t i = 0; i < PMA_ELECTRODE_COUNT; i++)
    {
        const char *result = pma_dpv_get_result_string(i);
        if (result == NULL)
        {
            printf("BLE TX [%u]: (null)\r\n", (unsigned)i);
            continue;
        }

        bool ok = pma_ble_send_string(p_nus, conn_handle, result);

        if (ok)
        {
            printf("BLE TX: %s\r\n", result);
        }
        else
        {
            printf("BLE TX FAILED: %s\r\n", result);
        }

        /* Short delay between notifications to allow phone to process */
        nrf_delay_ms(50);
    }

    printf("--- BLE Upload Complete ---\r\n");
}
