#include "RingBuffer.h"
#include "MCUI_Util.h"
#include <stdint.h>
#include <string.h>

#define REAL_SIZE (MCUI_RB_SIZE + 1)
#define CIRCULAR_ADD(a, b) (((a) + (b)) >= REAL_SIZE ? ((a) + (b) - REAL_SIZE) : ((a) + (b)))
#define MOVE(ptr, steps) ptr = CIRCULAR_ADD(ptr, steps)

void MCUI_RB_init(RingBuffer *self) {
    self->head = 0;
    self->tail = 0;
}

MCUI_RB_LenSize MCUI_RB_get_free(RingBuffer *self) {
    MCUI_RB_LenSize head = self->head, tail = self->tail;
    return tail > head ? tail - head - 1 : tail + REAL_SIZE - head - 1;
}

MCUI_RB_LenSize MCUI_RB_get_free_ctns(RingBuffer *self) {
    MCUI_RB_LenSize head = self->head, tail = self->tail;
    return tail > head ? tail - head - 1 : REAL_SIZE - head - (tail == 0);
    //"-(tail==0)":if tail is 0, the last position can't be used
}

MCUI_RB_LenSize MCUI_RB_get_used(RingBuffer *self) {
    MCUI_RB_LenSize head = self->head, tail = self->tail;
    return head >= tail ? head - tail : head + REAL_SIZE - tail;
}

MCUI_RB_LenSize MCUI_RB_get_used_ctns(RingBuffer *self) {
    MCUI_RB_LenSize head = self->head, tail = self->tail;
    return head >= tail ? head - tail : REAL_SIZE - tail;
}

uint8_t* MCUI_RB_get_head_ptr(RingBuffer *self) {
    return self->buf + self->head;
}

MCUI_Ret MCUI_RB_push_byte(RingBuffer *self, uint8_t data) {
    if (MCUI_RB_get_free(self) <= 0)
        return MCUI_ERROR;

    self->buf[self->head] = data;
    MOVE(self->head, 1);
    return MCUI_OK;
}

MCUI_Ret MCUI_RB_push_bytes(RingBuffer *self, uint8_t *data, MCUI_RB_LenSize data_len) {
    if (MCUI_RB_get_free(self) < data_len)
        return MCUI_ERROR;

    MCUI_RB_LenSize ctns_len, cpy_size;
    do {
        ctns_len = MCUI_RB_get_free_ctns(self);
        cpy_size = MCUI_MIN(ctns_len, data_len);
        memcpy(self->buf + self->head, data, cpy_size);
        MOVE(self->head, cpy_size);
        data_len -= cpy_size;
        data += cpy_size;
    } while (data_len > 0);
    return MCUI_OK;
}

MCUI_Ret MCUI_RB_pop_byte(RingBuffer *self, uint8_t *dst) {
    if (MCUI_RB_get_used(self) <= 0)
        return MCUI_ERROR;

    *dst = self->buf[self->tail];
    MOVE(self->tail, 1);
    return MCUI_OK;
}

MCUI_Ret MCUI_RB_pop_bytes(RingBuffer *self, uint8_t *dst, MCUI_RB_LenSize pop_len) {
    if (MCUI_RB_get_used(self) < pop_len)
        return MCUI_ERROR;

    MCUI_RB_LenSize ctns_len, cpy_size;
    do {
        ctns_len = MCUI_RB_get_used_ctns(self);
        cpy_size = MCUI_MIN(ctns_len, pop_len);
        memcpy(dst, self->buf + self->tail, cpy_size);
        MOVE(self->tail, cpy_size);
        pop_len -= cpy_size;
        dst += cpy_size;
    } while (pop_len > 0);
    return MCUI_OK;
}

MCUI_Ret MCUI_RB_at(RingBuffer *self, uint8_t *dst, MCUI_RB_LenSize index) {
    if (index >= MCUI_RB_get_used(self))
        return MCUI_ERROR;
    *dst = self->buf[CIRCULAR_ADD(self->tail, index)];
    return MCUI_OK;
}

MCUI_Ret MCUI_RB_move_head(RingBuffer *self, MCUI_RB_LenSize steps) {
    if(MCUI_RB_get_free(self) < steps)
        return MCUI_ERROR;
    MOVE(self->head, steps);
    return MCUI_OK;
}

MCUI_Ret MCUI_RB_move_tail(RingBuffer *self, MCUI_RB_LenSize steps) {
    if(MCUI_RB_get_used(self) < steps)
        return MCUI_ERROR;
    MOVE(self->tail, steps);
    return MCUI_OK;
}

