/**
 * @file    ble_result_upload.h
 * @brief   PMA-Sensor BLE result upload via NUS (Nordic UART Service)
 *
 * Sends three DPV peak current result strings after the three-electrode
 * scan completes. Format: "electrode_name,peak_current_ua" with 6 decimal places.
 */

#ifndef BLE_RESULT_UPLOAD_H__
#define BLE_RESULT_UPLOAD_H__

#include <stdint.h>
#include "ble_nus.h"

/**
 * @brief Upload three DPV result strings via BLE NUS Notify.
 *        Each string is sent as a separate notification with a short
 *        delay between transmissions.
 *
 * @param p_nus        Pointer to the BLE NUS service instance
 * @param conn_handle  Active BLE connection handle
 */
void pma_ble_upload_results(ble_nus_t *p_nus, uint16_t conn_handle);

/**
 * @brief Send a single string via BLE NUS Notify.
 *        Blocks until transmission completes or times out.
 *
 * @param p_nus        Pointer to the BLE NUS service instance
 * @param conn_handle  Active BLE connection handle
 * @param str          Null-terminated string to send
 * @return true if sent successfully, false on error
 */
bool pma_ble_send_string(ble_nus_t *p_nus, uint16_t conn_handle, const char *str);

#endif /* BLE_RESULT_UPLOAD_H__ */
