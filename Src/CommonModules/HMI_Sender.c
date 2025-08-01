#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "usart.h"
#include "HMI_Sender.h"
#include "Handler.h"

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

void HMI_send_study_finish() {
    char str[] = {0XD1,0XA7,0XCF,0XB0,0XCD,0XEA,0XB3,0XC9,'\0'};
    HMI_send("b0.txt=\"%s\"", str);
}

void HMI_send_filter_type(FilterType type) {
    char lpstr[] = {0XC0,0XE0,0XD0,0XCD,0X3A,0XB5,0XCD,0XCD,0XA8,'\0'};
    char hpstr[] = {0XC0,0XE0,0XD0,0XCD,0X3A,0XB8,0XDF,0XCD,0XA8,'\0'};
    char bpstr[] = {0XC0,0XE0,0XD0,0XCD,0X3A,0XB4,0XF8,0XCD,0XA8,'\0'};
    char bsstr[] = {0XC0,0XE0,0XD0,0XCD,0X3A,0XB4,0XF8,0XD7,0XE8,'\0'};
    char *str;
    switch(type) {
        case LowPass: str = lpstr; break;
        case HighPass: str = hpstr; break;
        case BandPass: str = bpstr; break;
        case BandStop: str = bsstr; break;
    }
    HMI_send("t0.txt=\"%s\"", str);
}

