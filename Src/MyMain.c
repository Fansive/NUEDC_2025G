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
Sampler sampler;
uint8_t rdy = 0;

uint16_t adc_buf[1024];
float adc_result[1024];

void MyMain(){
    HAL_UART_Receive_IT(&huart3, rx_buf, 1);
    Sample_init(&sampler, &hadc1, &htim1, adc_buf, 1024);
    Sample_start(&sampler);
    println("start");
    while(!sampler.adc_finish);
    println("end");
    Sample_cast(&sampler, adc_result);
    SerialPack_send_input(adc_result, 1024);
    HAL_Delay(1000);
    Sample_start(&sampler);
    while(!sampler.adc_finish);
    SerialPack_send_input(adc_result, 1024);

    // filter_fir()

    HAL_Delay(100);//上电延时,确保串口屏初始化完成
    sprintf(hmi_inst_buf, "addt 1,0,200");
    hmi_send();
    uint8_t buf[200];
    for(int i = 0; i < 200; i++) {
        buf[i] = 128;
    }
    HAL_Delay(50);
    HAL_UART_Transmit(&huart3, buf, 200, 1000);
    while(1) {
        
    }
    while(1) {
        if(rx_flag) {
            printf("RECV:%d ", rx_buf[0]);
            rx_flag = 0;
        }
    }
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

    }
}
