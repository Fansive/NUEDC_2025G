#include"MyMain.h"

#define SS_GPIOX        GPIOA
#define SS_Pin          GPIO_PIN_2

#define SCK_GPIOX       GPIOE
#define SCK_Pin         GPIO_PIN_12

#define MOSI_GPIOX      GPIOE
#define MOSI_Pin        GPIO_PIN_6

#define MISO_GPIOX      GPIOE
#define MISO_Pin        GPIO_PIN_13

void MI_SPI_Write_SS(uint8_t bit_val){
    HAL_GPIO_WritePin(SS_GPIOX, SS_Pin, bit_val);
}

void MI_SPI_Write_SCK(uint8_t bit_val){
    HAL_GPIO_WritePin(SCK_GPIOX, SCK_Pin, bit_val);
}

void MI_SPI_Write_MOSI(uint8_t bit_val){
    HAL_GPIO_WritePin(MOSI_GPIOX, MOSI_Pin, bit_val);
}

uint8_t MI_SPI_Read_MISO(void){
    return HAL_GPIO_ReadPin(MISO_GPIOX, MISO_Pin);
    
}

void MI_SPI_Init(void){
    MI_SPI_Write_SS(1);
    MI_SPI_Write_SCK(0);
}

void MI_SPI_Start(void){
    MI_SPI_Write_SS(0);
}

void MI_SPI_Stop(void){
    MI_SPI_Write_SS(1);
}
 
uint8_t MI_SPI_SwapByte(uint8_t byte_to_send){
    for(uint8_t i = 0; i < 8; i++){
        MI_SPI_Write_MOSI(byte_to_send & 0x80);
        byte_to_send <<= 1;
        MI_SPI_Write_SCK(1);
        byte_to_send |= MI_SPI_Read_MISO();
        MI_SPI_Write_SCK(0);
    }
    return byte_to_send;
}