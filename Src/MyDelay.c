#include "MyMain.h"
#include "core_cm7.h"

static uint32_t ticks_per_us = 0;
void MyDelay_init(void) {
    ticks_per_us = 2 * HAL_RCC_GetHCLKFreq() / 1000000;
}

//us值 <= (2^32-1) / (HCLK/10^6)
//例如,HCLK = 480MHz, us <= 8,947,848
void MyDelay_us(uint32_t us)
{
    uint32_t start = SysTick->VAL;
    uint32_t ticks_target = us * ticks_per_us;
    uint32_t elapsed = 0;

    while (elapsed < ticks_target)
    {
        uint32_t current = SysTick->VAL;
        if (start >= current)
            elapsed += start - current;
        else
            elapsed += start + (SysTick->LOAD - current);  // 计数器溢出情况
        start = current;
    }
}
