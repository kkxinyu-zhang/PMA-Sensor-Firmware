/*
 * @Description:
 * @Version: 2.0
 * @Autor: LZJ
 * @Date: 2023-12-15 12:27:20
 * @LastEditors: LZJ
 * @LastEditTime: 2024-03-06 16:21:49
 */
#include "nrf_drv_twi.h"
#include "SWV.h"

/**
 * @description: SWV实验参数的结构体
 * @return {*}
 * @author: LZJ
 */
struct SWV_config_struct
{
    EXPERMENT_NAME SWV_Example_Name; // 实验名称
    uint16_t Init_E;                 // 起始电压
    uint16_t Final_E;                // 结束电压
    uint16_t Incr_E;                 // 步进电压
    uint16_t Amplitude;              // 幅度电压
    uint16_t Index_E;                // 当前电压
    uint32_t Frequency;              // 方波频率，1-1000HZ
    // uint32_t Period_Full;            // 方波周期，在对应频率下的方波周期
    uint32_t Quiet_Time;            // 等待时间
    uint8_t Sensitivity;            // 灵敏度
    uint32_t expperiment_time_bese; // 实验时基
} SWV_experiment;

/**
 * @description: 定时器的回调函数
 * @param {nrf_timer_event_t} event_type: 发生中断的比较寄存器数，与定时初始化时有关
 * @param {void*} p_context: 溢出处理指针，目前为null，暂时未深究作用
 * @return {*}
 * @author: LZJ
 */
static void SWV_timer_event_handle()
{
    FRAME_RISE_STATUS risez_state = FRAME_RAIS_NORMAL;
    uint16_t index;
    uint32_t frame_index;
    double adc_neg;
    double adc_pos;

    risez_state = Frame_Index_Rise(&index);
    frame_index = frame_getFrameIndex();

    if (index != FRAME_NULL)
    {
        switch (index)
        {
        case 0: // 恢复基点电压
            SWV_experiment.Index_E = SWV_experiment.Index_E + SWV_experiment.Incr_E;
            // 输出新的电压基准
            DAC_twi_output(SWV_experiment.Index_E - SWV_experiment.Amplitude);
            break;

        case 1: // 基点采样
            adc_neg = ADC_GetValue_V();
            break;

        case 2: // 脉冲输出
            // 输出电压基准加脉冲幅度
            DAC_twi_output(SWV_experiment.Index_E + SWV_experiment.Amplitude);
            break;

        case 3: // 脉冲采样
            adc_pos = ADC_GetValue_V();
            Uart_WriteData_double(2, (double)SWV_experiment.Index_E * 3.3 / 4096 - 1.5, adc_pos - adc_neg);
            break;

        default:
            break;
        }
    }

    if (risez_state == FRAME_RISE_LOOPCLEAR && SWV_experiment.Index_E >= SWV_experiment.Final_E)
    {
        timer_disable(); // 结束实验
    }
}

/**
 * @description: SWV初始化，目前没有可以自动参数状态调节，仅实现
 * @return {*}
 * @author: LZJ
 */
void SWV_experiment_init(void)
{
    uint32_t array[4] = {0};
    SWV_experiment.SWV_Example_Name = SWV;
    SWV_experiment.Init_E = 0x0f0;
    SWV_experiment.Final_E = 0xe00;
    SWV_experiment.Incr_E = 0x040;
    SWV_experiment.Amplitude = 0x0d0;
    SWV_experiment.Index_E = SWV_experiment.Init_E;
    SWV_experiment.Frequency = 50;
    // SWV_experiment.Period_Full = ;
    SWV_experiment.Quiet_Time = 3;
    SWV_experiment.Sensitivity = 5;
    SWV_experiment.expperiment_time_bese = (uint32_t)(1000000.00 / (double)SWV_experiment.Frequency / 4.0 + 0.5);

    // 变基帧位点
    array[0] = 1;

    // 基段采样点
    array[1] = 2;

    // 脉冲开始
    array[2] = 3;

    // 脉冲采样点
    array[3] = 4;

    // 帧初始化
    Frame_Init(SWV_experiment.expperiment_time_bese, SWV_experiment.Quiet_Time, 4, array, 4);
    ADC_Init(ADC_SAMPLE_BUFFER, ADC_MODE_SINGLE, 1);
    // 等待时间电压施加
    DAC_twi_output(SWV_experiment.Index_E);

    // 开始定时器，开始试验
    timer_handle_instead(SWV_timer_event_handle);
    timer_init(SWV_experiment.expperiment_time_bese);
    timer_enable();
}
