#include"main.h"

static volatile uint8_t key_down[4];

uint8_t Key_Get(uint8_t key) {
    if(key_down[key]) {
        key_down[key] = 0;
        return 1;
    }
    return 0;
}

void Key_Wait(uint8_t key) {
    while(!key_down[key]);
    key_down[key] = 0;
}

void HAL_GPIO_EXTI_Callback(uint16_t gpio_pin) {
    switch(gpio_pin) {
        case GPIO_PIN_0: key_down[0] = 1; break;
        case GPIO_PIN_1: key_down[1] = 1; break;
        case GPIO_PIN_2: key_down[2] = 1; break;
        case GPIO_PIN_3: key_down[3] = 1; break;
    }
}

