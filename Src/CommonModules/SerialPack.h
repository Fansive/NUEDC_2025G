#pragma once
#include <stdio.h>
#include <stdint.h>

void SerialPack_send_input(float input_signal[], uint32_t fft_n);
void SerialPack_send_input_uint32(uint32_t input_signal[], uint32_t fft_n);
void SerialPack_send_input_uint16(uint16_t input_signal[], uint32_t fft_n);
void println(const char* format,...);
