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

//该函数获取的实际上是触发ADC采样的定时器频率,定时器频率不能给的太高(必须<=ADC采样频率)
float Sample_get_fs(Sampler *self) {
    TIM_TypeDef *inst = self->htim->Instance;
    uint32_t tim_clk;
    if(inst == TIM1 || inst == TIM8 || inst == TIM15 || inst == TIM16 || inst == TIM17)
        tim_clk = HAL_RCC_GetPCLK2Freq() * 2;
    else  
        tim_clk = HAL_RCC_GetPCLK1Freq() * 2;
    return 1.0 * tim_clk / (inst->PSC+1) / (inst->ARR+1);
}

//定时器经预分频后的频率: 4MHz
#define TIM_FREQ_PSC (4*1000*1000)
void Sample_set_fs(Sampler *self, float new_fs) {
    __HAL_TIM_DISABLE(self->htim);
    __HAL_TIM_SET_AUTORELOAD(self->htim, TIM_FREQ_PSC/new_fs - 1);
    __HAL_TIM_ENABLE(self->htim);
}

// void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc) {
//     if(hadc->Instance == ADC1) {

//     }
// }
