#ifndef GAME_MENU_H
#define GAME_MENU_H

#include "msl/msl_types.h"
#include "mwScreenEngine/TextureCollection.h"
#include "runtime/mk_struct.h"

struct OptionsSoundPdata {
    MkHdr hdr;
    MslSoundHandle sound_handle;
};

struct PauseMenuPdata {
    MkHdr hdr;
    int player;
    int was_paused;
};

extern int target_game_mode;

extern int need_to_reload_systemart;
const char* get_pause_menu_name(void);

float p_pause_menu_switch(void);
void adjust_screen_reset(void);
void adjust_screen_position(int direction);
int get_color_red_value(void);
int get_color_green_value(void);
int get_color_blue_value(void);
int get_gamma_value(void);
int get_widescreen_state(void);
int get_progressive_scan_state(void);
int get_contrast_value(void);
int get_brightness_value(void);
void push_video_settings(void);
void reset_video_defaults(void);
void adjust_brightness(int delta);

void play_current_soundtrack(void);
const char* get_current_soundtrack_composer(void);
const char* get_current_soundtrack_description(void);
const char* get_current_soundtrack_title(void);
int get_current_soundtrack(void);
void set_current_soundtrack(int index);
void get_soundtrack_title_list(const char*** titles_out, int* count_out, int* stride_out);

const char* get_screens_online_options_newaccountpassword(void);
const char* get_screens_online_options_newaccountname(void);
const char* get_p2_player_name(void);
const char* get_p1_player_name(void);

typedef struct ModeSelectPortrait {
    const char* sec_name;
    unsigned int flags;
} ModeSelectPortrait;

void get_modeselect_portrait_list(GVTexturePair out);
int get_num_modeselect_portraits(void);
void set_menu_mode(int mode);

void controller_setup_save_to_profile(int player, int save);
void cconfig_get_button_textures(GVTexturePair out);
int controller_get_texture_index_for_button(int player, int button);
int controller_get_player_last_button(int player);
void cconfig_assign_button(int player, int button);
void cconfig_set_current_cell(int player, int cell);
int controller_get_num_adjustable_buttons(void);
void controller_setup_p2_state(int enabled);
void controller_setup_p1_state(int enabled);
int get_pause_menu_ssh(void);

float p_main_menu(void);
void menu_init(void);

extern int menu_player;

#endif
