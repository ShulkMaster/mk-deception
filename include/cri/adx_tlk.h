#ifndef CRI_ADX_TLK_H
#define CRI_ADX_TLK_H

#include "cri/adxt_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

void ADXT_StartSj(ADXTHandle* handle, SJ* input);
extern s32 ADXT_GetNumChan(ADXTHandle* handle);
extern s32 ADXT_GetStat(ADXTHandle* handle);
extern void ADXT_Stop(ADXTHandle* handle);
extern void ADXT_Destroy(ADXTHandle* decoder);
extern void ADXT_TermSupply(ADXTHandle* decoder);
extern void ADXT_GetTime(ADXTHandle* decoder, s32* value, s32* scale);
extern void ADXT_ExecServer(void);
extern void ADXT_DestroyAll(void);
extern void ADXT_SetLnkSw(ADXTHandle* handle, s32 enabled);
s32 ADXT_GetNumSmplObuf(ADXTHandle* handle);

void ADXT_Init(void);
void ADXT_Finish(void);
ADXTHandle* ADXT_Create(s32 maximum_channels, void* work, s32 work_size);
void ADXT_Pause(ADXTHandle* handle, s32 paused);
void ADXT_SetAutoRcvr(ADXTHandle* handle, s32 mode);
s32 ADXT_GetErrCode(ADXTHandle* handle);
s32 ADXT_GetNumSmpl(ADXTHandle* handle);
void ADXT_SetSvrFreq(ADXTHandle* handle, s32 frequency);
s32 ADXT_IsHeader(const u8* data, s32 size, s32* header_size);
s32 ADXT_IsEndcode(const u8* data, s32 size, s32* end_size);
void ADXT_InsertHdrSfa(ADXTHandle* decoder, int channels, int sample_rate,
                       int sample_count);
void ADXT_SetTimeOfst(ADXTHandle* handle, s32 offset);
s32 ADXT_InsertSilence(ADXTHandle* handle, s32 channels, s32 samples);
void ADXT_GetTranspose(ADXTHandle* handle, s32* transpose, s32* fine_transpose);
void ADXT_SetTranspose(ADXTHandle* handle, s32 transpose, s32 fine_transpose);
s32 ADXT_GetOutVol(ADXTHandle* handle);
void ADXT_SetOutVol(ADXTHandle* handle, s32 volume);
s32 ADXT_GetSfreq(ADXTHandle* handle);
s32 ADXT_GetOutPan(ADXTHandle* handle, s32 channel);
void ADXT_SetOutPan(ADXTHandle* handle, s32 channel, s32 pan);
s32 ADXT_DiscardSmpl(ADXTHandle* handle, s32 samples);
void ADXT_SetDefSvrFreq(s32 frequency);
void adxt_start_stm(
    ADXTHandle* handle, const char* filename, void* directory, s32 file_offset,
    s32 file_sectors);
void ADXT_ExecHndl(ADXTHandle* handle);
void adxt_stat_decinfo(ADXTHandle* handle);
void adxt_set_outpan(ADXTHandle* handle);
void adxt_eos_entry(void* object);
void adxt_trap_entry(void* object);
void adxt_trap_entry_lps(void* object);
int adxt_exec_fssvr(void* object);
int adxt_exec_tsvr(void* object);
void adxini_lscerr_cbfn(void* object, const char* message);
void adxini_rnaerr_cbfn(void* object, const char* message);
void ADXT_ExecFsSvr(void);

#ifdef __cplusplus
}
#endif

#endif
