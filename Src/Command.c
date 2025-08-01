#include"MyMain.h"
#include"Command.h"

#define FRAME_HEAD_0 0XA0
#define FRAME_LEN_0 4
#define FRAME_HEAD_1 0XA1
#define FRAME_LEN_1 8
#define FRAME_HEAD_2 0XA2
#define FRAME_LEN_2 1
#define FRAME_HEAD_3 0XA3
#define FRAME_LEN_3 1


uint8_t Command_recv[100];
volatile static FrameType frame_type;
volatile static uint8_t has_frame = 0;
volatile static uint8_t frame_receiving = 0;

void Command_StartRecv() {
    HAL_UART_Receive_IT(&huart3, Command_recv, 1);
}

uint8_t Command_HasFrame(FrameType *frameType) {
    if(has_frame) {
        has_frame = 0;
        *frameType = frame_type;
        return 1;
    }
    return 0;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART3) {
        if(frame_receiving) {
            frame_receiving = 0;
            has_frame = 1;
            HAL_UART_Receive_IT(&huart3, Command_recv, 1);
            return;
        }

        if(Command_recv[0] == FRAME_HEAD_0) {
            frame_receiving = 1;
            frame_type = FRAME0;
            HAL_UART_Receive_IT(&huart3, Command_recv, FRAME_LEN_0);
        }
        else if(Command_recv[0] == FRAME_HEAD_1) {
            frame_receiving = 1;
            frame_type = FRAME1;
            HAL_UART_Receive_IT(&huart3, Command_recv, FRAME_LEN_1);
        }
        else if(Command_recv[0] == FRAME_HEAD_2) {
            frame_receiving = 1;
            frame_type = FRAME2;
            HAL_UART_Receive_IT(&huart3, Command_recv, FRAME_LEN_2);
        }
        else if(Command_recv[0] == FRAME_HEAD_3) {
            frame_receiving = 1;
            frame_type = FRAME3;
            HAL_UART_Receive_IT(&huart3, Command_recv, FRAME_LEN_3);
        }
        else {
            HAL_UART_Receive_IT(&huart3, Command_recv, 1);
        }
    }
    
}
