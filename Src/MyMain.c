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
#include "AD9959.H"
#include "dac.h"
#include "Command.h"
#include "Handler.h"
#include "Key.h"

uint16_t dac_table[1024];

void DAC_Gen() {
    HAL_TIM_Base_Start(&htim4);
    HAL_DAC_Start_DMA(&hdac1, DAC_CHANNEL_1, (uint32_t*)dac_table, sizeof(dac_table)/sizeof(dac_table[0]), DAC_ALIGN_12B_R);
}


void MyMain(){
    println("ON");
    AD9959_Init();
    Handle_Init();
    HAL_TIM_Base_Start(&htim2); //用于测量时间

    Write_Amplitude(0, 1023);
    Write_frequence(0, 6 *1000*1000);
    
    Command_StartRecv();
    while(1) {
        FrameType frame_type;
        if(Command_HasFrame(&frame_type))
            Handle_Commands(frame_type);
    }
     
}

