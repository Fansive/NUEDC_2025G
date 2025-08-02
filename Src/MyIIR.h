#pragma once 

#define MAX_ORDER 3

typedef struct {
    float a[MAX_ORDER + 1];  // a[0] = 1
    float b[MAX_ORDER + 1];
    int order;
    float x_hist[MAX_ORDER + 1];
    float y_hist[MAX_ORDER + 1];
    int idx;  // 当前环形缓冲索引（从 0 到 order）
} IIRFilter;

void IIR_init(IIRFilter *filt, const float *b, const float *a, int order);
float IIR_process(IIRFilter *filt, float input);


