/**
 * @file    DPV.c
 * @brief   DPV experiment control — legacy frame-based and PMA three-electrode.
 */

#include "nrf_drv_twi.h"
#include "DPV.h"
#include "Regulation.h"
#include "calibration.h"
#include "current_convert.h"

/*===========================================================================
 * LEGACY CODE — preserved for backward compatibility with CV, SWV, NPV, etc.
 *===========================================================================*/

#define R_M 2000.00f

int j = 0;
int foolt = 0;
double adc_base = 0.0;
double adc_pulse = 0.0;
double adc_pulse_end = 0.0;
double adc_smoothFilter_arr_in[120] = {0.0};
double adc_smoothFilter_arr_out[120] = {0.0};

void smoothFilter(double in_arr[], double out_arr[], int size)
{
    out_arr[0] = in_arr[0];
    for (int i = 1; i < size - 1; i++)
    {
        out_arr[i] = (in_arr[i - 1] + in_arr[i] + in_arr[i + 1]) / 3;
    }
    out_arr[size - 1] = in_arr[size - 1];
}

int getfoolt(void)
{
    return foolt;
}

void output(void)
{
    smoothFilter(adc_smoothFilter_arr_in, adc_smoothFilter_arr_out, 120);
    for (int i = 0; i < 120; i++)
    {
        printf("Ain=%0.10lf,Aout=%0.10lf\n", adc_smoothFilter_arr_in[i], adc_smoothFilter_arr_out[i]);
        nrf_delay_ms(100);
    }
    foolt = 0;
}

/** @brief Legacy linear calibration: y = a + b*x → x = (y - a) / b */
double DPV_Compensate(double y)
{
    double a = -0.031461;
    double b = 0.975385714285714;
    return (y - a) / b;
}

/** @brief qsort comparator for double values (ascending). */
static int compare_double(const void *p1, const void *p2)
{
    double a = *((double *)p1);
    double b = *((double *)p2);
    if (a == b) return 0;
    return (a < b) ? -1 : 1;
}

/** @brief Legacy DPV experiment parameter struct. */
struct DPV_config_struct
{
    EXPERMENT_NAME DPV_Example_Name;
    double   Init_E;
    double   Final_E;
    double   Incr_E;
    double   Amplitude;
    double   Index_E;
    uint32_t Pulse_Width;
    uint32_t Sample_Width;
    uint32_t Pulse_Period;
    uint32_t Quiet_Time;
    uint8_t  Sensitivity;
    uint32_t expperiment_time_bese;
} DPV_experiment;

/** @brief Legacy timer callback: drives frame-based DPV state machine. */
void DPV_timer_event_handle(void)
{
    FRAME_RISE_STATUS risez_state = FRAME_RAIS_NORMAL;
    uint16_t index;
    double adc_sum = 0.0;
    double adc_arr[100] = {0.0};

    risez_state = Frame_Index_Rise(&index);

    if (index != FRAME_NULL)
    {
        switch (index)
        {
        case 0: /* Restore base potential for next point */
            adc_pulse_end = ADC_GetValue_V();
            DPV_experiment.Index_E += DPV_experiment.Incr_E;
            DAC_twi_output(DAC_Volt_to_HEX(DPV_experiment.Index_E));
            break;

        case 1: /* Baseline sample — 100 pts, trim extremes, avg middle 80 */
            for (int i = 0; i < 100; i++)
            {
                adc_arr[i] = ADC_GetValue_V();
            }
            qsort(adc_arr, 100, sizeof(double), compare_double);
            for (int i = 10; i < 90; i++)
            {
                adc_sum += adc_arr[i];
            }

            adc_base = adc_sum / 80;
			adc_sum=0;
            break;

        case 2: /* Pulse step — base + amplitude */
            DAC_twi_output(DAC_Volt_to_HEX(DPV_experiment.Index_E + DPV_experiment.Amplitude));
            break;

        case 3: /* Pulse sample — 100 pts, trim extremes, avg middle 80 */
            for (int i = 0; i < 100; i++)
            {
                adc_arr[i] = ADC_GetValue_V();
            }
            qsort(adc_arr, 100, sizeof(double), compare_double);
            for (int i = 10; i < 90; i++)
            {
                adc_sum += adc_arr[i];
            }

            adc_pulse = adc_sum / 80;
			adc_sum=0;

            adc_smoothFilter_arr_in[j] = adc_pulse / R_M - adc_base / R_M;
            j++;

            // Uart_WriteData_double(2, (double)DPV_experiment.Index_E * 3.3 / 4096 - 1.5, (adc_pulse - adc_base) / 150000.00);
            printf("V=%0.10lf,A=%0.10lf,V1=%lf,V2=%lf\n", DPV_experiment.Index_E, adc_pulse / R_M - adc_base / R_M,adc_base,adc_pulse);

            break;

        default:
            break;
        }
    }
    if (risez_state == FRAME_RISE_LOOPCLEAR && DPV_experiment.Index_E >= DPV_experiment.Final_E)
    {
        timer_disable();
        foolt = 1;
    }
}

