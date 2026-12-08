#ifndef MKD_SOFDEC_SFD_TRANSPORT_H
#define MKD_SOFDEC_SFD_TRANSPORT_H

#include "dolphin/types.h"
#include "cri/sj.h"
#include "sofdec/sfd_error.h"
#include "sofdec/sfd_header.h"
#include "sofdec/sfd_player_types.h"
#include "sofdec/sfd_timer.h"

typedef struct SfdTransportInterface SfdTransportInterface;
typedef struct SfdTransportSetup SfdTransportSetup;
typedef struct SfdVideoFrameState SfdVideoFrameState;
typedef void (*SfdBufferHandleCallback)(SfdHandle* handle, int stream_index);
typedef void (*SfdBufferObjectCallback)(SfdCallbackObject object,
                                        int stream_index);

typedef struct SfdBufferChannel {
    SJ* stream_joint;
    SfdBufferHandleCallback handle_callback;
    SfdBufferObjectCallback object_callback;
    SfdCallbackObject object;
} SfdBufferChannel;

typedef struct SfdPtsEntry {
    long long pts;
    unsigned char* data;
    int size;
} SfdPtsEntry;

typedef struct SfdPtsQueue {
    SfdPtsEntry* entries;
    int capacity;
    int count;
    int write_index;
    int read_index;
} SfdPtsQueue;

typedef struct SfdBufferSupply {
    int kind;
    SJ* stream_joint;
    unsigned char* buffer;
    int buffer_size;
    int extra_size;
    int field_14;
} SfdBufferSupply;

typedef struct SfdBufferRingWork {
    SfdBufferSupply supply;
    unsigned char* delimiter_position;
    unsigned char* delimiter_end;
    int write_total;
    int read_total;
    SfdPtsQueue pts_queue;
} SfdBufferRingWork;

typedef struct SfdBufferTransfer {
    SJCK chunks[2];
    int reserved[3];
} SfdBufferTransfer;

typedef struct SfdBufferVideoWork {
    unsigned char* buffer;
    int buffer_size;
    int reserved_08;
    int reserved_0C;
    SfdVideoFrameState* video_frames;
} SfdBufferVideoWork;

typedef struct SfdBufferAudioWork {
    unsigned char* buffer;
    int buffer_size;
    int reserved[7];
    int reserved_tail[3];
} SfdBufferAudioWork;

typedef union SfdBufferWork {
    SfdBufferRingWork ring;
    SfdBufferVideoWork video;
    SfdBufferAudioWork audio;
    SfdBufferChannel user_channels[3];
} SfdBufferWork;

typedef int (*SfdTransportLifecycleFn)(SfdHandle* handle);
typedef int (*SfdTransportPauseFn)(SfdHandle* handle, int state);
typedef int (*SfdTransportTransferFn)(SfdHandle* handle,
                                      SfdTransportValue parameter,
                                      int value);
typedef int (*SfdTransportBufferFn)(SfdHandle* handle, void* buffer);

struct SfdTransportInterface {
    SfdTransportLifecycleFn init;
    SfdTransportLifecycleFn finish;
    SfdTransportLifecycleFn exec_server;
    SfdTransportLifecycleFn create;
    SfdTransportLifecycleFn destroy;
    SfdTransportLifecycleFn standby;
    SfdTransportLifecycleFn start;
    SfdTransportLifecycleFn stop;
    SfdTransportPauseFn pause;
    SfdTransportBufferFn get_write;
    SfdTransportTransferFn add_write;
    SfdTransportBufferFn get_read;
    SfdTransportTransferFn add_read;
    SfdTransportTransferFn seek;
};

typedef struct SfdBufferState {
    int storage_mode;
    int active;
    int prepared;
    int terminated;
    SfdBufferWork work;
    int input_transport;
    int output_transport;
    int reserved_54[8];
} SfdBufferState;

typedef struct SfdVideoFrameInfo {
    int width, height, macroblocks_per_row, macroblock_rows;
    int picture_type;
    int display_time_value, display_time_scale;
    int output_format;
    void* frame_buffer;
    int decoded_dct_count, skipped_dct_count, picture_order, time_value,
        concat_time_value;
    void* picture_user_buffer;
    int field_3C, field_40, reserved_44, display_mode, reserved_4C;
    long long picture_pts;
    int field_58, field_5C, field_60, field_64;
    short field_68, field_6A;
    unsigned char fields_6C[0x0F];
    unsigned char reserved_7B[5];
} SfdVideoFrameInfo;

