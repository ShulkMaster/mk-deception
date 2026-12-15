#ifndef GAME_BGND_MAB_H
#define GAME_BGND_MAB_H

struct MkObj;
struct PlyrInfo;
struct Vec;
struct YinyangFishPair;
struct FenceSection;
struct MkFlippedBoneMap;

void start_fish_attack(
    struct MkObj* target, struct YinyangFishPair* pairs, int use_bad_fish);
void debug_create_axis_indicator(struct PlyrInfo* player, struct Vec* position);
void init_plyr_severed_limb_list(struct PlyrInfo* player);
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
void do_yinyang_statue_explosion(struct MkObj* statue);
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
void skytemple_player_explode(
    unsigned int player_index, float x, float y, float z);
void obj_setup_for_animation(
    struct MkObj* object, const int* tags,
    struct MkFlippedBoneMap* flipped_bone_map, void* ground_colls);
void player_body_explode(
    struct PlyrInfo* player, struct Vec* direction, float scale);
int get_offset_of_closest_fence_section(
    struct Vec* point, struct FenceSection* sections, int offset,
    int apply_offset);
struct MkObj* cut_player_in_half(struct MkObj* player_object);

#endif
