/*
 * @Description:
 * @Version: 2.0
 * @Autor: LZJ
 * @Date: 2023-12-15 12:27:20
 * @LastEditors: LZJ
 * @LastEditTime: 2024-07-20 19:41:34
 */
#include "nrf_drv_twi.h"
#include "CV.h"
#include "DAC.h"

/**
 * @description: CV实验参数的结构体
 * @return {*}
 * @author: LZJ
 */
struct CV_config_struct
{
    EXPERMENT_NAME CV_Example_Name; // 实验名称
    uint16_t Init_E;                // 起始电位
    uint16_t Final_E;               // 结束电位
    uint16_t FirstPoint_E;          // 第一顶点电位
    uint16_t SecondPoint_E;         // 第二顶点电位
    double ScanRate_E;              // 扫描速率
    uint16_t Index_E;               // 当前电位
    uint16_t Line_Begin;            // 当前折线起点
    uint16_t Line_END;              // 当前折线终点
    LINE_DIRECTION Line_Direction;  // 当前折线方向
    uint32_t Sweep_Segments;        // 斜坡段数，高低顶点间的折线数量
    uint16_t Init2FristPoint;       // 起始电位到第一个顶点的差值
    uint16_t Fist2Second;           // 两顶点间的差值
    uint16_t Last2Final;            // 最后一个顶点到结束电位的差值
    uint32_t Frame_end;             // 结束帧的值
    uint32_t Sample_Interval;       // 采样间隔，单位ms，暂时不起作用，目前固定为0.8mV采样一次，即DAC改变值
    uint32_t Quiet_Time;            // 等待时间，单位s
    uint8_t Sensitivity;            // 灵敏度
    uint32_t expperiment_time_bese; // 实验时基
} CV_experiment;

/**
 * @description: 获取折线方向
 * @param {uint16_t} Fist_E 第一个电位值，一般为当前的电位值
 * @param {uint16_t} Second_E 第二个电位值，一般为目标电位值
 * @return {LINE_DIRECTION} 返回折线的方向，POS或NEG
 * @author: LZJ
 */
LINE_DIRECTION CV_getLineDirection(uint16_t Fist_E, uint16_t Second_E)
{
    if (Fist_E > Second_E)
    {
        return NEG;
    }
    else
    {
        return POS;
    }
}

/**
 * @description: 定时器的回调函数
 * @param {nrf_timer_event_t} event_type: 发生中断的比较寄存器数，与定时初始化时有关
 * @param {void*} p_context: 溢出处理指针，目前为null，暂时未深究作用
 * @return {*}
 * @author: LZJ
 */
void CV_timer_event_handle()
{
    FRAME_RISE_STATUS risez_state = FRAME_RAIS_NORMAL;
    uint16_t index;
    uint32_t frame_index;
    double adc_value;

    risez_state = Frame_Index_Rise(&index);
    frame_index = frame_getFrameIndex();
    FRAME_STATUS risez_status = frame_getFrameStatus();

    if (risez_status == FRAME_EXPERIMENTTIME)
    {
        if (frame_index == CV_experiment.Frame_end || risez_state == FRAME_RISE_LOOPCLEAR)
        {
            timer_disable(); // 结束实验
            return;
        }
        else if (frame_index == CV_experiment.Init2FristPoint)
        {
            CV_experiment.Line_Begin = CV_experiment.Line_END;
            CV_experiment.Line_END = CV_experiment.SecondPoint_E;
            CV_experiment.Line_Direction = CV_getLineDirection(CV_experiment.Line_Begin, CV_experiment.Line_END);
            //					printf("1 begin=%d\tend=%d\tdier=%d\n", CV_experiment.Line_Begin, CV_experiment.Line_END, CV_experiment.Line_Direction);
        }
        else if (frame_index > CV_experiment.Init2FristPoint && (frame_index - CV_experiment.Init2FristPoint) % CV_experiment.Fist2Second == 0)
        {
            CV_experiment.Line_Begin = CV_experiment.Line_END;
            if (CV_experiment.Line_END == CV_experiment.FirstPoint_E)
            {
                CV_experiment.Line_END = CV_experiment.SecondPoint_E;
            }
            else
            {
                CV_experiment.Line_END = CV_experiment.FirstPoint_E;
            }
            if ((frame_index - CV_experiment.Init2FristPoint) / CV_experiment.Fist2Second == CV_experiment.Sweep_Segments)
            {
                CV_experiment.Line_END = CV_experiment.Final_E;
            }
            CV_experiment.Line_Direction = CV_getLineDirection(CV_experiment.Line_Begin, CV_experiment.Line_END);
            //					printf("2 begin=%d\tend=%d\tdier=%d\n", CV_experiment.Line_Begin, CV_experiment.Line_END, CV_experiment.Line_Direction);
        }

        if (CV_experiment.Line_Direction == POS)
        {
            CV_experiment.Index_E++;
        }
        else
        {
            CV_experiment.Index_E--;
        }
        DAC_twi_output(CV_experiment.Index_E);
        adc_value = ADC_GetValue_V();
        Uart_WriteData_double(2, (double)CV_experiment.Index_E * 3.3 / 4096 - 1.5, (adc_value - 1.5) / 93100);
    }
}