struct SfdVideoFrameState {
    int state;
    int field_04;
    SfdVideoFrameInfo info;
};

typedef struct SfdBufferCreateConfig {
    const SfdTransportSetup* transport_setup;
    unsigned char* memory;
    int buffer_sizes[7];
    int field_24;
    int ring_alignment;
} SfdBufferCreateConfig;

typedef struct SfdCreateConfig {
    SfdBufferCreateConfig buffer;
    int picture_user_buffer_minimum;
    int maximum_width;
    int maximum_height;
    int video_output_format;
    unsigned char* handle_memory;
    int handle_memory_size;
} SfdCreateConfig;

typedef struct SfdTransportState {
    int prepared;
    int terminated;
    void* context;
    const SfdTransportInterface* interface;
    int input_buffer;
    int output_buffer;
    int output_buffer2;
    int output_buffer3;
    int state;
    unsigned char unknown_0024[0x20];
} SfdTransportState;

typedef struct SfdUserOutputWork {
    int state;
    SfdBufferChannel channels[3];
} SfdUserOutputWork;

struct SfdTransportSetup {
    const SfdTransportInterface* entries[9];
};

typedef struct SfdTransportRegistry {
    const SfdTransportInterface* entries[15];
} SfdTransportRegistry;

typedef struct SfdAudioOutputCallbacks SfdAudioOutputCallbacks;
typedef void (*SfdAudioSetPanFn)(SfdHandle*, int, int,
                                 SfdAudioOutputCallbacks*);
typedef int (*SfdAudioGetPanFn)(SfdHandle*, int,
                                SfdAudioOutputCallbacks*);
typedef void (*SfdAudioSetVolumeFn)(SfdHandle*, int,
                                    SfdAudioOutputCallbacks*);
typedef int (*SfdAudioGetVolumeFn)(SfdHandle*, SfdAudioOutputCallbacks*);
typedef void (*SfdAudioSetSpeedFn)(SfdHandle*, int);

struct SfdAudioOutputCallbacks {
    void* output_context;
    SfdAudioSetPanFn set_pan;
    SfdAudioGetPanFn get_pan;
    SfdAudioSetVolumeFn set_volume;
    SfdAudioGetVolumeFn get_volume;
    SfdAudioSetSpeedFn set_speed;
    int reserved_18;
};

struct SfdHandle {
    SfdCreateConfig create_config;
    int change_flag;
    int playback_state;
    int requested_state;
    int pause_switch;
    int pause_count;
    unsigned char unknown_0058[0x20];
    SfdHeaderState header_state;
    SfdPlaybackSettings playback_settings;
    int field_094C;
    SfdPlaybackRuntime playback_runtime;
    SfdErrorInfo error_info;
    SfdConditionValue conditions_primary[100];
    SfdConditionValue conditions_secondary[100];
    int field_0D24;
    SfdTimerState timer_state;
    SfdBufferState buffers[8];
    SfdVideoFrameState video_frames[16];
    SfdTransportState transports[9];
    unsigned char unknown_218C[4];
    unsigned char mps_work_storage[0x168];
    unsigned char unknown_22F8[0xA8];
    unsigned char mpv_work_storage[0x1020];
    unsigned char unknown_33C0[0xB4];
    SfdAudioOutputCallbacks audio_output_callbacks;
    SfdUserOutputWork user_output_work;
    int field_34C4;
    SfdSeekState seek_state;
    SfdTimerSummary timer_summaries[6];
};

typedef struct SfdBufferHn {
    unsigned char pad[0x1308];
    SfdBufferState buffer;
} SfdBufferHn;

#define SFBUF_GET_HN(handle, n) \
    ((SfdBufferHn*)((unsigned char*)(handle) + (n) * sizeof(SfdBufferState)))

RETAIL_LAYOUT_CHECK(SfdTransportInterfaceSizeCheck,
    sizeof(SfdTransportInterface) == 0x38);
