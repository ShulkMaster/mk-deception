#ifndef MKD_SOFDEC_SFD_MPVF_H
#define MKD_SOFDEC_SFD_MPVF_H

#include "sofdec/mpv_mc.h"
#include "sofdec/sfd_player_types.h"
#include "sofdec/sfd_transport.h"

typedef struct SfdVideoFrameState SfdVideoFrameState;

typedef struct SfdMpvPictureUserData {
    void* buffer;
    int size;
} SfdMpvPictureUserData;

typedef struct SfdMpvPictureUserBuffers {
    void* base;
    int buffer_count;
    int buffer_size;
    SfdMpvPictureUserData entries[17];
} SfdMpvPictureUserBuffers;

typedef struct SfdMpvAuxWork {
    SfdMpvPictureUserBuffers picture_buffers;
    long long picture_pts;
} SfdMpvAuxWork;

typedef struct SfdMpvParameters {
    s32 chroma_width;
    s32 chroma_height;
    s32 width;
    s32 height;
    s32 reference_buffer;
    s32 maximum_width;
    s32 maximum_height;
    s32 frame_count;
    s32 frame_buffer;
} SfdMpvParameters;

RETAIL_LAYOUT_CHECK(SfdMpvParametersSizeCheck,
    sizeof(SfdMpvParameters) == 0x24);

typedef struct SfdMpvFrame {
    int state;
    int reference_count;
    void* frame_buffer;
    SfdTimerTimeUnit time_unit;
    int display_time_value;
    int display_time_scale;
    int decoded_dct_count;
    int skipped_dct_count;
    int picture_order;
    int time_value;
    int concat_time_value;
    SfdMpvPictureUserData* picture_user_buffer;
    MPVPictureInfo picture_info;
    long long picture_pts;
} SfdMpvFrame;

typedef struct SfdMpvFrameWork {
    MPVContext* decoder;
    SfdMpvParameters setup_values;
    void* saved_pair[2];
    void* address_table[16];
    SfdMpvFrame* active_frame;
    int decode_state;
    int decode_mode;
    int decoder_terminated;
    int gop_state;
    int skip_count;
    int concat_count;
    MPVPictureInfo picture_info;
    int last_group_count;
    int new_group;
    int active_size_threshold;
    int pts_temporal_reference;
    int pts_picture_offset;
    int pts_max_delta;
    int reserved_124;
    SfdPtsEntry pts_entry;
    int plane_indices[2];
    MPVPlaneSet planes[2];
    SfdMpvFrame* reference_frames[2];
    SfdMpvFrame* pending_frame;
    int frame_state[3];
    int frame_count;
    int reserved_17C;
    SfdMpvFrame frames[16];
    SfdMpvAuxWork aux;
} SfdMpvFrameWork;

RETAIL_LAYOUT_CHECK(SfdMpvFrameSizeCheck, sizeof(SfdMpvFrame) == 0xE0);
RETAIL_LAYOUT_CHECK(SfdMpvFrameWorkSizeCheck,
    sizeof(SfdMpvFrameWork) == 0x1020);

void SFD_SetMpvParaTbl(SfdMpvParameters* parameters,
                       void** reference_buffers,
                       void** frame_buffers);
int SFMPVF_IsNextFrmReady(SfdHandle* handle);
SfdMpvFrame* SFMPVF_HoldFrm(SfdHandle* handle, int* sole_frame);
void SFMPVF_EndRefFrm(SfdMpvFrame* frame);
void SFMPVF_EndDrawFrm(SfdMpvFrame* frame);
void SFMPVF_RefStbyFrm(SfdMpvFrame* frame);
void SFMPVF_StbyFrm(SfdMpvFrame* frame);
void SFMPVF_FreeFrm(SfdMpvFrame* frame);
SfdMpvFrame* SFMPVF_AllocFrm(SfdHandle* handle);
int SFMPVF_GetNumFrm(SfdHandle* handle);
void SFMPVF_SetGopStat(SfdHandle* handle, int state);
int SFMPVF_IsTermDec(SfdHandle* handle);
void SFMPVF_TermDec(SfdHandle* handle);
SfdVideoFrameState* SFMPVF_SearchVfrmData(SfdHandle* handle,
                                          const SfdMpvFrame* frame);
SfdMpvFrame* SFMPVF_SearchFrmObj(SfdHandle* handle,
                                 const SfdVideoFrameInfo* info);

#endif
