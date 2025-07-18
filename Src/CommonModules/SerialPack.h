#pragma once
#include <stdio.h>
#include <stdint.h>

void SerialPack_send_input(float input_signal[], uint32_t fft_n);
void println(const char* format,...);
