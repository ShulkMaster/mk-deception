#ifndef CRI_ADX_RNA_H
#define CRI_ADX_RNA_H

#include "dolphin/types.h"
#include "cri/ax_rna.h"

#ifdef __cplusplus
extern "C" {
#endif

void ADXRNA_SetAdjsfreqFlg(AXRNAHandle* rna, int enabled);
int ADXRNA_SetStmHdInfo(AXRNAHandle* rna, void* stream_header);
void ADXRNA_SetTotalNumSmpl(AXRNAHandle* rna, int samples);
int ADXRNA_DiscardData(AXRNAHandle* rna, int samples);
void ADXRNA_SetBitPerSmpl(AXRNAHandle* rna, int bits);
void ADXRNA_SetOutPan(AXRNAHandle* rna, int channel, int pan);
void ADXRNA_SetOutVol(AXRNAHandle* rna, int volume);
void ADXRNA_SetOutBalance(AXRNAHandle* rna, int balance);
void ADXRNA_SetSfreq(AXRNAHandle* rna, int frequency);
void ADXRNA_SetNumChan(AXRNAHandle* rna, int channels);
void ADXRNA_ExecServer(void);
int ADXRNA_GetNumRoom(AXRNAHandle* rna);
int ADXRNA_GetNumData(AXRNAHandle* rna);
void ADXRNA_SetPlaySw(AXRNAHandle* rna, int enabled);
void ADXRNA_SetTransSw(AXRNAHandle* rna, int enabled);
void ADXRNA_Destroy(AXRNAHandle* rna);
AXRNAHandle* ADXRNA_Create(SJ** streams, int max_channels, void* work);
void ADXRNA_EntryErrFunc(RNAErrorCallback callback, void* object);
void ADXRNA_Finish(void);
void ADXRNA_Init(void);

#ifdef __cplusplus
}
#endif

#endif
