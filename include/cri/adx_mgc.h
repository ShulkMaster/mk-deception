#ifndef CRI_ADX_MGC_H
#define CRI_ADX_MGC_H

typedef struct ADXMThreadParams {
    int lock_priority;
    int safe_priority;
    int vsync_priority;
    int fs_priority;
    int field_10;
    int mwidle_priority;
} ADXMThreadParams;

#ifdef __cplusplus
extern "C" {
#endif

void ADXM_SetupThrd(ADXMThreadParams* params);
void ADXM_SetCbErr(void (*callback)(void*, char*), void* object);
void ADXM_ShutdownThrd(void);
void ADXM_ExecMain(void);
extern int ADXM_IsSetupThrd(void);
extern void ADXM_WaitVsync(void);

void adxm_lock(void* object);
void adxm_unlock(void* object);
void adxm_goto_mwidle_border(void* object);
void adxm_safe_proc(void* argument);
void adxm_vsync_proc(void* argument);
void adxm_fs_proc(void* argument);
void adxm_mwidle_proc(void* argument);

#ifdef __cplusplus
}
#endif

#endif
