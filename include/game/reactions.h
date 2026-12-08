#ifndef GAME_REACTIONS_H
#define GAME_REACTIONS_H

#include "runtime/mk_struct.h"

typedef struct MkObj MkObj;
typedef struct PlyrPdata PlyrPdata;
typedef struct PlyrInfo PlyrInfo;
typedef struct ScreenObj ScreenObj;
typedef struct MkProc MkProc;
typedef struct ScriptRawArgs ScriptRawArgs;

typedef float (*ReactionEntry)(void);

struct ReactionDispatchPair {
    int call_type;
    ReactionEntry entry;
};

typedef struct ReactionXferAddress {
    struct ReactionDispatchPair dispatch;
    int power_level;
    int state;
    int flags;
} ReactionXferAddress;

struct ReactionTransferPdata {
    MkHdr hdr;
    MkProc* opponent_proc;
    unsigned int opponent_proc_instance;
    PlyrPdata* opponent_pdata;
    MkObj* opponent_obj;
};

int reaction_fetch_current_flags(int player);
int reaction_fetch_current_power_level(int player);
void reaction_xfer_him_nohit(int reaction);
float r_chest2_stumble(void);
void fight_fx_im_hit_with_breaker_flash(
    int player, MkObj* object, int bone, int use_bone, float y_offset);

void run_reaction_cleanup_function(PlyrPdata* player);

void general_flash_fx(
    int player, MkObj* object, const char* effect_name, int bone, int use_bone,
    float y_offset);
int reaction_xfer_him(int reaction, float damage_scale, int block_type);
void damage_him(float amount);
void damage_me(float amount);
void flash_hit_at_bid(int bone);
void high_flash_check(void);
void low_flash_check(void);
void medium_flash_check(void);
void damage_player(PlyrPdata* source, float amount);
void fight_fx_im_hit_flash(
    int player, MkObj* object, int bone, int use_bone, ScriptRawArgs* script_args,
    float y_offset);
void flash_hit_at_bid_with_y(int bone, float y_offset);
void load_script_as_reaction(unsigned int slot, int script);

float r_call_script_function(void);

void fight_fx_blades_clash(PlyrPdata* player);
float r_call_player_char_script_function(void);
ScreenObj* display_image_by_plyr(int slot, const char* image_name, PlyrInfo* source, int unused,
                                 float y_offset);

float r_hit_wall(void);

void damage_p2(float amount);
void damage_p1(float amount);
float j_counter_caught(void);
float r_jump_slambounce_final_hit(void);
float r_jump_chin3_final_hit(void);

#endif
