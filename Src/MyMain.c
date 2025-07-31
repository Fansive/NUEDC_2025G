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


void MyMain(){
    println("ON");
    AD9959_Init();
    Handle_Init();
    HAL_TIM_Base_Start(&htim2); //用于测量时间

    Write_Amplitude(0, 1023);
    // Write_frequence(0, 320 *1000);    
    // Write_Amplitude(0, 1023);
    // Write_frequence(0, 300 * 1000);

    // for(int i = 1; i < 100; i++) {
    //     Write_frequence(0, i*1000);
    //     HAL_Delay(100);
    // }
    
    Command_StartRecv();
    while(1) {
        FrameType frame_type;
        if(Command_HasFrame(&frame_type))
            Handle_Commands(frame_type);
    }
     
}

