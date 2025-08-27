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

typedef enum {
    Sine, Square, Others
} WaveType;

static uint32_t AFR_freq_to_idx(float freq, float fs, uint32_t fft_n) {
    return freq / fs * fft_n;
}
static float AFR_idx_to_freq(uint32_t idx, float fs, uint32_t fft_n) {
    return idx * fs / fft_n;
}

static uint32_t find_max_freq(float afr[], uint32_t afr_len) {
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

static float find_peak(float afr[], uint32_t idx, uint32_t off) {
    float max_f = -100;
    for(int i = idx - off; i <= idx + off; i++)
        max_f = MI_MAX(max_f, afr[i]);
    return max_f;
}

const float a3_ratio_table[] = {
    0.104f, 0.204f, 0.294f, 0.371f, 0.434f, 0.482f, 0.513f, 0.527f, 0.525f
};

// A5/A1（第五次谐波幅度与基波比值）
const float a5_ratio_table[] = {
    0.063f, 0.120f, 0.170f, 0.212f, 0.244f, 0.267f, 0.280f, 0.284f, 0.279f
};

int get_duty_cycle(float f1, float f3, float f5) {
    float f3_f1 = f3/f1, f5_f1 = f5/f1;
    float min_diff = 999;
    int duty_cycle_idx;
    for(int i = 0; i < MI_LEN(a3_ratio_table); i++) {
        float diff = fabs(f3_f1 - a3_ratio_table[i]) + fabs(f5_f1 - a5_ratio_table[i]);
        if(diff < min_diff) {
            min_diff = diff;
            duty_cycle_idx = i;
        }
    }
    return duty_cycle_idx * 5 + 10;
}

static WaveType judge_wave_type(uint32_t max_freq, uint32_t afr_len) {
    Sample_set_fs(&sampler, 2 * 1000 * 1000);
    Sample_start(&sampler);
    while(!sampler.adc_finish); 
    sampler.adc_finish = 0;

    Sample_cast(&sampler, real);
    memset(imag, 0, FB_N * sizeof(float));
    MCUI_FFT(real, imag, FB_M);
    MCUI_FFT_to_AFR(real, imag, FB_M, real);
    real[0] = 0;
    
    
    float fs = Sample_get_fs(&sampler);
    uint32_t f_1x_idx = AFR_freq_to_idx(max_freq, fs, FB_N);
    uint32_t f_3x_idx = AFR_freq_to_idx(3 * max_freq, fs, FB_N);
    uint32_t f_5x_idx = AFR_freq_to_idx(5 * max_freq, fs, FB_N);
    float f_1x = find_peak(real, f_1x_idx, 5);
    float f_3x = find_peak(real, f_3x_idx, 5);
    float f_5x = find_peak(real, f_5x_idx, 5);
    float ratio = (f_3x + f_5x) / f_1x;
    println("1x:%f 3x:%f 5x:%f Ratio:%f",f_1x, f_3x, f_5x, ratio);
    println("##3x:%f 5x:%f ", f_3x/f_1x, f_5x/f_1x);

    if(ratio > 0.15) {
        println("DUTY_CYCLE:%d%%", get_duty_cycle(f_1x, f_3x, f_5x));
        return Square;
    }
    return Sine;
    // SerialPack_send_input(real, FB_N/2);
}

static uint32_t find_freq_signal_type(WaveType *wave_type) {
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

    uint32_t max_f = find_max_freq(real, FB_N / 2);
    // *wave_type = judge_wave_type(max_f, FB_N / 2);
    *wave_type = Sine;
    char *wtype = "Others";
    if(*wave_type == Sine) wtype = "Sine";
    else if(*wave_type == Square) wtype = "Square";
    println("max_f:%d wave_type:%s", max_f, wtype);
    return max_f;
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
    Write_Amplitude(channel, Handle_get_amp_word(afr[freq/200 - 1] * 250 * 2));
}

void Feedback_Sine(uint32_t in_freq);
void Feedback_Square(uint32_t in_freq);


#define TIM2_TIME_MS (__HAL_TIM_GetCounter(&htim2)/(200.0*1000))
void Feedback_Start() {
    __HAL_TIM_SetCounter(&htim2, 0);
    WaveType wave_type = Sine;
    uint32_t in_freq = find_freq_signal_type(&wave_type);

    if(wave_type == Sine)
        Feedback_Sine(in_freq);
    else if(wave_type == Square)
        Feedback_Square(in_freq);
    HMI_send("tsw b2,1");
}

void Feedback_Sine(uint32_t in_freq) {
    set_amp_by_AFR(0, in_freq);
    uint32_t fword = in_freq * FTW_COEF - 5;
    println("IN_FREQ:%d fword:%d", in_freq, fword);
    Write_RawFrequencyWord(0,  fword);
    HAL_Delay(20);

    Sample_init(&fb_sampler, &hadc2, &htim1, fb_adc_buf, FB_SAMPLE_N);
    Sample_set_fs(&fb_sampler, 5000);
    uint32_t stable_cnt = 0;
    while(1) {
        if(TIM2_TIME_MS > 4500) {
            Write_RawFrequencyWord(0, in_freq * FTW_COEF);
            set_amp_by_AFR(0, in_freq);
            return;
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
            Write_RawFrequencyWord(0,  fword);
        }
        HAL_Delay(20);
    }
    println("Finish in %f", __HAL_TIM_GetCounter(&htim2)/(200.0*1000*1000));
}


/*方波部分*/

void DAC_output(float freq, int am, int phase, char seq)
{
    uint8_t DAC_output_data [9];
    freq /= 10 * 1000;
    uint32_t freq_temp = freq * 859001;
    for(int i = 0; i < 4; i++)
    {
        DAC_output_data[3-i] = freq_temp & 0xff;
        freq_temp = freq_temp >> 8;
    }
    DAC_output_data[5] = am & 0xff;
    am = am >> 8;
    DAC_output_data[4] = am & 0xff;

    if(seq % 2 == 0) {
        phase += 32768;
    }
    phase %= 65536;
    DAC_output_data[7] = phase & 0xff;
    phase = phase >> 8;
    DAC_output_data[6] = phase & 0xff;
    DAC_output_data[8] = seq;

    uint8_t head = 0x5A;
    HAL_UART_Transmit(&huart5, &head, 1, 1000);
    HAL_UART_Transmit(&huart5,DAC_output_data,9,1000);
    HAL_UART_Transmit(&huart1, &head, 1, 1000);
    HAL_UART_Transmit(&huart1,DAC_output_data,9,1000);
}

uint16_t get_phase_word(uint8_t amp_neg ,float phase) {
    if(amp_neg)
        phase += 180;
    while(phase < -360) phase += 360;
    while(phase > 360) phase -= 360;
    return phase * 182.04;
}

const float square_45_amp[] = {.1262, .1551, .0733, .0060, -.047, -.0773, -.124, -.1563, -.129, -.0813};
const uint16_t square_45_phase[] = {50778, 36036, 21294, 39312, 24570, 9828, 60606, 45864, 31122, 16380};
void Feedback_Square(uint32_t in_freq) {

    for(int i = 1; i <= 10; i++) {
        float amp = square_45_amp[i - 1];
        uint16_t phase = square_45_phase[i - 1];
        uint16_t phase_word = get_phase_word(amp < 0, phase);
        DAC_output(10*1000 * i, fabs(amp)*1024/2, phase_word, i);
    }
}
