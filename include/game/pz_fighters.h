#ifndef MKD_PZ_FIGHTERS_H
#define MKD_PZ_FIGHTERS_H

#include "math/gxVect.h"
typedef struct MkObj MkObj;
typedef struct ScreenObj ScreenObj;
typedef struct AniTextureControl AniTextureControl;
typedef struct PuzzlePresentState PuzzlePresentState;
typedef struct MkProc MkProc;
typedef struct AnimScript AnimScript;
typedef struct PuzzleAttackParameters PuzzleAttackParameters;
typedef struct ScriptSlot ScriptSlot;
typedef struct PuzzleFighterMove PuzzleFighterMove;
typedef struct PlyrPdata PlyrPdata;

typedef void (*PuzzleObjectArrivalFn)(int x, int y);
typedef float (*PuzzleFatalityProcessFn)(void);

typedef enum PuzzleFighterEventType {
    PZ_EVENT_ROUND_START = 0,
    PZ_EVENT_LOAD,
    PZ_EVENT_ROUND_STOP,
    PZ_EVENT_EXIT,
    PZ_EVENT_BALANCE,
    PZ_EVENT_FLOOR_CLEAR,
    PZ_EVENT_CHAIN,
    PZ_EVENT_SUPER_MOVE_START,
    PZ_EVENT_BOARD_HIGH,
    PZ_EVENT_BOARD_LOW,
    PZ_EVENT_FATALITY,
    PZ_EVENT_ROUND_WON,
    PZ_EVENT_BLOCKS_CLEARED,
    PZ_EVENT_WARMUP,
    PZ_EVENT_MATCH_WON,
    PZ_EVENT_UNLOAD,
    PZ_EVENT_SUPER_MOVE_WINDUP,
    PZ_EVENT_SUPER_MOVE_DONE,
    PZ_EVENT_PREROUND,
    PZ_EVENT_LOAD_FATALITY,
    PZ_EVENT_PREPARE_WARMUP,
    PZ_EVENT_SUPERBREAKER,
    PZ_EVENT_SUPERBREAKER_ON_GROUND,
    PZ_EVENT_BOARD_PEAK,
    PZ_EVENT_NEW_PIECE,
    PZ_EVENT_SUPER_MOVE_READY,
} PuzzleFighterEventType;

typedef enum PuzzleFightRequest {
    PZ_FIGHT_REQUEST_BLOCKS = 0,
    PZ_FIGHT_REQUEST_CHAIN,
    PZ_FIGHT_REQUEST_FLOOR_CLEAR,
    PZ_FIGHT_REQUEST_SPECIAL_MOVE,
    PZ_FIGHT_REQUEST_RELIEF = 5,
    PZ_FIGHT_REQUEST_OHNO,
    PZ_FIGHT_REQUEST_PEAK,
    PZ_FIGHT_REQUEST_OHYEAH,
    PZ_FIGHT_REQUEST_WINNING_BIG,
} PuzzleFightRequest;

typedef enum PuzzleMoveRequest {
    PZ_MOVE_REQUEST_SPECIAL_MOVE = 1,
    PZ_MOVE_REQUEST_END_OF_ROUND,
    PZ_MOVE_REQUEST_SCRIPTED_MOVE,
    PZ_MOVE_REQUEST_SUPER_MOVE_WINDUP,
    PZ_MOVE_REQUEST_SUPER_MOVE_DONE,
    PZ_MOVE_REQUEST_RELIEF,
    PZ_MOVE_REQUEST_OHNO,
    PZ_MOVE_REQUEST_BOMB_REACTION,
    PZ_MOVE_REQUEST_BOMB_REACTION_ON_GROUND,
    PZ_MOVE_REQUEST_PEAK,
    PZ_MOVE_REQUEST_OHYEAH,
    PZ_MOVE_REQUEST_IN_SUPER_MOVE,
    PZ_MOVE_REQUEST_END_OF_ROUND_ANIMS,
    PZ_MOVE_REQUEST_WARMUP,
    PZ_MOVE_REQUEST_CONTINUATION,
    PZ_MOVE_REQUEST_RANDOM_FATALITY,
    PZ_MOVE_REQUEST_FIRST_BLOCK,
    PZ_MOVE_REQUEST_SUPER_MOVE_AVAILABLE,
    PZ_MOVE_REQUEST_WINNING_BIG,
} PuzzleMoveRequest;

