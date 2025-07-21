#pragma once
#include <stdint.h>

void filter_fir(float *in_buf, float *out_buf);
void MI_FIR_filter(float in_buf[], float out_buf[], float coef[], float fir_state[], uint32_t num_tap, uint32_t block_size);
