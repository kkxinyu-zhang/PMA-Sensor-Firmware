/*
 * @Description:
 * @Version: 2.0
 * @Autor: LZJ
 * @Date: 2023-12-15 12:27:20
 * @LastEditors: LZJ
 * @LastEditTime: 2024-03-01 20:19:20
 */

#ifndef CV_H__
#define CV_H__

#include "nrf_delay.h"
#include "ADC.h"
#include "DAC.h"
#include "timer.h"
#include "experiment_frame.h"
#include "uart.h"
#include "math.h"
#include <stdint.h>
#include <stdbool.h>

/**
 * @description: 定义折线方向的枚举变量值
 * @return {*}
 * @author: LZJ
 */
typedef enum
{
    POS = 0, // 递增方向，即向上
    NEG = 1  // 递减方向，即向下
} LINE_DIRECTION;

/**
 * @description: CV初始化，目前没有可以自动参数状态调节，仅实现
 * @return {*}
 * @author: LZJ
 */
void CV_experiment_init(void);

#endif // AT24C02_H__
