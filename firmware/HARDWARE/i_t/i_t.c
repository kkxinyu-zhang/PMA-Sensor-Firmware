/*
 * @Description:
 * @Version: 2.0
 * @Autor: LZJ
 * @Date: 2023-12-15 12:27:20
 * @LastEditors: LZJ
 * @LastEditTime: 2024-03-05 19:38:32
 */
#include "nrf_drv_twi.h"
#include "i_t.h"

/**
 * @description: i_t实验参数的结构体
 * @return {*}
 * @author: LZJ
 */
struct i_t_config_struct
{
    EXPERMENT_NAME i_t_Example_Name; // 实验名称
    uint16_t Init_E;                 // 起始电位
    uint16_t Index_E;                // 当前电位
    uint32_t Sample_Interval;        // 采样间隔，单位1ms
    uint32_t Run_Time;               // 脉冲周期，单位1ms
    uint32_t Quiet_Time;             // 等待时间，单位s
    uint8_t Sensitivity;             // 灵敏度
    uint32_t expperiment_time_bese;  // 实验时基
} i_t_experiment;

/**
 * @description: 定时器的回调函数
 * @param {nrf_timer_event_t} event_type: 发生中断的比较寄存器数，与定时初始化时有关
 * @param {void*} p_context: 溢出处理指针，目前为null，暂时未深究作用
 * @return {*}
 * @author: LZJ
 */
void i_t_timer_event_handle()
{
    FRAME_RISE_STATUS risez_state = FRAME_RAIS_NORMAL;
    uint16_t index;
    uint32_t frame_index;
    double adc_value;

    risez_state = Frame_Index_Rise(&index);
    frame_index = frame_getFrameIndex();

    if (risez_state == FRAME_RISE_LOOPCLEAR)
    {
        printf("index=%d\n", i_t_experiment.Index_E);
        timer_disable(); // 结束实验
    }

    adc_value = ADC_GetValue_V();
    Uart_WriteData_double(2, (double)i_t_experiment.Sample_Interval * frame_index, adc_value);
}

/**
 * @description: i_t初始化，目前没有可以自动参数状态调节，仅实现
 * @return {*}
 * @author: LZJ
 */
void i_t_experiment_init(void)
{
    uint32_t array[1] = {0};
    i_t_experiment.i_t_Example_Name = i_t;
    i_t_experiment.Init_E = 0x800;
    i_t_experiment.Index_E = i_t_experiment.Init_E;
    i_t_experiment.Sample_Interval = 200;
    i_t_experiment.Run_Time = 50000;
    i_t_experiment.Quiet_Time = 3;
    i_t_experiment.Sensitivity = 5;
    i_t_experiment.expperiment_time_bese = i_t_experiment.Sample_Interval;

    // 帧初始化
    Frame_Init(i_t_experiment.expperiment_time_bese, i_t_experiment.Quiet_Time, 1, array, i_t_experiment.Run_Time / i_t_experiment.Sample_Interval);
    ADC_Init(ADC_SAMPLE_BUFFER, ADC_MODE_SINGLE, W1_ADC);
    // 等待时间电位施加
    DAC_twi_output(i_t_experiment.Index_E);

    // 开始定时器，开始试验
    timer_handle_instead(i_t_timer_event_handle);
    timer_init(i_t_experiment.expperiment_time_bese * 1000);
    timer_enable();
}
