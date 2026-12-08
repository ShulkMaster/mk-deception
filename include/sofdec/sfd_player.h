#ifndef MKD_SOFDEC_SFD_PLAYER_H
#define MKD_SOFDEC_SFD_PLAYER_H

#include "dolphin/types.h"
#include "sofdec/sfd_library.h"

typedef struct MPVPlaneSet MPVPlaneSet;

typedef void (*SfdPlayerRecordFrameFn)(SfdHandle* handle, void* frame);
typedef void (*SfdPlayerConditionFn)(SfdHandle* handle, int parameter,
                                     int* picture_counts);
typedef struct SfdPlayerPtsInfo {
    long long pts;
    int size;
} SfdPlayerPtsInfo;
typedef int (*SfdPlayerSetPtsInfoFn)(SfdPtsManager* state,
                                     const SfdPlayerPtsInfo* info);
typedef void (*SfmpsElementCallback)(void* argument, int element_id);

typedef struct SfdAdxtParameters {
    int stream_buffer_size;
    int stream_buffer_extra_size;
    void* stream_buffer;
    int maximum_channels;
    int decoder_work_size;
    int decoder_buffer_size;
    void* decoder_buffer;
} SfdAdxtParameters;

RETAIL_LAYOUT_CHECK(SfdAdxtParametersSizeCheck,
    sizeof(SfdAdxtParameters) == 0x1C);

SfdConditionValue SFSET_GetCond(SfdHandle* handle, int condition);
int SFD_GetTrHn(SfdHandle* handle, int transport_index, void** output);
int SFD_GetCond(SfdHandle* handle, int condition, int* value);
int SFD_SetCond(SfdHandle* handle, int condition, SfdConditionValue value);
int SFD_GetHnStat(SfdHandle* handle);
int SFPL2_Standby(SfdHandle* handle);
int SFPL2_Pause(SfdHandle* handle, int paused);
void SFTIM_InitHn(SfdHandle* handle, SfdTimerState* state);
void SFTIM_VbIn(void);
void SFSEE_InitHn(SfdSeekState* state);
void SFSEE_ExecServer(SfdHandle* handle);
void SFSEE_FixAvPlay(SfdHandle* handle, int video_enabled,
                     int audio_enabled);
int SFD_EntrySeek(SfdHandle* handle, SfdSeeWork* work);
int SFD_SetByteRate(SfdHandle* handle, int byte_rate);
int SFD_SetFileSize(SfdHandle* handle, int file_size);
int SFD_SetTotTime(SfdHandle* handle, int value, int scale);
int SFD_SetSeekPos(SfdHandle* handle, int position);
int SFD_SetUsrTimeFn(SfdHandle* handle, SfdTimeSourceFn callback);
int SFD_SetUsrIsSkipFn(SfdHandle* handle, SfdUserIsSkipFn callback);
int SFD_SetExtClockFn(SfdHandle* handle, SfdExternalClockFn callback, int arg0,
                      SfdCallbackObject arg1);
int SFD_GetFps(SfdHandle* handle, int* frame_rate);
int SFD_GetTime(SfdHandle* handle, int* value, int* scale);
int SFD_SetSpeed(SfdHandle* handle, int speed);
void SFD_SetAdxtPara(SfdAdxtParameters* parameters);
int SFD_GetOutVol(SfdHandle* handle);
void SFD_SetOutVol(SfdHandle* handle, int volume);
int SFD_GetOutPan(SfdHandle* handle, int channel);
void SFD_SetOutPan(SfdHandle* handle, int channel, int pan);
int SFD_SetVideoPts(SfdHandle* handle, unsigned char* entries, int buffer_size);
int SFMPV_SaveCond(SfdHandle* handle, int* conditions, int buffer_size);
void SFMPV_RestoreCond(SfdHandle* handle, const int* conditions, int count);

int SFD_SetSupplySj(SfdHandle* handle, SfdBufferSupply* supply);
int SFD_SetElementOutSj(SfdHandle* handle, int element_id, SJ* stream,
                        SfmpsElementCallback callback,
                        void* callback_argument);
void SFD_RelFrm(SfdHandle* handle, void* frame);
int SFD_GetFrm(SfdHandle* handle, void** frame);
int SFD_TermSupply(SfdHandle* handle);
int SFPLY_GetResetFlg(void);
int SFD_Stop(SfdHandle* handle);
int SFD_Start(SfdHandle* handle);
int SFD_Destroy(SfdHandle* handle);
SfdHandle* SFD_Create(SfdCreateConfig* create,
                     const void* transport_buffer_setup);
int SFD_ExecOne(SfdHandle* handle);
int SFD_IsSvrWait(void);
void SFPLY_AddSkipPic(SfdHandle* handle, int count, int parameter);
void SFPLY_AddDecPic(SfdHandle* handle, int count, int parameter);
int SFD_IsHnSvrWait(SfdHandle* handle);
void SFD_VbIn(void);
void SFPLY_Init(void);

extern SfdPlayerRecordFrameFn SFPLY_recordgetfrm;
extern int sfply_last_hnctrl_wksiz;
extern SfdPlayerSetPtsInfoFn SFPLY_SetPtsInfo;
extern void (*SFPLY_ResetPtsm)(SfdPtsManager* pts);
extern const unsigned int SFPLY_cond_dfl[101];

int SFD_SetMpvCond(SfdHandle* handle, int condition, int value);
void SFD_CalcYccPlane(void* buffer, int width, int height, MPVPlaneSet* output);
int SFD_IsNextFrmReady(SfdHandle* handle);
int SFD_SetPicUsrBuf(SfdHandle* handle, void* buffer, int buffer_count, int buffer_size);
int SFD_SetAudioCh(SfdHandle* handle, int channel);
int SFD_Standby(SfdHandle* handle);
int SFD_Pause(SfdHandle* handle, int pause);
void SFAOAP_SetSpeed(SfdHandle* handle, int speed);

#endif
