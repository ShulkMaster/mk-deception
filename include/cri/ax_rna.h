#ifndef CRI_AX_RNA_H
#define CRI_AX_RNA_H

#include "dolphin/types.h"

typedef struct AXRNAHandle AXRNAHandle;
typedef struct SJ SJ;

#ifdef __cplusplus
extern "C" {
#endif

void AXRNA_SetAdjsfreqFlg(AXRNAHandle* handle, int enabled);
int AXRNA_DiscardData(AXRNAHandle* handle, int samples);
int AXRNA_SetStmHdInfo(AXRNAHandle* handle, void* stream_header);
void AXRNA_SetBitPerSmpl(AXRNAHandle* handle, int bits);
void AXRNA_SetOutPan(AXRNAHandle* handle, s32 channel, s32 pan);
void AXRNA_SetOutVol(AXRNAHandle* handle, int volume);
void AXRNA_SetSfreq(AXRNAHandle* handle, int sample_rate);
void AXRNA_SetNumChan(AXRNAHandle* handle, int channels);
void AXRNA_ExecServer(void);
void AXRNA_ExecHndl(AXRNAHandle* handle);
void axrna_end_flash(uptr request_address);
void axrna_end_trans(uptr request_address);
void axrna_update_play(AXRNAHandle* handle);
int AXRNA_GetNumRoom(AXRNAHandle* handle);
int AXRNA_GetNumData(AXRNAHandle* handle);
void AXRNA_SetPlaySw(AXRNAHandle* handle, int enabled);
void AXRNA_SetTransSw(AXRNAHandle* handle, int enabled);
void AXRNA_Destroy(AXRNAHandle* handle);
AXRNAHandle* AXRNA_Create(SJ** inputs, s32 max_channels);
void axrna_voice_drop(void* voice_data);
void AXRNA_Finish(void);
void AXRNA_Init(void);
void RNARES_Finish(void);
void RNAERR_CallErrFunc(const char* message);
void GCRNA_UnlockCs(void);
void GCRNA_LockCs(void);

#ifdef __cplusplus
}
#endif

#endif
