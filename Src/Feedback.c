#include "HMI_Sender.h"
#include "MI_Util.h"
#include "Key.h"
#include "string.h"
#include "tim.h"
#include "SerialPack.h"
#include "FFT.h"
#include "Handler.h"
#include "AD9959.H"
#include "adc.h"

#define FB_M 12
#define FB_N (1<<12)
static uint16_t fb_adc_buf[FB_N];
static float real[FB_N], imag[FB_N]; 

static uint32_t find_freq(float afr[], uint32_t afr_len) {
    float max_amp = -100;
    uint32_t max_idx;
    for(int i = 2; i < afr_len; i++) {
        if(afr[i] > max_amp) {
            max_amp = afr[i];
            max_idx = i;
        }
    }
    float freq = max_idx * Sample_get_fs(&sampler) / (2 * afr_len);
    return ((int)(freq + 100)) / 200 * 200;
}

static uint32_t sample_and_find_freq() {
    sampler.dma_buf = fb_adc_buf;
    sampler.sample_count = FB_N;
    sampler.adc_finish = 0;
    Sample_set_fs(&sampler, 200 * 1000);
    Sample_start(&sampler);
    
    while(!sampler.adc_finish); 
    sampler.adc_finish = 0;
    Sample_cast(&sampler, real);
    memset(imag, 0, FB_N * sizeof(float));
    MCUI_FFT(real, imag, FB_M);
    MCUI_FFT_to_AFR(real, imag, FB_M, real);
    return find_freq(real, FB_N / 2);
}


#define FTW_COEF (8.589934592 * 5)
#define FB_SAMPLE_N 500
#define FREQ_DIFF_COEF (2.7777777f * 1.2)
#define STABLE_THD 0.024f
Sampler fb_sampler;
extern void MI_sort_float(float *buf, int n);

float fb_get_vpp(float *buf, uint32_t len) {
    float vmax = 0, vmin = 0;
    const int skip = 30, avg_cnt = 20;
    for(int i = skip; i < skip + avg_cnt; i++)
        vmin += buf[i];
    for(int i = len - 1 - skip; i > len - 1 - skip - avg_cnt; i--)
        vmax += buf[i];
    return (vmax - vmin) / avg_cnt;
}
void set_amp_by_AFR(uint8_t channel, uint32_t freq) {
    float *afr = Handle_get_AFR();
    println("AFR_COEF: %f", afr[freq/200 - 1]);
    Write_Amplitude(channel, Handle_get_amp_word(afr[freq/200 - 1] * 250));
}
#define TIM2_TIME_MS (__HAL_TIM_GetCounter(&htim2)/(200.0*1000))
void Feedback_Start() {
    __HAL_TIM_SetCounter(&htim2, 0);
    uint32_t in_freq = sample_and_find_freq(); 
    set_amp_by_AFR(1, in_freq);
    uint32_t fword = in_freq * FTW_COEF - 5;
    Write_RawFrequencyWord(1, fword);
    HAL_Delay(20);

    Sample_init(&fb_sampler, &hadc2, &htim1, fb_adc_buf, FB_SAMPLE_N);
    Sample_set_fs(&fb_sampler, 5000);
    uint32_t stable_cnt = 0;
    while(1) {
        if(TIM2_TIME_MS > 4000) {
            //TODO
        }
        Sample_start(&fb_sampler);
        while(!fb_sampler.adc_finish);
        fb_sampler.adc_finish = 0;
        Sample_cast(&fb_sampler, imag);

        memcpy(real, imag, FB_SAMPLE_N * sizeof(float));
        MI_sort_float(real, FB_SAMPLE_N);
        float freq_diff = fb_get_vpp(real, FB_SAMPLE_N);
        
        println("f_diff:%f", freq_diff);
        if(freq_diff < STABLE_THD) {
            stable_cnt++;
            if(stable_cnt == 3)
                break;
        }
        else {
            stable_cnt = 0;
            println("FREQ++");
            fword++;
            Write_RawFrequencyWord(1, fword);
        }
        HAL_Delay(20);
    }
    set_amp_by_AFR(2, in_freq);
    Write_RawFrequencyWord(2, fword);
    println("Finish in %f", __HAL_TIM_GetCounter(&htim2)/(200.0*1000*1000));
    
}

