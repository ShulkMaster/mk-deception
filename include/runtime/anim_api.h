#ifndef RUNTIME_ANIM_API_H
#define RUNTIME_ANIM_API_H

#include "dolphin/types.h"

typedef struct AnimPdata AnimPdata;
typedef struct MkHdr MkHdr;
typedef struct MkObj MkObj;

float anim_script_lastframe(struct AnimScript* script);

struct MorphFrameHeader {
    unsigned short frame;
    unsigned char target;
    unsigned char next_target;
    float position;
};
RETAIL_LAYOUT_CHECK(MorphFrameHeaderSize, (sizeof(struct MorphFrameHeader) == 8));

typedef struct MorphScript {
    unsigned int frame_count;
    struct MorphFrameHeader* frame_table;
} MorphScript;

float p_animate(void);
void reset_ani_data_space(void);
void start_morph_proc(void);

extern struct MkFlippedBoneMap flipped_human_bones;
struct MorphState;
int pose_morph(struct MorphState* morph);
struct MorphState* obj_start_morph(
    MkObj* obj, unsigned int sobj_id, MorphScript* script, unsigned int flags);

void set_root_and_obj_movement_weights(
    AnimPdata* animation, float root_weight, float object_weight);

#endif
