#include "MyMain.h"
#include <usart.h>
#include "MyDelay.h"
#include "tim.h"
#include "SerialPack.h"
#include <string.h>
#include "Filter.h"
#include "FFT.h"
#include "adc.h"
#include "ADC_Sample.h"

uint8_t rx_buf[1];
uint8_t rx_flag = 0;
char hmi_inst_buf[100];

void hmi_send() {
    const uint8_t hmi_frame_tail[3] = {0xff, 0xff, 0xff};
    HAL_UART_Transmit(&huart3, hmi_inst_buf, strlen(hmi_inst_buf), 2000);
    HAL_UART_Transmit(&huart3, hmi_frame_tail, 3, 1000);
}

#define FFT_N 1024
Sampler sampler;
uint16_t adc_buf[FFT_N];
float adc_result[FFT_N];
float fir_result[FFT_N];
volatile uint8_t key=0;

void MyMain(){
    Sample_init(&sampler, &hadc1, &htim1, adc_buf, FFT_N);
    Sample_start(&sampler);
    while(!sampler.adc_finish);
    Sample_cast(&sampler, adc_result);
    SerialPack_send_input(adc_result, FFT_N);
    while(!key);
    filter_fir(adc_result, fir_result);
    SerialPack_send_input(fir_result, FFT_N);
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc) {
    if(hadc->Instance == ADC1) {
        Sample_stop_fromISR(&sampler);
    }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART3)  // 判断哪个串口
    {
        rx_flag = 1;
        HAL_UART_Receive_IT(&huart3, rx_buf, 1);
    }
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if(GPIO_Pin == GPIO_PIN_0) {
        key = 1;
    }
}
