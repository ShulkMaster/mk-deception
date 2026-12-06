#ifndef GAME_PLYRPROFILE_H
#define GAME_PLYRPROFILE_H

#include "dolphin/types.h"
#include "mwScreenEngine/TextureCollection.h"

#include "game/profile_unlock.h"
#include "game/profile_code.h"
#include "game/konquest_save.h"
#include "runtime/mk_proc.h"

typedef struct StorageProfileSlot StorageProfileSlot;

extern int p1_profile_device;
extern int p1_profile_slot;
extern int p1_profile_status;
extern int p2_profile_device;
extern int p2_profile_slot;
extern int p2_profile_status;
extern int profile_code_state[2];

/*
 * plyrprofile.o - player profiles + memcard boot PPWLS ("what's loaded").
 * Deeper CARD I/O is memcard/gcmcard. Campaign history: docs/campaigns/index.md.
 *
 * Retail: Boot chain (after legal in p_attract_mode):
 *   gamelogic_jump(6, p_player_profile_boot_screen_entry_point)
 *     -> set_section_memory_scheme(SECTION_MEMORY_SCHEME_PROFILE)
 *     -> jump_sleep(p_player_profile_whats_loaded_screen)
 *          -> load_screen("common/memory_card/mc_main") + fade + wait
 *          -> gamelogic_jump(0, p_atm_loop)
 * Soft ceiling: g_bMemCardScreensDisabled is only consulted from insert_mu;
 *   not a boot fast-path in this tree.
 *
 * Menu create/view/delete (B22): cases 18-20 in p_main_menu jump to
 *   p_create_profile / p_view_profile / p_delete_profile; exit via
 *   gamelogic_jump(6, p_main_menu).
 */

#define SECTION_MEMORY_SCHEME_PROFILE 4

#define PROFILE_SIZE 0x5C0
#define PROFILE_SWITCHMAP_COUNT 16

/*
 * Runtime / on-card profile blob (sizeof 0x5C0). Layout shared with
 * StorageProfileSlot for name/pin/icon; unlock bitfields @ +0x148..+0x188
 * (is_mark_as_unlocked categories 1..10).
 *
 * name @ +0x08, PIN @ +0x13, icon @ +0x19, switch_map @ +0x108,
 * unlock words @ +0x148.., konquest @ +0x190 (0x36C), idChecksum @ +0x5B8.
 */
struct ProfilePuzzleStats {
    unsigned int versus_wins;
    unsigned int versus_losses;
    unsigned int total_wins;
    unsigned int total_losses;
    char pad10[8];
    unsigned int best_chain;
    char pad1C[4];
    unsigned int best_counter_drop;
};
RETAIL_LAYOUT_CHECK(check_ProfilePuzzleStats_size, (sizeof(struct ProfilePuzzleStats) == 0x24));

typedef struct PlayerProfile {
    unsigned char active; /* +0x00 */
    unsigned char pad01[7]; /* +0x01 */
    char name[0xB]; /* +0x08 */
    unsigned char pin[6]; /* +0x13 */
    unsigned char icon; /* +0x19 -- PPWLS index into ppwls_icon[] */
    unsigned char pad1A[2];
    int arcade_wins;
    int arcade_losses;
    int versus_wins;
    int versus_losses;
    int online_wins;
    int online_losses;
    int ladder_completions;
    unsigned char pad38[8];
    int koins[6]; /* +0x40 */
    int lifetime_koins[6]; /* +0x58 */
    unsigned char pad70[0x88 - 0x70];
    int wager_wins[6];
    int wager_losses[6];
    unsigned char padB8[0x104 - 0xB8];
    int rumble; /* +0x104 */
    int switch_map[PROFILE_SWITCHMAP_COUNT]; /* +0x108 -- word0 of each default entry */
    ProfileUnlockBits64 unlock_cat1; /* +0x148 */
    ProfileUnlockBits64 unlock_cat2; /* +0x150 */
    unsigned int unlock_cat3; /* +0x158 */
    unsigned int pad15C; /* +0x15C */
    ProfileUnlockBits64 unlock_cat4; /* +0x160 */
    unsigned int unlock_cat5; /* +0x168 */
    unsigned int unlock_cat6; /* +0x16C, indexed from bit 10 */
    ProfileUnlockBits64 unlock_cat7; /* +0x170 */
    ProfileUnlockBits64 unlock_cat8; /* +0x178 */
    ProfileUnlockBits64 unlock_cat9; /* +0x180 */
    unsigned int unlock_cat10; /* +0x188 */
    unsigned int pad18C; /* +0x18C */
    struct KonquestProfileSave konquest; /* +0x190 */
    unsigned int chess_local_ai_wins;
    unsigned int chess_local_ai_losses;
    unsigned int chess_local_human_wins;
    unsigned int chess_local_human_losses;
    unsigned int chess_online_wins;
    unsigned int chess_online_losses;
    int bg_team_valid;
    int bg_team[5];
    struct ProfilePuzzleStats puzzle_stats;
    unsigned char pad550[0x5B8 - 0x550];
    int idChecksum; /* +0x5B8 */
    unsigned char pad5BC[0x5C0 - 0x5BC];
} PlayerProfile; /* 0x5C0 */
RETAIL_LAYOUT_CHECK(check_PlayerProfile_size, (sizeof(PlayerProfile) == PROFILE_SIZE));

