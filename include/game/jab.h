#ifndef GAME_JAB_H
#define GAME_JAB_H

#include "runtime/mk_struct.h"

typedef struct Vec Vec;

typedef struct MkObj MkObj;
typedef struct PlyrPdata PlyrPdata;
typedef struct LightDef LightDef;

MkObj* jab_spawn_point_light_at_world_pos(LightDef* definition, Vec* position);
void jab_face_obj(MkObj* object, Vec* direction);
void jab_setup_kiss_emitter_obj(MkObj* object);
void obj_scale_over_time(MkObj* object, Vec* target, float ticks);

extern void bulvan_function(int command);
void jab_attach_drink_obj_to_hand(MkObj* drink, Vec* offset, const Vec* angles);
void jab_start_jade_boomerang_throw(MkProcLatch* proc_ref, MkObjRef* boomerang_ref, float unused_parameter);
void jab_stop_dragon_king_shake(void);
void jab_destroy_drink_obj_in_hand(void);
void jab_flash_screen(int color, float intensity, float duration);
void initialize_clone_lights(LightDef** definitions);
void jab_shake_dragon_king(float distance, float speed);
void jab_release_jade_boomerang(MkProcLatch* proc_ref);
MkObj* jab_attach_point_light_to_obj_bone(LightDef* definition, MkObj* object, int bone);
extern void sh_spawn_grinder_crush_pfx(void);
extern void sh_set_grinder_speed(float speed);
void sh_start_grinder_crush_blood(Vec* position, PlyrPdata* player, MkObj* object);
void sh_start_grinder_crush_chunks(Vec* position, PlyrPdata* player);
void sh_start_grinder_chunk_spew(Vec* position, PlyrPdata* player);
void sh_start_grinder_meat_spew(Vec* position, PlyrPdata* player);

void jab_attach_wiff_to_sobj(
    MkObj* object, int sobj_id, const char* wiff_name, const char* texture_name,
    int section, float rate, int frame);
#endif
