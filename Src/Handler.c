#include "Command.h"
#include "SerialPack.h"
#include "AD9959.H"
#include "ADC_Sample.h"
#include "adc.h"
#include "tim.h"


const float HS_table[] = {4.93227508308290,4.74410433346406,4.47217807823675,4.15780015056108,3.83413348996084,3.52230180881378,3.23319613837758,2.97089469513613,2.73559881445450,2.52559276686605,2.33838751976253,2.17132777173861,2.02188476180857,1.88777796782012,1.76700902335968,1.65785365895046,1.55883581838246,1.46869617055799,1.38636086310795,1.31091304749564,1.24156803282092,1.17765212139967,1.11858482522085,1.06386403582783,1.01305370372980,0.965773616246349,0.921690913836483,0.880513039392942,0.841981865854494,0.805868792169299};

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
    println("hs:%f", hs);
    return get_amp_word(amp / hs / 8);
}

void Handle_Init(void) {
    Sample_init(&sampler, &hadc1, &htim1, adc_buf, FFT_N);
    Sample_set_fs(&sampler, 2*1000*1000);
    println("fs:%f", Sample_get_fs(&sampler));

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
    int32_t freq = p[0], amp = p[1];
    Write_frequence(0, freq);
    Write_Amplitude(0, get_HsOut_amp_word(freq, amp));
    println("F1:%d %d", *(int32_t*)Command_recv, *(int32_t*)(Command_recv+4));
}

static void Handle_Frame2() {
    Sample_start(&sampler);
    while(1) {
        if(sampler.adc_finish) {
            sampler.adc_finish = 0;
            Sample_cast(&sampler, adc_res);
            SerialPack_send_input(adc_res, FFT_N);
        }
    }
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc) {
    if(hadc->Instance == ADC1) {
        Sample_stop_fromISR(&sampler);
    }
}

