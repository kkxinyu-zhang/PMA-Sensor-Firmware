/*
 * @Description:
 * @Version: 2.0
 * @Autor: LZJ
 * @Date: 2023-12-11 22:37:07
 * @LastEditors: LZJ
 * @LastEditTime: 2024-07-03 13:27:27
 */
#include "uart.h"
#include <stdarg.h>

/**
 * @description: 串口中断函数
 * @param {app_uart_evt_t} *p_event
 * @return {*}
 * @author: LZJ
 */
void Uart_handle(app_uart_evt_t *p_event)
{
    if (p_event->evt_type == APP_UART_COMMUNICATION_ERROR)
    {
        APP_ERROR_HANDLER(p_event->data.error_communication);
    }
    else if (p_event->evt_type == APP_UART_FIFO_ERROR)
    {
        APP_ERROR_HANDLER(p_event->data.error_code);
    }
}

/**
 * @description: 串口初始化
 * @return {*}
 * @author: LZJ
 */
void Uart_Iint(void)
{
    uint32_t err_code;
    const app_uart_comm_params_t comm_params =
        {
            RX_pin_num,
            TX_pin_num,
            RTS_pin_num,
            CTS_pin_num,
            APP_UART_FLOW_CONTROL_DISABLED,
            false,
            NRF_UART_BAUDRATE_115200};

    APP_UART_FIFO_INIT(&comm_params,
                       UART_RX_BUF_SIZE,
                       UART_TX_BUF_SIZE,
                       Uart_handle,
                       APP_IRQ_PRIORITY_LOWEST,
                       err_code);

    APP_ERROR_CHECK(err_code);
}

/**
 * @description: 传输uint8_t数据数组，
 * @param {uint8_t} *pData 数组指针，即数组的变量名
 * @param {uint8_t} dataLen 长度，即需要传输的数据数组的长度
 * @return {*}
 * @author: LZJ
 */
void Uart_WriteData(uint8_t *pData, uint8_t dataLen)
{
    for (uint8_t i = 0; i < dataLen; i++)
    {
        app_uart_put(pData[i]);
    }
}

/**
 * @description: 传输字符串数据
 * @param {char} *pData 字符串指针
 * @return {*}
 * @author: LZJ
 */
void Uart_WriteData_string(char *pData)
{
    printf("%s", pData);
}

/**
 * @description: 传输uint32_t类型数据，参数格式：需要传输的数据个数，参数1，参数2...
 * @param {uint8_t} num 传输数据的个数
 * @param {...} 需要传输的uint32_t类型的数据
 * @return {*}
 * @author: LZJ
 */
void Uart_WriteData_uint(uint8_t num, ...)
{
    va_list p_args;
    va_start(p_args, num);

    uint32_t val;

    for (uint8_t i = 0; i < num; i++)
    {
        val = va_arg(p_args, uint32_t);
        if (i == 0)
        {
            printf("%d", val);
            continue;
        }
        else
        {
            printf(",%d", val);
        }
    }
    printf("\n");
    va_end(p_args);
}

/**
 * @description: 传输int32_t类型数据，参数格式：需要传输的数据个数，参数1，参数2...
 * @param {uint8_t} num 传输数据的个数
 * @param {...} 需要传输的int32_t类型的数据
 * @return {*}
 * @author: LZJ
 */
void Uart_WriteData_int(uint8_t num, ...)
{
    va_list p_args;
    va_start(p_args, num);

    int32_t val;

    for (uint8_t i = 0; i < num; i++)
    {
        val = va_arg(p_args, int32_t);
        if (i == 0)
        {
            printf("%d", val);
            continue;
        }
        else
        {
            printf(",%d", val);
        }
    }
    printf("\n");
    va_end(p_args);
}

/**
 * @description: 传输double类型数据，参数格式：需要传输的数据个数，参数1，参数2...
 * @param {uint8_t} num 传输数据的个数
 * @param {...} 需要传输的double类型的数据
 * @return {*}
 * @author: LZJ
 */
void Uart_WriteData_double(uint8_t num, ...)
{
    va_list p_args;
    va_start(p_args, num);

    double val;

    for (uint8_t i = 0; i < num; i++)
    {
        val = va_arg(p_args, double);
        if (i == 0)
        {
            printf("%0.10lf", val);
            continue;
            ;
        }
        else
        {
            printf(",%0.10lf", val);
        }
    }
    printf("\n");
    va_end(p_args);
}

/**
 * @description: 串口接收数据函数
 * @param {uint8_t *} p_data 接收数据的数组
 * @return {*}
 * @author: LZJ
 */
void Uart_ReadData(uint8_t *p_data)
{
    app_uart_get(p_data);
}