/** @brief Initialize legacy DPV experiment with frame-based timer. */
void DPV_experiment_init(void)
{
    uint32_t array[4] = {0};

    DPV_experiment.DPV_Example_Name      = DPV;
    DPV_experiment.Init_E                = 0;
    DPV_experiment.Final_E               = 0.5;
    DPV_experiment.Incr_E                = 0.004;
    DPV_experiment.Amplitude             = 0.05;
    DPV_experiment.Index_E               = DPV_experiment.Init_E;
    DPV_experiment.Pulse_Width           = 60;
    DPV_experiment.Sample_Width          = 10;
    DPV_experiment.Pulse_Period          = 500;
    DPV_experiment.Quiet_Time            = 20;
    DPV_experiment.Sensitivity           = 5;
    DPV_experiment.expperiment_time_bese =
        return_frame_time(3,
                          DPV_experiment.Pulse_Period,
                          DPV_experiment.Sample_Width,
                          DPV_experiment.Pulse_Width);

    printf("OK\n");

    /* Frame phase timing array: base restore, baseline sample, pulse start, pulse sample */
    array[0] = 1;
    array[1] = (DPV_experiment.Pulse_Period - DPV_experiment.Pulse_Width -
                DPV_experiment.Sample_Width) / DPV_experiment.expperiment_time_bese;
    array[2] = (DPV_experiment.Pulse_Period - DPV_experiment.Pulse_Width) /
               DPV_experiment.expperiment_time_bese + 1;
    array[3] = (DPV_experiment.Pulse_Period - DPV_experiment.Sample_Width) /
               DPV_experiment.expperiment_time_bese;

    Frame_Init(DPV_experiment.expperiment_time_bese * 1000,
               DPV_experiment.Quiet_Time, 4, array,
               DPV_experiment.Pulse_Period / DPV_experiment.expperiment_time_bese);

    ADC_Init(ADC_SAMPLE_SINGLE, ADC_MODE_SINGLE, W3_ADC);

    /* Set initial DAC output to start potential */
    DAC_twi_output(DAC_Volt_to_HEX(DPV_experiment.Init_E));

    /* Start frame-based timer */
    timer_handle_instead(DPV_timer_event_handle);
    timer_init(DPV_experiment.expperiment_time_bese * 1000);
    timer_enable();
}

/*===========================================================================
 * PMA DPV IMPLEMENTATION — three-electrode sequential DPV scan
 *===========================================================================*/

static float    g_peaks_ua[PMA_ELECTRODE_COUNT];
static char     g_result_strings[PMA_ELECTRODE_COUNT][64];
static bool     g_scan_complete = false;
static float    g_delta_i_buf[PMA_DPV_POINT_COUNT];