extern PlayerProfile p1_profile;
extern PlayerProfile p2_profile;

#define PPWLS_PROC_PID 0x3008
#define PPWLS_PROC_PRIO 0x23
#define PPWLS_TIMEOUT_PROC_PDATA 8

#define PPWLS_SCREEN_SLOT 0x90046
#define PPWLS_SCREEN_PATH "common/memory_card/mc_main"

#define PPWLS_EVENT_REFRESH 0x1FB7
#define PPWLS_EVENT_DONE 0x1FBE

#define PPWLS_FADE_FRAMES 10

typedef struct ProfileIconNames {
    const char* color;
    const char* alpha;
} ProfileIconNames;

extern ProfileIconNames ppwls_icon[];

float p_player_profile_boot_screen_entry_point(void);
float p_reset_ppwls_timeout(void);
void reset_ppwls_timeout(void);
void set_ppwls_input_done(void);
void init_player_profiles(void);
void unload_player_profiles(void);
#ifdef __cplusplus
extern "C"
#endif
void unload_p1_player_profile(void);
#ifdef __cplusplus
extern "C"
#endif
void unload_p2_player_profile(void);

void memory_save_profile(int player, PlayerProfile* dest);
void memory_load_profile(int player, PlayerProfile* src);
StorageProfileSlot* scan_storage_for_code(int* state, int player, int port,
                                          unsigned char* code, int* device, int* slot);
int move_profile_p1_to_p2(void);
int move_profile_p2_to_p1(void);
int count_all_profiles(void);
#ifdef __cplusplus
extern "C"
#endif
char* ppv_get_current_profile_name(void);
void mark_profile_as_in_use(int device, int slot);

float p_create_profile(void);
float p_view_profile(void);
float p_delete_profile(void);
void erase_player_profile(int device, int slot);
void check_new_mu_for_in_use_profiles(int device);
#ifdef __cplusplus
extern "C"
#endif
void ppc_set_button_answer(int answer);
#ifdef __cplusplus
extern "C"
#endif
void ppc_set_current_icon_selection(int icon);
#ifdef __cplusplus
extern "C"
#endif
int ppc_get_code_state(void);
#ifdef __cplusplus
extern "C"
#endif
void ppc_transition_pause(int paused);
#ifdef __cplusplus
extern "C"
#endif
int pne_is_name_already_used(void);
void pp_name_entry_proces_char_entry(const char* key_name);
#ifdef __cplusplus
extern "C"
#endif
char* get_current_create_a_profile_name(void);

void set_profile_to_default(PlayerProfile* profile);
void summarize_unlocked_items(void);
int get_coffin_bit(const unsigned char* bits, unsigned int index);
void set_coffin_bit(unsigned char* bits, unsigned int index, int value);

int is_mark_as_unlocked(PlayerProfile* profile, int category, int character);
void mark_as_unlocked(PlayerProfile* profile, int category, int character);
void mark_as_locked(PlayerProfile* profile, int category, int character);

int validate_save_location(int player);
int validate_konq_save_location(int player);
int validate_konq_load_location(int player);
void quit_from_konquest(void);

int find_device_display_status(int device);
void format_or_recreate_a_device(int device);
int does_name_already_exist(const char* name);
int ppl_get_multi_profile_count(int player);
int ppl_get_multi_profile_names_p1(char** out);
int ppl_get_multi_profile_names_p2(char** out);
void ppl_get_multi_profile_icon_p1(GVTexturePair out, int count);
void ppl_get_multi_profile_icon_p2(GVTexturePair out, int count);

#ifdef __cplusplus
extern "C"
#endif
void ppv_get_current_profile_koins(char* dest, int index);
#ifdef __cplusplus
extern "C"
#endif
void ppv_get_current_profile_arcade_finishes(char* dest);
void ppv_view_profile_icon_list(GVTexturePair out);
#ifdef __cplusplus
extern "C"
#endif
void ppv_update_profile_cursor(int delta);
void get_profile_stats(char** outs);
#ifdef __cplusplus
extern "C"
#endif
void format_value_to_display(char* dest, unsigned int value);
#ifdef __cplusplus
extern "C"
#endif
char* get_heros_name(int which);

int move_to_profile(int count, unsigned char* code, int* devicePtr, int* slotPtr);

#endif
