#include "arm_math.h"
#define __FPU_PRESENT 1

#define NUM_TAP 10
#define BLOCK_SIZE 1024

float coef[] = {-0.0566030252430068,-0.0661878655996143,0.0245915007586999,0.127337177385136,0.275397386100250,0.310331437173097,0.275397386100250,0.127337177385136,0.0245915007586999,-0.0661878655996143,-0.0566030252430068};
float fir_state[NUM_TAP + BLOCK_SIZE - 1];

// void filter_fir(float *in_buf, float *out_buf) {
//     arm_fir_instance_f32 fir_init;
//     arm_fir_init_f32(&fir_init, NUM_TAP, coef, fir_state, BLOCK_SIZE);
//     arm_fir_f32(&fir_init, in_buf, out_buf, BLOCK_SIZE);
// }
