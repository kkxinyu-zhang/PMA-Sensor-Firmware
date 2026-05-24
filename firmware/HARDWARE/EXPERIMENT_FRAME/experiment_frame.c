/*
 * @Description: 
 * @Version: 2.0
 * @Autor: LZJ
 * @Date: 2024-06-26 23:30:54
 * @LastEditors: LZJ
 * @LastEditTime: 2024-07-03 16:10:21
 */
/*
 * @Description:
 * @Version: 2.0
 * @Autor: LZJ
 * @Date: 2023-12-15 20:04:42
 * @LastEditors: LZJ
 * @LastEditTime: 2024-03-06 15:57:52
 */
#include "nrf52.h"
#include "experiment_frame.h"
#include <stdarg.h>

/**
 * @description: 实验帧结构体，存放实验中帧相关的参数
 * @return {*}
 * @author: LZJ
 */
struct FRAME_EXPERMENT
{
    FRAME_STATUS frame_status;           // 目前帧的状态
    uint32_t all_time_frame;             // 全部帧数，即已进行的静默时间帧数+已进行的实验帧数
    uint32_t quiet_time_frame;           // 静默时间的帧数值，判断是否结束静默时间
    uint32_t quiet_time_frame_gone;      // 记录等待时间走过多少帧
    uint32_t frame_loop_max;             // 实验时的一个帧循坏所需的帧数
    uint32_t experiment_time_frame_gone; // 记录已实验的帧数
    uint32_t frame_index;                // 当前帧数
    uint32_t frame_time;                 // 帧时基，即一帧多少时间，目前单位ms
    uint8_t trigger_frame_cnt;           // 触发帧个数
    uint32_t trigger_frame[16];          // 触发帧的位号数组，最大支持16个帧识别点
} frame_experiment_struct;

/**
 * @description: 将所有的帧变量置零
 * @return {*}
 * @author: LZJ
 */
void Frame_Clear(void)
{
    memset(&frame_experiment_struct.trigger_frame, 0,
           sizeof(frame_experiment_struct.trigger_frame[0]) * frame_experiment_struct.trigger_frame_cnt);
    memset(&frame_experiment_struct, 0, sizeof(frame_experiment_struct));
}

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
void Frame_Init(uint32_t time_base, uint32_t quiet_time, uint8_t frame_cnt, uint32_t *frame_array, uint32_t loop_frame)
{
    Frame_Clear();                                         // 清零所有值
    frame_experiment_struct.frame_time = time_base;        // 根据输入的时基进行配置
    frame_experiment_struct.trigger_frame_cnt = frame_cnt; // 根据输入的触发个数进行配置
    for (uint8_t i = 0; i < frame_cnt; i++)
    {
        frame_experiment_struct.trigger_frame[i] = frame_array[i]; // 循环配置每个触发值
//        printf("tigger[%d]=%d\n",i,frame_experiment_struct.trigger_frame[i]);
    }
    frame_experiment_struct.frame_status = FRAME_QUIETTIME;                   // 配置当前状态为静默时间
    frame_experiment_struct.frame_loop_max = loop_frame;                      // 设置循环最大值
    frame_experiment_struct.quiet_time_frame = quiet_time * 1000000 / time_base; // 设置静默时间的帧结束值
}

/**
 * @description: 求最适合时基，即所有输入参数的最大公约数
 * @author: LZJ
 */
uint32_t return_frame_time(uint8_t num, ...)
{
    va_list p_args;
    va_start(p_args, num);

    uint32_t frame_time = 1;
    uint32_t min_val = 0xFFFF;
    uint8_t is_divide = 0;

    // 储存数组
    uint32_t arr[num];
    for (uint8_t i = 0; i < num; i++)
    {
        arr[i] = va_arg(p_args, uint32_t);
        if (min_val > arr[i])
        {
            min_val = arr[i];
        }
    }

    for (uint8_t i = min_val; i > 0; i--)
    {
        for (uint8_t j = 0; j < num; j++)
        {
            if (arr[j] % i == 0)
            {
                is_divide = 1;
            }
            else
            {
                is_divide = 0;
                break;
            }
        }
        if (is_divide)
        {
            frame_time = i;
            break;
        }
    }

    va_end(p_args);

    return frame_time;
}

/**
 * @description: 帧自增且进行判断节点是否符合触发要求
 * @return {FRAME_RISE_STATUS} 返回触发节点的下标，在静默时间和实验循环里若无触发则返回0xFFFF，在实验循环里节点归零时会返回0xF000，在静默时间里节点归零时会返回0x0F00;
 * @author: LZJ
 */
FRAME_RISE_STATUS Frame_Index_Rise(uint16_t *brust_val)
{
    FRAME_RISE_STATUS frame_rise_status = FRAME_RAIS_NORMAL;
    *brust_val = FRAME_NULL;
    if (frame_experiment_struct.frame_status == FRAME_EXPERIMENTTIME)
    {
        frame_experiment_struct.experiment_time_frame_gone++;

        // 判断是否符合触发，触发则返回对映的触发节点的下标
        for (uint8_t i = 0; i < frame_experiment_struct.trigger_frame_cnt; i++)
        {
            if (frame_experiment_struct.frame_index == frame_experiment_struct.trigger_frame[i])
            {
                *brust_val = i;
            }
        }

        // 达到循环点，则重新归零
        if (frame_experiment_struct.frame_index == frame_experiment_struct.frame_loop_max)
        {
            frame_experiment_struct.frame_index = 0;
            frame_rise_status = FRAME_RISE_LOOPCLEAR;
        }
    }
    else if (frame_experiment_struct.frame_status == FRAME_QUIETTIME)
    {
        frame_experiment_struct.quiet_time_frame_gone++;
        if (frame_experiment_struct.frame_index == frame_experiment_struct.quiet_time_frame)
        {
            frame_experiment_struct.frame_status = FRAME_EXPERIMENTTIME;
            frame_experiment_struct.frame_index = 0;
            frame_rise_status = FRAME_RISE_QUIETTIMEEND;
        }
    }

    // 准备下一个递增
    frame_experiment_struct.frame_index++;

    // 返回递增的状态
    return frame_rise_status;
}

/**
 * @description: 返回当前的帧值
 * @return {uint32_t} 当前的帧值
 * @author: LZJ
 */
uint32_t frame_getFrameIndex(void)
{
    return frame_experiment_struct.frame_index;
}

/**
 * @description: 返回当前的状态
 * @return {uint32_t} 当前的状态
 * @author: LZJ
 */
FRAME_STATUS frame_getFrameStatus(void)
{
    return frame_experiment_struct.frame_status;
}
