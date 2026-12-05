#ifndef GAME_KONQUEST_NPC_H
#define GAME_KONQUEST_NPC_H

#include "dolphin/types.h"
#include "game/konquest.h"
#include "game/konquest_lipsync.h"
#include "game/konquest_time.h"
#include "runtime/mk_obj_flags.h"
#include "runtime/mk_proc.h"
#include "runtime/mk_struct.h"

struct CollisionObj;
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
    char saved_script_state[0x140];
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

#endif
