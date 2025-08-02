#pragma once
#include <stdint.h>

void MCUI_FFT_512(float real[], float imag[], const uint8_t M);
void MCUI_FFT_to_AFR_512(float real[], float imag[], const uint8_t M, float afr[]);

