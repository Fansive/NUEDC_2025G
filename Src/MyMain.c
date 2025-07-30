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


volatile uint8_t key0 = 0;
void MyMain(){
    println("ON");
    AD9959_Init();
    Handle_Init();

    Write_frequence(0, 500*1000);
    Write_Amplitude(0, 300);
    
    Command_StartRecv();
    while(1) {
        FrameType frame_type;
        if(Command_HasFrame(&frame_type))
            Handle_Commands(frame_type);
    }
     
}


void HAL_GPIO_EXTI_Callback(uint16_t gpio_pin) {
    if(gpio_pin == GPIO_PIN_0) {
        key0 = 1;
    }
}
