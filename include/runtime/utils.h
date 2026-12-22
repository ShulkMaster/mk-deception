#ifndef UTILS_H
#define UTILS_H

#include "runtime/plyr_pdata.h"
#include "math/mk_math_types.h"
#include "runtime/mk_proc.h"

struct MaterialColorById;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct MkObj MkObj;
typedef struct MkSobj MkSobj;
typedef struct RwRGBA RwRGBA;
typedef struct RpAtomic RpAtomic;
typedef struct RpMaterial RpMaterial;
typedef struct AniTextureControl AniTextureControl;
typedef struct ScreenObj ScreenObj;
typedef struct StringObj StringObj;

typedef int (*MovieTapoutFn)(void);

void display_debug_damage(PlyrInfo* player, float damage);

const char* get_movie_name(int movie_id);
int play_movie(int movie_id, MovieTapoutFn tapout);
void screen_engine_play_movie(int index);
int are_death_traps_on(void);
int get_blood_level(void);
int get_puzzle_rounds_to_win(void);
void get_point_on_circle(Vec* center, float radius, float angle, Vec* out);
void award_koins_to_player(int player, int amount, int koin_type);
void show_koin_award(int player, int amount, int koin_type, int y);
float sobj_set_bounding_sphere_radius(MkSobj* sobj, float radius);
float sobj_get_bounding_sphere_radius(MkSobj* sobj);
void setup_fixed_block_heaps(void);
void load_and_set_refl_on_weapon(void);
void pause_procs(int flag);
int get_level_fatality_done_flag_state(void);
void set_level_fatality_done_flag_state(int state);
void pos_cam_for_current_level(void);
void reset_severed_limbs(int player);
void set_far_clip_plane(float dist);
MkObj* find_obj_by_id(int id);
MkProc* proc_create(MkProcEntryFn proc_fn, int proc_id);
int get_language(void);
void set_language(int language);
void initialize_language_settings(void);
int get_language_setting(void);
void blink_cursor(ScreenObj* obj, int proc_id, int on_ticks, int off_ticks);
void hide_or_show_2d_obj_by_id(int oid, int hide);
void service_game_timers(void);
void display_numerical_change(
    StringObj* string, int font, int start, int change,
    int ticks, int acceleration_interval);
void show_material(RpMaterial* material);
void hide_material(RpMaterial* material);
RpMaterial* material_set_color(
    RpMaterial* material, const RwRGBA* color);
RpAtomic* set_atomic_material_color(
    RpAtomic* atomic, const RwRGBA* color);
void obj_set_color_for_material_by_id(
    MkObj* obj, int id, RwRGBA* color);
void obj_set_color_for_all_materials(MkObj* obj, const RwRGBA* color);
void sobj_set_color_for_all_materials(MkSobj* sobj, const RwRGBA* color);
int save_profile(int player, int mode);
void save_both_profiles(int unused);
float p_load_profile(void);
int load_profile(int player, int port, unsigned char* code);
void pfx_2d_obj_set_alpha_by_id(int id, unsigned char alpha);
void pfx_2d_string_set_alpha(StringObj* obj, unsigned char alpha);
void pfx_2d_obj_set_alpha(ScreenObj* obj, unsigned char alpha);
void destroy_fade_box(void);
void create_fade_box(void);
void fade_from_black(int frames, int flag);
void fade_from_white(int frames, int flag);
void fade_to_black(int frames, int flag);
void fade_to_white(int frames, int flag);
void set_string_obj_alpha(StringObj* obj, float alpha);
void set_screen_obj_alpha(ScreenObj* obj, float alpha);

struct FadeScreenPdata {
    MkHdr hdr;
    int to_fade;
    int frames;
    int color;
    int audio_flag;
    ScreenObj* screen_obj;
    unsigned int screen_instance;
    unsigned char color_r;
    unsigned char color_g;
    unsigned char color_b;
    unsigned char alpha;
};

typedef struct UvScrollControl {
    MkHdr hdr;
    MkObj* owner;
    unsigned int owner_instance;
    union {
        RpAtomic* atomic;
        RpMaterial* material;
    };
    int target_is_atomic;
    unsigned int pass_flags;
    float rateU1;
    float rateV1;
    float rateU2;
    float rateV2;
    unsigned int pad2c;
    RwMatrix mtx1;
    RwMatrix mtx2;
} UvScrollControl;

UvScrollControl* find_uv_scroll_control_for_obj(MkObj* owner);
UvScrollControl* material_start_uv_scroll(
    MkObj* owner, RpMaterial* material, float u1, float v1, float u2,
    float v2);
UvScrollControl* sobj_start_uv_scroll(
    MkObj* owner, MkSobj* subobject, float u1, float v1, float u2,
    float v2);
UvScrollControl* start_sobj_uv_scroll(
    MkObj* owner, int sobj_id, float u1, float v1, float u2, float v2);
AniTextureControl* replace_sobj_texture_with_named_wiff(
    MkSobj* sobj, int handle, const char* texture, const char* wiff);
float sfrand_ab(float a, float b);
int random_percent(float percent);
float sfrand(float max);
float frand(float max);
int signrand(unsigned short range);
unsigned short randu0(unsigned short max);
unsigned int random(void);
int get_mode_of_play(void);
void set_mode_of_play(int mode);
int player_control_allowed(void);
void pop_game_state();
void push_game_state(int state);
int is_game_state_in_stack(int state);
int get_game_state(void);
void reset_game_state(void);
void init_global_vars(void);

unsigned long long stop_usec_timer(int id);
void start_usec_timer(int id);
void get_clean_system(void);
void destroy_players(void);
void create_empty_world(void);
void turn_off_post_effects(void);
int simple_3d_projectile_collision(
    Vec* previous_position, Vec* current_position,
    Vec* target_position, int mode, float collision_radius_squared,
    float maximum_distance_squared, float close_distance_squared);
int is_blind(PlyrPdata* fighter);
int is_big_boss(PlyrPdata* fighter);
int has_sidekick(PlyrPdata* fighter);
int am_i_female(PlyrPdata* fighter);

extern char pathname_buffer[];
typedef struct UsecTimerData {
    int running;
    int pad04;
    unsigned long long start;
    unsigned long long elapsed;
    char pad18[8];
} UsecTimerData;

extern UsecTimerData usec_timer_data[9];
extern int depth_of_field_active;

RpAtomic* set_atomic_material_color_by_id(RpAtomic* atomic, struct MaterialColorById* color_by_id);

#ifdef __cplusplus
}
#endif

#endif
