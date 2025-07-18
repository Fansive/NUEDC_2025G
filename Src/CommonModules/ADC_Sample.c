#include "ADC_Sample.h"
#include "tim.h"
#include "adc.h"

void Sample_init(Sampler *self, ADC_HandleTypeDef *hadc, TIM_HandleTypeDef *htim, uint16_t *dma_buf, uint32_t sample_count) {
    self->hadc = hadc;
    self->dma_buf = dma_buf;
    self->sample_count = sample_count;
    self->htim = htim;
    HAL_ADCEx_Calibration_Start(hadc, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED); //ADC校准
    HAL_TIM_Base_Start(self->htim);
}

void Sample_start(Sampler *self) {
    self->adc_finish = 0;
    HAL_ADC_Start_DMA(self->hadc, (uint32_t*)self->dma_buf, self->sample_count);
}

void Sample_cast(Sampler *self, float result[]) {
    for(int i = 0; i < self->sample_count; i++)
        result[i] = self->dma_buf[i] * 3.3 / 65535;
}

void Sample_stop_fromISR(Sampler *self) {
    HAL_ADC_Stop_DMA(self->hadc);
    self->adc_finish = 1;
}
// void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc) {
//     if(hadc->Instance == ADC1) {

//     }
// }