RETAIL_LAYOUT_CHECK(SfdBufferChannelSizeCheck,
    sizeof(SfdBufferChannel) == 0x10);
RETAIL_LAYOUT_CHECK(SfdPtsQueueSizeCheck, sizeof(SfdPtsQueue) == 0x14);
RETAIL_LAYOUT_CHECK(SfdPtsEntrySizeCheck, sizeof(SfdPtsEntry) == 0x10);
RETAIL_LAYOUT_CHECK(SfdBufferRingWorkSizeCheck,
    sizeof(SfdBufferRingWork) == 0x3C);
RETAIL_LAYOUT_CHECK(SfdBufferTransferSizeCheck,
    sizeof(SfdBufferTransfer) == 0x1C);
RETAIL_LAYOUT_CHECK(SfdBufferSupplySizeCheck, sizeof(SfdBufferSupply) == 0x18);
RETAIL_LAYOUT_CHECK(SfdBufferVideoWorkSizeCheck,
    sizeof(SfdBufferVideoWork) == 0x14);
RETAIL_LAYOUT_CHECK(SfdBufferAudioWorkSizeCheck,
    sizeof(SfdBufferAudioWork) == 0x30);
RETAIL_LAYOUT_CHECK(SfdBufferWorkSizeCheck, sizeof(SfdBufferWork) == 0x3C);
RETAIL_LAYOUT_CHECK(SfdBufferStateSizeCheck, sizeof(SfdBufferState) == 0x74);
RETAIL_LAYOUT_CHECK(SfdVideoFrameStateSizeCheck,
    sizeof(SfdVideoFrameState) == 0x88);
RETAIL_LAYOUT_CHECK(SfdTransportStateSizeCheck,
    sizeof(SfdTransportState) == 0x44);
RETAIL_LAYOUT_CHECK(SfdUserOutputWorkSizeCheck,
    sizeof(SfdUserOutputWork) == 0x34);
RETAIL_LAYOUT_CHECK(SfdTransportSetupSizeCheck,
    sizeof(SfdTransportSetup) == 0x24);
RETAIL_LAYOUT_CHECK(SfdBufferCreateConfigSizeCheck,
    sizeof(SfdBufferCreateConfig) == 0x2C);
RETAIL_LAYOUT_CHECK(SfdCreateConfigSizeCheck, sizeof(SfdCreateConfig) == 0x44);
RETAIL_LAYOUT_CHECK(SfdTransportRegistrySizeCheck,
    sizeof(SfdTransportRegistry) == 0x3C);
RETAIL_LAYOUT_CHECK(SfdAudioOutputCallbacksSizeCheck,
    sizeof(SfdAudioOutputCallbacks) == 0x1C);
RETAIL_LAYOUT_CHECK(SfdHandleSizeCheck, sizeof(SfdHandle) == 0x3598);

void SFPTS_InitPtsQue(SfdPtsQueue* queue);
int SFPTS_IsPtsQueFull(SfdHandle* handle, int buffer_index);
int SFPTS_ReadPtsQue(SfdHandle* handle, int buffer_index,
                     unsigned int position, SfdPtsEntry* output);
int SFPTS_WritePtsQue(SfdHandle* handle, int buffer_index,
                      SfdPtsEntry* entry, int* full);
void SFSET_SetCond(SfdHandle* handle, int condition,
                   SfdConditionValue value);
SfdConditionValue SFSET_GetCond(SfdHandle* handle, int condition);
int SFBUF_GetTermFlg(SfdHandle* handle, int buffer_index);
void SFBUF_SetTermFlg(SfdHandle* handle, int buffer_index, int terminated);
int SFBUF_RingGetDataSiz(SfdHandle* handle, int buffer_index);
int SFBUF_GetWTot(SfdHandle* handle, int buffer_index);
int SFBUF_GetRTot(SfdHandle* handle, int buffer_index);
int SFBUF_GetPrepFlg(SfdHandle* handle, int buffer_index);
void SFBUF_SetPrepFlg(SfdHandle* handle, int buffer_index, int prepared);
int SFBUF_VfrmAddRead(SfdHandle* handle, int buffer_index,
                      SfdTransportValue amount);
