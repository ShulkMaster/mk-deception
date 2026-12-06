#ifndef GAME_PSELECT_H
#define GAME_PSELECT_H

#include "game/pselect_textures.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct RwTexture RwTexture;
typedef struct PlyrInfo PlyrInfo;
typedef union ProfileUnlockBits64 ProfileUnlockBits64;

#define PSELECT_SEC_SLOT 0x17006A



int is_pselect_mode(void);
int is_char_locked(int char_id, int alt_bit);

void send_player_status_msg(PlyrInfo* player);
void pselect_handicap_update(int player, int value);
void pselect_handicap_show(int player, int show);
void pselect_bgnd_select_done(void);

int pselect_bgnd_has_weapon(void);
int pselect_bgnd_has_level_transition(void);
int pselect_bgnd_has_deathtrap(void);
int pselect_get_arena_index(void);

int get_num_pselect_body_textures(void);

char* pselect_get_style_name(int player, int style_idx);
char* pselect_get_difficulty_level(int player);
char* pselect_get_arena_name(void);
char* pselect_get_player_name(int player);

void pselect_player_moved(int player);
void bg_pselect_player_canceled(int player);
void pselect_player_canceled(int player);
void resolve_alternate_palettes(PlyrInfo* plyr);
void pselect_player_selected(PlyrInfo* plyr);

int pselect_get_body_texture_index(int player);
int pselect_get_selbox_pos(int player);
void pselect_update_selbox_pos(int player, int new_pos);

int bg_pselect_get_stage(int team);
int bg_pselect_get_offender_class(int team);

float p_bg_pselect(void);
float p_pz_pselect(void);
float p_pselect(void);
extern void init_wagering(void);
extern int get_current_wager_koin(void);
extern void ck_restore_kiddy(void);
extern void award_bet(void);
void pselect_update_profile_settings(void);

extern ProfileUnlockBits64 default_char_bits;
extern ProfileUnlockBits64 default_alt_char_bits;
extern ProfileUnlockBits64 default_pz_char_bits;

extern int psel_p1_handicap;
extern int psel_p2_handicap;

int pselect_background_select_available(void);
int pselect_is_random(int player);
void pselect_random_select(int player);
void wager_cancelled(void);
void wager_completed(void);
void ck_decrement_wager_koin_type(void);
void ck_increment_wager_koin_type(void);
void ck_decrement_bet(void);
void ck_increment_bet(void);
int ok_to_bring_out_wager_screen(void);
void pselect_start_code_entry(int player, int port);
void pselect_set_arena(int new_pos);
void pselect_init_arena_select(void);
int get_num_selectable_bgnds(void);
void bg_pselect_set_character(int team);
void bg_pselect_set_stage(int team, int stage);
void bg_pselect_save_team(int team);
void bg_pselect_load_team(int team);

#ifdef __cplusplus
}
#endif

#endif
