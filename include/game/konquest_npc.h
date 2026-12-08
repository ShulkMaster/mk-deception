#ifndef GAME_KONQUEST_NPC_H
#define GAME_KONQUEST_NPC_H

#include "dolphin/types.h"
#include "game/konquest.h"
#include "game/konquest_lipsync.h"
#include "game/konquest_time.h"
#include "runtime/mk_cmdscript_stack.h"
#include "runtime/mk_obj_flags.h"
#include "runtime/mk_proc.h"
#include "runtime/mk_struct.h"

struct CollisionObj;
typedef struct ScriptRawArgs ScriptRawArgs;
struct KonquestDialogAnimation;
struct KonquestNpc;

struct KonquestNpcAnimState {
    MkHdr hdr;
    int state_08;
    MkObj* object;
    struct CollisionObj* editor_object;
    struct KonquestTextureLatch texture_latch;
    union {
        int dialog_anim;
        struct KonquestDialogAnimation* dialog_sequence;
    };
    MkProc* proc;
    struct KonquestNpc* owner_npc;
    char pad28[4];
    unsigned int alpha;
};

struct KonquestPathData {
    MkHdr hdr;
    KonquestWaypoint* waypoints;
    int table_index;
    int waypoint_count;
    int travel_mode;
    int destination_type;
    Vec destination;
    int use_animation_override;
    int animation_override;
    int current_waypoint;
    int target_waypoint;
    int previous_waypoint;
    int step_direction;
    float speed;
};

struct KonquestNpcEventDefinition {
    int script_function;
    union {
        float distance;
        unsigned int startup_script;
    };
};

typedef struct KonquestNpcData {
    char* model_name;
    char* texture_name;
    char* name;
    int visible_material_ids[15];
    KonquestTimedEvent* timed_events;
    Vec position;
    float angle_y;
    struct KonquestNpcEventDefinition events[8];
    char pad9C[8];
    int idle_animation;
    int walk_animation;
    int run_animation;
    char padB0[4];
} KonquestNpcData;

struct KonquestNpcEvent {
    unsigned int script_function;
    float distance;
    int enabled;
};

typedef struct KonquestNpc {
    MkHdr hdr;
    char* name;
    KonquestNpcData* data;
    struct KonquestPathData* path;
    struct KonquestNpcAnimState* animation;
    MkProc* proc;
    union {
        int flags;
        struct {
            unsigned int flags_1C_bit7 : 1;
            unsigned int reaction_active : 1;
            unsigned int flags_1C_bit5 : 1;
            unsigned int model_visible : 1;
            unsigned int ignore_events : 1;
            unsigned int flags_1C_field_bit2 : 1;
            unsigned int flags_1C_field_bit1 : 1;
            unsigned int flags_1C_field_bit0 : 1;
            unsigned int flags_1D_bit7 : 1;
            unsigned int flags_1D_bit6 : 1;
            unsigned int flags_1D_bit5 : 1;
            unsigned int skip_visibility : 1;
            unsigned int flags_1D_pad_mid : 1;
            unsigned int reaction_mode : 1;
            unsigned int flags_1D_field_bit1 : 1;
            unsigned int flags_1D_field_bit0 : 1;
            unsigned int animation_override : 1;
            unsigned int wait_for_animation : 1;
            unsigned int state_change_pending : 1;
            unsigned int reset_timed_events : 1;
            unsigned int timed_event_pad_low : 4;
        };
    };
    union {
        char runtime_state[0x20];
        struct {
            union {
                unsigned int saved_object_flags;
                MkObjFlags saved_object_flag_bits;
            };
            Vec saved_position;
            char pad30[8];
            float saved_gravity;
            float saved_animation_step;
        };
    };
    int tile_index;
    int data_table_index;
    Vec initial_position;
    float current_waypoint_angle;
    int state;
    AniData* queued_animation;
    float queued_animation_frame;
    unsigned int animation_flags;
    int conversation_count;
    int punch_count;
    float wait_ticks;
    float animation_speed;
    unsigned int* saved_script_position;
    CmdScriptStackFrame saved_script_state[4];
    unsigned int saved_script_stack_depth;
    unsigned int saved_event_script;
    float camera_distance_squared;
    struct KonquestNpcEvent events[8];
    KonquestTimedEvent* next_timed_event;
    KonquestTime next_event_time;
    KonquestTime wake_time;
    MkProc* turn_proc;
    unsigned int turn_proc_instance;
    int state_264;
    int state_268;
    int state_26C;
    float distance_270;
    float value_274;
    float distance_278;
    unsigned int art_id;
} KonquestNpc;

