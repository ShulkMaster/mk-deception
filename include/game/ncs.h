#ifndef GAME_NCS_H
#define GAME_NCS_H

#include "msl/msl_types.h"
#include "runtime/anim_types.h"

struct MkObj;
struct PlyrInfo;
struct Vec;
struct NcsLimbUpdatePdata;
struct PlyrPdata;
struct MkHdr;
struct AnimPdata;
struct PrisonGrabPdata;

typedef struct NcsCameraWallRegion NcsCameraWallRegion;
typedef struct MkObj MkObj;
typedef struct PlyrPdata PlyrPdata;
typedef struct MkProc MkProc;

unsigned int start_blood_particles_scripts(int particle_mask, unsigned int bone);
unsigned int start_blood_particles(
    int particle_mask, unsigned int bone, struct PlyrPdata* player,
    struct MkObj* object);
void limb_sever_explode_apart(
    struct PlyrInfo* player, float arg1, float arg2, float strength, int mode);
void mkscripts_destroy_fk_bonematcher(struct MkHdr* bonematcher);
void animpdata_ani_to_frame_x_with_flag_check(
    struct AnimPdata* animation, float target_frame, int zone_check,
    int grab_check);
void ncs_script_debug_quickie(int command, float value, int unused);
void ncs_camera_wall_show_hide_alpha(NcsCameraWallRegion* regions);
void start_blood_splat_watcher(void);
float mkobj_pos_pos_dot_normal_xz(
    struct MkObj* from, const struct MkObj* to, const struct Vec* normal);
struct MkObj* limb_sever_set_motion(
    struct MkObj* owner, int limb, struct Vec* velocity, float gravity,
    struct NcsLimbUpdatePdata* motion, int enable_ground, float ground_offset,
    int ground_value, float vertical_bounce_scale, int frames_left,
    int include_children);

void limb_sever_bone_attach(
    struct PlyrInfo* target_player, int owner_bone,
    struct Vec* offset, struct Vec* rotation,
    struct PlyrInfo* owner_player, int limb, int target_bone,
    int include_children);

void limb_sever_explode_apart_plyr_num(
    int player, float arg1, float arg2, float strength, int mode);
void stop_prison_grab_proc(void);
void done_prison_grab_proc(struct PrisonGrabPdata* pdata);
void mkscripts_set_anim_check_flag(int zone_check, int grab_check);
void destroy_gore2_obj(unsigned int object_id, int particle_index);
void limb_sever_update_slide_end_coeff(struct NcsLimbUpdatePdata* limb, float coefficient);
struct MkObj* limb_sever_throw_away(
    struct PlyrInfo* player, int bone, int include_children);
void start_sweat_particles_scripts(int particle_mask, int bone);
void start_gore2_update(void);
extern void start_mkpfx_FadeSnapShot(void);
float p_sc_spear_retract(void);
float p_sc_spear_kill(void);

void start_sweat_particles(int particle_mask, int bone, PlyrPdata* player, MkObj* object);

MkProc* start_scorpion_spear(int hit_bone);
int pfx_plyr_bankowner(struct PlyrInfo* player);

extern const char* mkpfx_ncs_decal_array[7];
MkObj* mks_limb_sever(MkObj* object, int limb, int include_children);
void ncs_dkp_camera_konqchar_show_hide_alpha(int character_index, MkObj* character);
int dkp_check_plyr_state_for_grab(PlyrPdata* player);
MkObj* get_spearobj_from_spearproc(MkProc* proc);
void insert_mkobj_spearproc_parentobjitem(MkObj* parent, MkProc* proc);
void destroy_spearproc_bonematcher(MkProc* proc);
void xfer_spearproc_to_retract(MkProc* proc);
void retract_spear_from_camera(MkProc* proc);
MkProc* fire_spear_at_camera(PlyrPdata* player, unsigned int ticks);
void set_pdata_anim_step(struct AnimPdata* pdata, float step);
MkProc* proc_of_anim_pdata(struct AnimPdata* data);
MslSoundHandle play_his_random_voice(int sound);
MslSoundHandle play_his_snd_req(int sound);
void mkscripts_destroy_gusher(MkHdr* gusher);
void mkscripts_destroy_bonematcher(MkHdr* bonematcher);
void mkscripts_mkobj_insert_mkobj_cleanuplist(MkHdr* object, MkObj* owner);
MkProc* plyr_spawn_his_anim_limb(
    struct PlyrInfo* player, int limb, int include_children,
    AnimScript* animation_script, int transition, MkProcEntryFn entry,
    float animation_step);
struct NcsLimbUpdatePdata* limb_sever_find_existing_update_proc(
    struct PlyrInfo* player, int limb, int proc_id);
void limb_sever_destroy_existing_attach_proc(struct PlyrInfo* player, int limb);
MkObj* limb_sever_pop_head_up(
    struct PlyrInfo* player, float x_velocity, float y_velocity,
    float z_velocity, float gravity);
void mks_spawn_blood_pool_at_bid(
    struct PlyrInfo* source, MkObj* object, int bone, int large);
void spawn_blood_pool_at_bid(struct PlyrInfo* source, int bone, int large);
void start_gore2_pebbles(
    unsigned int object_id, int bone, MkObj* source,
    PlyrPdata* decal_owner, Vec* velocity,
    const Vec* rotation, Vec* scale,
    Vec* position_offset, float vertical_acceleration,
    float bounce_scale, int bounce_count);
int attach_gore2_obj(
    MkObj* owner, int bone, unsigned int object_id,
    const Vec* offset, const Vec* rotation);
struct PrisonGrabPdata* start_prison_grab_proc(
    MkObj* object, Vec* direction, float angle, float strength);
MkProc* fire_sc_spear(
    PlyrPdata* player, Vec* velocity, int hit_bone,
    int no_hit_reaction, MkHdr* bound_object, int getup);

#endif
