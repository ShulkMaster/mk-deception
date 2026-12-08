#ifndef MKD_SOFDEC_SFD_SEE_H
#define MKD_SOFDEC_SFD_SEE_H

#include "dolphin/types.h"
#include "sofdec/sfd_header.h"
#include "sofdec/sfd_player_types.h"

typedef struct SfmpsSavedSystemHeaders {
    unsigned char data[2][0xB0];
    int length[2];
} SfmpsSavedSystemHeaders;

typedef struct SfmpsSeekSnapshot {
    int active;
    int mux_rate;
    int rate_bound;
    int video_bound;
    int audio_bound;
    int field_014;
    long long scr_base;
    long long video_pts_baseline;
    int first_video_stream;
    int first_audio_stream;
    SfmpsSavedSystemHeaders system_headers;
} SfmpsSeekSnapshot;

typedef struct SfdMpvRawHeader {
    unsigned char data[0x200];
    int size;
} SfdMpvRawHeader;

typedef struct SfdMpvSeekCache {
    int valid;
    int byte_rate;
    int byte_rate_valid;
    SfdTimerTimeUnit initial;
    SfdMpvRawHeader raw_header;
} SfdMpvSeekCache;

typedef struct SfdAdxtSeekInfo {
    int ready;
    int byte_rate;
    int field_08;
    int channels;
    int sample_rate;
    int sample_count;
} SfdAdxtSeekInfo;

typedef struct SfdSeeTiming {
    unsigned char unknown_0000[0x80];
    int byte_rate;
    int discovered_file_size;
    int discovered_total_time_value;
    int discovered_total_time_scale;
    int video_enabled;
    int audio_enabled;
    int field_98;
    int file_size;
    int total_time_value;
    int total_time_scale;
    int requested_byte_rate;
    int seek_position;
    int field_B0;
    int field_B4;
    int current_total_time_value;
    int current_total_time_scale;
} SfdSeeTiming;

struct SfdSeeWork {
    int analyzed;
    int analyzed_byte_rate;
    int field_08;
    SfdHeaderState header;
    SfmpsSeekSnapshot system;
    unsigned char unknown_0A38[0x98];
    SfdMpvSeekCache video;
    SfdAdxtSeekInfo audio;
    unsigned char unknown_0D24[4];
    SfdSeeTiming timing;
};

RETAIL_LAYOUT_CHECK(SfmpsSavedSystemHeadersSizeCheck,
    sizeof(SfmpsSavedSystemHeaders) == 0x168);
RETAIL_LAYOUT_CHECK(SfmpsSeekSnapshotSizeCheck,
    sizeof(SfmpsSeekSnapshot) == 0x198);
RETAIL_LAYOUT_CHECK(SfdMpvSeekCacheSizeCheck, sizeof(SfdMpvSeekCache) == 0x23C);
RETAIL_LAYOUT_CHECK(SfdAdxtSeekInfoSizeCheck, sizeof(SfdAdxtSeekInfo) == 0x18);
RETAIL_LAYOUT_CHECK(SfdSeeTimingSizeCheck, sizeof(SfdSeeTiming) == 0xC0);
RETAIL_LAYOUT_CHECK(SfdSeeWorkSizeCheck, sizeof(SfdSeeWork) == 0xDE8);

#endif
