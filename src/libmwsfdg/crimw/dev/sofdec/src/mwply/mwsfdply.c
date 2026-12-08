#include "cri/sj.h"
#include "sofdec/mws_sound.h"
#include "cri/adxt_internal.h"
#include "runtime/cstring.h"
#include "sofdec/sfd_player.h"
#include "sofdec/mwsfd.h"
#include "movie/mwsfx.h"
#include "cri/lsc.h"

static const char range_handle_invalid[] =
    "E407021: mwPlyStartFnameRange: handle is invalid.";
static const char range_filename_null[] =
    "E407022: mwPlyStartFnameRange: fname is NULL.";
static const char filename_too_long[] =
    "E211121: filename is longer.";
static const char filename_range_format[] = "%08x.%08x";
static const char filename_range_failed[] =
    "E211151: ADXF_GetFnameRangeEx() faild.";


void MWSFPLY_RecordFname(MwsPlayer* player, const char* filename)
{
    if ((int)strlen(filename) > player->filename_capacity) {
        MWSFSVM_Error(filename_too_long);
        strncpy(player->filename, filename, player->filename_capacity);
    } else {
        strcpy(player->filename, filename);
    }
}

void mwPlyChkSupply(MwsPlayer* player)
{
    ADXStream* stream = player->stream;
    SfdHandle* sfd = player->sfd;

    if (stream != 0 && MWSTM_GetStat(stream) == 3) {
        SFD_TermSupply(sfd);
    }
}

void MWSFPLY_SetFlowLimit(MwsPlayer* player)
{
    int flow_limit = player->input_buffer_size;
    int adjusted_limit = 0.8 * flow_limit;

    MWSFD_SetFlowLimit(player, adjusted_limit, flow_limit);
}

static const char start_afs_invalid[] =
    "E1122638: mwPlyStartAfs: handle is invalid.";
static const char pause_handle_invalid[] =
    "E1122604 mwSfdPause; handle is invalid.";
static const char pause_failed[] =
    "E2007 mwSfdPause; can't pause (%s)";
static const char pause_on[] = "ON";
static const char pause_off[] = "OFF";
static const char stop_handle_invalid[] =
    "E1122602 mwSfdStop: handle is invalid.";
static const char stop_failed[] =
    "E2003 mwSfdStop:can't stop SFD";
static const char start_sj_handle_invalid[] =
    "E1122609 mwSfdStartSj: handle is invalid.";
static const char reset_failed[] =
    "E0203263: mw_sfd_start_ex: RESET failed.";
static const char set_additional_info_failed[] =
    "E201213 mw_sfd_start_ex: can't set AddInfSJ";
static const char standby_failed[] =
    "E20010703F mwPlySfdStandby: ";
static const char start_mem_handle_invalid[] =
    "E1122610 mwSfdStartMem: handle is invalid.";
static const char start_filename_handle_invalid[] =
    "E1122601: mwPlyStartFname: handle is invalid.";
static const char start_filename_null[] =
    "E10915C: mwPlyStartFname: fname is NULL.";
static const char pause_status_invalid[] =
    "E10821A : Invalid value of SFD_GetPaStat : %d";
static const char start_failed[] =
    "E20010703G mwPlySfdStart: ";

void mwSfdPause(MwsPlayer* player, int paused)
{
    SfdHandle* sfd;
    int pause_status;

    if (MWSFD_IsEnableHndl(player) == 0) {
        MWSFSVM_Error(pause_handle_invalid);
        return;
    }
    sfd = player->sfd;
    if (player->paused == 0 && paused == 0) {
        return;
    }
    if (MWSFD_GetPauseBdr() == 1 && player->create.file_type == 1) {
        if (SFD_GetCond(sfd, 6, &pause_status) == 0) {
            if (pause_status == 1) {
                mwlSfdSleepDecSvr(player);
            }
        } else {
            mwlSfdSleepDecSvr(player);
        }
    }
    if (SFD_Pause(sfd, paused) != 0) {
        MWSFLIB_SetErrCode(-0x136);
        MWSFSVM_Error(pause_failed, paused == 1 ? pause_on : pause_off);
    }
    MWSST_Pause(&player->sound, paused);
    player->paused = paused;
}

void mwSfdStop(MwsPlayer* player)
{
    SfdHandle* sfd;

    if (MWSFD_IsEnableHndl(player) == 0) {
        MWSFSVM_Error(stop_handle_invalid);
        return;
    }
    sfd = player->sfd;
    if (sfd != 0) {
        mwlSfdSleepDecSvr(player);
        player->status = 0;
        if (SFD_Stop(sfd) != 0) {
            MWSFLIB_SetErrCode(-0x134);
            MWSFSVM_Error(stop_failed);
        }
        MWSST_Stop(&player->sound);
        player->sound_state = 0;
        if (player->stream != 0) {
            MWSTM_ReqStop(player->stream);
        }
        LSC_Stop(player->loader);
    }
    mwPlyLinkStm(player, 0);
    player->entry_count = 0;
    LSC_Stop(player->loader);
}

