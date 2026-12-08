#ifndef MKD_SOUND_TRACKER_H
#define MKD_SOUND_TRACKER_H

#include "msl/msl_types.h"
#include "math/gxVect.h"
#include "runtime/mk_struct.h"

typedef struct TrackedSound {
    MkHdr hdr;
    MslSoundHandle sound_handle;
    int sound_id;
    union {
        Vec pos;
        struct {
            float pos_x;
            float pos_y;
            float pos_z;
        };
    };
    float max_dist;
    float min_dist;
    int out_of_range;
    int positional_pan;
    int tracking_enabled;
    int owner_uid;
} TrackedSound;

typedef struct SoundTrackerPdata {
    MkHdr hdr;
    MkPtr** sound_list;
} SoundTrackerPdata;

float p_track_sound(void);
TrackedSound* get_sound_tracker_data(void);
void make_new_tracked_sound(MkPtr** list_head, TrackedSound* sound);
void stop_tracked_sound(MkPtr** list_head, TrackedSound* sound);
void stop_sound_tracking_process(MkPtr** sound_list);
void start_sound_tracking_process(MkPtr** sound_list);

#endif
