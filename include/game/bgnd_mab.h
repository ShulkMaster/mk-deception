#ifndef GAME_BGND_MAB_H
#define GAME_BGND_MAB_H

struct MkHdr;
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

void misc_data_set_test_u32(unsigned int value);
void misc_data_set_test_float(float value);
int misc_data_get_col_obj_id(void);
int misc_data_get_col_obj_id2(void);
void misc_data_set_col_obj_id(int object_id);
void misc_data_set_col_obj_id2(int object_id);
void* misc_data_get_obj_ptr1(void);
void misc_data_set_obj_ptr1(void* object);
void do_yinyang_statue_explosion(struct MkHdr* statue);
void yinyang_set_good_fish_hide_flag(struct YinyangFishPair* fish, int hide, int count);
void yinyang_set_bad_fish_hide_flag(struct YinyangFishPair* fish, int hide, int count);
void set_evil_condition(int active);
int yy_is_evil_time_active(void);
int ok_to_do_evil_swap(void);
void set_evil_swap_status(int status);
void yinyang_reset_music_index(void);
void yinyang_start_music(void);
void yinyang_stop_music(void);
void yinyang_finish_music(void);
void yinyang_play_good_tune(void);
void yinyang_play_evil_tune(void);
void mab_test(void);
int is_point_in_fortress_exclusion_zone(const struct Vec* point);
void fortress_setup_exclusion_zone(
    const struct Vec* center, float width, float height, float depth, float angle);
void ck_put_weapon_away(struct PlyrInfo* player);

#endif
