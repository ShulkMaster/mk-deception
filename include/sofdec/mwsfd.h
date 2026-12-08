#ifndef SOFDEC_MWSFD_H
#define SOFDEC_MWSFD_H

#include "dolphin/types.h"
#include "sofdec/mws_alloc.h"
#include "sofdec/mws_create.h"
#include "sofdec/mws_sound.h"
#include "sofdec/sfd_player_types.h"
#include "cri/svm_callbacks.h"

typedef struct SfdHandle SfdHandle;
typedef struct MwsPlayer MwsPlayer;
typedef struct MwsPlayerInterface MwsPlayerInterface;
typedef struct SFXHandle SFXHandle;
typedef struct SJ SJ;
typedef struct ADXStream ADXStream;
typedef struct LSCObject LSCObject;

typedef struct MwsSfhInfo {
    int valid;
    int header_number;
    int color_adjustment;
    int maximum_frames;
    int effect_type;
} MwsSfhInfo;

typedef struct MwsPictureUserConfig {
    void* buffer;
    int buffer_size;
    int element_size;
} MwsPictureUserConfig;

struct MwsPlayer {
    MwsPlayerInterface* interface;
    int active;
    int status;
    MwsCreateParams create;
    int playback_mode;
    SfdHandle* sfd;
    ADXStream* stream;
    void* transport;
    LSCObject* loader;
    int requested_composition_mode;
    int composition_mode;
    int frame_sync;
    int flow_limit;
    int sleeping_server;
    int in_mwply_server;
    int in_sfd_server;
    int decoder_server_active;
    int field_070;
    signed char concat_play;
    signed char concat_stop_requested;
    signed char paused;
    unsigned char field_077;
    int entry_count;
    void* current_frame;
    int acquired_frames;
    int released_frames;
    int skipped_frames;
    int picture_structure;
    int chroma_format;
    int field_094;
    int field_098;
    int field_09C;
    int chroma_position_0;
    int chroma_position_1;
    int field_0A8;
    SFXHandle* sfx;
    void* composition_work;
    int composition_work_size;
    int header_count;
    int current_header;
    int next_header;
    MwsSfhInfo headers[8];
    MwsPictureUserConfig internal_picture_user;
    unsigned char reserved_170[0xC];
    MwsPictureUserConfig* picture_user;
    void* picture_user_buffer;
    int picture_user_capacity;
    void* picture_user_data;
    int picture_user_size;
    SJ* additional_info_sj;
    void* additional_info_buffer;
    int additional_info_buffer_size;
    void* additional_info_copy;
    int field_1A0;
    int previous_picture_order;
    int tag_state;
    unsigned char* tag_data;
    int tag_size;
    int field_1B4;
    char* filename;
    int filename_capacity;
    int start_requested;
    void* directory;
    int file_offset;
    int file_sectors;
    SJ* supply_sj;
    SJ* input_sj;
    void* input_buffer;
    int input_buffer_size;
    int input_buffer_extra_size;
    int supply_mode;
    void* supply_buffer;
    int supply_buffer_size;
    int supply_buffer_extra_size;
    SJ* memory_sj;
    void* memory_buffer;
    int memory_buffer_size;
    void* arena;
    unsigned int arena_size;
    unsigned char* arena_cursor;
    unsigned int arena_used;
    int allocation_count;
    void* allocations[32];
    MwsStHandle sound;
    int subtitle_channel;
    int field_2B0;
    int sound_state;
};

RETAIL_LAYOUT_CHECK(MwsSfhInfoSizeCheck, sizeof(MwsSfhInfo) == 0x14);
RETAIL_LAYOUT_CHECK(MwsPlayerSizeCheck, sizeof(MwsPlayer) == 0x2B8);

typedef struct MW_PLY_OBJ {
    MwsPlayerInterface* interface;
} MW_PLY_OBJ;
typedef MW_PLY_OBJ* MWPLY;

