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

void ADXT_GetTranspose(ADXTHandle* handle, s32* transpose, s32* fine_transpose);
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
