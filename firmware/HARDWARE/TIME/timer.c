/*
 * @Description:
 * @Version: 2.0
 * @Autor: LZJ
 * @Date: 2023-12-11 22:37:07
 * @LastEditors: LZJ
 * @LastEditTime: 2024-03-01 19:39:14
 */
#include "timer.h"
#include <stdbool.h>
#include <stdint.h>

/**
 * @description: 默认函数，用于配置外接中断指针函数的默认属性
 * @return {*}
 * @author: LZJ
 */
void default_handle(void)
{
    return;
}

/**
 * @description: 声明外接中断指针函数全局变量
 * @return {*}
 * @author: LZJ
 */
External_Interrupt_Functions external_interrupt_handle = default_handle;

/**
 * @description: 将外部中断函数传递进定时器的中断里
 * @return {*}
 * @author: LZJ
 */
void timer_handle_instead(External_Interrupt_Functions handle_instead)
{
    external_interrupt_handle = handle_instead;
}

/**
 * @description: 声明定时器结构体
 * @return {*}
 * @author: LZJ
 */
static const nrf_drv_timer_t timer_instance = NRF_DRV_TIMER_INSTANCE(1);

/**
 * @description: 定时器的中断函数
 * @param {nrf_timer_event_t} event_type  中断寄存器的类型
 * @param {void} *p_context 溢出事件指针，目前暂无用
 * @return {*}
 * @author: LZJ
 */
void timer_event_handler(nrf_timer_event_t event_type, void *p_context)
{
    switch (event_type)
    {
    case NRF_TIMER_EVENT_COMPARE0:
        external_interrupt_handle();
        break;

    default:
        // Do nothing.
        break;
    }
}

/**
 * @description: 初始化定时器，目前此函数仅提供一个定时器初始化，且原则上不变
 * @param {uint32_t} time_us 输入定时器的中断间隔时间，即实验帧的时基，单位us
 * @return {*}
 * @author: LZJ
 */
void timer_init(uint32_t time_us)
{
    uint32_t ticks;
    uint32_t err_code = NRF_SUCCESS;
    nrf_drv_timer_config_t timer_cfg;
    timer_cfg.mode = NRF_TIMER_MODE_TIMER;        // 设置定时器模式
    timer_cfg.bit_width = NRF_TIMER_BIT_WIDTH_32; // 设置定时器位宽
    timer_cfg.frequency = NRF_TIMER_FREQ_1MHz;    // 设置定时器的频率，即预分频
    timer_cfg.interrupt_priority = 6;             // 设置优先级为6
    timer_cfg.p_context = NULL;
    // 按照初始化结构体对定时器进行初始化，并连接中断函数
    err_code = nrf_drv_timer_init(&timer_instance, &timer_cfg, timer_event_handler);
    APP_ERROR_CHECK(err_code);
    ticks = nrf_drv_timer_us_to_ticks(&timer_instance, time_us); // 此函数为计算 n us需要多少个ticks
    // 此函数为将定时器的该CC寄存器，同时设置CC寄存器值即溢出值为ticks值，调用该CC寄存器清楚快捷方式，使能/失能该比较寄存器，（true/flase）
    nrf_drv_timer_extended_compare(&timer_instance, NRF_TIMER_CC_CHANNEL0, ticks, NRF_TIMER_SHORT_COMPARE0_CLEAR_MASK, true);
}

/**
 * @description: 使能定时器，即开启定时器中断
 * @return {*}
 * @author: LZJ
 */
void timer_enable(void)
{
    nrf_drv_timer_enable(&timer_instance);
}

/**
 * @description: 失能定时器，即关闭定时器
 * @return {*}
 * @author: LZJ
 */
void timer_disable(void)
{
    nrf_drv_timer_disable(&timer_instance);
}