struct MwsPlayerInterface {
    void* reserved[3];
    void (*vsync)(void);
    int (*exec_server)(MwsPlayer*);
    void (*destroy)(MWPLY);
    void (*start_filename)(MwsPlayer*, const char*);
    void (*stop)(MwsPlayer*);
    int (*get_status)(MwsPlayer*);
    void (*get_time)(MwsPlayer*, int*, int*);
    void (*pause)(MwsPlayer*, int);
    void (*set_volume)(MwsPlayer*, int);
    int (*get_volume)(MwsPlayer*);
    void (*set_pan)(MwsPlayer*, int, int);
    int (*get_pan)(MwsPlayer*, int);
    void (*start_sj)(MwsPlayer*, SJ*);
    void (*start_memory)(MwsPlayer*, void*, int);
};

RETAIL_LAYOUT_CHECK(MwsPlayerInterfaceSizeCheck, sizeof(MwsPlayerInterface) == 0x44);

typedef void (*MwsServerBorderCallback)(void* object);

typedef struct MwsLibraryWork {
    int field_00;
    float frame_rate;
    int max_width;
    int frame_pool;
    int server_mode;
    unsigned char reserved_014[0x10];
    int sleeping_server;
    MwsMallocFn malloc_fn;
    MwsFreeFn free_fn;
    void* allocator_object;
    unsigned char reserved_034[4];
    int use_picture_user_data;
    int pause_border;
    MwsServerBorderCallback enter_server;
    void* enter_server_object;
    MwsServerBorderCallback leave_server;
    void* leave_server_object;
    MwsServerBorderCallback idle_server;
    void* idle_server_object;
    int server_lock;
    int vsync_lock;
    unsigned char reserved_060[8];
    int error_code;
    MwsPlayer players[8];
} MwsLibraryWork;

RETAIL_LAYOUT_CHECK(MwsLibraryWorkSizeCheck, sizeof(MwsLibraryWork) == 0x162C);

typedef struct MwsInitParam {
    float frame_rate;
    int max_width;
    int frame_pool;
    int server_mode;
    int field_10;
    int field_14;
    int field_18;
    int svm_parameter;
} MwsInitParam;

RETAIL_LAYOUT_CHECK(MwsInitParamSizeCheck, sizeof(MwsInitParam) == 0x20);

#ifdef __cplusplus
extern "C" {
#endif

extern int mwsfd_init_flag;
extern int mwg_vcnt;

void mwPlyInitSfdFx(MwsInitParam* parameter);
void mwPlyFinishSfdFx(void);
MwsPlayer* mwPlyCreateSofdec(MwsCreateParams* params);
void mwPlySetAudioCh(MwsPlayer* player, int channel);
void mwPlySetSubtitleCh(MwsPlayer* player, int channel);
void mwPlySetSyncMode(MwsPlayer* player, int mode);
void mwPlySetFrmSync(MwsPlayer* player, int sync);
void mwPlyStartFnameLp(MwsPlayer* player, const char* filename);
void mwPlyGetCurFrm(void* object, void* output);
void mwPlyRelCurFrm(MwsPlayer* player);
int MWSFD_GetUsePicUsr(void);
int MWSFD_GetPauseBdr(void);
int MWSFLIB_SetErrCode(int error);
MwsLibraryWork* MWSFLIB_GetLibWorkPtr(void);
void MWSFLIB_SfdErrFunc(SfdCallbackObject object, int error);
int MWSFCRE_ResetSfdHn(MwsPlayer* player);
void MWSFCRE_SetSupplySj(MwsPlayer* player);
void MWSFPLY_RecordFname(MwsPlayer* player, const char* filename);
void mwPlyChkSupply(MwsPlayer* player);
void MWSFPLY_SetFlowLimit(MwsPlayer* player);
void mwSfdPause(MwsPlayer* player, int paused);
void mwSfdStop(MwsPlayer* player);
void mwSfdStopDec(MwsPlayer* player);
void mwSfdDestroy(MWPLY handle);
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
void MWSFSVM_EntryMainFunc(SVMServerFunction function, void* object);
void MWSFSVM_EntryIdleFunc(SVMServerFunction function, void* object);
void MWSFSVM_EntryIdVfunc(int id, SVMServerFunction function, void* object);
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
int MWSFRNA_GetOutPan(MwsPlayer* player, int channel);
void MWSFRNA_SetOutPan(MwsPlayer* player, int channel, int pan);
int MWSFRNA_GetOutVol(MwsPlayer* player);
void MWSFRNA_SetOutVol(MwsPlayer* player, int volume);
void mwPlySaveRsc(void);

#ifdef __cplusplus
}
#endif

#endif
