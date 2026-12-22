#ifndef GAME_PZ_MOVES_H
#define GAME_PZ_MOVES_H

typedef struct MkObj MkObj;
struct PuzzleProjectile;

typedef enum PuzzleReaction {
    PZ_REACT_FIREBALL = 0x04,
    PZ_REACT_BLOCK_HI = 0x05,
    PZ_REACT_BLOCK_LO = 0x06,
    PZ_REACT_UPPERCUT = 0x08,
    PZ_REACT_DIZZY_PUNCH = 0x11,
    PZ_REACT_STEP_THROW = 0x12,
    PZ_REACT_SHOVE = 0x14,
    PZ_REACT_MEDIUM_SHOVE = 0x16,
    PZ_REACT_HUGE_SHOVE = 0x17,
    PZ_REACT_SOLID_KICK = 0x18,
    PZ_REACT_SHOWOFF_PUNCH = 0x1D,
    PZ_REACT_FOOTSTOMP = 0x20,
    PZ_REACT_ALMOST_IN_GRINDER = 0x21,
    PZ_REACT_SPEAR_TUG = 0x23,
    PZ_REACT_LARGE_SHOVE = 0x24,
    PZ_REACT_SUPERMAN = 0x27,
    PZ_REACT_PROPELL = 0x29,
    PZ_REACT_LIGHT_PROPELL = 0x2B,
    PZ_REACT_PRESENT = 0x2D,
    PZ_REACT_GET_TO_POINT = 0x38,
} PuzzleReaction;

typedef enum PuzzleSharedScript {
    PZ_SHARED_SCRIPT_TAUNT = 0x30,
    PZ_SHARED_SCRIPT_POINT = 0x31,
    PZ_SHARED_SCRIPT_DISTRACT_AND_HIT = 0x32,
    PZ_SHARED_SCRIPT_POINT_NO_SPACE_CHECK = 0x33,
    PZ_SHARED_SCRIPT_R_COMING_DOWN = 0x34,
    PZ_SHARED_SCRIPT_POINT_REACTION_NO_SPACE = 0x36,
    PZ_SHARED_SCRIPT_GIVE_PRESENT = 0x37,
    PZ_SHARED_SCRIPT_BOMB_REACTION_FAR = 0x44,
    PZ_SHARED_SCRIPT_BOMB_REACTION_NEAR = 0x45,
} PuzzleSharedScript;

float pz_fighter_laugh(void);
float pz_fighter_whatever2(void);
void pz_fighter_shaking(void);
float pz_fighter_big_time_happy(void);
float pz_fighter_round_whew(void);
float pz_fighter_WTF(void);
float pz_fighter_WTF2(void);
float pz_fighter_execute_point_reaction_no_space(void);
float pz_fighter_execute_R_coming_down(void);
float pz_fighter_light_propell(void);
float pz_fighter_superman_move(void);
float r_pz_call_script_function(void);
float pz_fighter_one_arm_victory(void);
float pz_fighter_one_arm_victory2(void);
float pz_fighter_exit(void);
float pz_fighter_long_exit(void);
void pz_fighter_reaction_xfer_him(int reaction);
int pz_fighter_should_handle_special_move(unsigned int player, unsigned int move);
float pz_fighter_perform_special_move(void);
int pz_finish_him_request(void);
void pz_fighter_check_to_toggle_obj_and_ani_flips(unsigned int expected_player);
float pz_fighters_react_to_bomb_explosion(void);
float pz_fighter_perform_ohyeah_move(void);
float pz_fighter_perform_super_move_just_enabled(void);
float pz_fighter_perform_other_guy_super_move_just_enabled(void);
float pz_fighter_perform_ohno_move(void);
float pz_fighter_perform_center_pos_minor_adjustement(void);
float pz_fighter_perform_center_pos_single_close_move(void);
float pz_fighter_smart_flippy(void);
float pz_fighter_perform_center_pos_single_range_move(void);
float pz_fighter_perform_center_pos_range_attack(void);
float pz_fighter_perform_dist_attack(void);
float pz_fighter_perform_off_wall_attack(void);
float pz_fighter_random_taunt(void);
float pz_fighter_perform_other_guy_ohno(void);
float pz_fighter_perform_other_guy_ohyeah(void);
float pz_fighter_perform_other_guy_holding_onto_super_move(void);
float pz_fighter_perform_holding_onto_super_move(void);
float pz_fighter_perform_peak_move(void);
float pz_fighter_perform_relief_move(void);
float pz_fighter_dummy_propell(void);
float pz_fighter_perform_scripted_move(void);
void pz_fighter_walk_FB_true(int (*continue_test)(void), unsigned int duration, int forward);
void pz_fighter_shake_camera(int duration, float strength);
int pz_fighter_walk_until_danger_or_in_wrong_direction(void);
int pz_fighter_walk_until_fight_distance(void);
float pz_fighter_showoff_warmup2(void);
float pz_fighter_showoff_warmup1(void);
float pz_fighter_active_warmup2(void);
float pz_fighter_active_warmup1(void);
float pz_fighter_bow_warmup(void);
void pz_fighter_kill_global_projectile(void);
float pz_fighter_completely_prone(void);
float pz_fighter_won2(void);
float pz_fighter_wipe_blood_off(void);
void pz_fighter_wipe_blood_off_hands(void);
float pz_fighter_disgusted_with_grinding(void);
float pz_fighter_round_ground_pound(void);
float pz_fighter_round_failure(void);
float pz_fighter_laugh_small(void);
float pz_fighter_round_victory(void);
void pz_fighter_register_move(int move, int table, int parameter1, int parameter2, int character);
float pz_fighter_give_present(void);
float pz_fighter_footstomp(void);
float pz_fighter_punch_dizzyfall(void);
float pz_fighter_back_and_forth_showoff(void);
int pz_fighter_distance_check_wo_super_check(void);
int pz_fighter_distance_check(void);
float pz_fighter_execute_point_no_space_check(void);
float pz_fighter_execute_point(void);
float pz_fighter_perform_taunt(void);
void pz_fighter_release_other_player(int reaction);
void pz_fighter_step_throw_into_check(void);
void pz_fighter_create_space_between_fighters(void);
float pz_fighter_dash_back(void);
void pz_fighter_create_space_between_fighters_for_special_moves(void);
float pz_fighter_dizzy(void);
float pz_fighter_backflip_and_point(void);
float pz_fighter_just_backflip(void);
float pz_fighter_shove(void);
void pz_fighter_force_reaction_in_ticks(int reaction, int ticks);
float pz_fighter_inline_force_away_with_ani(float velocity, unsigned int coast_ticks, float damping,
                                            unsigned int damping_ticks);
void suspend_in_midair(float ticks);
void pz_fighter_function(unsigned int function);
void pz_fighter_kill_present(void);
void pz_fighter_allow_easy_continuation(void);
void pz_fighter_reset_continuation(void);
void pz_fighter_disallow_continuation(void);
void pz_fighter_allow_continuation(void);
float pz_fighter_clear_out_external_forces(void);
void pz_fighter_clear_out_all_external_forces(MkObj* fighter);

extern struct PuzzleProjectile* g_global_projectile;

float pz_fighter_perform_forced_scripted_move(void);
float pz_fighter_perform_forced_relief_move(void);
float pz_fighter_perform_forced_peak_move(void);
float pz_fighter_perform_forced_ohno_move(void);
float pz_fighter_perform_forced_ohyeah_move(void);
float pz_fighter_perform_forced_super_move_just_enabled(void);

#endif
