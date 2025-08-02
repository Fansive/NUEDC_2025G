#include <stdint.h>
#include <string.h>
#include "MyIIR.h"

void IIR_init(IIRFilter *filt, const float *b, const float *a, int order) {
    filt->order = order;
    memcpy(filt->b, b, (order + 1) * sizeof(float));
    memcpy(filt->a, a, (order + 1) * sizeof(float)); // a[0] == 1
    memset(filt->x_hist, 0, sizeof(filt->x_hist));
    memset(filt->y_hist, 0, sizeof(filt->y_hist));
    filt->idx = 0;
}

float IIR_process(IIRFilter *filt, float input) {
    int N = filt->order + 1;
    int idx = filt->idx;

    filt->x_hist[idx] = input;

    float output = 0.0f;

    // 输入部分：b 系数 * x_hist
    for (int i = 0; i < N; i++) {
        int xi = (idx - i + N) % N;
        output += filt->b[i] * filt->x_hist[xi];
    }

    // 输出反馈部分：a 系数（a[0]略过） * y_hist
    for (int i = 1; i < N; i++) {
        int yi = (idx - i + N) % N;
        output -= filt->a[i] * filt->y_hist[yi];
    }

    filt->y_hist[idx] = output;

    // 更新环形缓冲索引
    filt->idx = (idx + 1) % N;

    return output;
}