#ifdef VERSION_GQNE5D
#define KONQUEST_NPC_FLAG_IGNORE_EVENTS 0x08000000
#endif

#ifdef VERSION_SLUS_208_81
#define KONQUEST_NPC_FLAG_IGNORE_EVENTS 0x00000010
#endif

extern KonquestNpc* g_active_npc;
extern int konquest_human_bones[17];
extern struct MkFlippedBoneMap flipped_konquest_human_bones;

struct KonquestPathData* get_new_path_data_struct(void);
void add_npc(KonquestNpcData* data);
void remove_npc(KonquestNpcData* data);
void cleanup_npc_manager(void);
void initialize_npc_data(void);
void start_running_npcs(void);
void npc_update(int update_all);
void npc_reset_all_timed_events(void);
int npc_collision_callback(unsigned int* collision_id);
KonquestNpc* find_npc_by_data(KonquestNpcData* data);
KonquestNpc* konquest_make_monk_an_npc(void);
int is_this_the_monk_npc(KonquestNpc* npc);
void make_damashi_npc(MkObj* object);
void npc_make_visible(KonquestNpc* npc);
void npc_make_invisible(KonquestNpc* npc);
void npc_force_state_for_npc(KonquestNpc* npc, int next_state);
void npc_xfer(KonquestNpc* npc, MkProcEntryFn entry, int next_state);
void npc_signal_event(KonquestNpc* npc, int event_index);
int npc_hit_by_punch(
    KonquestNpc* npc, float maximum_distance, float maximum_angle);
void npc_take_control_of_him(
    KonquestNpcData* data, unsigned int script_function);
void npc_restart_his_normal_behavior(KonquestNpcData* data);
void npc_set_wait_ticks(float ticks);
void npc_suspend_cmdscript(void);
void npc_ani_1_frame(void);
void npc_blend_to_ani(
    int animation_id, unsigned int flags, float blend, float speed);
float p_npc_idle(void);
void npc_shadow_init(void);
void npc_shadow_teardown(void);
void npc_shadow_set_alpha(int alpha);
void npc_shadow_set_light_angle(Vec* angles);
void kill_lip_sync_procs(void);
float duration_of_lip_sync(const LipSyncKeyframe* keyframes);
float p_do_lip_synch(void);

