#ifndef GAME_FATALITY_H
#define GAME_FATALITY_H

typedef struct Vec Vec;

struct MkObj;
struct MkHdr;
struct BoneMatcherState;
struct FatalityRadiusCheck;
struct FatalityEmitterBind;
struct FatalityFacingController;
struct FatalitySonicWavePdata;
struct PlyrPdata;
struct RaidenLightningBoltPdata;
struct FatalityState;
struct FatalityObjectLatch;
struct FatalityFakeBoneMatcher;
struct MkProc;
struct PlyrInfo;
struct ClothInitEntry;
typedef struct MkObj MkObj;

#ifdef __cplusplus
extern "C" {
#endif

struct BoneMatcherState* regrab_weapon(
    int secondary, struct MkObj* object, struct MkObj* bound_object, int bone_id,
    const Vec* angles, const Vec* scale, const Vec* position);
int fat_bgnd_char_setup_radius_check(struct FatalityRadiusCheck* check);
int fatality_check_distance(unsigned int action);
unsigned int fatality_boraicho_light_fart_torch(struct MkObj* torch);
void fire_multi_emitter_pfx_via_tbl(
    const char* name, struct FatalityEmitterBind* table,
    struct MkObj* object, unsigned int* handles);
unsigned int pfxhandle_bgnd_spawn_at_sobj_id(
    const char* name, unsigned int sobj_id);
unsigned int pfxhandle_spawn_at_bid_next_bind_render(
    unsigned int effect, struct MkObj* object, int bone_id);
unsigned int pfxhandle_spawn_at_bid_next(
    unsigned int effect, struct MkObj* object, int bone_id);
unsigned int pfxhandle_spawn_at_bid(
    const char* name, struct MkObj* object, int bone_id);
void start_obj_scalar_proc(struct MkObj* object, Vec* start, Vec* target, Vec* step);
void sindel_scream_react_sound_start(void);
void sindel_sonic_sounds(struct FatalityObjectLatch* sound, int finished);
void set_victim_v3_units_away(float a, float b);
void mks_start_fatality_iceball(int player);
void fatality_release_other_player(void);
void start_bodyslam_bodysplat(float a, float b, float c, float d, float e);
void fade_fatality_screen(void);
float subzero_his_tinkle_snd(void);
void fix_axe_angle(const Vec* angles);
void ft_mileena_start_veil_ripoff(void);
float start_fatality(void);
extern void play_final_fatality_music(void);
float start_suicide(void);
float start_2nd_fatality(void);
struct FatalitySonicWavePdata* sindel_sonic_waves(float duration);
void start_raiden_lightning_scroll(
    struct MkObj* object, float u_step, float scroll_step, int flash,
    int scaling_index);
struct RaidenLightningBoltPdata* ft_raiden_summon_lightning_bolt(
    struct PlyrPdata* player, int bone_id, const char* model_name);
void fat_goro_fold_arms(
    struct PlyrPdata* player, struct MkObj* object, float speed, int transition);
struct MkObj* fatality_boraicho_get_jug(Vec* angles, Vec* offset);
void fkbm_obj_face_obj(
    struct FatalityFacingController* controller, struct MkObj* source,
    int source_bone, struct MkObj* target, int target_bone);
void bone_matcher_set_ang_pos(
    struct BoneMatcherState* matcher, struct MkObj* object, int bone_index,
    const Vec* angles, Vec* offset, int copy_bone_matrix);

void pfx_spawn_at_bid(const char* name, MkObj* object, int bone_id);

MkObj* weapon_bm_ignore(int weapon, int ignored);
void bone_matcher_reset_dest_mat_rot(MkObj* object, int bone_index);
void obj_hide_material_by_id(MkObj* object, int id);
void obj_unhide_material_by_id(MkObj* object, int id);
MkObj* fatality_ashrah_get_doll(
    const Vec* parent_offset, const Vec* child_offset, const Vec* rotation);
MkObj* fatality_boraicho_get_torch(const Vec* parent_offset, const Vec* rotation);
MkObj* subzero_start_iceblock(void);
MkObj* subzero_start_iceman(void);
struct FatalityState* get_fatality_state_ptr(void);
void kill_raiden_summon_lightning_bolt(struct RaidenLightningBoltPdata* lightning);
void subzero_start_ice_chunks(struct PlyrPdata* player);
void advance_to_weapon_style(struct PlyrPdata* player);
MkObj* show_single_weapon(struct PlyrPdata* player, int secondary);
void weapon_reflection_show_hide(
    struct PlyrPdata* player, int secondary, int hidden);
void obj_match_obj_pos(MkObj* source, MkObj* destination, float blend, int snap);
void obj_grnd_bounce(
    MkObj* object, const Vec* velocity, float gravity, float ground_offset,
    int bounces, float restitution);
struct MkProc* get_fake_bone_matcher_proc(struct FatalityFakeBoneMatcher* matcher);
struct FatalityFakeBoneMatcher* ft_fake_bone_matcher(
    MkObj* parent, MkObj* child, int child_bone, const Vec* parent_offset,
    const Vec* child_offset, const Vec* rotation, int mode, float blend);
void reset_fake_bone_matcher(
    struct FatalityFakeBoneMatcher* matcher, const Vec* parent_offset,
    const Vec* child_offset, const Vec* rotation, int child_bone, MkObj* child,
    float blend);
void fatality_explode_victim(struct PlyrInfo* player_info, float arg1, float arg2);
MkObj* load_cloth_boned_model(
    const char* name, int object_id, int slot, int flags, const int* bone_tags,
    struct ClothInitEntry* cloth_table, int cloth_count);

#ifdef __cplusplus
}
#endif

#endif
