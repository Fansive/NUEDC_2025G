#include "HMI_Sender.h"
#include "Command.h"
#include "SerialPack.h"
#include "AD9959.H"
#include "ADC_Sample.h"
#include "adc.h"
#include "tim.h"
#include "MI_Algorithm.h"
#include "Key.h"
#include "string.h"
#include "Handler.h"
#include "MI_Util.h"
#include "Feedback.h"
#include "FFT_512.h"

const float HS_table[] = {5.0291,4.779,4.5303,4.1978,3.8653,3.5328,3.2834,3.0341,2.7847,2.6184,2.4106,2.2444,2.0567,1.932,1.8074,1.7243,1.5996,1.5165,1.442,1.373,1.3044,1.25,1.1841,1.1426,1.0541,1.0387,0.95,0.922,0.881,0.84};

static void Handle_Frame0(void);
static void Handle_Frame1(void);
static void Handle_Frame2(void);

#define FFT_N 512
Sampler sampler;
uint16_t adc_buf[FFT_N];
float adc_res[FFT_N];

#define AFR_CAPACITY 2600
float afr[AFR_CAPACITY];
float afr_temp[AFR_CAPACITY];
uint32_t afr_p = 0;

uint16_t Handle_get_amp_word(float mv) {
    if(mv > 540) return 1023;
    else if(mv < 0) return 0;
    return mv * 1024 / 540;
}

static uint16_t get_HsOut_amp_word(int32_t freq, int32_t amp) {
    float hs = HS_table[(freq+50)/100 - 1];
    return Handle_get_amp_word(100 * amp / hs / 8);
}

static int float_cmp(float a, float b) {
    return a > b;
}
MI_DECLARE_SORT(float, float_cmp)
float calc_vpp(float buf[], uint32_t buf_len) {
    MI_sort_float(buf, buf_len);
    // SerialPack_send_input(buf, buf_len);
    float vpp_max = 0, vpp_min = 0;
    for(int i = 0; i < 8; i++) {
        vpp_min += buf[i];
        vpp_max += buf[buf_len - 1 - i];
    }
    return (vpp_max - vpp_min) / 8;
}

#define WINDOW 4
#define WINDOW_MID ((WINDOW-1)/2)
static void median_filter(float afr[], float dst[], uint32_t afr_len) {
    memcpy(dst, afr, sizeof(float)*afr_len);
    float sort_buf[WINDOW];
    for(uint32_t i = WINDOW_MID; i < afr_len - 1 - WINDOW_MID; i++) {
        memcpy(sort_buf, afr + i - WINDOW_MID, sizeof(float)*WINDOW);
        MI_sort_float(sort_buf, WINDOW);
        dst[i] = WINDOW % 2 ? sort_buf[WINDOW_MID] : (sort_buf[WINDOW_MID] + sort_buf[WINDOW_MID+1])/2;
    }
}
static void mean_filter(float afr[], float dst[], uint32_t afr_len) {
    const int wnd = 5;
    float sum = 0;
    memcpy(dst, afr, sizeof(float)*afr_len);
    for(int i = 0; i < afr_len; i++) {
        sum += afr[i];
        if(i >= wnd) sum -= afr[i - wnd];
        if(i >= wnd - 1) 
            dst[i - wnd/2] = sum/wnd;
    }
}

#define HIGH_FREQ_VPP_THD 0.05f
static void extra_judge(FilterType *type) {
    if(*type == BandPass || *type == BandStop) return;
    uint32_t freqs_MHz[] = {4, 5, 6, 7, 8};
    Sample_set_fs(&sampler, 2*1000*1000);
    float sum_vpp = 0;
    for(int i = 0; i < MI_LEN(freqs_MHz); i++) {
        Write_frequence(0, freqs_MHz[i]);
        HAL_Delay(1);
        Sample_start(&sampler);
        while(!sampler.adc_finish); sampler.adc_finish = 0;
        Sample_cast(&sampler, adc_res);
        float vpp = calc_vpp(adc_res, FFT_N);
        sum_vpp += vpp;
        println("%dMHz_VPP:%f", freqs_MHz[i], vpp);
        // SerialPack_send_input(adc_res, FFT_N);
        // Key_Wait(0);
    }
    uint8_t hf_gained = sum_vpp/MI_LEN(freqs_MHz) > HIGH_FREQ_VPP_THD;
    if(*type == LowPass && hf_gained) *type = BandStop;
    else if(*type == HighPass && !hf_gained) *type = BandPass;
}
typedef enum {
    UP, DOWN, NONE
} Trend;
static FilterType judge_by_trend(Trend trends[2]) {
    FilterType type;
    if(trends[0] == UP && trends[1] == UP)
        type = BandPass;
    else if(trends[0] == DOWN && trends[1] == DOWN)
        type = BandStop;
    else if(trends[0] == UP && trends[1] == DOWN)
        type = HighPass;
    else if(trends[0] == DOWN && trends[1] == UP)
        type = LowPass;
    else
        type = UnknownFilter;
    extra_judge(&type);
    switch(type) {
        case LowPass: println("<Filter>:Lowpass"); break;
        case HighPass: println("<Filter>:Highpass"); break;
        case BandPass: println("<Filter>:Bandpass"); break;
        case BandStop: println("<Filter>:BandStop"); break;
        case UnknownFilter: println("<Filter>:Unknown"); break;
    }
    return type;
}