void add_npc_list_to_world(int* npc_ids);
void conversation_init(int mode);
void conversation_term(void);
void hero_handle_conversation(void);
void hero_turn_to_face_position(const Vec* position);
void npc_ani_for_x_ticks(int ticks);
void npc_ani_to_end(void);
void npc_ani_to_frame_x(float frame);
void npc_blend_to_ani_string(int* animation_ids);
void npc_face_current_waypoint_angle(void);
void npc_fire_trigger(unsigned int trigger_id);
void npc_ignore_events(int enabled);
void npc_open_door_at_waypoint(void);
void npc_play_random_dialog_sequence(void);
void npc_prepare_for_unconscious_state(void);
void npc_punch_reaction_standard_setup(void);
void npc_punch_reaction_standard_shutdown(void);
void npc_reset_my_timed_events(void);
void npc_run_shove_animation(int animation_id);
void npc_set_ani_flags(unsigned int flags);
void npc_set_ani_frame(float frame);
void npc_set_ani_speed(float speed);
void npc_set_dialog_anim(int animation);
void npc_set_gravity(float gravity);
void npc_set_my_ang_y(float angle);
void npc_set_my_conversation_counter(int count);
void npc_set_my_punch_counter(int count);
void npc_set_pinanim_flag(int enabled);
void npc_set_snap_to_ground(int enabled);
void npc_shove_reaction_standard_setup(void);
void npc_shove_reaction_standard_shutdown(void);
void npc_sleep(float ticks);
void npc_sleep_until_model_loaded(void);
void npc_snap_to_face_monk(void);
void npc_stand_still(void);
void npc_start_blood_fall(void);
void npc_start_goro_bone_match(KonquestNpcData* data);
void npc_stop_goro_bone_match(void);
void npc_switch_camera_focus(int focus_mode);
void npc_turn_and_face_next_waypoint(void);
void npc_turn_and_face_player(int turn_player);
void npc_wait_for_state_change(void);
void npc_wait_for_wake_up(void);
void remove_npc_list(KonquestNpcData* list);
void npc_ani_to_blend_frame(float blend_frames);
void npc_assign_door_path(const s32 door_id, int travel_mode);
void npc_assign_path(void* path, int flags, int travel_mode);
void npc_assign_path_to_him(KonquestNpcData* data, void* path, int flags, int travel_mode);
void npc_at_waypoint_set_flags(int flags, int enabled);
void npc_attack(int attack_arg_a, int attack_arg_b);
void npc_blend_to_ani_with_offset(int animation_id, int flags, float blend, float step);
void npc_change_path_speed(float speed);
void npc_enable_event(int event_index, int enabled);
void npc_enable_his_event(KonquestNpcData* data, int event_index, int enabled);
void npc_glitch_him_to_ani(KonquestNpcData* data, int animation_id, int flags);
void npc_glitch_to_ani(int animation_id, int flags);
void npc_ignore_his_events(KonquestNpcData* data, int enabled);
void npc_lip_synch(int sound_id, LipSyncKeyframe* keyframes);
void npc_play_conversation_part(int dialog_id, int animation_id, int conversation_mode);
void npc_play_dialog_and_anim_sequence(int dialog_id, int animation_id);
void npc_play_two_player_one_shot_anims(int npc_animation_id, int monk_animation_id);
void npc_run_punch_animation(
    int animation_id, int flags, int unused, int use_blend, ScriptRawArgs* script_args,
    float gravity);
void npc_set_flags(int flags, int enabled);
void npc_set_his_ang_y(KonquestNpcData* data, float angle);
void npc_set_his_conversation_counter(KonquestNpcData* data, int count);
void npc_set_his_flags(KonquestNpcData* data, int flags, int enabled);
void npc_set_his_punch_counter(KonquestNpcData* data, int count);
void npc_set_his_world_pos(KonquestNpcData* data, float x, float y, float z);
void npc_set_my_ground_level(float ground_level);
void npc_set_my_movement_weight(float root_weight, float object_weight);
void npc_set_my_pos(float x, float y, float z);
void npc_set_my_world_pos(float x, float y, float z);
void npc_set_random_dialog_and_anim_sequence(int dialog, int animation);
void npc_set_wake_up_time(int unit, int amount);
void npc_start_fx_at_his_position(
    KonquestNpcData* data, const char* effect_name, const Vec* offset);
void npc_start_fx_at_position(const char* effect_name, const Vec* offset);
void npc_travel_path(int destination_type, int destination, int travel_mode);
void npc_travel_path_anim_override(int path_id, int path_arg, int animation, int travel_mode);
void npc_travel_to_world_position(Vec* position, int travel_mode);
KonquestNpcData* get_active_npc_data(void);
int npc_get_collision_direction_in_script(void);
int npc_get_conversation_count(void);
int npc_get_flag_state(int flags);
MkObj* npc_get_obj(KonquestNpcData* data);
int npc_get_punch_count(void);
int npc_punch_reaction_check_data(void);
int npc_get_his_flag_state(KonquestNpcData* data, int flags);

void vdestroy_path_data_struct(struct KonquestPathData* path);
void vdestroy_konquest_npc_struct(KonquestNpc* npc);
void npc_wait_for_dialog(void);
void npc_turn_and_face_angle(KonquestNpc* npc, float angle);
float p_npc_proc(void);
void npc_shadow_update(void);
float p_npc_manager(void);

#endif
