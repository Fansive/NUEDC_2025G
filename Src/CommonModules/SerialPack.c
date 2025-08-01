#include <stdio.h>
#include "MyMain.h"
#include <usart.h>
#include "SerialPack.h"
#include <stdarg.h>
#include <string.h>


#define SERIAL_SEND_PACK(tag, content) printf("<%s>", tag); content printf("</%s>", tag)

void SerialPack_send_input(float input_signal[], uint32_t fft_n){
    SERIAL_SEND_PACK("input",
        for (uint32_t i = 0; i < fft_n; i++)
            printf("%f ", input_signal[i]);
    );
}

void SerialPack_send_input_uint32(uint32_t input_signal[], uint32_t fft_n){
    SERIAL_SEND_PACK("input",
        for (uint32_t i = 0; i < fft_n; i++)
            printf("%d ", input_signal[i]);
    );
}

void SerialPack_send_input_uint16(uint16_t input_signal[], uint32_t fft_n){
    SERIAL_SEND_PACK("input",
        for (uint32_t i = 0; i < fft_n; i++)
            printf("%d ", input_signal[i]);
    );
}

int fputc(int ch, FILE* stream){
  HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 10);
  return ch;
}

void println(const char* format,...){
    char str[100];				//定义字符数组
    va_list arg;					//定义可变参数列表数据类型的变量arg
    va_start(arg, format);			//从format开始，接收参数列表到arg变量
    vsprintf(str, format, arg);	//使用vsprintf打印格式化字符串和参数列表到字符数组中
    va_end(arg);					//结束变量arg

    HAL_UART_Transmit(&huart1, (uint8_t *)str, strlen(str), 0xffff);
    const char newLine[] = {'\r', '\n'};
    HAL_UART_Transmit(&huart1, (uint8_t *)newLine, 2, 0xffff);
}

