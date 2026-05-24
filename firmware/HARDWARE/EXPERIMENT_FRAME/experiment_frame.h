/*
 * @Description:
 * @Version: 2.0
 * @Autor: LZJ
 * @Date: 2023-12-15 20:04:42
 * @LastEditors: LZJ
 * @LastEditTime: 2024-03-04 09:07:51
 */
#ifndef __EXPERIMNET_FRAME_H
#define __EXPERIMNET_FRAME_H

#include "nrf52.h"
#include "string.h"
#include "uart.h"

#define FRAME_NULL 0xFFFF

/**
 * @description: 用于帧递增时的状态返回
 * @return {*}
 * @author: LZJ
 */
typedef enum
{
    FRAME_RAIS_NORMAL = 0,  // 帧递增时处于正常状态
    FRAME_RISE_LOOPCLEAR,   // 帧在递增时触发循环清零零
    FRAME_RISE_QUIETTIMEEND // 帧在递增时触发等待时间结束
} FRAME_RISE_STATUS;

/**
 * @description: 定义实验的枚举变量值
 * @return {*}
 * @author: LZJ
 */
typedef enum
{
    DPV = 0, // DPV实验的编号
    CV = 1,  // CV实验编号
    i_t = 2, // i_t实验编号
    SWV = 3, // SWV实验编号
    NPV = 4, // NPV实验编号
		OCP = 5, // OCP实验编号
} EXPERMENT_NAME;

/**
 * @description: 判断是否在等待时间的帧内
 * @return {*}
 * @author: LZJ
 */
typedef enum
{
    FRAME_QUIETTIME = 0, // 说明在等待时间帧中
    FRAME_EXPERIMENTTIME // 说明在实验时间帧中
} FRAME_STATUS;

/**
 * @description: 初始化帧结构体的值以及配置时基，触发帧点等
 * @param {uint32_t} time_base 输入时基的值
 * @param {uint32_t} quiet_time 输入静默时间值
 * @param {uint8_t} frame_cnt 触发的帧节点个数
 * @param {uint32_t} *frame_array 触发的帧节点数组
 * @param {uint32_t} loop_frame 输入循环的帧数值
 * @return {*}
 * @author: LZJ
 */
void Frame_Init(uint32_t time_base, uint32_t quiet_time, uint8_t frame_cnt, uint32_t *frame_array, uint32_t loop_frame);

/**
 * @description: 帧自增且进行判断节点是否符合触发要求
 * @return {*} 返回触发节点的下标，在静默时间和实验循环里若无触发则返回0xFFFF，在实验循环里节点归零时会返回0xF000，在静默时间里节点归零时会返回0x0F00;
 * @author: LZJ
 */
FRAME_RISE_STATUS Frame_Index_Rise(uint16_t *brust_val);

/**
 * @description: 返回当前的帧值
 * @return {uint32_t} 当前的帧值
 * @author: LZJ
 */
uint32_t frame_getFrameIndex(void);

/**
 * @description: 求最大公约数，输入类型为uint32_t
 * @param {uint8_t} num输入参数的个数，
 * @return {uint32_t} 返回计算出的时基
 * @author: LZJ
 */
uint32_t return_frame_time(uint8_t num, ...);

/**
 * @description: 返回当前的状态
 * @return {uint32_t} 当前的状态
 * @author: LZJ
 */
FRAME_STATUS frame_getFrameStatus(void);

#endif /* __LED_H */
