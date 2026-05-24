/*
 * @Description:
 * @Version: 2.0
 * @Autor: LZJ
 * @Date: 2023-12-15 12:27:20
 * @LastEditors: LZJ
 * @LastEditTime: 2024-09-29 20:57:33
 */
#include "nrf_drv_twi.h"
#include "OCP.h"

/**
 * @brief 对OCP输出值进行校准
 *
 * @param y 目前测出的值
 * @return double 校准后的值
 */
double OCP_Compensate(double y)
{
    double a = -0.0208651363428558;
    double b = 1.11828020077912;
    double x = 0.0;
    x = (y - a) / b;
    return x;
}

static int intCompare(const void *p1, const void *p2)
{
    double double_a = *((double *)p1);
    double double_b = *((double *)p2);

    if (double_a == double_b)
        return 0;
    else if (double_a < double_b)
        return -1;
    else
        return 1;
}

double W2_value = 0.0;

/**
 * @description: OCP实验参数的结构体
 * @return {*}
 * @author: LZJ
 */
struct OCP_config_struct
{
    EXPERMENT_NAME OCP_Example_Name; // 实验名称
    uint32_t Sample_Interval;        // 采样间隔，单位ms
    uint32_t Run_Time;               // 运行时间，单位s
    uint32_t Quiet_Time;             // 等待时间，单位s
    uint8_t Sensitivity;             // 灵敏度
    uint32_t expperiment_time_bese;  // 实验时基，单位us
} OCP_experiment;

/**
 * @description: 定时器的回调函数
 * @param {nrf_timer_event_t} event_type: 发生中断的比较寄存器数，与定时初始化时有关
 * @param {void*} p_context: 溢出处理指针，目前为null，暂时未深究作用
 * @return {*}
 * @author: LZJ
 */
void OCP_timer_event_handle()
{
    FRAME_RISE_STATUS risez_state = FRAME_RAIS_NORMAL;
    uint16_t index;
    uint32_t frame_index;
    double adc_RE_E = 0.0;
    double adc_RE_min = 0.0, adc_RE_max = 0.0, adc_RE_sum = 0.0;
    double adc_RE_arr[100] = {0.0};

    risez_state = Frame_Index_Rise(&index);
    frame_index = frame_getFrameIndex();

    if (risez_state == FRAME_RISE_LOOPCLEAR)
    {
        timer_disable(); // 结束实验
        return;
    }

    // 切换采样的引脚，函数未写

    // 采样
    for (size_t i = 0; i < 100; i++)
    {
        // adc_RE_E = ADC_GetValue_V();
        // adc_RE_sum += adc_RE_E;
        adc_RE_arr[i] = ADC_GetValue_V();
    }

    qsort(adc_RE_arr, 100, sizeof(double), intCompare);
    for (int i = 9; i < 90; i++)
    {
        adc_RE_sum += adc_RE_arr[i];
    }

    adc_RE_E = adc_RE_sum / 80;

    // Uart_WriteData_double(2, (double)frame_index * (double)OCP_experiment.Sample_Interval / 1000.0, adc_RE_E/2);

    printf("T=%lf,U=%0.10lf\n", (double)frame_index * (double)OCP_experiment.Sample_Interval / 1000.0, adc_RE_E / 2);

    // printf("frame_index=%d\n", frame_index);
}

/**
 * @description: OCP初始化，目前没有可以自动参数状态调节，仅实现
 * @return {*}
 * @author: LZJ
 */
void OCP_experiment_init(void)
{
    uint32_t array[1] = {0};
    OCP_experiment.OCP_Example_Name = OCP;
    OCP_experiment.Run_Time = 300;
    OCP_experiment.Sample_Interval = 100;
    OCP_experiment.Quiet_Time = 0;
    OCP_experiment.Sensitivity = 5;
    OCP_experiment.expperiment_time_bese = OCP_experiment.Sample_Interval * 1000;

    // 使DAC处于下电状态，即关闭DAC
    DAC_twi_disable();

    // 帧初始化
    Frame_Init(OCP_experiment.expperiment_time_bese, OCP_experiment.Quiet_Time, 1, array, OCP_experiment.Run_Time * 1000 / OCP_experiment.Sample_Interval);
    ADC_Init(ADC_SAMPLE_SINGLE, ADC_MODE_DIEFERENTIAL, RE_OUT);
    // 开始定时器，开始试验
    timer_handle_instead(OCP_timer_event_handle);
    timer_init(OCP_experiment.expperiment_time_bese);
    timer_enable();
}
