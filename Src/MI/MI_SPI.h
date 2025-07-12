#pragma once
#include<stdint.h>

void MI_SPI_Write_SS(uint8_t bit_val);
void MI_SPI_Write_SCK(uint8_t bit_val);
void MI_SPI_Write_MOSI(uint8_t bit_val);
uint8_t MI_SPI_Read_MISO(void);
void MI_SPI_Init(void);
void MI_SPI_Start(void);
void MI_SPI_Stop(void);
uint8_t MI_SPI_SwapByte(uint8_t byte_to_send);

