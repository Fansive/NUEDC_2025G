#pragma once
#include "Command.h"
#include "ADC_Sample.h"

typedef enum {
    LowPass, HighPass, BandPass, BandStop, UnknownFilter
} FilterType;

extern Sampler sampler;
 
void Handle_Commands(FrameType frameType);
void Handle_Init(void);
float calc_vpp(float buf[], uint32_t buf_len);
float *Handle_get_AFR(void);
uint16_t Handle_get_amp_word(float mv);


