#pragma once
#include"usart.h"

typedef enum {
    FRAME0, FRAME1, FRAME2, FRAME3
} FrameType; 

extern uint8_t Command_recv[100];

void Command_StartRecv(void);
uint8_t Command_HasFrame(FrameType *frameType);
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);
