#pragma once
#include "main.h"

typedef struct {
    ADC_HandleTypeDef *hadc;
    uint16_t *dma_buf;
    uint32_t sample_count;
    TIM_HandleTypeDef *htim;
    volatile uint8_t adc_finish;
} Sampler;

void Sample_init(Sampler *self, ADC_HandleTypeDef *hadc, TIM_HandleTypeDef *htim, uint16_t *dma_buf, uint32_t sample_count);
void Sample_start(Sampler *self);
void Sample_cast(Sampler *self, float result[]);
void Sample_stop_fromISR(Sampler *self);
float Sample_get_fs(Sampler *self);
void Sample_set_fs(Sampler *self, float new_fs);
