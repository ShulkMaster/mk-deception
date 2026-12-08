#ifndef GAME_MOVES_H
#define GAME_MOVES_H

struct GlobalMoveset;
struct PlyrPdata;
typedef struct AnimScript AniData;
struct MovesAttackInfo;
typedef struct MkObj MkObj;
typedef struct PlyrPdata PlyrPdata;
typedef struct ScriptRawArgs ScriptRawArgs;

int is_weapon_style(struct GlobalMoveset* style);
void advance_active_moveset(struct PlyrPdata* player);
struct GlobalMoveset* get_active_moveset_from_pdata(struct PlyrPdata* player);
void start_special_weapon_monitor(int unused);

float joy_dash_back(void);
float p_block(void);
float p_swap_levels(void);
float switch_proc_attack_4(void);
float switch_proc_attack_3(void);
float switch_proc_attack_1(void);
float switch_proc_attack_5(void);
float switch_proc_advance_moveset(void);
float switch_proc_pickup(void);
float switch_proc_attack_2(void);
int check_for_dead_movement(void);
float do_my_fatality(void);
float do_my_2nd_fatality(void);
void pre_attack_chores(void);
void update_my_last_switch(void);
void share_my_attack_info(float duration, float divisor);
int get_fatality_available_flag(void);
float j_duck_block_loop(void);
float jump_away_opponent(void);
float jump_towards_opponent(void);
float step_backward(void);
float step_forward(void);
float step_left(void);
float step_right(void);
float x_block(void);

extern int g_drone_blocking_in_reaction;
void set_block_requirement(int requirement);
void advance_my_moveset(void);
extern float blend_to_stance_j_exit(void);
extern int g_drone_faked_out;
float j_front_roll_right(void);
void sidekick_switch_style_swap(float unread_arg, unsigned int count);
float j_flying_kick2(void);
float fall_dead(void);
void noobsmoke_sidekick_double_charge(void);
float throw_spear(void);
float j_back_rollup_OUT(void);
int noobsmoke_fire_projectile_request(void);
void switch_plyr_positions(void);
float j_back_rollup_IN(void);
void kobra_teleport_position(void);
void forced_step_forward(void);
void advance_my_current_switch(void);
void clear_his_f_constrained(void);
float do_my_suicide(void);
int advance_my_sidekick_from_behind_with_moveset(void);
float dizzy(void);
float front_rollup(void);
void noobsmoke_sidekick_projectile(void);
void noob_victory_entrance(void);
float j_flying_kick(void);
int get_victory_flip_flags(void);
void smoke_victory_entrance(void);
void kill_spear(void);
void start_scorpion_teleport_scale(ScriptRawArgs* script_args, float scale_rate, float hold_ticks);
float victory(void);
void disable_mileena_collisions(int);
float j_ass_rollup(void);
float x_advance_fatality(void);
void mileena_sky_set_position(void);
void kenshi_teleport_position(void);
float wall_dodge(void);
float jump_towards_opponent_bgnd_transition(void);
float j_block_loop(void);
float big_boss_end_of_round(void);
float j_front_roll_left(void);
void blast_effect_at_plyr(void);
void scorpion_teleport_position(void);
void idle_his_anim_proc(void);
extern float glitch_to_stance_j_exit(void);
extern void big_boss_death(void);
extern void sidekick_intro_check(void);

void attack_opponent_with(AniData* animation, struct MovesAttackInfo* info, int reaction);
void configure_iceball(MkObj* iceball);
void attack_to_frame_x(
    AniData* animation, float frame, float blend_rate, float step, float weight,
    unsigned int voice_event, unsigned int whoosh_event, int transition);

void advance_sidekick_with_moveset(PlyrPdata* player);

float x_attack_1(void);
float x_attack_2(void);
float x_attack_3(void);
float x_attack_4(void);
float x_attack_5(void);
float x_advance_moveset(void);
float rotate_toward_j_exit(void);
void drop_active_weapon_to_original_position(PlyrPdata* player);

#endif
