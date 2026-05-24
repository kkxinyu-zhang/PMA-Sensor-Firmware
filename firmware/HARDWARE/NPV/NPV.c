/*
 * @Description:
 * @Version: 2.0
 * @Autor: LZJ
 * @Date: 2023-12-15 12:27:20
 * @LastEditors: LZJ
 * @LastEditTime: 2023-12-27 21:02:43
 */
#include "nrf_drv_twi.h"
#include "NPV.h"

/**
 * @description: NPV实验参数的结构体
 * @return {*}
 * @author: LZJ
 */
struct NPV_config_struct
{
    EXPERMENT_NAME NPV_Example_Name; // 实验名称
    uint16_t Init_E;                 // 其实电压
    uint16_t Final_E;                // 结束电压
    uint16_t Incr_E;                 // 步进电压
    uint16_t Amplitude;              // 幅度电压
    uint16_t Index_E;                // 当前电压
    uint32_t Pulse_Width;            // 脉冲宽度
    uint32_t Sample_Width;           // 采样宽度
    uint32_t Pulse_Period;           // 脉冲周期
    uint32_t Quiet_Time;             // 等待时间
    uint8_t Sensitivity;             // 灵敏度
    uint32_t expperiment_time_bese;  // 实验时基
} NPV_experiment;

/**
 * @description: 定时器的回调函数
 * @param {nrf_timer_event_t} event_type: 发生中断的比较寄存器数，与定时初始化时有关
 * @param {void*} p_context: 溢出处理指针，目前为null，暂时未深究作用
 * @return {*}
 * @author: LZJ
 */
void NPV_timer_event_handle()
{
    FRAME_RISE_STATUS risez_state = FRAME_RAIS_NORMAL;
    uint16_t index;
    double adc_base;
    double adc_pulse;

    risez_state = Frame_Index_Rise(&index);

    if (index != FRAME_NULL)
    {
        switch (index)
        {
        case 0: // 恢复基点电压
            NPV_experiment.Index_E += NPV_experiment.Incr_E;
            // 输出新的电压基准
            DAC_twi_output(NPV_experiment.Index_E);
            nrf_delay_us(100);
            break;

        case 1: // 基点采样
            adc_base = ADC_GetValue_V();
            break;

        case 2: // 脉冲输出
            // 输出电压基准加脉冲幅度
            DAC_twi_output(NPV_experiment.Index_E + NPV_experiment.Amplitude);
            nrf_delay_us(100);
            break;

        case 3: // 脉冲采样
            adc_pulse = ADC_GetValue_V();
            Uart_WriteData_double(2, (double)NPV_experiment.Index_E * 3.3 / 4096 - 1.5, adc_pulse - adc_base);
            nrf_delay_us(100);
            break;

        default:
            break;
        }
    }
    if (risez_state == FRAME_RISE_LOOPCLEAR && NPV_experiment.Index_E==NPV_experiment.Final_E)
    {
        timer_disable(); // 结束实验
    }
}

/**
 * @description: NPV初始化，目前没有可以自动参数状态调节，仅实现
 * @return {*}
 * @author: LZJ
 */
void NPV_experiment_init(void)
{
    uint32_t array[4] = {0};
    NPV_experiment.NPV_Example_Name = NPV;
    NPV_experiment.Init_E = 0x000;
    NPV_experiment.Final_E = 0xe00;
    NPV_experiment.Incr_E = 0x040;
    NPV_experiment.Amplitude = 0x0d0;
    NPV_experiment.Index_E = NPV_experiment.Init_E;
    NPV_experiment.Pulse_Width = 60;
    NPV_experiment.Sample_Width = 20;
    NPV_experiment.Pulse_Period = 500;
    NPV_experiment.Quiet_Time = 3;
    NPV_experiment.Sensitivity = 5;
    NPV_experiment.expperiment_time_bese = return_frame_time(3, NPV_experiment.Pulse_Period, NPV_experiment.Sample_Width, NPV_experiment.Pulse_Width);

    // 变基帧位点
    array[0] = 1;

    // 基段采样点
    array[1] = (NPV_experiment.Pulse_Period - NPV_experiment.Pulse_Width - NPV_experiment.Sample_Width) / NPV_experiment.expperiment_time_bese;

    // 脉冲开始
    array[2] = (NPV_experiment.Pulse_Period - NPV_experiment.Pulse_Width) / NPV_experiment.expperiment_time_bese;

    // 脉冲采样点
    array[3] = (NPV_experiment.Pulse_Period - NPV_experiment.Sample_Width) / NPV_experiment.expperiment_time_bese;

    Uart_WriteData_uint(1, 4);
    nrf_delay_ms(500);
    // 帧初始化
    Frame_Init(NPV_experiment.expperiment_time_bese, NPV_experiment.Quiet_Time, 4, array, NPV_experiment.Pulse_Period / NPV_experiment.expperiment_time_bese);

    // 等待时间电压施加
    DAC_twi_output(NPV_experiment.Index_E);

    // 开始定时器，开始试验
    timer_handle_instead(NPV_timer_event_handle);
    timer_init(NPV_experiment.expperiment_time_bese);
    timer_enable();
}
