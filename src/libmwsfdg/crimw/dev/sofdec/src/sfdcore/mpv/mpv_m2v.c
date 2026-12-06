#include "sofdec/mpv_mc.h"

int MPVM2V_DecodeFrm(MPVContext* context, SJ* stream, MPVFrameBuffers* buffers) {
    return -1;
}

int MPVM2V_DecodePicAtr(MPVContext* context, SJ* stream) {
    return -1;
}

void MPVM2V_SetCond(MPVContext* context, int index, int value) {}

void MPVM2V_Destroy(MPVContext* context) {}

void* MPVM2V_Create(void) {
    return 0;
}

void MPVM2V_Finish(void) {}

void MPVM2V_Init(void) {}