int SFBUF_VfrmGetRead(SfdHandle* handle, int buffer_index, void** output);
int SFBUF_SetSupplySj(SfdHandle* handle, SfdBufferSupply* supply);
void SFBUF_SetUoch(SfdHandle* handle, int buffer_index, int channel,
                   SfdBufferChannel* config);
void SFBUF_GetUoch(SfdHandle* handle, int buffer_index, int channel,
                   SfdBufferChannel* output);
int SFBUF_RingAddWrite(SfdHandle* handle, int buffer_index, int parameter,
                       int value);
int SFBUF_RingGetWrite(SfdHandle* handle, int buffer_index,
                       SfdBufferTransfer* transfer);
int SFBUF_RingAddRead(SfdHandle* handle, int buffer_index, int amount);
int SFBUF_RingGetRead(SfdHandle* handle, int buffer_index,
                      SfdBufferTransfer* transfer);
int SFBUF_RingGetSj(SfdHandle* handle, int buffer_index, SJ** output);
void SFBUF_RingSetDlm(SfdHandle* handle, int buffer_index,
                      unsigned char* position, unsigned char* end_position);
void SFBUF_RingGetDlm(SfdHandle* handle, int buffer_index,
                      unsigned char** position, unsigned char** end_position);
void SFBUF_GetFlowCnt(SJ* stream_joint, int* write_count, int* read_count);
long long SFBUF_UpdateFlowCnt(long long count, unsigned int position);
void SFBUF_AddRtotSj(SfdHandle* handle, int buffer_index, int amount);
int SFBUF_GetRingBufSiz(SfdHandle* handle, int buffer_index);
int SFBUF_InitHn(SfdHandle* handle, SfdBufferState* buffers,
                 SfdBufferCreateConfig* create);
void SFBUF_DestroySj(SfdHandle* handle);
void SFBUF_Init(int* work);
void SFBUF_Finish(int* work);
int SFTRN_GetTermFlg(SfdHandle* handle, int transport_index);
void SFTRN_SetTermFlg(SfdHandle* handle, int transport_index, int terminated);
int SFTRN_GetPrepFlg(SfdHandle* handle, int transport_index);
void SFTRN_SetPrepFlg(SfdHandle* handle, int transport_index, int prepared);
int SFCON_IsVideoEndcodeSkip(SfdHandle* handle);
int SFCON_IsSystemEndcodeSkip(SfdHandle* handle);
int SFCON_IsEndcodeSkip(SfdHandle* handle);
int SFCON_ReadTotSmplQue(SfdHandle* handle, int* samples, int* sample_rate);
int SFCON_WriteTotSmplQue(SfdHandle* handle, int samples, int sample_rate);
void SFCON_UpdateConcatTime(SfdHandle* handle, int concat_time);
int SFD_SetConcatPlay(SfdHandle* handle);
int SFTRN_IsSetup(SfdHandle* handle, int transport_index);
int SFTRN_CallTrtTrif(SfdHandle* handle, int transport_index,
                      int callback_index, SfdTransportValue parameter,
                      int value);
int SFTRN_CallTrSetup(SfdHandle* handle, int callback_index);
int SFTRN_InitHn(SfdHandle* handle, SfdTransportState* transports,
                 SfdBufferCreateConfig* create,
                 const void* buffer_setup);
int SFTRN_Finish(SfdTransportRegistry* registry);
int SFTRN_Init(SfdTransportRegistry* registry,
               SfdTransportRegistry* source);

int SFD_SetUsrSj(SfdHandle* handle, int channel, SJ* stream_joint,
                 SfdBufferHandleCallback callback);

extern const SfdTransportInterface SFD_tr_in_mem;
extern const SfdTransportInterface SFD_tr_sd_mps;
extern const SfdTransportInterface SFD_tr_vd_mpv;
extern const SfdTransportInterface SFD_tr_ad_adxt;
extern const SfdTransportInterface SFD_tr_vo_manu;
extern const SfdTransportInterface SFD_tr_ao_auto_p;
extern const SfdTransportInterface SFD_tr_uo;

int SFMPS_GetConcatCnt(SfdHandle* handle);

#endif
