#pragma once

#define MI_MAX(a, b) ((a) > (b) ? (a) : (b))
#define MI_MIN(a, b) ((a) < (b) ? (a) : (b))
#define MI_LEN(x) (sizeof(x)/sizeof((x)[0]))
#define MI_GETBIT(x, bit) (!!((x)&(1U<<(bit))))

typedef enum {
    MI_OK = 1, MI_ERROR = -1
} MI_Ret;

