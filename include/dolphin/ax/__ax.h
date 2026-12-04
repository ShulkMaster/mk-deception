#ifndef _DOLPHIN_AX_INTERNAL_H_
#define _DOLPHIN_AX_INTERNAL_H_

#include "dolphin/ax.h"

#ifdef __cplusplus
extern "C" {
#endif

extern u16 __AXCompressorTable[3360];
extern u16 axDspSlave[];
extern u16 axDspSlaveLength;
extern u32 __AXClMode;
extern AXPROFILE __AXLocalProfile;

void __AXAllocInit(void);
AXVPB* __AXGetStackHead(u32 priority);
void __AXServiceCallbackStack(void);
void __AXPushFreeStack(AXVPB* voice);
void __AXPushCallbackStack(AXVPB* voice);
AXVPB* __AXPopCallbackStack(void);
void __AXRemoveFromStack(AXVPB* voice);

void __AXAuxInit(void);
void __AXGetAuxAInput(uptr* address);
void __AXGetAuxAInputDpl2(uptr* address);
void __AXGetAuxAOutput(uptr* address);
void __AXGetAuxAOutputDpl2R(uptr* address);
void __AXGetAuxAOutputDpl2Ls(uptr* address);
void __AXGetAuxAOutputDpl2Rs(uptr* address);
void __AXGetAuxBInput(uptr* address);
void __AXGetAuxBOutput(uptr* address);
void __AXGetAuxBForDPL2(uptr* address);
void __AXGetAuxBOutputDPL2(uptr* address);
void __AXProcessAux(void);

u32 __AXGetCommandListCycles(void);
uptr __AXGetCommandListAddress(void);
void __AXNextFrame(void* sbuffer, void* buffer);
void __AXClInit(void);

void __AXOutNewFrame(u32 less_dsp_cycles);
void __AXOutAiCallback(void);
void __AXOutInitDSP(void);
void __AXOutInit(u32 output_buffer_mode);

AXPROFILE* __AXGetCurrentProfile(void);

uptr __AXGetStudio(void);
void __AXPrintStudio(void);
void __AXSPBInit(void);
void __AXDepopVoice(AXPB* pb);

u32 __AXGetNumVoices(void);
void __AXServiceVPB(AXVPB* voice);
void __AXSyncPBs(u32 less_dsp_cycles);
AXPB* __AXGetPBs(void);
void __AXSetPBDefault(AXVPB* voice);
void __AXVPBInit(void);

#ifdef __cplusplus
}
#endif

#endif
