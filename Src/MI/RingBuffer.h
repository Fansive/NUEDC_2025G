#pragma once
#include<stdint.h>
#include"MCUI_Util.h"

#define MCUI_RB_SIZE 200


#if MCUI_RB_SIZE <= 255
typedef uint8_t MCUI_RB_LenSize;
#elif MCUI_RB_SIZE <= 65535
typedef uint16_t MCUI_RB_LenSize;
#elif MCUI_RB_SIZE > 65535
typedef uint32_t MCUI_RB_LenSize; 
#endif

typedef struct {
    uint8_t buf[MCUI_RB_SIZE + 1];
    MCUI_RB_LenSize head; //write, then increment
    MCUI_RB_LenSize tail; //increment, then read
} RingBuffer;

void MCUI_RB_init(RingBuffer *self);
MCUI_RB_LenSize MCUI_RB_get_free(RingBuffer *self);
MCUI_RB_LenSize MCUI_RB_get_free_ctns(RingBuffer *self);
MCUI_RB_LenSize MCUI_RB_get_used(RingBuffer *self);
MCUI_RB_LenSize MCUI_RB_get_used_ctns(RingBuffer *self);
MCUI_Ret MCUI_RB_push_byte(RingBuffer *self, uint8_t data);
MCUI_Ret MCUI_RB_push_bytes(RingBuffer *self, uint8_t *data, MCUI_RB_LenSize data_len);
MCUI_Ret MCUI_RB_pop_byte(RingBuffer *self, uint8_t *dst);
MCUI_Ret MCUI_RB_pop_bytes(RingBuffer *self, uint8_t *dst, MCUI_RB_LenSize pop_len);
MCUI_Ret MCUI_RB_at(RingBuffer *self, uint8_t *dst, MCUI_RB_LenSize index);
uint8_t* MCUI_RB_get_head_ptr(RingBuffer *self);
MCUI_Ret MCUI_RB_move_head(RingBuffer *self, MCUI_RB_LenSize steps);
MCUI_Ret MCUI_RB_move_tail(RingBuffer *self, MCUI_RB_LenSize steps);
