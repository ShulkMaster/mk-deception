#ifndef SOFDEC_MWSFD_H
#define SOFDEC_MWSFD_H

#include "dolphin/types.h"

typedef struct SfdHandle SfdHandle;
typedef struct MwsPlayer MwsPlayer;
typedef struct SJ SJ;
typedef struct ADXStream ADXStream;
typedef struct LSCObject LSCObject;

#ifdef __cplusplus
extern "C" {
#endif

int MWSFD_GetUsePicUsr(void);
int MWSFD_GetPauseBdr(void);
int MWSFLIB_SetErrCode(int error);
int MWSFCRE_ResetSfdHn(MwsPlayer* player);
void MWSFCRE_SetSupplySj(MwsPlayer* player);
void MWSFPLY_RecordFname(MwsPlayer* player, const char* filename);
void mwPlyChkSupply(MwsPlayer* player);
void MWSFPLY_SetFlowLimit(MwsPlayer* player);
void mwSfdPause(MwsPlayer* player, int paused);
void mwSfdStop(MwsPlayer* player);
void mwSfdStopDec(MwsPlayer* player);
void mwSfdStartSj(MwsPlayer* player, SJ* stream);
void mwSfdStartMem(MwsPlayer* player, void* buffer, int buffer_size);
void mwSfdStartFname(MwsPlayer* player, const char* filename);
int mwPlySfdStart(MwsPlayer* player);
int mwSfdGetOutPan(MwsPlayer* player, int channel);
void mwSfdSetOutPan(MwsPlayer* player, int channel, int pan);
int mwSfdGetOutVol(MwsPlayer* player);
void mwSfdSetOutVol(MwsPlayer* player, int volume);
void mwSfdGetTime(MwsPlayer* player, int* value, int* scale);
int mwSfdGetStat(MwsPlayer* player);
void MWSFD_SetFlowLimit(MwsPlayer* player, int limit, int maximum_size);
void MWSFD_SetCond(MwsPlayer* player, int condition, int value);
SfdHandle* mwPlyGetSfdHn(MwsPlayer* player);
void MWSFFRM_SetShfCbFn(MwsPlayer* player);
void MWSFFRM_InitSfhInfTable(MwsPlayer* player);
int mwPlyGetFxType(MwsPlayer* player);
void mwPlyLinkStm(MwsPlayer* player, int link);
void MWSFLSC_SetFlowLimit(MwsPlayer* player, int minimum_buffer_size);
int MWSFLSC_IsFsStatErr(LSCObject* loader);
void mwlSfdSleepDecSvr(MwsPlayer* player);
void MWSFSVR_SetHnSfdSvrFlg(MwsPlayer* player, int enabled);
void MWSFSVR_SetHnMwplySvrFlg(MwsPlayer* player, int enabled);
void MWSFSVR_SetMwsfdSvrFlg(int enabled);
int mwSfdExecSvrHndl(MwsPlayer* player);
void mwSfdVsync(void);
int MWSFSVR_IdleThrdProc(void* object);
int MWSFSVR_MainThrdProc(void* object);
int MWSFSVR_VsyncThrdProc(void* object);
void MWSFSVM_GotoIdleBorder(void);
int MWSFSVM_TestAndSet(int* value);
void MWSFSVM_DeleteMainFunc(void);
void MWSFSVM_DeleteIdleFunc(void);
void MWSFSVM_DeleteVfunc(void);
void MWSFSVM_Finish(void);
void MWSFSVM_Init(void);
void MWSFSEE_ChkSupply(MwsPlayer* player);
void MWSFSEE_StartFnameSub1(MwsPlayer* player, int offset, int length,
                            int end_position);
void MWSFSEE_StartFnameSub2(MwsPlayer* player, int offset, int length);
int MWSTM_GetStat(ADXStream* stream);
void MWSTM_ReqStop(ADXStream* stream);
int MWSTM_ReqStart(ADXStream* stream);
void MWSTM_SetFileRange(
    ADXStream* stream, const char* filename, void* directory, int file_offset,
    int file_sectors);
void MWSTM_Destroy(ADXStream* stream);
ADXStream* MWSTM_Create(void* source);
void MWSTM_SetFlowLimit(ADXStream* stream, int minimum_size, int maximum_size);
int MWSTM_IsFsStatErr(ADXStream* stream);
int MWSTM_FinishStatic(void);
int MWSTM_InitStatic(void);
void mwPlyRestoreRsc(void);
void mwPlySaveRsc(void);

#ifdef __cplusplus
}
#endif

#endif
