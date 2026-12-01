#ifndef GAME_KONQUEST_NPC_H
#define GAME_KONQUEST_NPC_H

#include "dolphin/types.h"
#include "game/konquest.h"
#include "game/konquest_time.h"
#include "runtime/mk_obj_flags.h"
#include "runtime/mk_proc.h"
#include "runtime/mk_struct.h"

struct KonquestNpcAnimState;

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
            union {
                unsigned char flags_1C;
                struct {
                    unsigned char flags_1C_bit7 : 1;
                    unsigned char reaction_active : 1;
                    unsigned char flags_1C_bit5 : 1;
                    unsigned char model_visible : 1;
                    unsigned char ignore_events : 1;
                    unsigned char flags_1C_field_bit2 : 1;
                    unsigned char flags_1C_field_bit1 : 1;
                    unsigned char flags_1C_field_bit0 : 1;
                };
            };
            union {
                unsigned char flags_1D;
                struct {
                    unsigned char flags_1D_bit7 : 1;
                    unsigned char flags_1D_bit6 : 1;
                    unsigned char flags_1D_bit5 : 1;
                    unsigned char skip_visibility : 1;
                    unsigned char flags_1D_pad_mid : 1;
                    unsigned char reaction_mode : 1;
                    unsigned char flags_1D_field_bit1 : 1;
                    unsigned char flags_1D_field_bit0 : 1;
                };
            };
            union {
                unsigned char timed_event_flags;
                struct {
                    unsigned char animation_override : 1;
                    unsigned char wait_for_animation : 1;
                    unsigned char state_change_pending : 1;
                    unsigned char reset_timed_events : 1;
                    unsigned char timed_event_pad_low : 4;
                };
            };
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
    int state_58;
    AniData* queued_animation;
    float queued_animation_frame;
    unsigned int animation_flags;
    int conversation_count;
    int punch_count;
    float wait_ticks;
    float animation_speed;
    unsigned int saved_script_position;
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

struct KonquestPathData* get_new_path_data_struct(void);

#endif
