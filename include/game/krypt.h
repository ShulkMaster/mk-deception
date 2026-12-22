#ifndef GAME_KRYPT_H
#define GAME_KRYPT_H

#include "runtime/mk_pebble.h"
#include "runtime/anim_pdata.h"
#include "runtime/image.h"
typedef struct MkFileInfo MkFileInfo;
#include "runtime/mk_struct.h"
#include "runtime/sound_tracker.h"
#include "mwScreenEngine/TextureCollection.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CoffinEntry {
    unsigned int coffin_type;
    unsigned int cost;
    unsigned int prize_kind;
    unsigned int gallery_art;
    unsigned int kontent_type;
    char* blurb;
    int award_sound_index;
    unsigned int movie_kind;
    int unlock_or_movie;
    char* long_description;
} CoffinEntry;

#ifdef VERSION_GQNE5D
#define KONTENT_ITEM_COUNT 0x1B7
#endif

#ifdef VERSION_SLUS_208_81
#define KONTENT_ITEM_COUNT 0x1B5
#endif

typedef struct KontentPdata {
    MkHdr hdr;
    int current_selection;
    int item_count;
    int items[KONTENT_ITEM_COUNT];
    int category;
    int player_port;
    struct PlayerProfile* profile;
    struct ProfileCommon* profile_common;
    StringObj* bio_text;
    unsigned int bio_text_instance;
} KontentPdata;

struct MkPfx;

typedef struct KryptPdata {
    MkHdr hdr;
    int player_port;
    PebbleData* pebble_wall_a;
    PebbleData* pebble_wall_b;
    PebbleData* pebble_wall_c;
    PebbleData* pebble_wall_d;
    PebbleData* coffin_pebble_type0;
    PebbleData* coffin_pebble_type1;
    PebbleData* coffin_pebble_type2;
    PebbleData* coffin_pebble_type3;
    PebbleData* pebble_grid_a;
    PebbleData* pebble_grid_b;
    PebbleData* lid_closed_pebbles;
    PebbleData* lid_open_pebbles;
    PebbleData* fire_pot_pebbles;
    ScreenObjLatch wallet_back;
    ScreenObjLatch wallet_front;
    int layout_dirty;
    int current_row;
    int current_column;
    ScreenObj* award_image_left;
    ScreenObj* award_image_right;
    ScreenObjLatch award_notice_top;
    ScreenObjLatch award_notice_left;
    ScreenObjLatch award_notice_right;
    ScreenObjLatch award_notice_bottom;
    ScreenObjLatch award_frame;
    ScreenObjLatch open_button;
    ScreenObjLatch exit_button;
    StringObjLatch wallet_text[6];
    StringObjLatch hud_label_l;
    StringObjLatch hud_label_r;
    StringObjLatch hud_string_20011;
    StringObjLatch use_key_string;
    int tombstone_hud_ticks;
    struct MkPfx* pfx_koins;
    struct MkPfx* pfx_letters;
    struct MkPfx* pfx_numbers;
    int award_applied;
    AnimPdata* anim_pdata;
    MkProc* anim_proc;
    int move_blocked;
    int footstep_frame_index;
    int wallet_open_ticks;
    int wallet_open;
    int* konquest_key_table;
    int konquest_key_max;
    int available_key_coffin;
    int konquest_key_bit_count;
    MkPtr* tracked_sound_list;
    TrackedSound* fire_pot_sounds[6];
    struct PlayerProfile* player_profile;
    struct ProfileCommon* profile_common;
    struct KonquestProfileSave* profile_konquest;
} KryptPdata;

float p_krypt_mode(void);

void hide_kontent_bio_text(void);
void unhide_kontent_bio_text(void);
void kill_kontent_bio_text(void);
void get_gallery_page_number_string(char* out);
char* get_long_coffin_description(void);
const char* get_coffin_blurb(void);
void create_fullscreen_gallery_image_list(GVTexturePair out, int count);
void start_loading_kontent_image(void);
void kontent_set_current_selection(int selection);
void create_gallery_image_list(GVTexturePair out, int count);
int get_number_kontent_items(void);
float p_kontent_setup(void);
float p_kontent(void);

void setup_tombstones(void);
int load_pix_section(
    int slot, const CoffinEntry* entries, int index, int enabled, int flags);
int load_binary_data(
    MkFileInfo* file_info, CoffinEntry** entries, char* strings,
    int* loaded, int entry_count);
void display_prize_description(CoffinEntry* entries, int index, int last_index, int available,
                               unsigned int string_bank, int priority);
void move_picture_to_camera(ScreenObjLatch* picture_latch);
void remove_prize_description(void);
MkObj* load_krypt_character(char* character_name);
void set_pebble_positions_for_row(int row, int start_col, int count, Vec* origin);

void* get_krypt_anim_pdata(void);
void* get_krypt_character_obj(void);
int get_krypt_current_column(void);
int get_krypt_current_row(void);
void transition_to_krypt_character_anim_script(int animation_id, int flags, int step);
void set_krypt_character_anim_script(
    int animation_id, int flags, float step);
void set_krypt_character_previous_root_angle(float angle);
void set_krypt_character_angle(float angle);
void set_krypt_character_pos(Vec* position);

extern int krypt_data_loaded;
extern int gallery_data_loaded;
extern KontentPdata* kontent_pdata;
extern void* prize_description_block;
extern CoffinEntry* coffin_data;
extern KryptPdata* krypt_pdata;

#ifdef __cplusplus
}
#endif

#endif
