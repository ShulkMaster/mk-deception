#include "platform/fast_rw.h"
#include "rw/rwengine.h"

int RwRenderStateSet_SRCBLEND_DESTBLEND(int srcBlend, int destBlend) {
    rwEngineRecord()->unk10.unk10(0xa, (void*)(uptr)srcBlend);
    return rwEngineRecord()->unk10.unk10(0xb, (void*)(uptr)destBlend);
}

void RwRenderStateSet_rwRENDERSTATEVERTEXALPHAENABLE(int enable) {
    rwEngineRecord()->unk10.unk10(0xc, (void*)(uptr)enable);
}

void RwRenderStateSet_rwRENDERSTATECULLMODE(int mode) {
    rwEngineRecord()->unk10.unk10(0x14, (void*)(uptr)mode);
}

void RwRenderStateSet_rwRENDERSTATEZTESTENABLE(int enable) {
    rwEngineRecord()->unk10.unk10(0x6, (void*)(uptr)enable);
}

void RwRenderStateSet_rwRENDERSTATEZWRITEENABLE(int enable) {
    rwEngineRecord()->unk10.unk10(0x8, (void*)(uptr)enable);
}

void RwRenderStateSet_rwRENDERSTATETEXTUREFILTER(int filter) {
    rwEngineRecord()->unk10.unk10(0x9, (void*)(uptr)filter);
}