typedef enum PuzzleFighterState {
    PZ_FIGHTER_STATE_IDLE = 0,
    PZ_FIGHTER_STATE_MOVING,
    PZ_FIGHTER_STATE_ACTING,
    PZ_FIGHTER_STATE_TARGETED,
    PZ_FIGHTER_STATE_HIT,
    PZ_FIGHTER_STATE_BLOCKING,
    PZ_FIGHTER_STATE_ROUND_WON,
    PZ_FIGHTER_STATE_ROUND_LOST,
    PZ_FIGHTER_STATE_WARMUP,
    PZ_FIGHTER_STATE_GOING_IDLE,
} PuzzleFighterState;

typedef enum PuzzleDistanceClass {
    PZ_DISTANCE_CLOSE = 0x1,
    PZ_DISTANCE_MEDIUM = 0x2,
    PZ_DISTANCE_FAR = 0x4,
} PuzzleDistanceClass;

typedef enum PuzzleFighterActiveFlag {
    PZ_FIGHTER_REACTION_ENABLED = 0x1,
    PZ_FIGHTER_REACTION_BLOCKED = 0x2,
    PZ_FIGHTER_DISTANCE_FIXED = 0x4,
} PuzzleFighterActiveFlag;

#define PZ_FIGHTER_PROC_PID 0xC001
#define PZ_PRIORITY_IMMEDIATE 15
#define PZ_PRIORITY_END_OF_ROUND 16
#define PZ_PENDING_MOVE_COUNT 2
#define PZ_SCRIPT_MOVE_FLOOR_CLEAR 13
#define PZ_SCRIPT_MOVE_COUNT 14

typedef struct PuzzleFighterMove {
    int request_type;
    float block_count;
    float chain_count;
    int forced_variation;
    unsigned int priority;
    unsigned int script_move;
    unsigned int player;
    int distance_class;
    unsigned int active_flags;
    unsigned int has_followup;
    union {
        unsigned int policy_word;
        struct {
            unsigned char special_move : 1;
            unsigned char super_move_windup_done : 1;
            unsigned char super_move_done : 1;
            unsigned char bomb_reaction : 1;
            unsigned char continuation_allowed : 1;
            unsigned char continuation_pending : 1;
            unsigned char easy_continuation : 1;
            unsigned char forced_move : 1;
            unsigned char continuation_enabled : 1;
        };
    };
    unsigned int continuation_move;
    unsigned int continuation_priority;
} PuzzleFighterMove;

typedef struct PuzzleFighterStartFlags {
    signed char enabled : 1;
    signed char player0_started : 1;
    signed char player1_started : 1;
    signed char player0_scored : 1;
    signed char player1_scored : 1;
    unsigned char unused : 3;
} PuzzleFighterStartFlags;

typedef struct PuzzleFightersEngine {
    float balance;
    Vec arena_axis;
    Vec constraint_axis;
    Vec center;
    Vec player1_idle;
    Vec player2_idle;
    Vec fighter_posts[2];
    int round_running;
    int super_move_active;
    int move_active;
    PuzzleFighterMove fighter_move;
    unsigned int pending_move_count;
    PuzzleFighterMove pending_moves[PZ_PENDING_MOVE_COUNT];
    int fighters_positioned;
    MkProc* master_proc;
    int positioning_active;
    int fighter_state[2];
    int force_repel;
    int fatality_abort;
    int fatality_active;
    int fatality_ready;
    unsigned int fatality_victim;
    unsigned int fatality_attacker;
    MkObj* left_arm;
    MkObj* right_arm;
    MkObj* heart;
    MkObj* chunk1;
    MkObj* chunk2;
    MkObj* bloodyrib;
    MkObj* left_eye;
    MkObj* right_eye;
    MkObj* present_object;
    MkObj* projectile_objects[2];
    int fatality_index;
    unsigned int random_event_cooldown;
    int breakout;
    int y_constraint_enabled[2];
    float y_constraint[2];
    unsigned int fatality_timer;
    float fatality_motion;
    ScreenObj* screen_objects[2];
    AniTextureControl* texture_controls[2];
    unsigned int balance_update_timer;
    float pending_balance;
    PuzzleFighterStartFlags start_flag_bits;
    unsigned int immediate_request_player;
    unsigned int immediate_request_type;
    int immediate_request_timer;
    int immediate_request_active;
    unsigned int warmup_type;
    char pad1B0[4];
    int field_1B4;
    int balance_out_of_range;
    PuzzlePresentState* present;
    int reaction_slots[6];
    int field_1D8;
    int super_move_request_pending;
    int taunt_timer;
    int reactions_disabled;
} PuzzleFightersEngine;