/** @brief Sample 20 ADC points at 1 kHz (1 ms spacing), return average in uV */
static int32_t dpv_sample_window_uv(void)
{
    int64_t sum = 0;

    for (uint16_t i = 0; i < PMA_DPV_SAMPLES_PER_WINDOW; i++)
    {
        int16_t raw = 0;
        ADC_GetValue_Single(&raw);
        sum += raw;
        if (i < PMA_DPV_SAMPLES_PER_WINDOW - 1)
        {
            nrf_delay_us(1000);  /* 1 kHz sample rate */
        }
    }

    int16_t avg_raw = (int16_t)(sum / PMA_DPV_SAMPLES_PER_WINDOW);
    return pma_saadc_raw_to_uv(avg_raw);
}

/** @brief Scan a single electrode and extract peak current. Returns peak in uA. */
static float pma_dpv_scan_electrode(pma_electrode_t electrode)
{
    uint32_t rf_ohm = 0;
    const char *name = NULL;
    int32_t e_base_mv = PMA_DPV_START_MV;
    uint16_t dac_code = 0;
    float peak_ua = -999999.0f;
    int peak_index = -1;

    /* Select electrode via TMUX1209 */
    tmux_select_electrode(electrode);
    rf_ohm = tmux_get_current_rf_ohm();
    name = tmux_get_current_electrode_name();

    if (rf_ohm == 0)
    {
        printf("ERROR: Invalid electrode or zero Rf\r\n");
        g_peaks_ua[electrode] = 0.0f;
        return 0.0f;
    }

    printf("\r\n--- Start electrode: %s, Rf=%lu ohm ---\r\n", name, (unsigned long)rf_ohm);

    /* Set DAC to initial potential */
    dac_code = pma_potential_mv_to_dac_code(e_base_mv);
    DAC_twi_output(dac_code);
    printf("DAC: E_target=%ld mV, V_DAC=%ld mV, code=%u\r\n",
           (long)e_base_mv,
           (long)PMA_E_TARGET_TO_DAC_MV(e_base_mv),
           dac_code);

    /* Quiet time: 20 s at initial potential */
    printf("Quiet time: %lu ms...\r\n", (unsigned long)PMA_DPV_QUIET_TIME_MS);
    nrf_delay_ms(PMA_DPV_QUIET_TIME_MS);

    /* DPV scan: 201 points */
    for (uint16_t pt = 0; pt < PMA_DPV_POINT_COUNT; pt++)
    {
        int32_t v_base_uv = 0;
        int32_t v_pulse_uv = 0;
        float i_base_ua = 0.0f;
        float i_pulse_ua = 0.0f;
        float delta_i_ua = 0.0f;

        /* --- Baseline phase --- */
        dac_code = pma_potential_mv_to_dac_code(e_base_mv);
        DAC_twi_output(dac_code);

        /* Wait baseline settling: period - pulse_width - sample_window */
        {
            uint32_t wait_ms = PMA_DPV_PULSE_PERIOD_MS - PMA_DPV_PULSE_WIDTH_MS
                             - PMA_DPV_SAMPLE_WINDOW_MS;
            nrf_delay_ms(wait_ms);
        }

        /* Baseline sample window: 20 ms at 1 kHz → 20 points */
        v_base_uv = dpv_sample_window_uv();
        i_base_ua = pma_uv_to_ua(v_base_uv, rf_ohm);

        /* --- Pulse phase --- */
        dac_code = pma_potential_mv_to_dac_code(e_base_mv + PMA_DPV_PULSE_AMP_MV);
        DAC_twi_output(dac_code);

        /* Wait pulse settling: pulse_width - sample_window */
        {
            uint32_t wait_ms = PMA_DPV_PULSE_WIDTH_MS - PMA_DPV_SAMPLE_WINDOW_MS;
            nrf_delay_ms(wait_ms);
        }

        /* Pulse sample window: 20 ms at 1 kHz → 20 points */
        v_pulse_uv = dpv_sample_window_uv();
        i_pulse_ua = pma_uv_to_ua(v_pulse_uv, rf_ohm);

        /* --- Calculate delta_i --- */
        delta_i_ua = i_pulse_ua - i_base_ua;
        g_delta_i_buf[pt] = delta_i_ua;

        /* Debug output */
        printf("%s,%u,%ld,%.6f,%.6f,%.6f\r\n",
               name, pt, (long)e_base_mv,
               (double)i_base_ua, (double)i_pulse_ua, (double)delta_i_ua);

        /* Track max positive peak */
        if (delta_i_ua > peak_ua)
        {
            peak_ua = delta_i_ua;
            peak_index = (int)pt;
        }

        /* Advance to next potential step */
        e_base_mv += PMA_DPV_STEP_MV;
    }

    /* Store result */
    g_peaks_ua[electrode] = peak_ua;

    snprintf(g_result_strings[electrode], sizeof(g_result_strings[electrode]),
             "%s,%.6f", name, (double)peak_ua);

    printf("Peak: %s,%.6f uA (at point %d)\r\n", name, (double)peak_ua, peak_index);

    return peak_ua;
}

