#pragma once
#include<stdint.h>

void MCUI_FFT(float real[], float imag[], const uint8_t M);
void MCUI_RFFT(float real[],float imag[], uint8_t M);
void MCUI_FFT_to_AFR(float real[], float imag[], const uint8_t M, float afr[]);

