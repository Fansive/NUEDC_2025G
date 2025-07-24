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
#include "HMI_Sender.h"
#include "RingBuffer.h"


uint8_t rx1_buf[50];
volatile uint8_t rx1_p = 0;
volatile uint8_t uart1_recv_cmd = 0;
uint8_t tx1_buf[200];

volatile uint8_t rx2_recv;
RingBuffer rb;

void MyMain(){
    println("ON");
    MCUI_RB_init(&rb);
     
    HAL_UART_Receive_IT(&huart1, rx1_buf, 1);
    HAL_UART_Receive_IT(&huart2, &rx2_recv, 1);
    while(1) {
        if(uart1_recv_cmd) {
            uart1_recv_cmd = 0;
            HAL_UART_Transmit(&huart2, rx1_buf, rx1_p, 1000);
            rx1_p = 0;
            HAL_UART_Receive_IT(&huart1, rx1_buf, 1);
        }
        uint32_t count = MCUI_RB_get_used(&rb);
        if(count > 0) {
            MCUI_RB_pop_bytes(&rb, tx1_buf, count);
            HAL_UART_Transmit(&huart1, tx1_buf, count, 1000);
        }
    }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        if(rx1_buf[rx1_p++] == '\n')
            uart1_recv_cmd = 1;
        else
            HAL_UART_Receive_IT(&huart1, rx1_buf + rx1_p, 1);
    }
    else if (huart->Instance == USART2) {
        MCUI_RB_push_byte(&rb, rx2_recv);
        HAL_UART_Receive_IT(&huart2, &rx2_recv, 1);
    }
}

const char response[] = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n<h1>Hello</h1>\r\n";
void HAL_GPIO_EXTI_Callback(uint16_t gpio_pin) {
    if(gpio_pin == GPIO_PIN_0) {
        HAL_UART_Transmit(&huart2, response, sizeof(response), 2000);
    }
}