void pma_dpv_init(void)
{
    /* Initialize SAADC for WE_ADC (AIN3, single-ended, blocking) */
    ADC_Init(ADC_SAMPLE_SINGLE, ADC_MODE_SINGLE, WE_ADC_INPUT);
    printf("PMA DPV ADC init: AIN3 single-ended, blocking mode\r\n");
}

void pma_dpv_run_all_electrodes(void)
{
    printf("\r\n========================================\r\n");
    printf("PMA-Sensor DPV Three-Electrode Scan\r\n");
    printf("========================================\r\n");
    printf("E_start=%d mV, E_end=%d mV, E_step=%d mV\r\n",
           PMA_DPV_START_MV, PMA_DPV_END_MV, PMA_DPV_STEP_MV);
    printf("Pulse amplitude=%d mV, period=%lu ms, width=%lu ms\r\n",
           PMA_DPV_PULSE_AMP_MV,
           (unsigned long)PMA_DPV_PULSE_PERIOD_MS,
           (unsigned long)PMA_DPV_PULSE_WIDTH_MS);
    printf("Points per electrode: %d\r\n", PMA_DPV_POINT_COUNT);
    printf("Sample window: %lu ms, 1 kHz, %d points/window\r\n",
           (unsigned long)PMA_DPV_SAMPLE_WINDOW_MS,
           PMA_DPV_SAMPLES_PER_WINDOW);
    printf("========================================\r\n");

    /* Scan electrodes in fixed order: piR651 → piR17458 → piR20485 */
    const pma_electrode_t order[] = {
        PMA_ELECTRODE_PIR651,
        PMA_ELECTRODE_PIR17458,
        PMA_ELECTRODE_PIR20485,
    };

    for (uint8_t i = 0; i < PMA_ELECTRODE_COUNT; i++)
    {
        printf("\r\n>>> Electrode %u/%u\r\n", (unsigned)(i + 1), (unsigned)PMA_ELECTRODE_COUNT);
        pma_dpv_scan_electrode(order[i]);
    }

    /* Disable TMUX after scan */
    tmux_disable();

    /* Disable DAC output */
    DAC_twi_output(DAC_OFF);

    g_scan_complete = true;

    printf("\r\n========================================\r\n");
    printf("DPV Scan Complete\r\n");
    for (uint8_t i = 0; i < PMA_ELECTRODE_COUNT; i++)
    {
        printf("Result %u: %s\r\n", (unsigned)(i + 1), g_result_strings[i]);
    }
    printf("========================================\r\n");
}

float pma_dpv_get_peak_ua(pma_electrode_t electrode)
{
    if (electrode >= PMA_ELECTRODE_COUNT)
    {
        return 0.0f;
    }
    return g_peaks_ua[electrode];
}

const char *pma_dpv_get_result_string(uint8_t index)
{
    if (index >= PMA_ELECTRODE_COUNT)
    {
        return NULL;
    }
    return g_result_strings[index];
}

bool pma_dpv_is_scan_complete(void)
{
    return g_scan_complete;
}
