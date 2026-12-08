#ifndef CRI_LSC_H
#define CRI_LSC_H

#include "cri/lsc_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

void LSC_UnlockCrs(s32* state);
void LSC_LockCrs(s32* state);
void LSC_CallStatFunc(void);
s32 LSC_GetStat(LSCObject* lsc);
void LSC_SetLpFlg(LSCObject* lsc, s32 loop);
void LSC_SetFlowLimit(LSCObject* lsc, s32 minimum_buffer_size);
s32 LSC_GetNumStm(LSCObject* lsc);
void LSC_Start(LSCObject* lsc);
s32 LSC_EntryFname(LSCObject* lsc, const char* filename);
void LSC_ExecServer(void);
void LSC_Stop(LSCObject* lsc);
s32 LSC_EntryFileRange(
    LSCObject* lsc, const char* filename, void* directory, s32 offset,
    s32 sector_count);
void LSC_SetStmHndl(LSCObject* lsc, ADXStream* stream);
void LSC_Destroy(LSCObject* lsc);
LSCObject* LSC_Create(SJ* sj);
void LSC_Finish(void);
void LSC_Init(void);
typedef void (*LSCErrCallback)(void* object, const char* message);

void LSC_CallErrFunc(const char* format, ...);
void LSC_EntryErrFunc(LSCErrCallback callback, void* object);
void lsc_ExecHndl(LSCObject* lsc);

#ifdef __cplusplus
}
#endif

#endif
