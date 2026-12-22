#ifndef GAME_PLYR_H
#define GAME_PLYR_H

#include "runtime/plyr_pdata.h"
#include "runtime/mk_proc.h"

#define PLYR1_ID 0x1001
#define PLYR2_ID 0x1002
#define PLYR1_AUX_PID 0x100A
#define PLYR2_AUX_PID 0x100B
#define PLYR1_SIDEKICK_PID 0xC028
#define PLYR2_SIDEKICK_PID 0xC029
#define PLYR1_ART_SLOT 0x3000A
#define PLYR2_ART_SLOT 0x4000A
#define PLYR1_SHARED_ART_SLOT 0x3000B
#define PLYR2_SHARED_ART_SLOT 0x4000B
#define PLYR1_ANIM_ART_SLOT 0x3000C
#define PLYR2_ANIM_ART_SLOT 0x4000C

typedef struct AnimPdata AnimPdata;
typedef struct PlyrPdata PlyrPdata;

PlyrPdata* get_mkpdata_plyr(void);
void vdestroy_mkpdata_plyr(PlyrPdata* pdata);
void init_mkpdata_plyrs(void);
void plyr_spawn_anim(AnimScript* animation, MkProcEntryFn entry);
float p_animate_weapon_rest(void);
float p_plyr_aux(void);
float p_plyr_aux2(void);
void init_plyr_info_struct(PlyrInfo* player);
void plyr_turn_on_mirrorguy(PlyrInfo* player);
void plyr_turn_off_mirrorguy(PlyrInfo* player);
void plyr_turn_on_shadowbox(PlyrInfo* player);
void plyr_turn_off_shadowbox(PlyrInfo* player);
int load_plyr_model_async(int player, int char_id, PlyrInfoFlags flags);
void set_player_state(PlyrInfo* player, int state);

int plyr_pdata_get_previous_state(PlyrPdata* pdata);
int plyr_pdata_is_alt_costume(PlyrInfo* player);
int plyr_pdata_get_state(PlyrPdata* pdata);
int plyr_pdata_get_pchr(PlyrPdata* pdata);
ScriptSlot* plyr_pdata_get_cmo(PlyrPdata* pdata);
int plyr_pdata_get_plyr_num(PlyrPdata* pdata);
MkObj* plyr_pdata_get_his_obj(PlyrPdata* pdata);
MkObj* plyr_pdata_get_plyr_obj(PlyrPdata* pdata);
PlyrPdata* plyr_pdata_get_his_plyr_pdata(PlyrPdata* pdata);
PlyrInfo* plyr_pdata_get_plyr_info(PlyrPdata* pdata);
PlyrPdata* get_my_plyr_pdata(void);
PlyrPdata* get_his_plyr_pdata(void);
PlyrPdata* get_plyr_pdata_plyr_num(int player);
MkObj* get_plyr_obj_plyr_num(int player);
int get_my_plyr_num(void);
MkObj* get_my_plyr_obj(void);
MkObj* get_his_plyr_obj(void);
PlyrInfo* get_plyr_info(void);
void cleanup_player_globals(void);
int get_my_particle_player_bank_num(void);
int plyr_pdata_sidekick_active(PlyrPdata* pdata);
MkObj* plyr_pdata_get_sidekick_obj(PlyrPdata* pdata);
MkObj* get_my_sidekick_obj(void);
float plyr_anim_get_frame(AnimPdata* pdata);
AnimPdata* get_my_plyr_anim_pdata(void);
int is_sidekick_active(PlyrInfo* player);
float player_sleep_forever(void);
void set_attack_type(int attack_type);
void add_facial_damage(float amount);

void create_player(int player_index, PlyrInfo* player);
void show_player(PlyrPdata* player);
void hide_player(PlyrPdata* player, int hide_weapons);
void delete_player(int player_index);
void destroy_mkpdata_plyr(PlyrPdata* pdata);
void load_aux_weapon(WeaponDefinition* definition);
void puzzle_fighter_scale(MkObj* object, float scale);
void move_player(MkObj* object, Vec* position, Vec* angles);
void move_player_no_constrain_update(
    MkObj* object, Vec* position, Vec* angles);
void release_other_player(void);
int check_release_other_player(void);
MkHdr* plyr_grab_other_flip_states(
    int player_flip, int opponent_flip);
void rnd_plyrs(void);
void start_plyrs(void);
void swap_active_plyr_proc(void);
void xfer_player_proc(MkProc* proc, MkProcEntryFn entry);
int is_special_move_available(PlyrPdata* player, int move_id);

float active_sidekick_swap(PlyrPdata* pdata, int mode);
float active_sidekick_swap_change_style(PlyrPdata* pdata);
float active_sidekick_swap_from_behind(PlyrPdata* pdata);
float active_sidekick_swap_from_sky(PlyrPdata* pdata);

extern ScriptSlot* reactions_cmo;
extern MkHdr* apdata_save;
extern PlyrPdata* his_pdata;
extern MkProc* plyr_anim_proc;
extern int p1_current_switch_bit;
extern int p1_current_switch_time;
extern int p1_last_switch_bit;
extern int p1_last_switch_time;
extern int p2_current_switch_bit;
extern int p2_current_switch_time;
extern int p2_last_switch_bit;
extern int p2_last_switch_time;

int get_player_number(MkObj* player);
void tag_team_activate_player(MkObj* object, int player);
void become_plyr1_proc(void);
void become_plyr2_proc(void);
void setup_vomit_slip_sound(void);
void exit_plyr_proc(void);
float plyr_get_pos(unsigned int axis);
void register_baraka_cb_functions(void);
void switch_to_bgnd_moveset(PlyrPdata* player, int moveset);
void start_baraka_jaw_monitor(void);
void plyr_invulnerable_to_projectiles(PlyrPdata* pdata, int enabled);
void start_baraka_blades_monitor(void);
float sidekick_cool_vanish(PlyrPdata* player);
void show_baraka_one_blade_only(PlyrPdata* pdata, int first_blade);
void plyr_start_script_in_proc(int proc_id, unsigned int function);
void stop_vomit_slip_sound(void);
int plyr_in_spin_react(PlyrPdata* pdata);

void plyr_start_script_in_plyr_pdata_proc(PlyrPdata* fighter, int proc_id, unsigned int function);

#endif
