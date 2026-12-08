#include "cri/sj.h"
#include "runtime/cstring.h"
#include "runtime/cstdio.h"
#include "sofdec/sfd_error.h"
#include "sofdec/sfd_library.h"
#include "movie/mwsfx.h"
#include "sofdec/mwsfd.h"
#include "cri/cri_build.h"
#include "cri/adx_tlk.h"
#include "cri/lsc.h"

const char mwsfd_ver_str[] =
    "\nMWSFD/GC Ver.3.31 Build:" MWSFD_BUILD_DATE " " MWSFD_BUILD_TIME "\n\0"
    CRI_BUILD_APPEND;
static const SfdTransportRegistry mwsfd_trentry = {{
    &SFD_tr_in_mem, &SFD_tr_sd_mps, &SFD_tr_vd_mpv, &SFD_tr_vo_manu,
    &SFD_tr_ad_adxt, &SFD_tr_ao_auto_p, &SFD_tr_uo,
    0, 0, 0, 0, 0, 0, 0, 0
}};
static const SfdLibraryConfig mwsfd_initsfdpara = {
    (SfdTransportRegistry*)&mwsfd_trentry, 0xEA24
};
const int mwsfd_siz_mwplyhn = sizeof(MwsPlayer);

static const char* cri_verstr_ptr;
MwsLibraryWork mwsfd_libwork;
static int mwg_sfd_errcode[16];
static int mwg_sfd_errcnt;
static char mwg_sfd_errstr[0x100];
void* mwsfd_err_mwsfdhn;
SfdHandle* mwsfd_err_sfdhn;
int mwsfd_init_flag;
int mwsfd_init_cnt;

static int mwPlySfdInit(int timer_source);
static void mwsflib_InitLibWork(MwsInitParam* parameter);
static inline void mwsflib_SetLibPrm(MwsLibraryWork* work, MwsInitParam* parameter);

MwsLibraryWork* MWSFLIB_GetLibWorkPtr(void)
{
    return &mwsfd_libwork;
}

static void mwsflib_LscErrFunc(void* object, const char* message)
{
    MWSFSVM_Error(message);
}

void mwPlyInitSfdFx(MwsInitParam* parameter)
{
    MwsInitParam local;
    MwsInitParam* sfd_parameter;

    if (parameter == 0) {
        MWSFSVM_Error("E1122611 mwPlyInitSfdFx: iprm is NULL.");
        return;
    }
    memset(&local, 0, sizeof(local));
    local.frame_rate = parameter->frame_rate;
    local.max_width = parameter->max_width;
    local.frame_pool = parameter->frame_pool;
    local.server_mode = parameter->server_mode;
    local.field_10 = parameter->field_10;
    local.field_14 = parameter->field_14;
    local.field_18 = parameter->field_18;
    local.svm_parameter = parameter->svm_parameter;
    sfd_parameter = &local;
    cri_verstr_ptr = mwsfd_ver_str;
    MWSFSVM_Init();
    local.frame_pool -= 2;
    if (local.frame_pool < 0) {
        local.frame_pool = 0;
    }

    if (mwsfd_init_cnt == 0) {
        ADXT_Init();
        SJRBF_Init();
        SJMEM_Init();
        SJUNI_Init();
        if (MWSTM_InitStatic() != 0) {
            MWSFLIB_SetErrCode(-0x65);
            MWSFSVM_Error("E2005 mwPlyInitSfdFx: can't init GSC");
        }
        mwsflib_InitLibWork(sfd_parameter);
        mwg_vcnt = 0;
        if (mwPlySfdInit((int)(0.5f + local.frame_rate * 1000.0f)) != 0) {
            MWSFSVM_Error("ERR20010421A : mwPlyInitSfdFx");
        }
        mwsfd_init_flag = 1;
        MWSFD_SetCond(0, 0x1B, local.frame_rate);
        MWSFD_SetCond(0, 7, 1);
        LSC_Init();
        LSC_EntryErrFunc(mwsflib_LscErrFunc, 0);
        MWSFSFX_Init();
        MWSFSVM_EntryIdVfunc(2, MWSFSVR_VsyncThrdProc, 0);
        MWSFSVM_EntryMainFunc(MWSFSVR_MainThrdProc, 0);
        MWSFSVM_EntryIdleFunc(MWSFSVR_IdleThrdProc, 0);
    }
    mwsfd_init_cnt++;
}

static void mwsflib_InitLibWork(MwsInitParam* parameter)
{
    MwsLibraryWork* work;

    work = &mwsfd_libwork;
    memset(work, 0, sizeof(mwsfd_libwork));
    MWSFSVR_SetMwsfdSvrFlg(0);
    work->vsync_lock = 0;
    mwsflib_SetLibPrm(&mwsfd_libwork, parameter);
    work->use_picture_user_data = 1;
    work->pause_border = 1;
}

