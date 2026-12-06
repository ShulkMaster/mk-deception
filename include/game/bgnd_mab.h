#ifndef GAME_BGND_MAB_H
#define GAME_BGND_MAB_H

struct MkObj;
struct PlyrInfo;
struct Vec;
struct YinyangFishPair;

void start_fish_attack(struct MkObj* target, int attack_kind, int target_kind);
void debug_create_axis_indicator(struct PlyrInfo* player, struct Vec* position);
void yinyang_make_fish_jump(struct YinyangFishPair* fish, int count);
void mab_script_trace_func(const char* message);
void skytemple_make_scream_sound(int player);

void reset_collision_system(void);
void init_misc_bgnd_data(void);

#endif
