#ifndef MKD_ANIM_TYPES_H
#define MKD_ANIM_TYPES_H

#include "dolphin/types.h"
#include "math/gxVect.h"
#include "runtime/mk_proc.h"

typedef struct AnimTagFrame AnimTagFrame;
typedef struct AnimScript AniData;
typedef struct MkObj MkObj;
typedef struct PlyrPdata PlyrPdata;

typedef struct AnimChannelHeader {
    int type;
    unsigned int target;
    unsigned int data_offset;
} AnimChannelHeader;

typedef struct AnimMergedChannelHeader {
    int type;
    unsigned int target;
} AnimMergedChannelHeader;

typedef struct AnimScript {
    unsigned int identifier;
    char name[0x14];
    unsigned int frame_count;
    int track_count;
    unsigned int merged_frame_stride;
    unsigned int tag_data_offset;
    unsigned int tag_end_offset;
    unsigned short flags;
    short palette_index;
    int loop_offset_x;
    int loop_offset_y;
    int loop_offset_z;
    union {
        AnimChannelHeader tracks[1];
        AnimMergedChannelHeader merged_tracks[1];
    };
} AnimScript;

#ifdef VERSION_GQNE5D
#define ANIM_PDATA_SIZE 0x104
#endif

#ifdef VERSION_SLUS_208_81
#define ANIM_PDATA_SIZE 0x100
#endif

typedef struct AnimPdata {
    MkHdr hdr;
    MkProc* proc;
    unsigned int proc_instance;
    MkObj* obj;
    unsigned int obj_instance;
    PlyrPdata* owner;
    unsigned int owner_instance;
    int auxiliary_track;
    unsigned int last_exec_tick;
    unsigned int updates_this_tick;
    union {
        AniData* animation;
        AnimScript* script;
    };
    unsigned int flags;
    float previous_frame;
    float frame;
    float low_frame;
    float high_frame;
    float step;
    float step_accel;
    void (*frame_callback)(struct AnimPdata*, float*);
    Vec anim_offset;
    float anim_angle;
    float field_60;
    union {
        float weight;
        float obj_movement_weight;
    };
    union {
        float weight_velocity;
        float root_movement_weight;
    };
    AnimScript* old_script;
    unsigned int old_flags;
    float old_frame;
    float old_low_frame;
    float old_high_frame;
    float old_step;
    float old_step_accel;
    void (*old_frame_callback)(struct AnimPdata*, float*);
    Vec old_anim_offset;
    float old_anim_angle;
    float old_field_9C;
    float old_obj_movement_weight;
    float old_root_movement_weight;
    float transition_weight;
    float transition_step;
    float transition_accel;
    float hand_transition;
    float hand_transition_step;
    float hand_transition_limit;
    int track_capacity;
    void** track_data;
    AnimTagFrame* tag_frame;
#ifdef VERSION_GQNE5D
    unsigned char* bone_remap;
#endif
    AnimScript* hand_anim_script;
    AnimScript* next_hand_script;
    float hand_transition_frames;
    char padDC[8];
    unsigned int hand_flags;
    unsigned int field_E8;
    char padEC[8];
    int rest_ticks;
    float landing_start;
    float landing_end;
    char pad100[4];
} AnimPdata;

RETAIL_LAYOUT_CHECK(AnimPdataSizeCheck, sizeof(AnimPdata) == ANIM_PDATA_SIZE);

#endif
