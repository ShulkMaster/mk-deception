#ifndef SETTINGS_H
#define SETTINGS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct GameSettings {
    float volume[6];
    int kombat_difficulty;
    int arcade_difficulty;
    int puzzle_difficulty;
    int rounds_to_win;
    int puzzle_rounds_to_win;
    int round_time;
    int damage_level;
    int blood_level;
    int death_traps;
    int fight_loading_image;
    int konquest_loading_image;
    int chess_loading_image;
    int puzzle_loading_image;
    int field_4C;
    int field_50;
    int color_red;
    int color_blue;
    int color_green;
    int display_brightness;
    int gamma;
    int contrast;
} GameSettings;

extern GameSettings game_settings;

int get_kombat_difficulty(void);
void reset_default_gameplay_settings(void);
void reset_default_audio_settings(void);
void set_game_option(int option_id, int value);
int get_game_option(int option_id);
void set_volume(int channel, int percent);
int get_volume(int channel);
int save_game_settings(void);
void save_game_settings_in_action_handler(void);
int load_game_settings(void);
void memory_move_game_setting(GameSettings* dst, const GameSettings* src);
void set_gsettings_to_default(GameSettings* dst);
int save_gsettings(int device);
void init_gsettings(void);

#ifdef __cplusplus
}
#endif

#endif
