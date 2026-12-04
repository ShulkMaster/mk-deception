#include "dolphin/ax.h"
#include "dolphin/ax/__ax.h"
#include "dolphin/os/OSCache.h"

static s32 __AXBufferAuxA[3][480] __attribute__((aligned(32)));
static s32 __AXBufferAuxB[3][480] __attribute__((aligned(32)));
static void (*__AXCallbackAuxA)(void*, void*);
static void (*__AXCallbackAuxB)(void*, void*);
static void* __AXContextAuxA;
static void* __AXContextAuxB;
static s32* __AXAuxADspWrite;
static s32* __AXAuxADspRead;
static s32* __AXAuxBDspWrite;
static s32* __AXAuxBDspRead;
static u32 __AXAuxDspWritePosition;
static u32 __AXAuxDspReadPosition;
static u32 __AXAuxDspWritePositionDpl2;
static u32 __AXAuxDspReadPositionDpl2;
static u32 __AXAuxCpuReadWritePosition;

void __AXAuxInit(void)
{
    int i;
    s32* pA;
    s32* pB;

    __AXCallbackAuxA = 0;
    __AXCallbackAuxB = 0;
    __AXContextAuxA = 0;
    __AXContextAuxB = 0;
    __AXAuxDspWritePosition = 0;
    __AXAuxDspReadPosition = 1;
    __AXAuxDspWritePositionDpl2 = 0;
    __AXAuxDspReadPositionDpl2 = 1;
    __AXAuxCpuReadWritePosition = 2;

    pA = &__AXBufferAuxA[0][0];
    pB = &__AXBufferAuxB[0][0];
    for (i = 0; i < (int)(sizeof(__AXBufferAuxA[0]) / sizeof(__AXBufferAuxA[0][0])); i++) {
        *pA = 0;
        pA++;
        *pB = 0;
        pB++;
    }
}

void __AXGetAuxAInput(uptr* p)
{
    if (__AXCallbackAuxA) {
        *p = (uptr)&__AXBufferAuxA[__AXAuxDspWritePosition][0];
    } else {
        *p = 0;
    }
}

void __AXGetAuxAInputDpl2(uptr* p)
{
    *p = (uptr)&__AXBufferAuxB[__AXAuxDspWritePosition][320];
}

void __AXGetAuxAOutput(uptr* p)
{
    *p = (uptr)&__AXBufferAuxA[__AXAuxDspReadPosition][0];
}

void __AXGetAuxAOutputDpl2R(uptr* p)
{
    *p = (uptr)&__AXBufferAuxA[__AXAuxDspReadPosition][160];
}

void __AXGetAuxAOutputDpl2Ls(uptr* p)
{
    *p = (uptr)&__AXBufferAuxA[__AXAuxDspReadPosition][320];
}

void __AXGetAuxAOutputDpl2Rs(uptr* p)
{
    *p = (uptr)&__AXBufferAuxB[__AXAuxDspReadPosition][320];
}

void __AXGetAuxBInput(uptr* p)
{
    if (__AXCallbackAuxB) {
        *p = (uptr)&__AXBufferAuxB[__AXAuxDspWritePosition][0];
    } else {
        *p = 0;
    }
}

void __AXGetAuxBOutput(uptr* p)
{
    *p = (uptr)&__AXBufferAuxB[__AXAuxDspReadPosition][0];
}

void __AXGetAuxBForDPL2(uptr* p)
{
    *p = (uptr)&__AXBufferAuxB[__AXAuxDspWritePositionDpl2][0];
}

void __AXGetAuxBOutputDPL2(uptr* p)
{
    *p = (uptr)&__AXBufferAuxB[__AXAuxDspReadPositionDpl2][0];
}

void __AXProcessAux(void)
{
    __AXAuxADspWrite = &__AXBufferAuxA[__AXAuxDspWritePosition][0];
    __AXAuxADspRead = &__AXBufferAuxA[__AXAuxDspReadPosition][0];
    __AXAuxBDspWrite = &__AXBufferAuxB[__AXAuxDspWritePosition][0];
    __AXAuxBDspRead = &__AXBufferAuxB[__AXAuxDspReadPosition][0];

    if (__AXCallbackAuxA) {
        if (__AXClMode == 2) {
            AX_AUX_DATA_DPL2 auxData;
            auxData.l = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][0];
            auxData.r = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][160];
            auxData.ls = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][320];
            auxData.rs = &__AXBufferAuxB[__AXAuxCpuReadWritePosition][320];
            DCInvalidateRange(auxData.l, sizeof(__AXBufferAuxA[0]));
            DCInvalidateRange(auxData.rs, sizeof(__AXBufferAuxB[0]) / 3);
            __AXCallbackAuxA(&auxData, __AXContextAuxA);
            DCFlushRangeNoSync(auxData.l, sizeof(__AXBufferAuxA[0]));
            DCFlushRangeNoSync(auxData.rs, sizeof(__AXBufferAuxB[0]) / 3);
        } else {
            AX_AUX_DATA auxData;
            auxData.l = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][0];
            auxData.r = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][160];
            auxData.s = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][320];
            DCInvalidateRange(auxData.l, sizeof(__AXBufferAuxA[0]));
            __AXCallbackAuxA(&auxData, __AXContextAuxA);
            DCFlushRangeNoSync(auxData.l, sizeof(__AXBufferAuxA[0]));
        }
    }

    if (__AXCallbackAuxB && __AXClMode != 2) {
        AX_AUX_DATA auxData;
        auxData.l = &__AXBufferAuxB[__AXAuxCpuReadWritePosition][0];
        auxData.r = &__AXBufferAuxB[__AXAuxCpuReadWritePosition][160];
        auxData.s = &__AXBufferAuxB[__AXAuxCpuReadWritePosition][320];
        DCInvalidateRange(auxData.l, sizeof(__AXBufferAuxB[0]));
        __AXCallbackAuxB(&auxData, __AXContextAuxB);
        DCFlushRangeNoSync(auxData.l, sizeof(__AXBufferAuxB[0]));
    }

    __AXAuxDspWritePosition += 1;
    __AXAuxDspWritePosition %= 3;
    __AXAuxDspReadPosition += 1;
    __AXAuxDspReadPosition %= 3;
    __AXAuxDspWritePositionDpl2 += 1;
    __AXAuxDspWritePositionDpl2 &= 1;
    __AXAuxDspReadPositionDpl2 += 1;
    __AXAuxDspReadPositionDpl2 &= 1;
    __AXAuxCpuReadWritePosition += 1;
    __AXAuxCpuReadWritePosition %= 3;
}