/**
 * @description: 获取在此扫描速率下的每1 hex 所需的时间
 * @param {double} ScanRate CV的扫描速率
 * @return {*} 此扫描速率下的每1 hex 所需的时间
 * @author: LZJ
 */
uint32_t CV_getPer_hex_Times(double ScanRate)
{
    uint32_t Per_hex_Times = (uint32_t)(3.300 * 1000000.0 / (ScanRate * 4096.0) + 0.5);
    return Per_hex_Times;
}

/**
 * @description: 返回两个电位的十六进制差值
 * @param {uint16_t} Fist_E 第一个电位
 * @param {uint16_t} Second_E 第二个电位
 * @return {uint6_t} 两个电位间的差值
 * @author: LZJ
 */
uint16_t CV_getLen(uint16_t Fist_E, uint16_t Second_E)
{
    if (Fist_E == Second_E)
    {
        return 0;
    }
    else if (Fist_E > Second_E)
    {
        return Fist_E - Second_E;
    }
    else
    {
        return Second_E - Fist_E;
    }
}

/**
 * @description: CV初始化，目前没有可以自动参数状态调节，仅实现
 * @return {*}
 * @author: LZJ
 */
void CV_experiment_init(void)
{
    CV_experiment.CV_Example_Name = CV;
    CV_experiment.Init_E = DAC_Volt_to_HEX(-0.2);
    CV_experiment.Final_E = DAC_Volt_to_HEX(-0.2);
    CV_experiment.FirstPoint_E = DAC_Volt_to_HEX(-0.2);
    CV_experiment.SecondPoint_E = DAC_Volt_to_HEX(0.6);
    CV_experiment.ScanRate_E = 0.02;
    CV_experiment.Line_Begin = CV_experiment.Init_E;
    CV_experiment.Index_E = CV_experiment.Line_Begin;
    CV_experiment.Sweep_Segments = 2;
    CV_experiment.Init2FristPoint = CV_getLen(CV_experiment.Init_E, CV_experiment.FirstPoint_E);
    CV_experiment.Fist2Second = CV_getLen(CV_experiment.FirstPoint_E, CV_experiment.SecondPoint_E);
    CV_experiment.Last2Final = CV_getLen((CV_experiment.Sweep_Segments % 2 == 0 ? CV_experiment.FirstPoint_E : CV_experiment.SecondPoint_E),
                                         CV_experiment.Final_E);
    CV_experiment.Frame_end = CV_experiment.Init2FristPoint +
                              CV_experiment.Sweep_Segments * CV_experiment.Fist2Second +
                              CV_experiment.Last2Final;
    CV_experiment.Sample_Interval = CV_getPer_hex_Times(CV_experiment.ScanRate_E);
    CV_experiment.Quiet_Time = 50;
    CV_experiment.Sensitivity = 5;
    CV_experiment.expperiment_time_bese = CV_experiment.Sample_Interval;
    if (CV_experiment.Init2FristPoint != 0)
    {
        CV_experiment.Line_END = CV_experiment.FirstPoint_E;
    }
    else
    {
        CV_experiment.Line_END = CV_experiment.SecondPoint_E;
    }
    CV_experiment.Line_Direction = CV_getLineDirection(CV_experiment.Line_Begin, CV_experiment.Line_END);

    printf("CV:\nInit E(V)=%f\nHigh E(V)=%f\nLow E(V)=%f\nScan Rate(V/s)=%f\nSegment=%d\nSmpl Interval(V)=0.0008\nQuiet Time(s)=%d\n", -0.2, 0.6, -0.2, CV_experiment.ScanRate_E, CV_experiment.Quiet_Time);

    uint32_t array[1];

    array[0] = 0xFFFFFFFF;

    // 帧初始化
    Frame_Init(CV_experiment.expperiment_time_bese, CV_experiment.Quiet_Time, 1, array, 0xFFFFFFFF);
    ADC_Init(ADC_SAMPLE_BUFFER, ADC_MODE_SINGLE, W2_ADC);
    // 等待时间电位施加
    DAC_twi_output(CV_experiment.Line_Begin);

    // 开始定时器，开始试验
    timer_handle_instead(CV_timer_event_handle);
    timer_init(CV_experiment.expperiment_time_bese);
    timer_enable();
}
