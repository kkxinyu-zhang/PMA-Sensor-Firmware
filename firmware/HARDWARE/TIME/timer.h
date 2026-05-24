/*
 * @Description:
 * @Version: 2.0
 * @Autor: LZJ
 * @Date: 2023-12-11 22:37:07
 * @LastEditors: LZJ
 * @LastEditTime: 2024-03-05 16:53:03
 */
#ifndef __TIME_H
#define __TIME_H

#include "nrf52.h"
#include "nrf_drv_timer.h"

/**
 * @description: 声明外接中断指针函数类型
 * @return {*}
 * @author: LZJ
 */
typedef void (*External_Interrupt_Functions)(void);

/**
 * @description: 将外部中断函数传递进定时器的中断里
 * @return {*}
 * @author: LZJ
 */
void timer_handle_instead(External_Interrupt_Functions handle_instead);

/**
 * @description: 初始化定时器，目前此函数仅提供一个定时器初始化，且原则上不变
 * @param {uint32_t} time_us 输入定时器的中断间隔时间，即实验帧的时基
 * @return {*}
 * @author: LZJ
 */
void timer_init(uint32_t time_us);

/**
 * @description: 使能定时器，即开启定时器中断
 * @return {*}
 * @author: LZJ
 */
void timer_enable(void);

/**
 * @description: 失能定时器，即关闭定时器
 * @return {*}
 * @author: LZJ
 */
void timer_disable(void);

#endif
