#ifndef GAME_BLOOD_H
#define GAME_BLOOD_H

#include "math/mk_math_types.h"

typedef struct Vec Vec;

typedef struct GusherPdata GusherPdata;
typedef struct MkObj MkObj;

struct BloodVelocityState;
struct BloodSpawnStep;
struct BloodPath;
struct BloodModelData;
struct MkBone;
struct PlyrPdata;
typedef struct MkProc MkProc;
typedef struct PlyrPdata PlyrPdata;



void spawn_bld_splat(const char* name, struct PlyrPdata* owner, Vec* position);
void spawn_decal_emitter(
    const char* name, PlyrPdata* owner, Vec* position,
    const MKMATRIX* orientation, float angle);
void spawn_bld_fall(
    const char* blood_type, struct MkBone* bone, Vec* position,
    Vec* velocity, struct PlyrPdata* owner);
void plyr_obj_load_bld_data(
    struct PlyrPdata* fighter, struct BloodModelData* model, MkObj* object,
    char* path_name);
void plyr_bleed_small_cycle_ext(
    struct PlyrPdata* pdata, int bone, struct PlyrPdata* owner);
void plyr_bleed_large_ext(
    struct PlyrPdata* pdata, int bone, struct PlyrPdata* owner);
void plyr_bleed_medium_cycle(struct PlyrPdata* pdata, int bone);
void start_decal_emitter_watcher(void);

typedef struct GusherStep {
    const char* blood_type;
    float velocity_scale;
    float interval;
} GusherStep;

extern GusherStep heart_beat[];
extern struct MkPtr* gusher_list;
extern int blood_type_list[12];

GusherPdata* start_gusher(
    GusherStep* steps, void* owner, MkObj* object, int bone,
    Vec* position, Vec* direction);

int is_blood_disabled(void);
void gusher_destroy_list(void);
void reset_blood_decals(void);
extern void bleed_startup(void);
void bleed_init(void);
extern void bleed_restart(void);

void kill_gusher(MkProc* proc);

void plyr_bleed_mouth(PlyrPdata* pdata);

#endif
