#pragma once

#define MCUI_MAX(a, b) ((a) > (b) ? (a) : (b))
#define MCUI_MIN(a, b) ((a) < (b) ? (a) : (b))
#define MCUI_LEN(x) (sizeof(x)/sizeof(x[0]))
#define MCUI_GETBIT(x, bit) (!!((x)&(1U<<(bit))))

typedef enum {
    MCUI_OK = 1, MCUI_ERROR = -1
} MCUI_Ret;
