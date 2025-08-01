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

#define FTW_COEF 8.589934592

static uint32_t read_adc() {
    HAL_ADC_Start(&hadc2);
    HAL_ADC_PollForConversion(&hadc2, HAL_MAX_DELAY);
    return HAL_ADC_GetValue(&hadc2);
}

#define FB_SAMPLE_N 500
#define FREQ_DIFF_COEF 2.7777777f
#define STABLE_THD 0.1f
Sampler fb_sampler;
void Feedback_Start() {
    uint32_t fword = sample_and_find_freq() * FTW_COEF - 5;
    Write_RawFrequencyWord(1, fword);

    Sample_init(&fb_sampler, &hadc2, &htim1, fb_adc_buf, FB_SAMPLE_N);
    Sample_set_fs(&fb_sampler, 5000);
    while(1) {
        Sample_start(&fb_sampler);
        while(!fb_sampler.adc_finish);
        fb_sampler.adc_finish = 0;
        Sample_cast(&fb_sampler, imag);
        float freq_diff = calc_vpp(imag, FB_SAMPLE_N) * FREQ_DIFF_COEF;
        println("f_diff:%f", freq_diff);
        if(freq_diff < STABLE_THD)
            break;
        else {
            println("FREQ++");
            fword++;
            Write_RawFrequencyWord(1, fword);
        }
        HAL_Delay(10);
        // SerialPack_send_input(imag, FB_SAMPLE_N);

    }
}

