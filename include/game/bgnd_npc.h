#ifndef GAME_BGND_NPC_H
#define GAME_BGND_NPC_H

#include "dolphin/types.h"
#include "math/gxVect.h"
#include "runtime/mk_struct.h"

typedef struct MkObj MkObj;
typedef struct MkProc MkProc;
typedef struct AnimPdata AnimPdata;
typedef struct ArenaObstacle ArenaObstacle;

typedef struct BgndNpc {
    MkHdr hdr;
    unsigned int id;
    MkObj* object;
    MkProc* anim_process;
    AnimPdata* animation;
    MkProc* brains;
    struct BgndNpcAuxData* aux_data;
    ArenaObstacle* obstacle;
    Vec anchor;
    Vec momentum;
    float last_hit_id[2];
    float field_44;
    char pad48[0x3C];
    float rope_length;
    float acceleration_divisor;
    float field_8C;
    float acceleration_scale;
    float swing_angle;
    float phase;
    char pad9C[8];
    int active;
    int swing_ticks;
    char padAC[8];
    MkProc* collision_track_process;
    MkProc* command_process;
    struct BgndNpcAniCommand* animation_command;
    float field_C0;
    float field_C4;
    float field_C8;
    float field_CC;
    float field_D0;
} BgndNpc;
RETAIL_LAYOUT_CHECK(BgndNpcSize, (sizeof(BgndNpc) == 0xD4));

BgndNpc* bgnd_fetch_npc(unsigned int npc_id);

#endif
