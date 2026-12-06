#ifndef GAME_NCS_H
#define GAME_NCS_H

struct MkObj;
struct PlyrInfo;
struct Vec;
struct NcsLimbUpdatePdata;
struct PlyrPdata;
struct MkHdr;
struct AnimPdata;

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
    int ground_value, float vertical_bounce_scale, int field_18,
    int include_children);

void limb_sever_bone_attach(
    struct PlyrInfo* target_player, int owner_bone,
    struct Vec* offset, struct Vec* rotation,
    struct PlyrInfo* owner_player, int limb, int target_bone,
    int include_children);

void limb_sever_explode_apart_plyr_num(int a, float b, float c, float d, int e);
void stop_prison_grab_proc(void);
void done_prison_grab_proc(struct PrisonGrabPdata* pdata);
void mkscripts_set_anim_check_flag(int zone_check, int grab_check);
void destroy_gore2_obj(unsigned int object_id, int particle_index);
void limb_sever_update_slide_end_coeff(struct NcsLimbUpdatePdata* limb, float coefficient);
struct MkObj* limb_sever_throw_away(
    struct PlyrInfo* player, int bone, int include_children);
void start_sweat_particles_scripts(int a, int b);
void start_gore2_update(void);
extern void start_mkpfx_FadeSnapShot(void);
float p_sc_spear_retract(void);
float p_sc_spear_kill(void);

void start_sweat_particles(int particle_mask, int bone, PlyrPdata* player, MkObj* object);

MkProc* start_scorpion_spear(int field_34);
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

#endif