#define DIFF_THD 0.0005f
#define CNT_THD 15
static FilterType judge_filter_type(float afr[], uint32_t afr_len) {
    Trend trends[2] = {NONE, NONE};
    int32_t up_cnt = 0, down_cnt = 0;
    int i;
    for(i = 1; i < afr_len; i++) {
        float diff = afr[i] - afr[i-1];
        if(fabs(diff) < DIFF_THD)
            continue;
        up_cnt += afr[i] > afr[i-1];
        down_cnt += afr[i] < afr[i-1];
        if(up_cnt - down_cnt >= CNT_THD) {
            trends[0] = UP;
            break;
        }
        else if(down_cnt - up_cnt >= CNT_THD) {
            trends[0] = DOWN;
            break;
        }
        printf("(%d,%d)", up_cnt, down_cnt);
    }
    println("LEFT:(%d)", i);
    up_cnt = down_cnt = 0;
    for(i = afr_len - 2; i >= 0; i--) {
        float diff = afr[i] - afr[i+1];
        if(fabs(diff) < DIFF_THD)
            continue;
        up_cnt += afr[i] > afr[i+1];
        down_cnt += afr[i] < afr[i+1];
        if(up_cnt - down_cnt >= CNT_THD) {
            trends[1] = UP;
            break;
        }
        else if(down_cnt - up_cnt >= CNT_THD) {
            trends[1] = DOWN;
            break;
        }
        printf("(%d,%d)", up_cnt, down_cnt);
    }
    println("RIGHT:(%d)", i);

    return judge_by_trend(trends);
}

void Handle_Init(void) {
    Sample_init(&sampler, &hadc1, &htim1, adc_buf, FFT_N);

}

void Handle_Commands(FrameType frameType) {
    switch(frameType) {
        case FRAME0: Handle_Frame0(); break;
        case FRAME1: Handle_Frame1(); break;
        case FRAME2: Handle_Frame2(); break;
        case FRAME3: Feedback_Start(); break;
    }
}

static void Handle_Frame0() {
    int32_t freq = *(int32_t*)Command_recv;
    Write_frequence(0, freq);
    Write_Amplitude(0, Handle_get_amp_word(400));
    println("Frame0:%d", freq);
}   

static void Handle_Frame1() {
    int32_t *p = (int32_t*)Command_recv;
    int32_t freq = p[0 ], amp = p[1];
    Write_frequence(0, freq);
    Write_Amplitude(0, get_HsOut_amp_word(freq, amp));
    println("F1:%d %d", *(int32_t*)Command_recv, *(int32_t*)(Command_recv+4));
}

uint32_t get_fs_ratio(uint32_t freq) {
    if(freq < 150*1000) return 10;
    else if(freq < 200*1000) return 8;
    else if(freq < 300 * 1000) return 6;
    else return 4;
}

uint16_t in_adc_buf[FFT_N];


static void Handle_Frame2() {
    Write_frequence(0, 200);
    println("Start Learning...");
    Sampler in_sampler;
    Sample_init(&in_sampler, &hadc2, &htim1, in_adc_buf, FFT_N);
    Sample_set_fs(&in_sampler, 2000);

    Sample_set_fs(&sampler, 2000);
    Sample_start(&sampler);
    for(uint32_t i = 400; i <= 500 * 1000 + 200; i += 200) {
        while(!sampler.adc_finish); sampler.adc_finish = 0;

        Write_frequence(0, i);
        Sample_cast(&sampler, adc_res);
        float new_fs = i * get_fs_ratio(i);
        Sample_set_fs(&sampler, new_fs);
        Sample_start(&sampler);
        float vpp = calc_vpp(adc_res, FFT_N); //此处计算的vpp是上一轮采样得到的
        afr[afr_p++] = vpp;

        // SerialPack_send_input(adc_res, FFT_N);
        // println("VPP:%f", vpp);
        // Key_Wait(0);
    }
    if(sampler.adc_finish) 
        sampler.adc_finish = 0;
    
    median_filter(afr, afr_temp, afr_p);
    SerialPack_send_input(afr_temp, afr_p);
    // Key_Wait(0);
    // mean_filter(afr_temp, afr, FFT_N);
    // SerialPack_send_input(afr, afr_p);
    // Key_Wait(0);
    FilterType type = judge_filter_type(afr_temp, afr_p);
    HMI_send_filter_type(type == UnknownFilter ? LowPass : type);
    HMI_send_study_finish();
}

float *Handle_get_AFR() {
    return afr_temp;
}

extern Sampler fb_sampler;
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc) {
    if(hadc->Instance == ADC1) {
        Sample_stop_fromISR(&sampler);
    }
    else if(hadc->Instance == ADC2) {
        Sample_stop_fromISR(&fb_sampler);
    }
}


