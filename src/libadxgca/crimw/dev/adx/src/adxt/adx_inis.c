#include "cri/adxt_internal.h"
#include "cri/svm.h"
#include "runtime/cstring.h"
#include "cri/adx_mgc.h"
#include "cri/adx_tlk.h"
#include "cri/adx_sjd.h"
#include "cri/adx_stm.h"
#include "cri/adx_errs.h"
#include "cri/adx_crs.h"
#include "cri/adx_rna.h"
#include "cri/lsc.h"
#include "cri/adxf_internal.h"
#include "cri/cri_build.h"

typedef void (*AdxErrorCallback)(void* object, const char* message);

extern void ADXRNA_EntryErrFunc(AdxErrorCallback callback, void* object);
extern void LSC_EntryErrFunc(AdxErrorCallback callback, void* object);

int adxt_init_cnt = 0;
int adxt_svr_id = 0;
int adxt_svr_main_id = 0;
int adxt_svr_fs_id = 0;
int adxt_vsync_cnt = 0;
ADXTHandle adxt_obj[16];
static const char* cri_verstr_ptr;

int adxt_vsync_svr_flag = 1;

const char adxt_build[0x50] =
    "\nADXT/GC Ver.9.28 Build:" ADXT_BUILD_DATE " " ADXT_BUILD_TIME "\n\0"
    CRI_BUILD_APPEND;

static int adxt_exec_main_nothrd(void* object);
static int adxt_exec_main_thrd(void* object);

void ADXT_Finish(void)
{
    adxt_init_cnt--;
    if (adxt_init_cnt == 0) {
        ADXT_DestroyAll();
        ADXRNA_Finish();
        ADXF_Finish();
        ADXSTM_Finish();
        LSC_Finish();
        ADXCRS_Lock();
        SVM_DelCbSvr(2, 1);
        SVM_DelCbSvr(4, adxt_svr_fs_id);
        SVM_DelCbSvr(5, adxt_svr_main_id);
        SVM_Finish();
        ADXSJD_Finish();
        ADXERR_Finish();
        SJMEM_Finish();
        SJRBF_Finish();
        SJUNI_Finish();
        ADXCRS_Unlock();
    }
}

ADXTHandle* ADXT_GetObj(int index)
{
    return &adxt_obj[index];
}

void ADXT_Init(void)
{
    cri_verstr_ptr = adxt_build;
    if (adxt_init_cnt == 0) {
        ADXCRS_Init();
        ADXCRS_Lock();
        SJUNI_Init();
        SJRBF_Init();
        SJMEM_Init();
        ADXERR_Init();
        ADXSTM_Init();
        ADXSJD_Init();
        ADXF_Init();
        ADXRNA_Init();
        LSC_Init();
        SVM_Init();
        ADXRNA_EntryErrFunc(adxini_rnaerr_cbfn, 0);
        LSC_EntryErrFunc(adxini_lscerr_cbfn, 0);
        memset(adxt_obj, 0, sizeof(adxt_obj));
        if (ADXM_IsSetupThrd() == 1 && adxt_vsync_svr_flag == 1) {
            SVM_SetCbSvrId(2, 1, adxt_exec_tsvr, 0);
            adxt_svr_fs_id = SVM_SetCbSvr(4, adxt_exec_fssvr, 0);
            adxt_svr_main_id = SVM_SetCbSvr(5, adxt_exec_main_thrd, 0);
        } else {
            adxt_svr_main_id = SVM_SetCbSvr(5, adxt_exec_main_nothrd, 0);
        }
        adxt_vsync_cnt = 0;
        ADXT_SetDefSvrFreq(60);
        ADXCRS_Unlock();
    }
    adxt_init_cnt++;
}

int adxt_exec_fssvr(void* object)
{
    ADXT_ExecFsSvr();
    return 0;
}

int adxt_exec_tsvr(void* object)
{
    ADXT_ExecServer();
    return 0;
}

static int adxt_exec_main_nothrd(void* object)
{
    ADXT_ExecServer();
    ADXT_ExecFsSvr();
    LSC_ExecServer();
    return 0;
}

static int adxt_exec_main_thrd(void* object)
{
    LSC_ExecServer();
    return 0;
}

void adxini_lscerr_cbfn(void* object, const char* message)
{
    ADXERR_CallErrFunc1(message);
}

void adxini_rnaerr_cbfn(void* object, const char* message)
{
    ADXERR_CallErrFunc1(message);
}