struct PuzzleRegisteredMove {
    int script_move;
    unsigned int chance;
    unsigned int conditions;
};

struct PuzzleMasterMoveTable {
    unsigned int count;
    struct PuzzleRegisteredMove moves[15];
};

struct PuzzleProcessEntry {
    PuzzleFatalityProcessFn process;
    unsigned int chance;
    unsigned int conditions;
};

struct PuzzleProcessTable {
    unsigned int count;
    struct PuzzleProcessEntry entries[15];
};

struct PuzzleFighterMoveTables {
    unsigned int common_count;
    int common_moves[15];
    struct PuzzleMasterMoveTable master_tables[PZ_SCRIPT_MOVE_COUNT];
};

float pz_fighter_check_breakout(void);
void pz_fighter_dont_fudge_desired_distance(void);
int pz_fighter_is_losing_big(unsigned int player);
float pz_fighter_fetch_plyr_to_home_post_distance(int player);
int pz_fighter_should_he_breakout(void);
void pz_fighter_set_y_constrain(MkObj* player_obj, int mode, float value);
int pz_fighter_is_winning_big(unsigned int player);
float pz_fighter_fetch_distance_to_center_pos(void);
void pz_fighter_move_into_fighting_position(void);
extern struct PuzzleFighterMoveTables g_pz_fighter_tables;
void pz_fighter_force_repel_during_attack(void);
int pz_fighter_fatality_over(void);
int pz_fighter_is_round_over(void);
extern float p_plyr_pz_fighter_start(void);

void pz_fighter_attack(AnimScript* animation, PuzzleAttackParameters* attack, int reaction);
void pz_fighter_startup_attack(
    AnimScript* animation, float frame, float blend_rate, float step, float weight,
    unsigned int voice_event, unsigned int whoosh_event, int transition,
    unsigned int reaction_mode, float desired_distance);

extern PuzzleFightersEngine g_pz_fighters_engine;
extern ScriptSlot* pz_shared_cmo;
float p_plyr_pz_fighter_entry(void);
PuzzleFighterMove* pz_get_fighter_move(void);
int pz_fighter_close_enough_to_super_move(unsigned int player);
void pz_fighters_calc_distance_to_desired_idle_pos_abs(float* player1_distance,
                                                       float* player2_distance,
                                                       float* player1_absolute,
                                                       float* player2_absolute);
void pz_fighters_calc_distance_to_desired_idle_pos(float* player1_distance,
                                                   float* player2_distance);

void pz_fighter_anim_object_to(
    unsigned int object, int mirror, float frame_rate, int frame,
    Vec* start, Vec* target, Vec* velocity, float gravity_step,
    int minimum_velocity_y, unsigned int target_ticks, int bounce,
    PuzzleObjectArrivalFn arrival);
MkObj* pz_fighter_get_player_obj(unsigned int player);
MkProc* pz_fighter_get_player_proc(unsigned int player);
PlyrPdata* pz_get_pdata_by_id(unsigned int player);
float pz_fighter_handle_distance_attack(PuzzleFighterMove* move);
float pz_fighter_ani_attack(
    float end_frame, float reaction_frame, int reaction,
    float hit_distance, unsigned int reaction_mode);
float pz_fighter_process_random_fatality_event(
    PuzzleFighterMove* move, PuzzleFatalityProcessFn reaction);
void pz_fighter_classify_move_8012260C(unsigned int block_count, int chain_count,
                                       unsigned int* move, unsigned int* priority,
                                       unsigned int fight_request);

#endif
