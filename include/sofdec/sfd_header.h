#ifndef MKD_SOFDEC_SFD_HEADER_H
#define MKD_SOFDEC_SFD_HEADER_H

#include "dolphin/types.h"

typedef struct SfdHandle SfdHandle;

typedef struct SfdHeaderAudioInfo {
    int codec;
    int layer;
    int channel_count;
    int sample_rate;
} SfdHeaderAudioInfo;

typedef struct SfdHeaderVideoInfo {
    int codec;
    int bit_rate;
    int width;
    int height;
    int picture_rate;
    int has_effective_features;
    int color_type;
    int picture_type;
    int fixed_flag;
    int sequence_header_fixed_flag;
    int expand;
    int gop_n;
    int gop_m;
} SfdHeaderVideoInfo;

typedef struct SfdHeaderState {
    int processed;
    int mux_version_major;
    int mux_version_minor;
    s32 byte_rate;
    int header_size;
    int pack_type;
    int packet_size_length;
    int pack_size;
    int element_count;
    int audio_element_count;
    int video_element_count;
    int private_element_count;
    int maximum_audio_length;
    int maximum_video_length;
    int maximum_frame_count;
    int private_stream_1;
    int private_stream_2;
    int audio_stream;
    int video_stream;
    SfdHeaderAudioInfo audio;
    SfdHeaderVideoInfo video;
    int raw_header_size;
    unsigned char raw_header[0x800];
} SfdHeaderState;

RETAIL_LAYOUT_CHECK(SfdHeaderStateSizeCheck, sizeof(SfdHeaderState) == 0x894);

void SFHDS_InitFhd(SfdHeaderState* state);
void SFHDS_FinishFhd(SfdHeaderState* state);
int SFHDS_SetHdr(SfdHandle* handle, int stream_index,
                 const unsigned char* data, int size, int* header_flag);
int SFHDS_GetColType(SfdHandle* handle);
void SFHDS_Init(void);
void SFHDS_Finish(void);

int SFHDS_GetMuxVerNum(SfdHandle* handle);
void SFHDS_ReprocessHdr(SfdHandle* handle);

#endif
