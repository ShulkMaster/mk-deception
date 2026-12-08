#include "cri/sj.h"
#include "sofdec/sfd_transport.h"
#include "sofdec/mwsfd.h"
#include "movie/mwsfx.h"
#include "cri/lsc.h"

static const char filename_format[] = "%08x.%08x";
static const char start_invalid[] =
    "E1122630: mwPlyStartFnameLp: handle is invalid.";
static const char start_null[] =
    "E10915A: mwPlyStartFnameLp: fname is NULL.";
static const char entry_invalid[] =
    "E1122633: mwPlyEntryFname: handle is invalid.";
static const char entry_null[] =
    "E10915B: mwPlyEntryFname: fname is NULL.";
static const char entry_failed[] =
    "E204021: mwPlyEntryFname: Can't entry file'%s'";
static const char loop_invalid[] =
    "E1122641: mwPlySetLpFlg: handle is invalid.";
static const char seamless_invalid[] =
    "E1122634: mwPlyStartSeamless: handle is invalid.";
static const char link_invalid[] =
    "E1122642: mwPlyLinkStm: handle is invalid.";
static const char link_failed[] =
    "E99072101 mwPlyLinkStm: can't link stream";
static const char get_filename_invalid[] =
    "E1122637: mwPlyGetSlFname: handle is invalid.";
static const char stream_number_invalid[] =
    "E10821B : Invalid value of stm_no : %d";
static const char range_start_invalid[] =
    "E407024: mwPlyStartFnameRangeLp: handle is invalid.";
static const char range_entry_invalid[] =
    "E407023: mwPlyEntryFnameRange: handle is invalid.";
static const char afs_start_invalid[] =
    "E1122632: mwPlyStartAfsLp: handle is invalid.";
static const char afs_entry_invalid[] =
    "E1122636: mwPlyEntryAfs: handle is invalid.";
static const char afs_entry_failed[] =
    "E008311 mwPlyEntryAfs: can't entry pid=%d fid=%d";
static const char release_seamless_invalid[] =
    "E1122635: mwPlyReleaseSeamless: handle is invalid.";
static const char release_loop_invalid[] =
    "E1122631: mwPlyReleaseLp: handle is invalid.";

void mwPlyLinkStm(MwsPlayer* player, int link)
{
    SfdHandle* sfd;

    if (MWSFD_IsEnableHndl(player) == 0) {
        MWSFSVM_Error(link_invalid);
        return;
    }
    sfd = player->sfd;
    if (player->concat_play == 1 && link == 0) {
        player->concat_stop_requested = 1;
    }
    if (player->concat_play == 0 && link == 1) {
        if (SFD_SetConcatPlay(sfd) != 0) {
            MWSFSVM_Error(link_failed);
        }
    }
    player->concat_play = link;
}

void MWSFLSC_SetFlowLimit(MwsPlayer* player, int minimum_buffer_size)
{
    if (player->loader != 0) {
        LSC_SetFlowLimit(player->loader, minimum_buffer_size);
    }
}

int MWSFLSC_IsFsStatErr(LSCObject* loader)
{
    return LSC_GetStat(loader) == 3;
}

void mwPlyEntryFname(MwsPlayer* player, const char* filename)
{
    if (MWSFD_IsEnableHndl(player) == 0) {
        MWSFSVM_Error(entry_invalid);
        return;
    }
    if (filename == 0) {
        MWSFSVM_Error(entry_null);
        return;
    }
    if (LSC_EntryFname(player->loader, filename) < 0) {
        player->status = 4;
        MWSFSVM_Error(entry_failed, filename);
        return;
    }
    player->entry_count++;
}

static inline void mwPlySetLpFlg(MwsPlayer* player, int loop)
{
    if (MWSFD_IsEnableHndl(player) == 0) {
        MWSFSVM_Error(loop_invalid);
        return;
    }
    LSC_SetLpFlg(player->loader, loop);
}

static inline void mwPlyStartSub(void* handle)
{
    MwsPlayer* player = handle;

    mwPlyLinkStm(handle, 1);
    mwSfdStartSj(player, player->input_sj);
    MWSFPLY_SetFlowLimit(player);
    LSC_Start(player->loader);
    if (player->supply_sj != 0) {
        SJ_Reset(player->supply_sj);
    }
    MWSFCRE_SetSupplySj(player);
}

void mwPlyStartSeamless(MwsPlayer* player)
{
    if (MWSFD_IsEnableHndl(player) == 0) {
        MWSFSVM_Error(seamless_invalid);
        return;
    }
    mwPlyStartSub(player);
}

void mwPlyStartFnameLp(MwsPlayer* player, const char* filename)
{
    if (MWSFD_IsEnableHndl(player) == 0) {
        MWSFSVM_Error(start_invalid);
        return;
    }
    if (filename == 0) {
        MWSFSVM_Error(start_null);
        return;
    }
    MWSFPLY_RecordFname(player, filename);
    LSC_Stop(player->loader);
    mwPlyEntryFname(player, player->filename);
    mwPlySetLpFlg(player, 1);
    mwPlyStartSeamless(player);
}
