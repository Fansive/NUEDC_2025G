#include "Command.h"
#include "SerialPack.h"
#include "AD9959.H"
#include "ADC_Sample.h"
#include "adc.h"
#include "tim.h"
#include "MI_Algorithm.h"
#include "Key.h"

const float HS_table[] = {5.0291,4.779,4.5303,4.1978,3.8653,3.5328,3.2834,3.0341,2.7847,2.6184,2.4106,2.2444,2.0567,1.932,1.8074,1.7243,1.5996,1.5165,1.442,1.373,1.3044,1.25,1.1841,1.1426,1.0541,1.0387,0.95,0.922,0.881,0.84};

static void Handle_Frame0(void);
static void Handle_Frame1(void);
static void Handle_Frame2(void);

#define FFT_N 1024
Sampler sampler;
uint16_t adc_buf[FFT_N];
float adc_res[FFT_N];

static uint16_t get_amp_word(float mv) {
    return mv * 1024 / 540;
}

static uint16_t get_HsOut_amp_word(int32_t freq, int32_t amp) {
    float hs = HS_table[(freq+50)/100 - 1];
    return get_amp_word(100 * amp / hs / 8);
}

static int float_cmp(float a, float b) {
    return a > b;
}
MI_DECLARE_SORT(float, float_cmp)
static float calc_vpp(float buf[], uint32_t buf_len) {
    MI_sort_float(buf, buf_len);
    // SerialPack_send_input(buf, buf_len);
    float vpp_max = 0, vpp_min = 0;
    for(int i = 0; i < 20; i++) {
        vpp_min += buf[i];
        vpp_max += buf[buf_len - 1 - i];
    }
    return (vpp_max - vpp_min) / 20;
}

void Handle_Init(void) {
    Sample_init(&sampler, &hadc1, &htim1, adc_buf, FFT_N);

}

void Handle_Commands(FrameType frameType) {
    switch(frameType) {
        case FRAME0: Handle_Frame0(); break;
        case FRAME1: Handle_Frame1(); break;
        case FRAME2: Handle_Frame2(); break;
    }
}

static void Handle_Frame0() {
    int32_t freq = *(int32_t*)Command_recv;
    Write_frequence(0, freq);
    Write_Amplitude(0, get_amp_word(400));
    println("Frame0:%d", freq);
}   

static void Handle_Frame1() {
    int32_t *p = (int32_t*)Command_recv;
    int32_t freq = p[0 ], amp = p[1];
    Write_frequence(0, freq);
    Write_Amplitude(0, get_HsOut_amp_word(freq, amp));
    println("F1:%d %d", *(int32_t*)Command_recv, *(int32_t*)(Command_recv+4));
}

float afr[2600];
uint32_t afr_p = 0;
static void Handle_Frame2() {
    Write_frequence(0, 1000);
    println("Start Learning...");
    Sample_set_fs(&sampler, 4000);
    Sample_start(&sampler);
    for(uint32_t i = 1200; i <= 500 * 1000 + 200; i += 200) {
        while(!sampler.adc_finish); sampler.adc_finish = 0;
        Write_frequence(0, i);
        Sample_cast(&sampler, adc_res);
        Sample_set_fs(&sampler, i * 4);
        Sample_start(&sampler);
        float vpp = calc_vpp(adc_res, FFT_N); //此处计算的vpp是上一轮采样得到的
        afr[afr_p++] = vpp;
        println("VPP:%f", vpp);
        // Key_Wait(0);
    }
    SerialPack_send_input(afr, afr_p);
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc) {
    if(hadc->Instance == ADC1) {
        Sample_stop_fromISR(&sampler);
    }
}


