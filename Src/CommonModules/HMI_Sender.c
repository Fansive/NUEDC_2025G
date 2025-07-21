#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "usart.h"
#include "HMI_Sender.h"

#define HUART huart3
char hmi_command_buf[100];

void HMI_send(const char *format, ...) {
    va_list arg;
    va_start(arg, format);
    vsprintf(hmi_command_buf, format, arg);
    va_end(arg);
    const uint8_t hmi_frame_tail[3] = {0xff, 0xff, 0xff};
    HAL_UART_Transmit(&HUART, (const uint8_t *) hmi_command_buf, strlen(hmi_command_buf), 2000);
    HAL_UART_Transmit(&HUART, hmi_frame_tail, 3, 1000);
}

