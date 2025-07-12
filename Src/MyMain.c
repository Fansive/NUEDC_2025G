#include "MyMain.h"
#include <usart.h>
#include "MyDelay.h"
#include "tim.h"
#include "Serial.h"

 #define TIM_FREQ 230400000.0
 volatile int32_t cap0[100], cap1[100];
 volatile uint32_t cap0_p = 0, cap1_p = 0;

float get_phase(int32_t cnt, uint32_t freq) {
    float val = cnt / TIM_FREQ * freq * 360;
    if(val > 180) val = 360 - val;
    else if(val < -180) val = 360 + val;
    if(val > 1000 || val < -1000)
        printf("CNT:%d\t", cnt);
    return val;
}

void MyMain(){
    HAL_TIM_IC_Stop_IT(&htim2, TIM_CHANNEL_1);
    HAL_TIM_IC_Stop_IT(&htim2, TIM_CHANNEL_2);

    htim2.Instance->CCER |= (TIM_CCER_CC1E | TIM_CCER_CC2E);
    __HAL_TIM_ENABLE_IT(&htim2, TIM_IT_CC1 | TIM_IT_CC2);
    htim2.Instance->CNT = 0;
    __HAL_TIM_ENABLE(&htim2);  // 启动定时器

    println("SERIAL ON");
    while(1) {
        if(cap0_p >= 100 && cap1_p >= 100) {
            float total_phase = 0;
            for(int i = 0; i < 100; i++)
                total_phase += get_phase(cap1[i]-cap0[i], 200 * 1000);
            println("delta phase: %f", total_phase/100);
            while(1);
        }
    }
    
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM2) {
        if(htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1) {
            uint32_t captureValue = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
            if(cap0_p < 100)
                cap0[cap0_p++] = captureValue;
        }
        else if(htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2) {
            uint32_t captureValue = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);
            if(cap1_p < 100)
                cap1[cap1_p++] = captureValue;
        }

    }
}
 