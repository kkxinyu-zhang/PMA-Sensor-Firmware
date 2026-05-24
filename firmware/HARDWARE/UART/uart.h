/*
 * @Description:
 * @Version: 2.0
 * @Autor: LZJ
 * @Date: 2023-12-11 22:37:07
 * @LastEditors: LZJ
 * @LastEditTime: 2024-07-19 14:11:28
 */
#ifndef __UART_H
#define __UART_H

#include "nrf52.h"
#include "nrf_uart.h"
#include "app_uart.h"

#define UART_TX_BUF_SIZE 256 // 串口发送数据池大小
#define UART_RX_BUF_SIZE 256 // 串口接收数据池大小

#define RX_pin_num 9  // 串口RX引脚号
#define TX_pin_num 10  // 串口TX引脚号
#define RTS_pin_num 11 // 串口请求发送信号引脚号，目前悬空，仅为初始化
#define CTS_pin_num 12 // 串口清除发送信号引脚号，目前悬空，仅为初始化

/**
 * @description: 串口初始化
 * @return {*}
 * @author: LZJ
 */
void Uart_Iint(void);

/**
 * @description: 传输uint8_t数据数组，
 * @param {uint8_t} *pData 数组指针，即数组的变量名
 * @param {uint8_t} dataLen 长度，即需要传输的数据数组的长度
 * @return {*}
 * @author: LZJ
 */
void Uart_WriteData(uint8_t *pData, uint8_t dataLen);

/**
 * @description: 传输字符串数据
 * @param {char} *pData 字符串指针
 * @return {*}
 * @author: LZJ
 */
void Uart_WriteData_string(char *pData);

/**
 * @description: 传输uint32_t类型数据，参数格式：需要传输的数据个数，参数1，参数2...
 * @param {uint8_t} num 传输数据的个数
 * @param {...} 需要传输的uint32_t类型的数据
 * @return {*}
 * @author: LZJ
 */
void Uart_WriteData_uint(uint8_t num, ...);

/**
 * @description: 传输int32_t类型数据，参数格式：需要传输的数据个数，参数1，参数2...
 * @param {uint8_t} num 传输数据的个数
 * @param {...} 需要传输的int32_t类型的数据
 * @return {*}
 * @author: LZJ
 */
void Uart_WriteData_int(uint8_t num, ...);

/**
 * @description: 传输double类型数据，参数格式：需要传输的数据个数，参数1，参数2...
 * @param {uint8_t} num 传输数据的个数
 * @param {...} 需要传输的double类型的数据
 * @return {*}
 * @author: LZJ
 */
void Uart_WriteData_double(uint8_t num, ...);

/**
 * @description: 串口接收数据函数
 * @param {uint8_t *} p_data 接收数据的数组
 * @return {*}
 * @author: LZJ
 */
void Uart_ReadData(uint8_t *p_data);

#endif