static inline void mwsflib_SetLibPrm(MwsLibraryWork* work,
                                     MwsInitParam* parameter)
{
    if (parameter != 0) {
        work->frame_rate = parameter->frame_rate;
        work->max_width = parameter->max_width;
        work->frame_pool = parameter->frame_pool;
        work->server_mode = parameter->server_mode;
    } else {
        work->frame_rate = 59.94f;
        work->max_width = 1;
        work->frame_pool = 1;
        work->server_mode = 0;
    }
}

static int mwPlySfdInit(int timer_source)
{
    SfdLibraryConfig sfd_parameters;
    int result;

    sfd_parameters = mwsfd_initsfdpara;
    sfd_parameters.timer_source = timer_source;
    if (SFD_IsVersionCompatible("1.940", 0x3598) != 1) {
        MWSFSVM_Error("E011081 mwPlySfdInit: Not compatible SFD Version.");
        result = -1;
    } else if (SFD_Init(&sfd_parameters) != 0) {
        result = MWSFLIB_SetErrCode(-0x12D);
    } else if (SFD_SetErrFn(0, MWSFLIB_SfdErrFunc, 0) != 0) {
        result = MWSFLIB_SetErrCode(-0x12F);
    } else {
        result = 0;
    }
    return result;
}

int MWSFD_GetUsePicUsr(void)
{
    return mwsfd_libwork.use_picture_user_data;
}

int MWSFD_GetPauseBdr(void)
{
    return mwsfd_libwork.pause_border;
}

void mwPlyFinishSfdFx(void)
{
    MwsLibraryWork* work = &mwsfd_libwork;
    int index;

    mwsfd_init_cnt--;
    if (mwsfd_init_cnt != 0) {
        return;
    }
    index = 0;
    do {
        MwsPlayer* player = &work->players[index];

        if (player->active == 1) {
            mwSfdDestroy((MWPLY)player);
        }
        index++;
    } while (index < 8);
    MWSFSVM_DeleteVfunc();
    MWSFSVM_DeleteMainFunc();
    MWSFSVM_DeleteIdleFunc();
    MWSFSFX_Finish();
    LSC_Finish();
    SFD_Finish();
    ADXT_Finish();
    MWSTM_FinishStatic();
    SJUNI_Finish();
    SJMEM_Finish();
    SJRBF_Finish();
    MWSFSVM_Finish();
}

int MWSFLIB_SetErrCode(int error)
{
    mwsfd_libwork.error_code = error;
    if (error == 0) {
        return 0;
    }
    return error;
}

void MWSFLIB_SfdErrFunc(SfdCallbackObject object, int error)
{
    void* player = object;
    if (player != 0) {
        SfdHandle* sfd = mwPlyGetSfdHn(player);
        mwsfd_err_mwsfdhn = player;
        mwsfd_err_sfdhn = sfd;
    } else {
        mwsfd_err_mwsfdhn = 0;
        mwsfd_err_sfdhn = 0;
    }
    if (error != 0) {
        mwg_sfd_errcode[mwg_sfd_errcnt] = error;
        if (mwg_sfd_errcnt < 15) {
            mwg_sfd_errcnt++;
        }
    }

    switch (error) {
    case 0xFFFFFFFD:
    case 0xFFFFFFFE:
        sprintf(mwg_sfd_errstr, "DATA ERROR(%08X)", error);
        break;
    case 0xFF000F17:
    case 0xFF000F18:
        sprintf(mwg_sfd_errstr, "SFD ERROR(%08X): 'max_width, max_height' of creation parameter is small. Increase this value.", error);
        break;
    case 0xFF000408:
    case 0xFF00040C:
    case 0xFF000F1C:
        sprintf(mwg_sfd_errstr, "SFD ERROR(%08X): Read buffer is small. Increase 'max_bps' of creation parameter.", error);
        break;
    case 0xFF000F15:
        sprintf(mwg_sfd_errstr, "SFD ERROR(%08X): Frame pool size is incorrect. Set positive integer to 'nfrm_pool_wk' of creation parameter.", error);
        break;
    case 0xFF000C04:
        sprintf(mwg_sfd_errstr, "SFD ERROR(%08X): Number of ADXT handles exceeds its maximum number. MWPLY handle uses one ADXT handle(stereo) for MWSFD_FTYPE_SFD.", error);
        break;
    default:
        sprintf(mwg_sfd_errstr, "SFD ERROR(%08X)", error);
        break;
    }
    MWSFSVM_Error(mwg_sfd_errstr);
}
