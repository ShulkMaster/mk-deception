#ifndef GAME_PROJECTILE_H
#define GAME_PROJECTILE_H

#include "math/gxVect.h"
#include "msl/msl_types.h"
#include "runtime/mk_struct.h"

typedef struct ProjectileImpaleInfo {
    int parent_bone;
    Vec parent_offset;
    int child_bone;
    Vec child_offset;
    Vec rotation;
} ProjectileImpaleInfo;

typedef struct MkObj MkObj;
typedef struct LightDef LightDef;
typedef struct PlyrPdata PlyrPdata;

union ProjectileTarget {
    PlyrPdata* impaled_target;
    struct ProjectilePdata* retarget_source;
};

struct ProjectileFlagBits {
    unsigned int impale_info_set : 1;
    unsigned int random_position_set : 1;
    unsigned int random_rotation_set : 1;
    unsigned int collision_info_set : 1;
    unsigned int hit_script_set : 1;
    unsigned int end_script_set : 1;
    unsigned int block_script_set : 1;
    unsigned int ground_script_set : 1;
    unsigned int velocity_damping_set : 1;
    unsigned int not_duckable : 1;
    unsigned int track_2d : 1;
    unsigned int track_3d : 1;
    unsigned int continue_through_hit : 1;
    unsigned int remote_impale : 1;
};

union ProjectileFlags {
    unsigned int word;
    struct ProjectileFlagBits bits;
};

struct ProjectilePdata {
    MkHdr hdr;
    MkProcLatch player_process_latch;
    union ProjectileTarget target;
    MkObj* retarget_object;
    struct MkProc* process;
    unsigned int process_instance;
    MkObj* source_object;
    unsigned int source_object_instance;
    MkObj* object;
    unsigned int object_instance;
    float max_ticks;
    unsigned int hit_script_index;
    unsigned int end_callback_index;
    unsigned int block_script_index;
    unsigned int ground_script_index;
    int reaction;
    float reaction_scale;
    int reaction_flags;
    float collision_radius;
    float collision_height;
    float collision_depth;
    float ground_collision_ticks;
    float ground_height;
    Vec velocity_damping;
    Vec target_position;
    ProjectileImpaleInfo* impale_info;
    Vec random_position;
    Vec random_rotation;
    MslSoundHandle sound_handle;
    MkObj* tracking_light;
    unsigned int tracking_light_instance;
    int flight_sound;
    int impact_sound;
    int down_sound;
    union ProjectileFlags flags;
};

#ifdef __cplusplus
extern "C" {
#endif

void set_active_projectile_velocity_to_hit_gnd(float ticks);
void set_active_projectile_target_ground(
    float ticks, float collision_ticks, float collision_radius);
void set_active_projectile_upward_attack(Vec* target);
MkObj* set_active_projectile_tracking_light(LightDef* definition);
int get_bid_with_flip(MkObj* object, unsigned int bone_id);
void active_projectile_setup_done(void);
void set_active_projectile_velocity_damp(Vec* damping);
void set_active_projectile_max_ticks(int ticks);
void set_active_projectile_target_pos(Vec* position);
void set_active_projectile_p_handler(float (*handler)(void));
void set_active_projectile_rx_info(int reaction, float scale, int flags);
void set_active_projectile_dn_sound(int sound);
void set_active_projectile_sound(
    int start_sound, int flight_sound, int impact_sound);
void set_active_projectile_velocity(Vec* velocity);
void set_active_add_ang_y(float angle);
void set_active_projectile_hit_gnd_script(unsigned int script_index);
void set_active_projectile_end_script(unsigned int script_index);
void set_active_projectile_hit_script(unsigned int script_index);
void set_active_projectile_block_script(unsigned int script_index);
void set_active_projectile_collision_info(
    float radius, int enabled, float height, float depth);
void set_active_projectile_random_rot(float x, float y, float z);
void set_active_projectile_random_pos(float x, float y, float z);
void set_active_projectile_impale_info(
    ProjectileImpaleInfo* info, const int* bone_tags);
void set_active_projectile_continue_thru_hit(void);
void set_active_projectile_3d_track(void);
void set_active_projectile_2d_track(void);
void set_active_projectile_not_duckable(void);
MkObj* start_projectile_from_sidekick_bone(
    int bone_id, MkObj* existing_object, const char* model_name,
    float speed, float tolerance, Vec* bone_offset);
MkObj* start_projectile_from_plyr_bone(
    int bone_id, MkObj* existing_object, const char* model_name,
    float speed, float tolerance, Vec* bone_offset);
int check_for_throw(PlyrPdata* player);
float p_projectile_die(void);
float p_remote_hit(void);
void get_projectile_script_velocity(Vec* velocity);
void get_projectile_script_last_pos(Vec* position);
PlyrPdata* get_projectile_script_plyr_pdata(void);
int get_projectile_his_plyr_num(void);
int get_projectile_script_plyr_num(void);

#ifdef __cplusplus
}
#endif

#endif
