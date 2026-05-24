/*
 * @Description:
 * @Version: 2.0
 * @Autor: LZJ
 * @Date: 2023-12-15 12:27:20
 * @LastEditors: LZJ
 * @LastEditTime: 2024-03-04 09:22:40
 */

#ifndef OCP_H__
#define OCP_H__

#include "nrf_delay.h"
#include "ADC.h"
#include "DAC.h"
#include "timer.h"
#include "experiment_frame.h"
#include "uart.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @description: OCP初始化，目前没有可以自动参数状态调节，仅实现
 * @return {*}
 * @author: LZJ
 */
void OCP_experiment_init(void);

#endif // AT24C02_H__
