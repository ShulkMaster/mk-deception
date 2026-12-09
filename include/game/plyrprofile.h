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

#define SECTION_MEMORY_SCHEME_PROFILE 4

#define PROFILE_SIZE 0x5C0
#define PROFILE_SWITCHMAP_COUNT 16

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

typedef struct ProfileCommon {
    char name[0xB];
    unsigned char pin[6];
    unsigned char icon;
    unsigned char pad12[2];
    int arcade_wins;
    int arcade_losses;
    int versus_wins;
    int versus_losses;
    int online_wins;
    int online_losses;
    int ladder_completions;
    unsigned char pad30[8];
    unsigned int koins[6];
    unsigned int lifetime_koins[6];
    unsigned int spent_koins[6];
    int wager_wins[6];
    int wager_losses[6];
    unsigned char coffin_bits[0x4B];
    int rumble;
    int switch_map[PROFILE_SWITCHMAP_COUNT];
    ProfileUnlockBits64 unlock_cat1;
    ProfileUnlockBits64 unlock_cat2;
    unsigned int unlock_cat3;
    unsigned int pad154;
    ProfileUnlockBits64 unlock_cat4;
    unsigned int unlock_cat5;
    unsigned int unlock_cat6;
    ProfileUnlockBits64 unlock_cat7;
    ProfileUnlockBits64 unlock_cat8;
    ProfileUnlockBits64 unlock_cat9;
    unsigned int unlock_cat10;
    unsigned int pad184;
} ProfileCommon;
RETAIL_LAYOUT_CHECK(check_ProfileCommon_size, (sizeof(ProfileCommon) == 0x188));

typedef struct PlayerProfile {
    unsigned char active;
    unsigned char pad01[7];
    ProfileCommon common;
    struct KonquestProfileSave konquest;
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
    int idChecksum;
    unsigned char pad5BC[0x5C0 - 0x5BC];
} PlayerProfile;
RETAIL_LAYOUT_CHECK(check_PlayerProfile_size, (sizeof(PlayerProfile) == PROFILE_SIZE));

extern PlayerProfile p1_profile;
extern PlayerProfile p2_profile;
extern ProfileCommon* p1_profile_common;
extern ProfileCommon* p2_profile_common;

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