void mwSfdStopDec(MwsPlayer* player)
{
    SfdHandle* sfd = player->sfd;

    if (sfd != 0) {
        mwlSfdSleepDecSvr(player);
        player->status = 0;
        if (SFD_Stop(sfd) != 0) {
            MWSFLIB_SetErrCode(-0x134);
            MWSFSVM_Error(stop_failed);
        }
        MWSST_Stop(&player->sound);
        player->sound_state = 0;
        if (player->stream != 0) {
            MWSTM_ReqStop(player->stream);
        }
        LSC_Stop(player->loader);
    }
}

static int mwPlySfdStandby(MwsPlayer* player)
{
    if (SFD_Standby(player->sfd) != 0) {
        MWSFLIB_SetErrCode(-0x137);
        MWSFSVM_Error(standby_failed);
        return -0x137;
    }
    return 0;
}

static void mw_sfd_start_ex(MwsPlayer* player)
{
    MWSFLIB_GetLibWorkPtr();
    if (player->sfd != 0) {
        if (MWSFCRE_ResetSfdHn(player) != 0) {
            MWSFSVM_Error(reset_failed);
            return;
        }
        MWSST_Reset(player);
        MWSFTAG_ResetAinfSj(player);
        if (MWSFTAG_SetAinfSj(player) != 0) {
            MWSFSVM_Error(set_additional_info_failed);
            return;
        }
        MWSFTAG_InitTagInf(player);
        MWSFFRM_InitSfhInfTable(player);
    }
    player->acquired_frames = 0;
    player->released_frames = 0;
    mwPlySfdStandby(player);
    mwSfdPause(player, player->paused);
    MWSST_Pause(&player->sound, 1);
    MWSST_StartSj(&player->sound);
    player->skipped_frames = 0;
    player->concat_stop_requested = 0;
    player->status = 1;
}

void mwSfdStartSj(MwsPlayer* player, SJ* stream)
{
    if (MWSFD_IsEnableHndl(player) == 0) {
        MWSFSVM_Error(start_sj_handle_invalid);
        return;
    }
    mwSfdStopDec(player);
    player->supply_sj = stream;
    player->supply_mode = 2;
    player->supply_buffer = 0;
    player->supply_buffer_size = 0;
    player->supply_buffer_extra_size = 0;
    mw_sfd_start_ex(player);
    MWSFCRE_SetSupplySj(player);
}

void mwSfdStartMem(MwsPlayer* player, void* buffer, int buffer_size)
{
    if (MWSFD_IsEnableHndl(player) == 0) {
        MWSFSVM_Error(start_mem_handle_invalid);
        return;
    }
    mwSfdStopDec(player);
    SJ_Destroy(player->memory_sj);
    player->memory_sj = SJMEM_Create(buffer, buffer_size);
    player->supply_sj = player->memory_sj;
    player->memory_buffer = buffer;
    player->memory_buffer_size = buffer_size;
    mw_sfd_start_ex(player);
    MWSFCRE_SetSupplySj(player);
}

void mwSfdStartFnameSub(MwsPlayer* player, const char* filename, int offset,
                        int length)
{
    player->supply_sj = player->input_sj;
    mwSfdStopDec(player);
    mw_sfd_start_ex(player);
    MWSFPLY_RecordFname(player, filename);
    player->directory = 0;
    player->file_offset = 0;
    player->file_sectors = 0xFFFFF;
    player->start_requested = 1;
    MWSFSEE_StartFnameSub1(player, offset, length, 0xFFFFF);
    MWSFSEE_StartFnameSub2(player, offset, length);
}

#pragma dont_inline on
void mwSfdStartFname(MwsPlayer* player, const char* filename)
{
    if (MWSFD_IsEnableHndl(player) == 0) {
        MWSFSVM_Error(start_filename_handle_invalid);
        return;
    }
    if (filename == 0) {
        MWSFSVM_Error(start_filename_null);
        return;
    }
    mwSfdStartFnameSub(player, filename, 0, -1);
}
#pragma dont_inline reset

int mwPlySfdStart(MwsPlayer* player)
{
    if (SFD_Start(player->sfd) != 0) {
        MWSFLIB_SetErrCode(-0x133);
        MWSFSVM_Error(start_failed);
        return -0x133;
    }
    return 0;
}
