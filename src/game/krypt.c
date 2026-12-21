#include "game/krypt.h"
#include "runtime/anim_transition.h"
#include "runtime/anim_api_ext.h"
#include "game/plyr_globals.h"
#include "game/plyr.h"
#include "platform/main.h"
#include "libmkparticle/fields.h"
#include "libmkparticle/particle.h"
#include "libmkparticle/texture_anim.h"
#include "math/mk_math.h"

#include "game/bgnd.h"
#include "game/anim_tables.h"
#include "game/attract.h"
#include "game/game_info.h"
#include "game/menu.h"
#include "game/nbc.h"
#include "game/plyrprofile.h"
#include "game/pfxscript.h"
#include "platform/display_metrics.h"
#include "platform/io.h"
#include "platform/gcio.h"
#include "runtime/asset.h"
#include "runtime/anim_api.h"
#include "runtime/cam.h"
#include "runtime/cam_shake.h"
#include "runtime/cstdio.h"
#include "mw/mwScreenEngineGlue.h"
#include "runtime/cstring.h"
#include "runtime/fonts.h"
#include "runtime/light.h"
#include "runtime/mk_cmdscript.h"
#include "runtime/mk_fileinfo.h"
#include "runtime/mk_fileinfo_sections.h"
#include "runtime/mk_mem.h"
#include "runtime/mk_obj.h"
#include "runtime/mk_pdata.h"
#include "runtime/mk_particle.h"
#include "runtime/mk_proc.h"
#include "runtime/section.h"
#include "runtime/sound.h"
#include "runtime/utils.h"
#include "gameware/baresour.h"
#include "game/memcard.h"
#include "game/ending.h"

#ifdef VERSION_GQNE5D
#define KRYPT_PROC_PRIORITY 0x1F
#define KRYPT_MODE_PROC_PRIORITY 0x23
#define KRYPT_FIRE_POT_SOUND 0x3C3
#define KRYPT_COUNTING_SOUND 0x3BA
#define KRYPT_SINGLE_FOOTSTEP_SOUND 0x2B
#define KRYPT_SINGLE_FOOTSTEP_END_SOUND 0x3CC
#define KRYPT_RUNNING_FOOTSTEP_SOUND 0x2A
#define KRYPT_TOMBSTONE_TEXTURE 0x012A0000
#define KRYPT_DIALOG_PRIORITY 0x4C
#define KRYPT_DIALOG_BUTTON_PRIORITY 0x4B
#define KRYPT_DIALOG_FONT 9
#define KRYPT_DIALOG_PROMPT_SOUND 0x1AA4
#define KRYPT_DIALOG_OK_SOUND 0x1AA8
#define KRYPT_DIALOG_CLOSE_SOUND 0x1AA5
#endif

#ifdef VERSION_SLUS_208_81
#define KRYPT_PROC_PRIORITY 0x1E
#define KRYPT_MODE_PROC_PRIORITY 0x22
#define KRYPT_FIRE_POT_SOUND 0x39C
#define KRYPT_COUNTING_SOUND 0x393
#define KRYPT_SINGLE_FOOTSTEP_SOUND 0x28
#define KRYPT_SINGLE_FOOTSTEP_END_SOUND 0x3A5
#define KRYPT_RUNNING_FOOTSTEP_SOUND 0x27
#define KRYPT_TOMBSTONE_TEXTURE 0x012C0000
#define KRYPT_DIALOG_PRIORITY 0x4A
#define KRYPT_DIALOG_BUTTON_PRIORITY 0x49
#define KRYPT_DIALOG_FONT 0x10
#define KRYPT_DIALOG_PROMPT_SOUND 0x1B6B
#define KRYPT_DIALOG_OK_SOUND 0x1B6F
#define KRYPT_DIALOG_CLOSE_SOUND 0x1B6C
#endif

static void init_tombstone_koins(PfxVm* pfx);
static void init_tombstone_letters(PfxVm* pfx);
static void init_tombstone_numbers(PfxVm* pfx);
static float p_init_krypt_mode(void);
static float p_krypt_loop(void);
static float p_setup_krypt(void);
static float update_tombstone_koins(void);
static float update_tombstone_letters(void);
static float update_tombstone_numbers(void);
static void do_update(PfxVm* pfx);
static void move_wallet(int delta);

struct KryptFogFadePdata {
    MkHdr hdr;
    int alpha_step;
};

struct KryptCharacterAnimProcPdata {
    MkHdr hdr;
    MkObj* obj;
    unsigned int obj_instance;
    unsigned int script_index;
};

struct KryptCharacterMonitorPdata {
    MkHdr hdr;
    int delay_ticks;
    int elapsed_ticks;
};

extern int konquest_human_bones[];
extern MkFlippedBoneMap flipped_konquest_human_bones;
extern struct GroundCollisionEntry monk_ground_colls[];

int koin_position_offsets[6] = {0xE9, -0x8D, -0xE9, -0x2E, 0x2F, 0x8C};
int tombstone_pattern[4][4] = {
    {0, 1, 2, 3},
    {1, 3, 0, 2},
    {2, 0, 3, 1},
    {3, 2, 1, 0},
};
static int award_sound_table[3] = {0x3C4, 0x3C5, 0x3C6};
static int background_sounds[35] = {
    0x3D1, 0x3D2, 0x3D3, 0x3D4, 0x3D5, 0x3D6, 0x3D7,
    0x3D8, 0x3D9, 0x3DA, 0x3DB, 0x3DC, 0x3DD, 0x3DE,
    0x3DF, 0x3E0, 0x3E1, 0x3E2, 0x3E3, 0x3E4, 0x3E5,
    0x3E6, 0x3E7, 0x3E8, 0x3E9, 0x3EA, 0x3EB, 0x3EC,
    0x3ED, 0x3EE, 0x3EF, 0x3F0, 0x3F1, 0x3F2, 0x3F3,
};

static float p_follow_camera(void);

struct LightDefPoint camera_point_light = {
    {2, p_follow_camera, 3, {1.0f, 1.0f, 1.0f, 1.0f}}, 8.0f, {0.0f, 3.0f, 0.0f},
};
int footstep_frames[2][2] = {{20, 60}, {15, 37}};
unsigned int filter_masks[6] = {0x6000, 0x10004, 0, 0x48, 0x220, 0x10};

static const float s_tomb_col_spacing = 3.0f;
static const float s_tomb_col_origin = -28.5f;
static const float s_tomb_row_spacing = 5.0f;
static const float s_tomb_row_origin = 50.0f;
static const float s_tomb_z_near = 0.2f;
static const float s_tomb_z_far = 0.055f;
static const float s_tomb_digit_x_outer = 3.0f * 0.075f;
static const float s_tomb_digit_x_mid = 0.15f;
static const float s_tomb_digit_x_inner = 0.075f;
static const float s_tomb_koin_y = 2.5f;
static const float s_tomb_koin_z_near = 0.22f;
static const float s_tomb_koin_z_far = 0.085f;
static const float s_tomb_koin_open_uv_bias = 1.0f;

int krypt_data_loaded = 0;
KryptPdata* krypt_pdata;
CoffinEntry* coffin_data;
void* prize_description_block;
KontentPdata* kontent_pdata;
int gallery_data_loaded;

static void set_letter_positions_and_values(PfxVm* pfx);
static void set_number_positions_and_values(PfxVm* pfx);
static void set_koin_positions_and_colors(PfxVm* pfx);
static void setup_effect_lights(PfxVm* pfx);
static void position_fire_pots(void);
static float p_single_move_footstep_proc(void);
static float p_running_footstep_proc(void);
static void play_single_move_footsteps(void);
static void start_running_footstep_process(void);
static void stop_running_footstep_process(void);
static float p_counting_sound(void);
static void start_counting_noise(void);
static void stop_counting_noise(void);
static float p_krypt_animate(void);
static float p_fade_fog(void);
static int do_dialog(int dialog_type);
static int deduct_koins(int amount, unsigned int koin_type);
static void start_opening_coffin_effects(Vec* origin);
static void update_use_key_string(void);
static float p_fog_follow_camera(void);
static void start_closing_coffin_effects(Vec* origin);
static void move_coffin_to_position(Vec* position);
static float p_run_character_animation(void);
static float p_monitor_krypt_characters(void);
static float p_play_random_noise(void);
static float p_move_camera_and_open_coffin(void);
static float handle_controller_input(void);
static void init_konquest_keys(void);
static void adjust_level_of_detail(void);
void force_wallet_to_open_position(void);
void heads_up_display_visible(int visible);
void init_heads_up_display(void);

static int get_front_row(void) {
    int row;

    row = krypt_pdata->current_row - 1;
    if (row > 0x10) row = 0x10;
    if (row < 0) row = 0;
    return row;
}

static int get_leftmost_column(int visible_columns) {
    int col;

    col = krypt_pdata->current_column - visible_columns / 2;
    if (col < 0) col = 0;
    else if (col > 20 - visible_columns) col = 20 - visible_columns;
    return col;
}

static void get_row_and_column_position(int row, int column, Vec* position) {
    position->x = s_tomb_col_spacing * (float)column + s_tomb_col_origin;
    position->y = 0.0f;
    position->z = s_tomb_row_origin - s_tomb_row_spacing * (float)row;
}

static void hide_all_pebbles(void) {
    krypt_pdata->coffin_pebble_type0->count = 0;
    krypt_pdata->coffin_pebble_type1->count = 0;
    krypt_pdata->coffin_pebble_type2->count = 0;
    krypt_pdata->coffin_pebble_type3->count = 0;
    krypt_pdata->lid_closed_pebbles->count = 0;
    krypt_pdata->lid_open_pebbles->count = 0;
}

static inline MkHdr* krypt_object_header(MkObj* object) {
    if (object != 0) {
        return as_mkhdr(&object->hdr);
    }
    return 0;
}

static const char* get_coffin_prize_description(
    CoffinEntry* entries, int index, int available, int last_index) {
    if (!available) {
        return 0;
    }
    if (index < 0 || index > last_index) {
        return 0;
    }
    return entries[index].blurb;
}

static char* get_long_prize_description(
    CoffinEntry* entries, int index, int available, int last_index) {
    if (!available) {
        return 0;
    }
    if (index < 0 || index > last_index) {
        return 0;
    }
    return entries[index].long_description;
}

static int get_prize_category(CoffinEntry* entries, int index, int available, int last_index) {
    if (!available) {
        return -1;
    }
    if (index < 0 || index > last_index) {
        return -1;
    }
    return entries[index].kontent_type;
}

static int get_movie_number(CoffinEntry* entries, int index, int available, int last_index) {
    if (!available) {
        return -1;
    }
    if (index < 0 || index > last_index) {
        return -1;
    }
    if (entries[index].movie_kind == 0x14U) {
        return entries[index].unlock_or_movie;
    }
    return -1;
}

static int kontent_gallery_movie_tapout(void);

static int matches_category_filter(int index) {
    CoffinEntry* entry;
    unsigned int bit;

    entry = &coffin_data[index];
    if (entry == 0) {
        return 0;
    }
    bit = 1U << (unsigned char)entry->kontent_type;
    if ((bit & filter_masks[kontent_pdata->category]) != 0) {
        return 1;
    }
    return 0;
}

static int is_key_tombstone(int row, int column) {
    if (coffin_data[row * 20 + column].prize_kind == 6U) {
        return 1;
    }
    return 0;
}

static int is_gold_tombstone(int row, int column) {
    if (coffin_data[row * 20 + column].coffin_type == 4U) {
        return 1;
    }
    return 0;
}

static inline ScreenObj* krypt_pdata_live_open_button_obj(KryptPdata* owner) {
    ScreenObj* object = owner->open_button.object;
    if (object != 0) {
        if (object->instance == owner->open_button.instance) {
            return object;
        }
        object = 0;
    } else {
        object = 0;
    }
    return object;
}

static inline ScreenObj* krypt_pdata_live_exit_button_obj(KryptPdata* owner) {
    ScreenObj* object = owner->exit_button.object;
    if (object != 0) {
        if (object->instance == owner->exit_button.instance) {
            return object;
        }
        object = 0;
    } else {
        object = 0;
    }
    return object;
}

static void set_koin_values(void) {
    StringObj* string_obj;
    char value[8];
    int i;

    for (i = 0; i < 6; i++) {
        format_value_to_display(value, krypt_pdata->profile_common->koins[i]);
        string_obj = MK_LIVE(krypt_pdata->wallet_text[i].object, krypt_pdata->wallet_text[i].instance);
        if (string_obj != 0) {
            update_string_obj(string_obj, 0, value);
        } else {
            string_obj = string_center_xy(
                0x8310, 0, value, screen_width / 2 + koin_position_offsets[i], 0x22, KRYPT_DIALOG_BUTTON_PRIORITY);
            krypt_pdata->wallet_text[i].object = string_obj;
            krypt_pdata->wallet_text[i].instance = string_obj->instance;
        }
    }
}

static inline CoffinEntry* selected_coffin_entry(void) {
    return &coffin_data[
        krypt_pdata->current_column + krypt_pdata->current_row * 20];
}

static void award_koins(void) {
    CoffinEntry* entry;
    int koin_type;
    int amount;
    unsigned int* koins;
    int old_total;
    unsigned int* lifetime_koins;

    if (krypt_pdata->award_applied != 0) {
        return;
    }
    entry = &coffin_data[krypt_pdata->current_row * 20 + krypt_pdata->current_column];
    if (entry->movie_kind >= 100U) {
        koin_type = entry->movie_kind - 100;
        amount = entry->unlock_or_movie;
        koins = krypt_pdata->profile_common->koins;
        lifetime_koins = krypt_pdata->profile_common->lifetime_koins;
        old_total = koins[koin_type];
        koins[koin_type] += amount;
        lifetime_koins[koin_type] += amount;
        if (!save_profile(menu_player, 2)) {
            koins[koin_type] -= amount;
            lifetime_koins[koin_type] -= amount;
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
            return;
        }
        start_counting_noise();
        display_numerical_change(
            MK_LIVE(krypt_pdata->wallet_text[koin_type].object, krypt_pdata->wallet_text[koin_type].instance),
            0, old_total, amount, 1, 0x14);
        stop_counting_noise();
        _mkproc_sleep_ticks = 30.0f;
        aproc->vtbl->sleep();
    }
}

static void move_right(CameraPdata* camera) {
    if (camera != 0) {
        if (camera->target_pos.x < 28.5f) {
            camera->target_pos.x += 3.0f;
            krypt_pdata->current_column++;
            krypt_pdata->layout_dirty = 1;
            krypt_pdata->move_blocked = 0;
        } else {
            krypt_pdata->move_blocked = 1;
        }
    }
}

static void move_left(CameraPdata* camera) {
    if (camera != 0) {
        if (camera->target_pos.x > -28.5f) {
            camera->target_pos.x -= 3.0f;
            krypt_pdata->current_column--;
            krypt_pdata->layout_dirty = 1;
            krypt_pdata->move_blocked = 0;
        } else {
            krypt_pdata->move_blocked = 1;
        }
    }
}

static void move_forward(CameraPdata* camera) {
    if (camera != 0) {
        if (camera->target_pos.z > -40.0f) {
            camera->target_pos.z -= 5.0f;
            krypt_pdata->current_row++;
            krypt_pdata->layout_dirty = 1;
            krypt_pdata->move_blocked = 0;
        } else {
            krypt_pdata->move_blocked = 1;
        }
    }
}

static void move_backward(CameraPdata* camera) {
    if (camera != 0) {
        if (camera->target_pos.z < 55.0f) {
            camera->target_pos.z += 5.0f;
            krypt_pdata->current_row--;
            krypt_pdata->layout_dirty = 1;
            krypt_pdata->move_blocked = 0;
        } else {
            krypt_pdata->move_blocked = 1;
        }
    }
}

float p_krypt_mode(void) {
    MkProc* proc;

    set_section_memory_scheme(7);
    proc = _create_mkproc_generic_bigstack(
        0x2001, KRYPT_MODE_PROC_PRIORITY, p_init_krypt_mode, sizeof(KryptPdata),
        &krypt_pdata);
    if (proc != 0) {
        set_process_as_scriptable(proc);
        return -1.0f;
    }
    gamelogic_jump(0, p_atm_loop);
    return -1.0f;
}

static float p_init_krypt_mode(void) {
    RwResourcesSetArenaSize(0x100000);
    zero_pdata_payload(sizeof(KryptPdata), &krypt_pdata->hdr);
    if (menu_player == 0) {
        krypt_pdata->player_port = g_game_info.plyr0.pad_index;
        set_player_state(&g_game_info.plyr0, 2);
        krypt_pdata->player_profile = &p1_profile;
        krypt_pdata->profile_common = p1_profile_common;
        krypt_pdata->profile_konquest = p1_profile_konquest;
    } else {
        krypt_pdata->player_port = g_game_info.plyr1.pad_index;
        set_player_state(&g_game_info.plyr1, 2);
        move_profile_p1_to_p2();
        krypt_pdata->player_profile = &p2_profile;
        krypt_pdata->profile_common = p2_profile_common;
        krypt_pdata->profile_konquest = p2_profile_konquest;
    }
    krypt_data_loaded = 0;
    krypt_pdata->tombstone_hud_ticks = 3;
    set_mode_of_play(0xB);
    push_game_state(0xB);
    aproc->vtbl->jump_sleep(p_setup_krypt, 0.0f);
    return 0.0f;
}

static void start_spooky_sounds(void) {
    MkHdr* random_noise_pdata;

    _create_mkproc_generic_tinystack(
        0x823E, KRYPT_PROC_PRIORITY, p_play_random_noise, sizeof(MkHdr), &random_noise_pdata);
}

static void start_pfx_tombstone_labeller(void) {
    pfx_create_raw_userdata(0, 0, 0x24, 0x202, 2, (PfxInitCb)init_tombstone_koins, 0x823B,
                            update_tombstone_koins, (void**)&krypt_pdata->pfx_koins);
    krypt_pdata->pfx_koins->flag_bits.visible = 1;
    pfx_create_raw_userdata(0, 0, 0x48, 0x202, 2, (PfxInitCb)init_tombstone_letters, 0x823C,
                            update_tombstone_letters, (void**)&krypt_pdata->pfx_letters);
    krypt_pdata->pfx_letters->flag_bits.visible = 1;
    pfx_create_raw_userdata(0, 0, 0x90, 0x202, 2, (PfxInitCb)init_tombstone_numbers, 0x823D,
                            update_tombstone_numbers, (void**)&krypt_pdata->pfx_numbers);
    krypt_pdata->pfx_numbers->flag_bits.visible = 1;
}

static void create_krypt_point_light(void) {
    MkObj* light;

    light = load_light(&camera_point_light.def, &point_light_list, 0);
    if (light != 0) {
        light->flags.airborne = 1;
    }
}

static void start_krypt_character_monitor(void) {
    struct KryptCharacterMonitorPdata* monitor_pdata;

    monitor_pdata = 0;
    if (_create_mkproc_generic_bigstack(
            0x8241, KRYPT_PROC_PRIORITY, p_monitor_krypt_characters,
            sizeof(struct KryptCharacterMonitorPdata), &monitor_pdata) != 0 &&
        monitor_pdata != 0) {
        monitor_pdata->elapsed_ticks = 0;
        monitor_pdata->delay_ticks = 0;
    }
}

static float p_setup_krypt(void) {
    Vec cam_pos = {-1.126f, 6.534f, 58.529f};
    Vec cam_ang = {0.215f, 0.38f, 0.0f};

    start_sound_tracking_process(&krypt_pdata->tracked_sound_list);
    load_background(0x18);
    load_art_section_language(0x140066, &sec_krypt_screen_art);
    add_art_section(0x140066, &sec_krypt_award_art);
    load_font(9);
    load_font(0);
    load_font(7);

    load_binary_data(
        &sec_kryptdata, &coffin_data, prize_description_block, &krypt_data_loaded, KONTENT_ITEM_COUNT);

    setup_sound_banks(4);
    wait_for_sound_banks_to_load();
    start_tunes();
    start_spooky_sounds();

    load_string_bank(0x20000, "krypt_strings_eng.mko");
    setup_tombstones();
    active_cmdscript->mko = g_game_info.cmdscript;
    load_ssf(krypt_art_file_table);
    xfer_camera(p_krypt_camera_proc, 1);
    _mkproc_sleep_ticks = 2.0f;
    aproc->vtbl->sleep();
    set_camera_position(&cam_pos);
    set_camera_angle(&cam_ang);

    adjust_level_of_detail();

    start_pfx_tombstone_labeller();

    krypt_pdata->footstep_frame_index = 0;
    create_krypt_point_light();

    bgnd_anim_camera_setup();
    cam_set_intro_cam_pause_ticks(60.0f);
    camera_init_animation(bgnd_animations[BGND_ANI_INTRO_CAMERA], 0);
    camera_run_animation(0);
    turn_camera_on();
    fade_from_black(0x14, 0);
    camera_wait_for_animation_completion();
    bgnd_anim_camera_ended();

    turn_controllers_on();
    init_konquest_keys();
    init_heads_up_display();
    start_krypt_character_monitor();

    aproc->vtbl->jump_sleep(p_krypt_loop, 0.0f);
    return 0.0f;
}

static float p_krypt_loop(void) {
    handle_controller_input();
    if (krypt_pdata->layout_dirty != 0) {
        krypt_pdata->tombstone_hud_ticks = 3;
        adjust_level_of_detail();
        krypt_pdata->layout_dirty = 0;
    }
    return 1.0f;
}

static int coffin_n_already_opened(int coffin) {
    if (get_coffin_bit(krypt_pdata->profile_common->coffin_bits, coffin)) {
        return 1;
    }
    return 0;
}

static void get_coffin_letters(int coffin, char* letters) {
    sprintf(letters, "%c%c", coffin / 20 + 'A', coffin % 20 + 'A');
}

static int coffin_already_opened(int row, int column) {
    int coffin;

    coffin = row * 20 + column;
    return coffin_n_already_opened(coffin);
}

static int get_konquest_key_bit(int cost) {
    if (cost > krypt_pdata->konquest_key_max) {
        return -1;
    }
    return krypt_pdata->konquest_key_table[cost] - krypt_pdata->konquest_key_table[0] - 1;
}

static int scan_for_next_available_key_coffin(void) {
    CoffinEntry* entry;
    int key_bit;
    int index;
    int opened;

    for (index = 1; index < 400; index++) {
        entry = &coffin_data[index];
        if (entry->prize_kind == 6) {
            key_bit = get_konquest_key_bit(entry->cost);
            if (get_u8_bit(krypt_pdata->profile_konquest->inventory_bits,
                           krypt_pdata->konquest_key_bit_count, key_bit) != 0) {
                opened = coffin_n_already_opened(index);
                if (opened == 0) {
                    return index;
                }
            }
        }
    }
    return 0;
}

#pragma auto_inline off
static void update_use_key_string(void) {
    StringObj* use_key_text;
    KryptPdata* pdata;
    const char* use_key_label;
    char key_name[4];
    char text[32];

    pdata = krypt_pdata;
    use_key_text = MK_LIVE(pdata->use_key_string.object, pdata->use_key_string.instance);

    krypt_pdata->available_key_coffin = scan_for_next_available_key_coffin();
    if (krypt_pdata->available_key_coffin != 0) {
        use_key_label = get_string_by_id(0x20012);
        get_coffin_letters(krypt_pdata->available_key_coffin, key_name);
        sprintf(text, "%s %s", use_key_label, key_name);
        update_string_obj(use_key_text, 0, text);
    }
}

static void init_konquest_keys(void) {
    krypt_pdata->konquest_key_table = get_data_table_by_name("konquest_keys");
    if (krypt_pdata->konquest_key_table != 0) {
        krypt_pdata->konquest_key_max = get_row_count_for_table_by_pointer(
            g_game_info.cmdscript, krypt_pdata->konquest_key_table);
        krypt_pdata->konquest_key_bit_count =
            krypt_pdata->konquest_key_table[krypt_pdata->konquest_key_max - 1] -
            krypt_pdata->konquest_key_table[0] - 1;
        krypt_pdata->konquest_key_max -= 2;

        krypt_pdata->available_key_coffin = scan_for_next_available_key_coffin();
    }
}
#pragma auto_inline reset

static void unload_binary_data(CoffinEntry** entries, int* loaded, char* strings) {
    loaded = 0;
    if (strings != 0) {
        free_mem(strings);
        strings = 0;
    }
    if (*entries != 0) {
        free_mem(*entries);
        *entries = 0;
    }
}

int load_binary_data(
    MkFileInfo* file_info, CoffinEntry** entries, char* strings,
    int* loaded, int entry_count) {
    int strings_size;
    int file_length;
    const MkFileEntry* file;
    int i;

    if (*loaded != 0) {
        return 1;
    } else {
        file = mk_file_open_language(file_info, "rb", (void*)1);
        if (file == 0) {
            return 0;
        }

        file_length = mk_file_length(file);
        strings_size = file_length - entry_count * sizeof(CoffinEntry);
        strings = get_mem(strings_size);
        if (strings == 0) {
            return 0;
        }

        *entries = get_mem(entry_count * sizeof(CoffinEntry));
        if (*entries == 0) {
            return 0;
        }

        mk_file_read(*entries, sizeof(CoffinEntry), entry_count, file);
        mk_file_read(strings, 1, strings_size, file);
        mk_file_close(file);

        for (i = 0; i < entry_count; i++) {
            (*entries)[i].blurb = strings + (unsigned int)(*entries)[i].blurb;
            (*entries)[i].long_description =
                strings + (unsigned int)(*entries)[i].long_description;
        }

        *loaded = 1;
    }
    return 1;
}
int load_pix_section(
    int slot, const CoffinEntry* entries, int index, int enabled, int flags) {
    MkFileInfo* section;
    int gallery_art;

    if (enabled == 0) {
        return 0;
    }

    gallery_art = entries[index].gallery_art;
    section = get_mk_file_info_from_current_ssf(gallery_art);
    if (is_section_loading_or_loaded(slot, section) == 0) {
        unload_section_slot(slot);
    }
    load_art_section(slot, section);
    return ((gallery_art + 0x3EA) << 16) | flags;
}

static void load_pix_section_async(
    int slot, const CoffinEntry* entries, int index, int enabled) {
    MkFileInfo* section;

    if (enabled != 0) {
        section = get_mk_file_info_from_current_ssf(entries[index].gallery_art);
        unload_section_slot(slot);
        load_art_section_async(slot, section);
    }
}

static float p_follow_camera(void) {
    MkObj* camera;
    MkxRpLight* pdata;
    MkObj* obj;

    camera = MK_HDR_LIVE(camera_item.obj, camera_item.instance);

    pdata = (MkxRpLight*)pdata_of_proc(aproc);
    if (pdata == 0) {
        return -1.0f;
    }

    obj = MK_HDR_LIVE(pdata->obj, pdata->obj_instance);

    if (obj == 0) {
        return -1.0f;
    }

    if (pdata != 0 && obj != 0 && camera != 0) {
        obj->pos.value.x = camera->pos.value.x;
        obj->pos.value.y = camera->pos.value.y;
        obj->pos.value.z = camera->pos.value.z;

        if (krypt_pdata->pfx_koins != 0) {
            krypt_pdata->pfx_koins->vm.light_position.x = camera->pos.value.x;
            krypt_pdata->pfx_koins->vm.light_position.y = 2.0f;
            krypt_pdata->pfx_koins->vm.light_position.z = camera->pos.value.z - 3.0f;
        }
        if (krypt_pdata->pfx_numbers != 0) {
            krypt_pdata->pfx_numbers->vm.light_position.x = camera->pos.value.x;
            krypt_pdata->pfx_numbers->vm.light_position.y = 2.0f;
            krypt_pdata->pfx_numbers->vm.light_position.z = camera->pos.value.z - 3.0f;
        }
        if (krypt_pdata->pfx_letters != 0) {
            krypt_pdata->pfx_letters->vm.light_position.x = camera->pos.value.x;
            krypt_pdata->pfx_letters->vm.light_position.y = 2.0f;
            krypt_pdata->pfx_letters->vm.light_position.z = camera->pos.value.z - 3.0f;
        }
    }
    return 1.0f;
}

static float p_fog_follow_camera(void) {
    MkObj* camera;
    MkObjLatch* pdata;
    MkSobj* fog;

    pdata = (MkObjLatch*)pdata_of_proc(aproc);
    camera = MK_HDR_LIVE(camera_item.obj, camera_item.instance);

    if (pdata != 0 && camera != 0) {
        fog = MK_HDR_LIVE((MkSobj*)pdata->obj, pdata->obj_instance);
        if (fog != 0) {
            fog->pos.z = camera->pos.value.z;
        }
    }
    return 1.0f;
}

static void position_fire_pots(void) {
    PebbleData* pots;
    int i;

    pots = krypt_pdata->fire_pot_pebbles;
    pots->pebbles[0].matrix.pos.x = -9.069f;
    pots->pebbles[0].matrix.pos.y = 0.0f;
    pots->pebbles[0].matrix.pos.z = -51.581f;
    pots->pebbles[1].matrix.pos.x = 9.3f;
    pots->pebbles[1].matrix.pos.y = 0.0f;
    pots->pebbles[1].matrix.pos.z = -51.581f;
    pots->pebbles[2].matrix.pos.x = -32.944f;
    pots->pebbles[2].matrix.pos.y = 0.0f;
    pots->pebbles[2].matrix.pos.z = 7.598f;
    pots->pebbles[3].matrix.pos.x = -33.134f;
    pots->pebbles[3].matrix.pos.y = 0.0f;
    pots->pebbles[3].matrix.pos.z = 21.839f;
    pots->pebbles[4].matrix.pos.x = 32.963f;
    pots->pebbles[4].matrix.pos.y = 0.0f;
    pots->pebbles[4].matrix.pos.z = 7.355f;
    pots->pebbles[5].matrix.pos.x = 33.2f;
    pots->pebbles[5].matrix.pos.y = 0.0f;
    pots->pebbles[5].matrix.pos.z = 22.056f;

    for (i = 0; i < 6; i++) {
        krypt_pdata->fire_pot_sounds[i] = get_sound_tracker_data();
        krypt_pdata->fire_pot_sounds[i]->pos.x = pots->pebbles[i].matrix.pos.x;
        krypt_pdata->fire_pot_sounds[i]->pos.y = pots->pebbles[i].matrix.pos.y;
        krypt_pdata->fire_pot_sounds[i]->pos.z = pots->pebbles[i].matrix.pos.z;
        krypt_pdata->fire_pot_sounds[i]->pos.y = 1.0f;
        krypt_pdata->fire_pot_sounds[i]->sound_id = KRYPT_FIRE_POT_SOUND;
        krypt_pdata->fire_pot_sounds[i]->min_dist = 5.0f;
        krypt_pdata->fire_pot_sounds[i]->max_dist = 20.0f;
        krypt_pdata->fire_pot_sounds[i]->positional_pan = 1;
        make_new_tracked_sound(
            &krypt_pdata->tracked_sound_list, krypt_pdata->fire_pot_sounds[i]);
    }
}

static void start_follow_camera_process(MkSobj* sobj) {
    MkObjLatch* fog_pdata;

    fog_pdata = 0;
    if (_create_mkproc_generic_tinystack(
            0x823a, 0x1f, p_fog_follow_camera, sizeof(*fog_pdata),
            &fog_pdata) != 0 && fog_pdata != 0) {
        fog_pdata->obj = &sobj->hdr;
        fog_pdata->obj_instance = sobj->hdr.instance;
    }
}

void setup_tombstones(void) {
    MkSobj* sobj;
    MkSobj* sobj_b;
    PebbleData* pebble;
    RwV3d* position;
    int i;
    int col;
    int row;

    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x15);
    if (sobj != 0) {
        sobj->flags.bit09_4 = 1;
        pebble = create_pebble_userdata(sobj, 5, 0);
        krypt_pdata->pebble_wall_a = pebble;
        for (i = 0; i < 5; i++) {
            krypt_pdata->pebble_wall_a->pebbles[i].matrix.pos.z =
                -(5.0f * (4.0f * (float)i) - 50.0f);
        }
    }

    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x16);
    if (sobj != 0) {
        sobj->flags.bit09_4 = 1;
        pebble = create_pebble_userdata(sobj, 5, 0);
        krypt_pdata->pebble_wall_b = pebble;
        for (i = 0; i < 5; i++) {
            krypt_pdata->pebble_wall_b->pebbles[i].matrix.pos.z =
                -(5.0f * (4.0f * (float)i) - 45.0f);
        }
    }

    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x17);
    if (sobj != 0) {
        sobj->flags.bit09_4 = 1;
        pebble = create_pebble_userdata(sobj, 5, 0);
        krypt_pdata->pebble_wall_c = pebble;
        for (i = 0; i < 5; i++) {
            krypt_pdata->pebble_wall_c->pebbles[i].matrix.pos.z =
                -(5.0f * (4.0f * (float)i) - 40.0f);
        }
    }

    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x18);
    if (sobj != 0) {
        sobj->flags.bit09_4 = 1;
        pebble = create_pebble_userdata(sobj, 5, 0);
        krypt_pdata->pebble_wall_d = pebble;
        for (i = 0; i < 5; i++) {
            krypt_pdata->pebble_wall_d->pebbles[i].matrix.pos.z =
                -(5.0f * (4.0f * (float)i) - 35.0f);
        }
    }

    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 9);
    if (sobj != 0) {
        sobj_b = obj_find_sobj_by_id(g_game_info.bgnd_obj, 10);
        if (sobj_b != 0) {
            sobj_b->flags.bit09_4 = 1;
            sobj->flags.bit09_4 = 1;
            krypt_pdata->pebble_grid_a = create_pebble_userdata(sobj, 0xc, 0);
            krypt_pdata->pebble_grid_b = create_pebble_userdata(sobj_b, 0xc, 0);
            for (i = 0; i < 0xc; i++) {
                col = i % 3;
                row = i / 3;
                position = &krypt_pdata->pebble_grid_a->pebbles[i].matrix.pos;
                position->x =
                    3.0f * (float)((col + 1) * 5 - 1) + -28.5f;
                position->y = 0.0f;
                position->z =
                    -(5.0f * (float)((row + 1) * 4 - 1) - 50.0f);
                krypt_pdata->pebble_grid_b->pebbles[i].matrix.pos.x =
                    krypt_pdata->pebble_grid_a->pebbles[i].matrix.pos.x;
                krypt_pdata->pebble_grid_b->pebbles[i].matrix.pos.y =
                    krypt_pdata->pebble_grid_a->pebbles[i].matrix.pos.y;
                krypt_pdata->pebble_grid_b->pebbles[i].matrix.pos.z =
                    krypt_pdata->pebble_grid_a->pebbles[i].matrix.pos.z;
            }
        }
    }

    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 1);
    if (sobj != 0) {
        sobj->flags.bit09_4 = 1;
        krypt_pdata->coffin_pebble_type0 = create_pebble_userdata(sobj, 10, 0);
    }
    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 3);
    if (sobj != 0) {
        sobj->flags.bit09_4 = 1;
        krypt_pdata->coffin_pebble_type1 = create_pebble_userdata(sobj, 10, 0);
    }
    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 5);
    if (sobj != 0) {
        sobj->flags.bit09_4 = 1;
        krypt_pdata->coffin_pebble_type2 = create_pebble_userdata(sobj, 10, 0);
    }
    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 7);
    if (sobj != 0) {
        sobj->flags.bit09_4 = 1;
        krypt_pdata->coffin_pebble_type3 = create_pebble_userdata(sobj, 10, 0);
    }

    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x3c);
    if (sobj != 0) {
        sobj->flags.pos_enabled = 1;
        sobj->flags.pos_vel_enabled = 1;
    }
    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x3d);
    if (sobj != 0) {
        sobj->flags.angular_velocity_enabled = 1;
    }

    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x5a);
    if (sobj != 0) {
        sobj->flags.bit09_4 = 1;
        krypt_pdata->lid_closed_pebbles = create_pebble_userdata(sobj, 0x24, 0);
    }
    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x5b);
    if (sobj != 0) {
        sobj->flags.bit09_4 = 1;
        krypt_pdata->lid_open_pebbles = create_pebble_userdata(sobj, 0x24, 0);
    }

    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x32);
    if (sobj != 0) {
        sobj->flags.bit09_4 = 1;
        krypt_pdata->fire_pot_pebbles = create_pebble_userdata(sobj, 6, 0);
        position_fire_pots();
    }

    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x46);
    if (sobj != 0) {
        sobj_set_priority(sobj, 0x14);
        sobj->flags.pos_enabled = 1;
        start_follow_camera_process(sobj);
    }

    for (i = 0; i < 5; i++) {
        sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, i + 0x1e);
        if (sobj != 0) {
            sobj->flags.pos_enabled = 1;
            sobj->flags.ang_enabled = 1;
            hide_sobj(sobj);
        }
    }
}

static int get_tombstone_type(int row, int col) {
    int pattern_row = row % 4;
    int pattern_col = col % 4;

    return tombstone_pattern[pattern_row][pattern_col];
}

void set_pebble_positions_for_row(int start_row, int start_col, int count, Vec* origin) {
    int row = start_row;
    int pebble_count = 0;
    int i;
    PebbleData* pebble = 0;
    int col = start_col;
    int type;
    Vec lid_offset = {0.0f, 0.0f, 1.75f};
    RwV3d* position = 0;

    for (i = 0; i < count; i++) {
        type = get_tombstone_type(row, col);
        switch (type) {
        case 0:
            pebble = krypt_pdata->coffin_pebble_type0;
            break;
        case 1:
            pebble = krypt_pdata->coffin_pebble_type1;
            break;
        case 2:
            pebble = krypt_pdata->coffin_pebble_type2;
            break;
        case 3:
            pebble = krypt_pdata->coffin_pebble_type3;
            break;
        }
        if (pebble != 0) {
            pebble_count = pebble->count;
            position = &pebble->pebbles[pebble_count].matrix.pos;
            if (position == 0) {
                return;
            }
            position->x = i * 3.0f + origin->x;
            position->y = 0.0f;
            position->z = origin->z;
            pebble->count++;
        }
        if (coffin_already_opened(row, col)) {
            pebble = krypt_pdata->lid_open_pebbles;
        } else {
            pebble = krypt_pdata->lid_closed_pebbles;
        }
        if (pebble != 0) {
            pebble_count = pebble->count;
            pebble->pebbles[pebble_count].matrix.pos.x = position->x + lid_offset.x;
            pebble->pebbles[pebble_count].matrix.pos.y = position->y + lid_offset.y;
            pebble->pebbles[pebble_count].matrix.pos.z = position->z + lid_offset.z;
            pebble->pebbles[pebble_count].matrix.pos.y = 0.0f;
            pebble->count++;
        }
        col++;
    }
}

static void adjust_level_of_detail(void) {
    Vec origin = {0.0f, 0.0f, 0.0f};
    int col;
    int row;
    int first_row;

    hide_all_pebbles();
    first_row = get_front_row();
    col = get_leftmost_column(9);
    for (row = first_row; row < first_row + 4; row++) {
        get_row_and_column_position(row, col, &origin);
        set_pebble_positions_for_row(row, col, 9, &origin);
    }
}

static float p_counting_sound(void) {
    static int counter = 0;

    if (counter <= 0) {
        counter = 5;
        snd_req(KRYPT_COUNTING_SOUND);
    } else {
        counter--;
    }

    return 1.0f;
}

static void start_counting_noise(void) {
    _create_mkproc_generic_tinystack(0x8246, KRYPT_PROC_PRIORITY, p_counting_sound, sizeof(MkHdr), &empty_pdata);
}

static void stop_counting_noise(void) {
    destroy_mkprocs_pid(0x8246);
}

static int deduct_koins(int amount, unsigned int koin_type) {
    unsigned int* totals;
    ProfileCommon* profile;
    StringObj* wallet_text;
    int old_total;

    if (koin_type == 6) {
        if (amount > krypt_pdata->konquest_key_max) {
            amount = -1;
        } else {
            amount = krypt_pdata->konquest_key_table[amount] -
                      krypt_pdata->konquest_key_table[0] - 1;
        }
        if (amount < 0) {
            return 0;
        }
        set_u8_bit(krypt_pdata->profile_konquest->inventory_bits,
                   krypt_pdata->konquest_key_bit_count, amount, 0);
        if (save_profile(menu_player, 2) == 0) {
            set_u8_bit(krypt_pdata->profile_konquest->inventory_bits,
                       krypt_pdata->konquest_key_bit_count, amount, 1);
            return 0;
        }
        update_use_key_string();
        snd_req(0x3C2);
        _mkproc_sleep_ticks = 60.0f;
        aproc->vtbl->sleep();
        return 1;
    }

    totals = krypt_pdata->profile_common->koins;
    profile = krypt_pdata->profile_common;
    old_total = totals[koin_type];
    totals[koin_type] = old_total - amount;
    profile->spent_koins[koin_type] += amount;
    if (save_profile(menu_player, 2) == 0) {
        totals[koin_type] += amount;
        profile->spent_koins[koin_type] -= amount;
        return 0;
    }

    start_counting_noise();
    wallet_text = MK_LIVE(krypt_pdata->wallet_text[koin_type].object, krypt_pdata->wallet_text[koin_type].instance);
    display_numerical_change(wallet_text, 0, old_total, -amount, 1, 0x14);
    stop_counting_noise();
    _mkproc_sleep_ticks = 30.0f;
    aproc->vtbl->sleep();
    return 1;
}
static float p_single_move_footstep_proc(void) {
    random_snd_req(KRYPT_SINGLE_FOOTSTEP_SOUND);
    _mkproc_sleep_ticks = 19.0f;
    aproc->vtbl->sleep();
    random_snd_req(KRYPT_SINGLE_FOOTSTEP_SOUND);
    _mkproc_sleep_ticks = 17.0f;
    aproc->vtbl->sleep();
    snd_req(KRYPT_SINGLE_FOOTSTEP_END_SOUND);
    return -1.0f;
}

static void play_single_move_footsteps(void) {
    MkHdr* pdata = 0;

    _create_mkproc_generic_tinystack(0x8242, KRYPT_PROC_PRIORITY, p_single_move_footstep_proc, sizeof(MkHdr), &pdata);
}

static float p_running_footstep_proc(void) {
    for (;;) {
        if (krypt_pdata->move_blocked != 0) {
            break;
        }
        random_snd_req(KRYPT_RUNNING_FOOTSTEP_SOUND);
        _mkproc_sleep_ticks = 14.0f;
        aproc->vtbl->sleep();
    }

    if (find_mkproc_pid(0x8242) == 0) {
        play_single_move_footsteps();
    }
    return -1.0f;
}

static void start_running_footstep_process(void) {
    MkHdr* pdata = 0;

    if (find_mkproc_pid(0x8243) != 0 || krypt_pdata->move_blocked != 0) {
        return;
    }
    _create_mkproc_generic_tinystack(0x8243, KRYPT_PROC_PRIORITY, p_running_footstep_proc, sizeof(MkHdr), &pdata);
}

static void stop_running_footstep_process(void) {
    destroy_mkprocs_pid(0x8243);
    if (find_mkproc_pid(0x8242) == 0 && krypt_pdata->move_blocked == 0) {
        play_single_move_footsteps();
    }
}
static int do_dialog(int dialog_type) {
    int result = 0;
    ScreenObj* dialog_left;
    ScreenObj* dialog_right;
    ScreenObj* dialog_bottom = 0;
    StringObj* dialog_text;
    ScreenObj* yes_button = 0;
    ScreenObj* no_button = 0;
    ScreenObj* ok_button = 0;
    ScreenObj* hud_icon_a;
    ScreenObj* hud_icon_b;
    const char* message;

    hud_icon_a = MK_LIVE(krypt_pdata->open_button.object, krypt_pdata->open_button.instance);
    hud_icon_b = MK_LIVE(krypt_pdata->exit_button.object, krypt_pdata->exit_button.instance);
    message = 0;
    dialog_left = load_named_2d_pfxobj(0x140066, 0x830F, "DIALOG_LEFT", 0, KRYPT_DIALOG_PRIORITY);
    dialog_left->x = screen_width / 2 - 0xC0;
    dialog_left->y = screen_height / 2 + 0x32;
    dialog_right = load_named_2d_pfxobj(0x140066, 0x830F, "DIALOG_RIGHT", 0, KRYPT_DIALOG_PRIORITY);
    dialog_right->x = dialog_left->x + 0x100;
    dialog_right->y = dialog_left->y;
    eat_switch_edge(krypt_pdata->player_port, 6);
    eat_switch_edge(krypt_pdata->player_port, 0xB);
    force_wallet_to_open_position();

    switch (dialog_type) {
    case 0:
        dialog_bottom = load_named_2d_pfxobj(
            0x140066, 0x830F, "DIALOG_BOTTOM", 0, KRYPT_DIALOG_PRIORITY);
        dialog_bottom->x = dialog_left->x;
        dialog_bottom->y = dialog_left->y - 7;
        yes_button = load_named_2d_pfxobj(0x140066, 0x830F, "YES_BUTTON", 0, KRYPT_DIALOG_BUTTON_PRIORITY);
        yes_button->x = dialog_left->x + 0x163 - yes_button->pfx2d->tex_w;
        yes_button->y = dialog_left->y - 3;
        no_button = load_named_2d_pfxobj(0x140066, 0x830F, "NO_BUTTON", 0, KRYPT_DIALOG_BUTTON_PRIORITY);
        no_button->x = dialog_left->x + 0x1C;
        no_button->y = dialog_left->y - 3;
        message = get_string_by_id(0x20018);
        snd_req(KRYPT_DIALOG_PROMPT_SOUND);
        break;
    case 1:
        ok_button = load_named_2d_pfxobj(0x140066, 0x830F, "OK_BUTTON", 0, KRYPT_DIALOG_BUTTON_PRIORITY);
        if (ok_button != 0) {
            ok_button->x = dialog_left->x + 0x163 - ok_button->pfx2d->tex_w;
            ok_button->y = dialog_left->y - 3;
        }
        message = get_string_by_id(0x20019);
        snd_req(KRYPT_DIALOG_OK_SOUND);
        break;
    case 2:
        ok_button = load_named_2d_pfxobj(0x140066, 0x830F, "OK_BUTTON", 0, KRYPT_DIALOG_BUTTON_PRIORITY);
        if (ok_button != 0) {
            ok_button->x = dialog_left->x + 0x163 - ok_button->pfx2d->tex_w;
            ok_button->y = dialog_left->y - 3;
        }
        message = get_string_by_id(0x2001A);
        snd_req(KRYPT_DIALOG_OK_SOUND);
        break;
    }
    dialog_text = create_wrapped_string(
        0x8310, load_font(KRYPT_DIALOG_FONT), message, screen_width / 2 - 0x96,
        dialog_left->y + 0x5A, 0x12C, 0, 1, 0);
    if (dialog_text != 0) {
        dialog_text->priority = KRYPT_DIALOG_BUTTON_PRIORITY;
        insert_2d_obj((ScreenObj*)dialog_text);
    }
    hide_screen_obj(hud_icon_a);
    hide_screen_obj(hud_icon_b);

    for (;;) {
        if (check_switch_edge(krypt_pdata->player_port, 6) != 0) {
            if (dialog_type == 0) {
                snd_req(KRYPT_DIALOG_CLOSE_SOUND);
            } else {
                snd_req(KRYPT_DIALOG_CLOSE_SOUND);
                unhide_screen_obj(hud_icon_a);
                unhide_screen_obj(hud_icon_b);
            }
            result = 1;
            eat_switch_edge(krypt_pdata->player_port, 6);
            eat_switch_edge(krypt_pdata->player_port, 0xB);
            break;
        }
        if (check_switch_edge(krypt_pdata->player_port, 7) != 0) {
            if (dialog_type == 0) {
                result = 0;
                unhide_screen_obj(hud_icon_a);
                unhide_screen_obj(hud_icon_b);
                break;
            }
            eat_switch_edge(krypt_pdata->player_port, 5);
            eat_switch_edge(krypt_pdata->player_port, 7);
            eat_switch_edge(krypt_pdata->player_port, 4);
            eat_switch_edge(krypt_pdata->player_port, 8);
        }
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();
    }

    if (dialog_left->instance != 0) dialog_left->typed_vtbl->destroy(dialog_left);
    if (dialog_right->instance != 0) dialog_right->typed_vtbl->destroy(dialog_right);
    if (dialog_bottom != 0 && dialog_bottom->instance != 0)
        dialog_bottom->typed_vtbl->destroy(dialog_bottom);
    if (dialog_text->instance != 0) dialog_text->typed_vtbl->destroy(dialog_text);
    if (yes_button != 0 && yes_button->instance != 0)
        yes_button->typed_vtbl->destroy(yes_button);
    if (no_button != 0 && no_button->instance != 0)
        no_button->typed_vtbl->destroy(no_button);
    if (ok_button != 0 && ok_button->instance != 0)
        ok_button->typed_vtbl->destroy(ok_button);
    return result;
}

static int can_afford(unsigned int* koins, int cost, unsigned int kind) {
    int key_bit;

    if (kind == 6) {
        key_bit = get_konquest_key_bit(cost);
        if (key_bit < 0) {
            return 0;
        }
        if (get_u8_bit(krypt_pdata->profile_konquest->inventory_bits,
                       krypt_pdata->konquest_key_bit_count, key_bit) != 0) {
            return 1;
        }
        return 0;
    }
    if (koins[kind] >= cost) {
        return 1;
    }
    return 0;
}

static void mark_coffin_as_unopened(void) {
    int index;
    CoffinEntry* entry;

    index = krypt_pdata->current_column + krypt_pdata->current_row * 20;
    set_coffin_bit(krypt_pdata->profile_common->coffin_bits, index, 0);
    entry = &coffin_data[index];
    if (entry->movie_kind != 0 && entry->movie_kind < 20) {
        mark_as_locked(krypt_pdata->player_profile,
                       entry->movie_kind, entry->unlock_or_movie);
    }
}

static void mark_coffin_as_opened(void) {
    int index;
    CoffinEntry* entry;

    index = krypt_pdata->current_column + krypt_pdata->current_row * 20;
    set_coffin_bit(krypt_pdata->profile_common->coffin_bits, index, 1);
    entry = &coffin_data[index];
    if (entry->movie_kind != 0 && entry->movie_kind < 20) {
        mark_as_unlocked(krypt_pdata->player_profile,
                         entry->movie_kind, entry->unlock_or_movie);
    }
}

static void set_camera_position_for_coffin(int coffin, Vec* position) {
    int row;
    int column;

    row = coffin / 20;
    column = coffin % 20;
    if (row == krypt_pdata->current_row && column == krypt_pdata->current_column) {
        return;
    }
    snd_req(0x3C1);
    position->x = 3.0f * column + -28.5f;
    position->y = 4.4f;
    position->z = 55.0f - 5.0f * row;
    krypt_pdata->current_row = row;
    krypt_pdata->current_column = column;
    krypt_pdata->layout_dirty = 1;
}

static float handle_controller_input(void) {
    static int right_button_down = 0;
    static int left_button_down = 0;
    static int up_button_down = 0;
    static int down_button_down = 0;
    static unsigned int counter = 0;
    CameraPdata* camera;
    CoffinEntry* entry;
    unsigned int* totals;
    ScreenObj* open_button;
    ScreenObj* exit_button;
    int index;
    int cost;
    int kind;
    int key_bit;
    int available;
    int opened;

    camera = get_pdata_of_camera();
    if (camera != 0) {
    if (right_button_down != 0) {
        if (check_switch(krypt_pdata->player_port, 0xD) != 0) {
            if (++counter > 30U) {
                counter = 25;
                move_right(camera);
                start_running_footstep_process();
            }
        } else {
            right_button_down = 0;
            counter = 0;
            stop_running_footstep_process();
            krypt_pdata->move_blocked = 0;
        }
    } else if (left_button_down != 0) {
        if (check_switch(krypt_pdata->player_port, 0xF) != 0) {
            if (++counter > 30U) {
                counter = 25;
                move_left(camera);
                start_running_footstep_process();
            }
        } else {
            left_button_down = 0;
            counter = 0;
            stop_running_footstep_process();
            krypt_pdata->move_blocked = 0;
        }
    } else if (up_button_down != 0) {
        if (check_switch(krypt_pdata->player_port, 0xC) != 0) {
            if (++counter > 30U) {
                counter = 25;
                move_forward(camera);
                start_running_footstep_process();
            }
        } else {
            up_button_down = 0;
            counter = 0;
            stop_running_footstep_process();
            krypt_pdata->move_blocked = 0;
        }
    } else if (down_button_down != 0) {
        if (check_switch(krypt_pdata->player_port, 0xE) != 0) {
            if (++counter > 30U) {
                counter = 25;
                move_backward(camera);
                start_running_footstep_process();
            }
        } else {
            down_button_down = 0;
            counter = 0;
            stop_running_footstep_process();
            krypt_pdata->move_blocked = 0;
        }
    } else if (check_switch_edge(krypt_pdata->player_port, 0xD) != 0) {
        right_button_down = 1;
        move_right(camera);
        play_single_move_footsteps();
    } else if (check_switch_edge(krypt_pdata->player_port, 0xF) != 0) {
        left_button_down = 1;
        move_left(camera);
        play_single_move_footsteps();
    } else if (check_switch_edge(krypt_pdata->player_port, 0xC) != 0) {
        up_button_down = 1;
        move_forward(camera);
        play_single_move_footsteps();
    } else if (check_switch_edge(krypt_pdata->player_port, 0xE) != 0) {
        down_button_down = 1;
        move_backward(camera);
        play_single_move_footsteps();
    } else if (check_switch_edge(krypt_pdata->player_port, 6) != 0) {
        index = krypt_pdata->current_column + krypt_pdata->current_row * 20;
        entry = &coffin_data[index];
        cost = entry->cost;
        kind = entry->prize_kind;
        opened = coffin_n_already_opened(index);
        if (opened != 0) {
            snd_req(0x1AA8);
        } else {
            if (can_afford(krypt_pdata->profile_common->koins, cost, kind) != 0) {
                krypt_pdata->award_applied = 0;
                if (do_dialog(0) != 0) {
                    load_ssf(krypt_art_file_table);
                    index = krypt_pdata->current_column +
                            krypt_pdata->current_row * 20;
                    load_pix_section_async(0x150067, coffin_data, index, krypt_data_loaded);
                    mark_coffin_as_opened();
                    if (deduct_koins(cost, kind) != 0) {
                        aproc->vtbl->jump_sleep(p_move_camera_and_open_coffin, 0.0f);
                        return 0.0f;
                    }
                    open_button = krypt_pdata_live_open_button_obj(krypt_pdata);

                    exit_button = krypt_pdata_live_exit_button_obj(krypt_pdata);

                    if (krypt_pdata->award_applied == 0) {
                        mark_coffin_as_unopened();
                    }
                    snd_req(KRYPT_DIALOG_PROMPT_SOUND);
                    if (open_button != 0) unhide_screen_obj(open_button);
                    if (exit_button != 0) unhide_screen_obj(exit_button);
                    return 0.0f;
                }
            } else {
                if (kind == 6) {
                    do_dialog(2);
                } else {
                    do_dialog(1);
                }
            }
        }
    } else if (check_switch_edge(krypt_pdata->player_port, 7) != 0) {
        int i;
        for (i = 0; i < 6; i++) {
            TrackedSound* sound = krypt_pdata->fire_pot_sounds[i];
            if (sound != 0) {
                if (sound->hdr.instance != 0) {
                    sound->hdr.typed_vtbl->destroy(&sound->hdr);
                }
                krypt_pdata->fire_pot_sounds[i] = 0;
            }
        }
        stop_sound_tracking_process(&krypt_pdata->tracked_sound_list);
        unload_binary_data(&coffin_data, &krypt_data_loaded, prize_description_block);
        fade_to_black(10, 1);
        gamelogic_jump(6, p_main_menu);
    }

    if (check_switch(krypt_pdata->player_port, 2) != 0) {
        if (krypt_pdata->wallet_open == 0) {
            krypt_pdata->wallet_open = 1;
            snd_req(0x3B8);
        }
        move_wallet(6);
    } else if (krypt_pdata->wallet_open_ticks != 0) {
        krypt_pdata->wallet_open_ticks--;
    } else {
        if (krypt_pdata->wallet_open != 0) {
            krypt_pdata->wallet_open = 0;
            snd_req(0x3B9);
        }
        move_wallet(-6);
    }
    if (check_switch_edge(krypt_pdata->player_port, 1) != 0 &&
        krypt_pdata->available_key_coffin != 0) {
        set_camera_position_for_coffin(krypt_pdata->available_key_coffin, &camera->target_pos);
    }
    }
    return 1.0f;
}

static void move_coffin_to_position(Vec* position) {
    Vec offset = {-0.582f, -0.503f, 1.4008f};
    MkSobj* coffin;

    coffin = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x3C);
    if (coffin != 0) {
        coffin->pos.x = position->x + offset.x;
        coffin->pos.y = position->y + offset.y;
        coffin->pos.z = position->z + offset.z;
    }
}
static void start_opening_coffin_effects(Vec* origin) {
    Vec object_offsets[5] = {
        {-0.1f, 0.0f, 0.8f},
        {-0.1f, 0.0f, 2.2f},
        {0.0f, 0.0f, 2.5f},
        {0.1f, 0.0f, 2.2f},
        {0.1f, 0.0f, 0.8f},
    };
    float object_angles[5] = {-1.5707964f, -1.5707964f, 0.0f, 1.5707964f, 1.5707964f};
    Vec dust_offset = {0.0f, 0.25f, 2.0f};
    Vec dust_position = {0.0f, 0.0f, 0.0f};
    int dust_effect;
    MkObj* object;
    int emitter;
    MkPfx* particle;
    int i;
    int dirt_effect;
    int emitter_id;

    dirt_effect = fx_by_owner("dirt_fountain", 4);
    fx_reset(dirt_effect);
    fx_set(dirt_effect, 0x204, 0.0f);
    for (i = 0; i < 5; i++) {
        object = get_mkobj_frame(0x8311, 0);
        if (object != 0) {
            object->pos.value.x = origin->x + object_offsets[i].x;
            object->pos.value.y = origin->y + object_offsets[i].y;
            object->pos.value.z = origin->z + object_offsets[i].z;
            object->ang.y = object_angles[i];
            insert_particle_mkobj(object);
            update_mkobj(krypt_object_header(object));
            emitter = fx_next_emitter(dirt_effect);
            particle = pfx_from_emitter(emitter);
            if (particle == 0) {
                return;
            }
            emitter_id = emitter_id_from_handle(emitter);
            pfx_bind_emitter_num_to_obj(particle, object, 0, emitter_id);
            fx_restart_emit(emitter);
        }
    }
    dust_effect = fx_by_owner("coffin_dust_pfx", 4);
    fx_reset(dust_effect);
    dust_position.x = origin->x + dust_offset.x;
    dust_position.y = origin->y + dust_offset.y;
    dust_position.z = origin->z + dust_offset.z;
    fx_set_param_v3(dust_effect, 0x202, dust_position.x, dust_position.y, dust_position.z);
    fx_restart_emit(dust_effect);
}

static void start_closing_coffin_effects(Vec* origin) {
    Vec dust_offset = {0.0f, 0.25f, 2.0f};
    Vec effect_position = {0.0f, 0.0f, 0.0f};
    int dust;
    int fountain;
    dust = fx_by_owner("coffin_dust_pfx", 4);
    fx_reset(dust);
    effect_position.x = origin->x + dust_offset.x;
    effect_position.y = origin->y + dust_offset.y;
    effect_position.z = origin->z + dust_offset.z;
    fx_set_param_v3(
        dust, 0x202, effect_position.x, effect_position.y,
        effect_position.z);
    fx_restart_emit(dust);
    fountain = fx_by_owner("dirt_fountain", 4);
    if (fountain != 0) {
        fx_set(fountain, 0x204, 1.0f);
    }
}
void move_picture_to_camera(ScreenObjLatch* picture_latch) {
    ScreenObj* picture;

    picture = MK_LIVE(picture_latch->object, picture_latch->instance);
    unhide_screen_obj(picture);
    picture->scale_x = 0.1f;
    picture->scale_y = 0.1f;
    picture->x = screen_width / 2;
    picture->y = screen_height / 2;
    while (picture->scale_x < 2.0f) {
        picture->scale_x += 0.1f;
        picture->scale_y += 0.1f;
        picture->x = screen_width / 2 -
            (int)(256.0f * picture->scale_x / 2.0f);
        picture->y = screen_height / 2 -
            (int)(256.0f * picture->scale_y / 2.0f);
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();
    }
    hide_screen_obj(picture);
    picture->scale_x = 1.0f;
    picture->scale_y = 1.0f;
}
static void show_coffin_pic(void) {
    ScreenObj* notice_top;
    ScreenObj* notice_left;
    ScreenObj* notice_right;
    ScreenObj* notice_bottom;
    unsigned int art_oid;
    int index;

    notice_top = MK_LIVE(krypt_pdata->award_notice_top.object, krypt_pdata->award_notice_top.instance);
    notice_left = MK_LIVE(krypt_pdata->award_notice_left.object, krypt_pdata->award_notice_left.instance);
    notice_right = MK_LIVE(krypt_pdata->award_notice_right.object, krypt_pdata->award_notice_right.instance);
    notice_bottom = MK_LIVE(krypt_pdata->award_notice_bottom.object, krypt_pdata->award_notice_bottom.instance);
    unhide_screen_obj(notice_top);
    unhide_screen_obj(notice_left);
    unhide_screen_obj(notice_right);
    unhide_screen_obj(notice_bottom);
    if (krypt_pdata->award_image_left == 0) {
        load_ssf(krypt_art_file_table);
        index = krypt_pdata->current_column + krypt_pdata->current_row * 20;
        art_oid = load_pix_section(0x150067, coffin_data, index, krypt_data_loaded, 0);
        krypt_pdata->award_image_left = load_2d_pfxobj_xy(
            0x150067, 0x830F, art_oid, 0,
            screen_width / 2 - 0xC0, screen_height / 2 - 0x80, KRYPT_DIALOG_PRIORITY);
        krypt_pdata->award_image_right = load_2d_pfxobj_xy(
            0x150067, 0x830F, (art_oid + 1), 0,
            screen_width / 2 + 0x40, screen_height / 2 - 0x80, KRYPT_DIALOG_PRIORITY);
    }
}

static void hide_coffin_pic(void) {
    ScreenObj* notice_top;
    ScreenObj* notice_left;
    ScreenObj* notice_right;
    ScreenObj* notice_bottom;
    ScreenObj* object;

    notice_top = MK_LIVE(krypt_pdata->award_notice_top.object, krypt_pdata->award_notice_top.instance);
    notice_left = MK_LIVE(krypt_pdata->award_notice_left.object, krypt_pdata->award_notice_left.instance);
    notice_right = MK_LIVE(krypt_pdata->award_notice_right.object, krypt_pdata->award_notice_right.instance);
    notice_bottom = MK_LIVE(krypt_pdata->award_notice_bottom.object, krypt_pdata->award_notice_bottom.instance);
    hide_screen_obj(notice_top);
    hide_screen_obj(notice_left);
    hide_screen_obj(notice_right);
    hide_screen_obj(notice_bottom);
    object = krypt_pdata->award_image_left;
    hide_screen_obj(object);
    object = krypt_pdata->award_image_left;
    if (object->instance != 0) object->typed_vtbl->destroy(object);
    krypt_pdata->award_image_left = 0;
    object = krypt_pdata->award_image_right;
    hide_screen_obj(object);
    object = krypt_pdata->award_image_right;
    if (object->instance != 0) object->typed_vtbl->destroy(object);
    krypt_pdata->award_image_right = 0;
}

void display_prize_description(CoffinEntry* entries, int index, int last_index, int available,
                               unsigned int string_bank, int priority) {
    const char* title;
    char* description = 0;
    StringObj* description_obj = 0;

    title = get_string_by_id(string_bank | get_prize_category(entries, index, available, last_index));
    string_center_xy(
        0xA00F, 9, title, screen_width / 2,
        screen_height / 2 + 0x8A, priority);
    description = (char*)get_coffin_prize_description(entries, index, available, last_index);
    if (entries[index].kontent_type == 0xC &&
        (get_language() == 0 || get_language() == 5)) {
        char* separator = strchr(description, ':');
        if (separator != 0) *separator = '\n';
    }
    if (description != 0) {
        description_obj = create_wrapped_string(
            0xA00F, load_font(9), description, screen_width / 2 - 0xC0,
            screen_height / 2 - 0x87, 0x180, 0, 1, 0);
        if (description_obj != 0) {
            description_obj->priority = priority;
            insert_2d_obj((ScreenObj*)description_obj);
        }
    }
}
void remove_prize_description(void) {
    del_string_obj_by_id(0xA00F);
}
static void fade_fog_layer(int alpha_step) {
    struct KryptFogFadePdata* pdata;

    pdata = 0;
    if (_create_mkproc_generic_tinystack(
            0x823F, KRYPT_PROC_PRIORITY, p_fade_fog, sizeof(struct KryptFogFadePdata),
            &pdata) != 0 && pdata != 0) {
        pdata->alpha_step = alpha_step;
    }
}

static float p_fade_fog(void) {
    struct KryptFogFadePdata* pdata;
    unsigned int alpha;
    int step;

    pdata = (struct KryptFogFadePdata*)pdata_of_proc(aproc);
    if (pdata == 0) {
        return -1.0f;
    }

    step = pdata->alpha_step;
    if (obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x46) != 0) {
        if (step < 0) {
            alpha = 0xFF;
        } else {
            alpha = 0;
        }

        while (alpha <= 0xFF) {
            obj_set_sobj_alpha(g_game_info.bgnd_obj, 0x46, alpha);
            _mkproc_sleep_ticks = 1.0f;
            alpha += step;
            aproc->vtbl->sleep();
        }
    }

    return -1.0f;
}

static void play_award_sound(void) {
    CoffinEntry* entry;

    entry = selected_coffin_entry();
    snd_req(award_sound_table[entry->award_sound_index]);
}

static void push_coffin_out_of_ground(void) {
    MkSobj* coffin;

    coffin = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x3C);
    if (coffin != 0) {
        snd_req(0x3BB);
        snd_req(0x3BC);
        coffin->pos_vel.y = 0.02f;
        while (coffin->pos.y < 0.5f) {
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
        }
        coffin->pos_vel.y = 0.0f;
    }
}

static void open_coffin(void) {
    MkSobj* lid;

    lid = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x3D);
    if (lid != 0) {
        snd_req(0x3BD);
        lid->ang_vel.z = 0.06f;
        while (lid->ang.z < 2.3561945f) {
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
        }
        lid->ang_vel.z = 0.0f;
    }
}

static void close_coffin(void) {
    MkSobj* lid;

    lid = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x3D);
    if (lid != 0) {
        snd_req(0x3BE);
        lid->ang_vel.z = -0.06f;
        while (lid->ang.z - 0.08f > 0.0f) {
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
        }
        lid->ang_vel.z = 0.0f;
        lid->ang.z = 0.0f;
        snd_req(0x3BF);
    }
}

static void push_coffin_into_ground(void) {
    MkSobj* coffin;

    coffin = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x3C);
    if (coffin != 0) {
        snd_req(0x3C0);
        coffin->pos_vel.y = -0.02f;
        while (coffin->pos.y > -0.503f) {
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
        }
        coffin->pos_vel.y = 0.0f;
        coffin->pos.y = -0.503f;
    }
}

static float p_move_camera_and_open_coffin(void) {
    Vec coffin_position;
    Vec camera_angles = {1.0f, 3.4415927f, 0.0f};
    Vec camera_offset = {0.8f, 5.0f, 4.0f};
    CameraPdata* camera;
    ScreenObj* object;
    int selected;

    selected = krypt_pdata->current_column + krypt_pdata->current_row * 20;
    camera = get_pdata_of_camera();
    if (camera == 0) {
        return -1.0f;
    }
    camera->speed = 0.5f;
    heads_up_display_visible(0);

    get_row_and_column_position(krypt_pdata->current_row, krypt_pdata->current_column, &coffin_position);
    move_coffin_to_position(&coffin_position);
    adjust_level_of_detail();
    krypt_pdata->tombstone_hud_ticks = 3;

    fade_fog_layer(-8);

    camera->target_pos.x = coffin_position.x + camera_offset.x;
    camera->target_pos.y = coffin_position.y + camera_offset.y;
    camera->target_pos.z = coffin_position.z + camera_offset.z;
    camera->target_ang.x = camera_angles.x;
    camera->target_ang.y = camera_angles.y;
    camera->target_ang.z = camera_angles.z;
    camera->flags.pos_done = 0;
    _mkproc_sleep_ticks = 1.0f;
    aproc->vtbl->sleep();

    start_opening_coffin_effects(&coffin_position);
    shake_camera(10, 0.0075f);
    push_coffin_out_of_ground();
    open_coffin();

    move_picture_to_camera(&krypt_pdata->award_frame);
    show_coffin_pic();
    display_prize_description(
        coffin_data, selected, 0x190, krypt_data_loaded, 0x20000, 0x4A);
    play_award_sound();

    object = load_named_2d_pfxobj(0x140066, 0x830F, "OK_BUTTON", 0, KRYPT_DIALOG_PRIORITY);
    if (object != 0) {
        object->x = screen_width - 0x32 - object->pfx2d->tex_w;
        object->y = 0x32;
    }
    for (;;) {
        if (check_switch_edge(krypt_pdata->player_port, 6) != 0) {
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
            break;
        }
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();
    }
    if (object->instance != 0) {
        object->typed_vtbl->destroy(object);
    }

    destroy_mkobjs_oid(0x8311);
    hide_coffin_pic();
    remove_prize_description();

    close_coffin();

    camera->target_pos.x = coffin_position.x;
    camera->target_pos.y = coffin_position.y;
    camera->target_pos.z = coffin_position.z;
    camera->target_pos.y = 4.4f;
    camera->target_pos.z += 5.0f;
    camera->target_ang.x = 0.42f;
    camera->target_ang.y = 3.1415927f;
    camera->speed = 1.0f;
    shake_camera(8, 0.0075f);
    fade_fog_layer(8);

    start_closing_coffin_effects(&coffin_position);

    push_coffin_into_ground();
    heads_up_display_visible(1);

    award_koins();
    aproc->vtbl->jump_sleep(p_krypt_loop, 0.0f);
    return 0.0f;
}

void init_heads_up_display(void) {
    ScreenObj* screen_obj;
    StringObj* string_obj;
    ScreenObj* award_notice_top;
    ScreenObj* award_notice_left;
    ScreenObj* award_notice_right;
    ScreenObj* award_notice_bottom;
    ScreenObj* award_frame;
    StringObj* right_label;
    StringObj* right_text;
    char* string;

    screen_obj = load_named_2d_pfxobj(0x140066, 0x830F, "OPEN_BUTTON", 0, KRYPT_DIALOG_PRIORITY);
    if (screen_obj != 0) {
        screen_obj->x = screen_width - 0x32 - screen_obj->pfx2d->tex_w;
        screen_obj->y = screen_height - 0x52;
        krypt_pdata->open_button.object = screen_obj;
        krypt_pdata->open_button.instance = screen_obj->instance;
    }
    screen_obj = load_named_2d_pfxobj_xy(
        0x140066, 0x830F, "EXIT_BUTTON", 0, 0x32, screen_height - 0x52, KRYPT_DIALOG_PRIORITY);
    krypt_pdata->exit_button.object = screen_obj;
    krypt_pdata->exit_button.instance = screen_obj->instance;

    string_obj = string_left_xy(0x8310, 7, "l", 0x32, 0x32, 0x4D);
    krypt_pdata->hud_label_l.object = string_obj;
    krypt_pdata->hud_label_l.instance = string_obj->instance;
    string = get_string_by_id(0x20011);
    string_obj = string_left_xy(0x8310, 0, string, 0x56, 0x37, 0x4D);
    krypt_pdata->hud_string_20011.object = string_obj;
    krypt_pdata->hud_string_20011.instance = string_obj->instance;
    right_label = string_right_xy(
        0x8310, 7, "R", screen_width - 0x32, 0x32, 0x4D);
    krypt_pdata->hud_label_r.object = right_label;
    krypt_pdata->hud_label_r.instance = right_label->instance;
    string = get_string_by_id(0x20012);
    right_text = string_right_xy(
        0x8310, 0, string, screen_width - 0x5A, 0x37, 0x4D);
    krypt_pdata->use_key_string.object = right_text;
    krypt_pdata->use_key_string.instance = right_text->instance;

    screen_obj = load_named_2d_pfxobj_xy(
        0x140066, 0x830F, "WALLET_A", 0, screen_width / 2 - 0x140, 0, KRYPT_DIALOG_PRIORITY);
    krypt_pdata->wallet_back.object = screen_obj;
    krypt_pdata->wallet_back.instance = screen_obj->instance;
    screen_obj = load_named_2d_pfxobj_xy(
        0x140066, 0x830F, "WALLET_B", 0, screen_width / 2 + 0xC0, 0, KRYPT_DIALOG_PRIORITY);
    krypt_pdata->wallet_front.object = screen_obj;
    krypt_pdata->wallet_front.instance = screen_obj->instance;

    set_koin_values();

    award_notice_top = load_named_2d_pfxobj_xy(
        0x140066, 0x830F, "AWARD_NOTICE_TOP", 0,
        screen_width / 2 - 0x100, screen_height / 2 + 0x80, KRYPT_DIALOG_PRIORITY);
    krypt_pdata->award_notice_top.object = award_notice_top;
    krypt_pdata->award_notice_top.instance = award_notice_top->instance;
    award_notice_left = load_named_2d_pfxobj_xy(
        0x140066, 0x830F, "AWARD_NOTICE_LEFT", 0,
        screen_width / 2 - 0xD0, screen_height / 2 - 0x80, KRYPT_DIALOG_PRIORITY);
    krypt_pdata->award_notice_left.object = award_notice_left;
    krypt_pdata->award_notice_left.instance = award_notice_left->instance;
    award_notice_right = load_named_2d_pfxobj_xy(
        0x140066, 0x830F, "AWARD_NOTICE_RIGHT", 0,
        screen_width / 2 + 0xC0, screen_height / 2 - 0x80, KRYPT_DIALOG_PRIORITY);
    krypt_pdata->award_notice_right.object = award_notice_right;
    krypt_pdata->award_notice_right.instance = award_notice_right->instance;
    award_notice_bottom = load_named_2d_pfxobj_xy(
        0x140066, 0x830F, "AWARD_NOTICE_BOTTOM", 0,
        screen_width / 2 - 0x100, screen_height / 2 - 0xC0, KRYPT_DIALOG_PRIORITY);
    krypt_pdata->award_notice_bottom.object = award_notice_bottom;
    krypt_pdata->award_notice_bottom.instance = award_notice_bottom->instance;
    award_frame = load_named_2d_pfxobj_xy(
        0x140066, 0x830F, "AWARDFRAME", 0,
        screen_width / 2 - 0x80, screen_height / 2 - 0x80, KRYPT_DIALOG_PRIORITY);
    krypt_pdata->award_frame.object = award_frame;
    krypt_pdata->award_frame.instance = award_frame->instance;

    krypt_pdata->wallet_open_ticks = 0x78;
    krypt_pdata->wallet_open = 1;
    hide_screen_obj(award_notice_top);
    hide_screen_obj(award_notice_left);
    hide_screen_obj(award_notice_right);
    hide_screen_obj(award_notice_bottom);
    hide_screen_obj(award_frame);
    if (krypt_pdata->available_key_coffin != 0) {
        update_use_key_string();
    } else {
        hide_string_obj(right_label);
        hide_string_obj(right_text);
    }
}

static void display_koin_strings(int visible) {
    StringObj* wallet_text;
    int i;

    for (i = 0; i < 6; i++) {
        wallet_text = MK_LIVE(krypt_pdata->wallet_text[i].object, krypt_pdata->wallet_text[i].instance);
        if (wallet_text != 0) {
            if (visible) unhide_string_obj(wallet_text); else hide_string_obj(wallet_text);
        }
    }
}

void heads_up_display_visible(int visible) {
    ScreenObj* wallet_back;
    ScreenObj* wallet_front;
    ScreenObj* icon_a;
    ScreenObj* icon_b;
    StringObj* label_a;
    StringObj* label_b;
    StringObj* value_a;
    StringObj* value_b;

    wallet_back = MK_LIVE(krypt_pdata->wallet_back.object, krypt_pdata->wallet_back.instance);

    wallet_front = MK_LIVE(krypt_pdata->wallet_front.object, krypt_pdata->wallet_front.instance);

    icon_a = MK_LIVE(krypt_pdata->open_button.object, krypt_pdata->open_button.instance);

    icon_b = MK_LIVE(krypt_pdata->exit_button.object, krypt_pdata->exit_button.instance);

    label_a = MK_LIVE(krypt_pdata->hud_label_l.object, krypt_pdata->hud_label_l.instance);

    value_a = MK_LIVE(krypt_pdata->hud_string_20011.object, krypt_pdata->hud_string_20011.instance);

    label_b = MK_LIVE(krypt_pdata->hud_label_r.object, krypt_pdata->hud_label_r.instance);

    value_b = MK_LIVE(krypt_pdata->use_key_string.object, krypt_pdata->use_key_string.instance);

    if (wallet_back != 0) {
        if (visible) unhide_screen_obj(wallet_back); else hide_screen_obj(wallet_back);
    }
    if (wallet_front != 0) {
        if (visible) unhide_screen_obj(wallet_front); else hide_screen_obj(wallet_front);
    }
    if (icon_a != 0) {
        if (visible) unhide_screen_obj(icon_a); else hide_screen_obj(icon_a);
    }
    if (icon_b != 0) {
        if (visible) unhide_screen_obj(icon_b); else hide_screen_obj(icon_b);
    }
    if (label_a != 0 && value_a != 0) {
        if (visible) {
            unhide_string_obj(label_a);
            unhide_string_obj(value_a);
        } else {
            hide_string_obj(label_a);
            hide_string_obj(value_a);
        }
    }
    if (label_b != 0 && value_b != 0) {
        if (krypt_pdata->available_key_coffin && visible) {
            unhide_string_obj(label_b);
            unhide_string_obj(value_b);
        } else {
            hide_string_obj(label_b);
            hide_string_obj(value_b);
        }
    }
    display_koin_strings(visible);
}

static void move_koin_values(int delta) {
    StringObj* text;
    int index;

    for (index = 0; index < 6; index++) {
        text = MK_LIVE(krypt_pdata->wallet_text[index].object, krypt_pdata->wallet_text[index].instance);
        if (text != 0) {
            if ((delta > 0 && text->y < 34) || (delta < 0 && text->y > -66)) {
                text->y += delta;
                text->render_y += delta;
            } else if (delta > 0) {
                text->y = 34;
            } else {
                text->y = -66;
            }
        }
    }
}

static void force_koin_position(int y) {
    StringObj* text;
    StringObjLatch* wallet_text;
    char value[8];
    int i;

    for (i = 0; i < 6; i++) {
        wallet_text = krypt_pdata->wallet_text;
        text = MK_LIVE(wallet_text[i].object, wallet_text[i].instance);
        if (text != 0) {
            text->y = y + 0x22;
        }
    }

    for (i = 0; i < 6; i++) {
        format_value_to_display(value, krypt_pdata->profile_common->koins[i]);
        wallet_text = krypt_pdata->wallet_text;
        text = MK_LIVE(wallet_text[i].object, wallet_text[i].instance);
        if (text != 0) {
            update_string_obj(text, 0, value);
        } else {
            text = string_center_xy(0x8310, 0, value,
                                    screen_width / 2 + koin_position_offsets[i], 0x22, KRYPT_DIALOG_BUTTON_PRIORITY);
            krypt_pdata->wallet_text[i].object = text;
            krypt_pdata->wallet_text[i].instance = text->instance;
        }
    }
}

static void move_wallet(int delta) {
    ScreenObj* wallet_back;
    ScreenObj* wallet_front;

    wallet_back = MK_LIVE(krypt_pdata->wallet_back.object, krypt_pdata->wallet_back.instance);

    wallet_front = MK_LIVE(krypt_pdata->wallet_front.object, krypt_pdata->wallet_front.instance);

    if (wallet_back != 0 && wallet_front != 0) {
        if ((delta > 0 && wallet_back->y + delta < 0) ||
            (delta < 0 && wallet_back->y + delta > -100)) {
            wallet_back->y += delta;
            wallet_front->y += delta;
        } else if (delta > 0) {
            wallet_back->y = 0;
            wallet_front->y = 0;
        } else {
            wallet_back->y = -100;
            wallet_front->y = -100;
        }
    }
    move_koin_values(delta);
}

#pragma auto_inline off
void force_wallet_to_open_position(void) {
    ScreenObj* wallet_back;
    ScreenObj* wallet_front;

    wallet_back = MK_LIVE(krypt_pdata->wallet_back.object, krypt_pdata->wallet_back.instance);

    wallet_front = MK_LIVE(krypt_pdata->wallet_front.object, krypt_pdata->wallet_front.instance);

    if (wallet_back != 0 && wallet_front != 0) {
        wallet_back->y = 0;
        wallet_front->y = 0;
    }

    force_koin_position(0);
    krypt_pdata->wallet_open_ticks = 0x78;
    krypt_pdata->wallet_open = 1;
}
#pragma auto_inline reset

static void setup_effect_lights(PfxVm* pfx) {
    pfx_native_set_rgba(&pfx->color1B4, 0.0f, 0.0f, 0.0f, 255.0f);
    pfx->flag150_08 = 1;
    pfx->light_attenuation[0] = 1.0f;
    pfx->light_attenuation[1] = 0.0f;
    pfx->light_attenuation[2] = 5.0f / (20.0f * 20.0f);
    pfx_native_set_rgba(&pfx->light_color, 255.0f, 255.0f, 255.0f, 0.0f);
}

static void set_koin_positions_and_colors(PfxVm* pfx) {
    int row;
    int column;
    Vec* pos;
    float* uv;
    int uv_stride;
    int pos_stride;
    int front_row;
    int leftmost_column;
    Vec origin;
    Vec current;
    int rows = 4;
    int columns = 9;

    uv = pfx_get_field(pfx, -2, 0x301);
    uv_stride = pfx_get_struct_size(pfx, 0x301);
    pos = pfx_get_field(pfx, -2, 0x100);
    pos_stride = pfx_get_struct_size(pfx, 0x100);
    front_row = get_front_row();
    leftmost_column = get_leftmost_column(9);
    get_row_and_column_position(front_row, leftmost_column, &origin);
    current.x = origin.x;
    current.y = origin.y;
    current.z = origin.z;

    for (row = 0; row < rows; row++) {
        for (column = 0; column < columns; column++) {
            pos->x = current.x;
            pos->y = current.y + s_tomb_koin_y;
            if (is_gold_tombstone(front_row + row, leftmost_column + column)) {
                pos->z = current.z + s_tomb_koin_z_near;
            } else {
                pos->z = current.z + s_tomb_koin_z_far;
            }
            *uv = coffin_data[(front_row + row) * 20 + (leftmost_column + column)].prize_kind;
            if (coffin_data[(front_row + row) * 20 + (leftmost_column + column)].prize_kind == 6U &&
                coffin_already_opened(front_row + row, leftmost_column + column)) {
                *uv += 1.0f;
            }
            uv = (float*)((char*)uv + uv_stride);
            pos = (Vec*)((char*)pos + pos_stride);
            current.x += s_tomb_col_spacing;
        }
        current.x = origin.x;
        current.z -= s_tomb_row_spacing;
    }
}

static void set_number_positions_and_values(PfxVm* pfx) {
    int row;
    int column;
    Vec* pos;
    float* uv;
    int uv_stride;
    int pos_stride;
    int front_row;
    int leftmost_column;
    Vec origin;
    Vec current;
    int rows = 4;
    int columns = 9;
    unsigned int cost;
    unsigned int ones;
    unsigned int tens;
    unsigned int hundreds;
    unsigned int thousands;
    unsigned int slot;
    int particle;
    int fill;

    particle = 0;
    uv = pfx_get_field(pfx, -2, 0x301);
    uv_stride = pfx_get_struct_size(pfx, 0x301);
    pos = pfx_get_field(pfx, -2, 0x100);
    pos_stride = pfx_get_struct_size(pfx, 0x100);
    front_row = get_front_row();
    leftmost_column = get_leftmost_column(9);
    get_row_and_column_position(front_row, leftmost_column, &origin);
    current.x = origin.x;
    current.y = origin.y;
    current.z = origin.z;

    for (row = 0; row < rows; row++) {
        for (column = 0; column < columns; column++) {
            cost = coffin_data[(front_row + row) * 20 + (leftmost_column + column)].cost;
            thousands = cost / 1000;
            hundreds = cost / 100 - thousands * 10;
            tens = cost / 10 - thousands * 100 - hundreds * 10;
            ones = cost - thousands * 1000 - hundreds * 100 - tens * 10;
            slot = 0;

            if (thousands != 0) {
                pos->x = current.x - s_tomb_digit_x_outer;
                if (is_key_tombstone(front_row + row, leftmost_column + column)) {
                    pos->y = -10.0f;
                } else {
                    pos->y = current.y + 1.6f;
                }
                if (is_gold_tombstone(front_row + row, leftmost_column + column)) {
                    pos->z = current.z + s_tomb_z_near;
                } else {
                    pos->z = current.z + s_tomb_z_far;
                }
                *uv = thousands;
                uv = (float*)((char*)uv + uv_stride);
                pos = (Vec*)((char*)pos + pos_stride);
                slot = 4;
                particle++;
            }

            if (slot == 4) {
                pos->x = current.x - s_tomb_digit_x_inner;
            } else if (hundreds != 0) {
                pos->x = current.x - s_tomb_digit_x_mid;
                slot = 3;
            }

            if (slot >= 3) {
                if (is_key_tombstone(front_row + row, leftmost_column + column)) {
                    pos->y = -10.0f;
                } else {
                    pos->y = current.y + 1.6f;
                }
                if (is_gold_tombstone(front_row + row, leftmost_column + column)) {
                    pos->z = current.z + s_tomb_z_near;
                } else {
                    pos->z = current.z + s_tomb_z_far;
                }
                *uv = hundreds;
                uv = (float*)((char*)uv + uv_stride);
                pos = (Vec*)((char*)pos + pos_stride);
                particle++;
            }

            if (slot == 4) {
                pos->x = current.x + s_tomb_digit_x_inner;
            } else if (slot == 3) {
                pos->x = current.x;
            } else if (tens != 0) {
                pos->x = current.x - s_tomb_digit_x_inner;
                slot = 2;
            }

            if (slot >= 2) {
                if (is_key_tombstone(front_row + row, leftmost_column + column)) {
                    pos->y = -10.0f;
                } else {
                    pos->y = current.y + 1.6f;
                }
                if (is_gold_tombstone(front_row + row, leftmost_column + column)) {
                    pos->z = current.z + s_tomb_z_near;
                } else {
                    pos->z = current.z + s_tomb_z_far;
                }
                *uv = tens;
                uv = (float*)((char*)uv + uv_stride);
                pos = (Vec*)((char*)pos + pos_stride);
                particle++;
            }

            if (slot == 4) {
                pos->x = current.x + s_tomb_digit_x_outer;
            } else if (slot == 3) {
                pos->x = current.x + s_tomb_digit_x_mid;
            } else if (slot == 2) {
                pos->x = current.x + s_tomb_digit_x_inner;
            } else {
                pos->x = current.x;
                slot = 1;
            }

            if (slot >= 1) {
                if (is_key_tombstone(front_row + row, leftmost_column + column)) {
                    pos->y = -10.0f;
                } else {
                    pos->y = current.y + 1.6f;
                }
                if (is_gold_tombstone(front_row + row, leftmost_column + column)) {
                    pos->z = current.z + s_tomb_z_near;
                } else {
                    pos->z = current.z + s_tomb_z_far;
                }
                *uv = ones;
                uv = (float*)((char*)uv + uv_stride);
                pos = (Vec*)((char*)pos + pos_stride);
                particle++;
            }

            current.x += s_tomb_col_spacing;
        }
        current.x = origin.x;
        current.z -= s_tomb_row_spacing;
    }

    for (fill = particle; fill < pfx->particles.cursor; fill++) {
        pos->x = 0.0f;
        pos->y = -1.0f;
        pos->z = 0.0f;
        *uv = 0.0f;
        uv = (float*)((char*)uv + uv_stride);
        pos = (Vec*)((char*)pos + pos_stride);
    }
}

static void set_letter_positions_and_values(PfxVm* pfx) {
    int row;
    int column;
    Vec* pos;
    float* uv;
    int uv_stride;
    int pos_stride;
    int front_row;
    int leftmost_column;
    Vec origin;
    Vec current;
    int rows = 4;
    int columns = 9;
    int coffin;
    int letter_bias;

    uv = pfx_get_field(pfx, -2, 0x301);
    uv_stride = pfx_get_struct_size(pfx, 0x301);
    pos = pfx_get_field(pfx, -2, 0x100);
    pos_stride = pfx_get_struct_size(pfx, 0x100);
    front_row = get_front_row();
    leftmost_column = get_leftmost_column(9);
    get_row_and_column_position(front_row, leftmost_column, &origin);
    current.x = origin.x;
    current.y = origin.y;
    current.z = origin.z;

    for (row = 0; row < rows; row++) {
        for (column = 0; column < columns; column++) {
            coffin = (front_row + row) * 20 + leftmost_column + column;
            if (get_coffin_bit(krypt_pdata->profile_common->coffin_bits, coffin)) {
                letter_bias = 0x20;
            } else {
                letter_bias = 0;
            }

            pos->x = current.x - 0.14f;
            pos->y = current.y + 1.9f;
            if (is_gold_tombstone(front_row + row, leftmost_column + column)) {
                pos->z = current.z + s_tomb_z_near;
            } else {
                pos->z = current.z + s_tomb_z_far;
            }
            *uv = front_row + row + letter_bias;
            uv = (float*)((char*)uv + uv_stride);
            pos = (Vec*)((char*)pos + pos_stride);

            pos->x = current.x + 0.14f;
            pos->y = current.y + 1.9f;
            if (is_gold_tombstone(front_row + row, leftmost_column + column)) {
                pos->z = current.z + s_tomb_z_near;
            } else {
                pos->z = current.z + s_tomb_z_far;
            }
            *uv = leftmost_column + column + letter_bias;
            uv = (float*)((char*)uv + uv_stride);
            pos = (Vec*)((char*)pos + pos_stride);

            current.x += s_tomb_col_spacing;
        }
        current.x = origin.x;
        current.z -= s_tomb_row_spacing;
    }
}

static void init_tombstone_koins(PfxVm* pfx) {
    pfx->particles.capacity = 0x24;
    pfx->particles.cursor = 0x24;
    pfx->flag150_40 = 1;
    pfx->billboard_size = 0.4f;
    pfx->flag150_80 = 1;
    pfx->flag150_10 = 1;
    pfx->geometry_axis0.x = 1.0f;
    pfx->geometry_axis0.y = 0.0f;
    pfx->geometry_axis0.z = 0.0f;
    pfx->geometry_axis1.x = 0.0f;
    pfx->geometry_axis1.y = 1.0f;
    pfx->geometry_axis1.z = 0.0f;
    setup_effect_lights(pfx);
    set_pfx_texture(pfx, 0x00140064, KRYPT_TOMBSTONE_TEXTURE + 0x4);
    pfx_texture_animate(pfx, 0x80, 0x2a, 0x2a, 0x8, 1.0f);
    pfx->texture_anim.mode = 0;
}

static void init_tombstone_numbers(PfxVm* pfx) {
    pfx->particles.capacity = 0x90;
    pfx->particles.cursor = 0x90;
    pfx->flag150_40 = 1;
    pfx->billboard_size = 0.18f;
    pfx->flag150_80 = 1;
    pfx->flag150_10 = 1;
    pfx->geometry_axis0.x = 1.0f;
    pfx->geometry_axis0.y = 0.0f;
    pfx->geometry_axis0.z = 0.0f;
    pfx->geometry_axis1.x = 0.0f;
    pfx->geometry_axis1.y = 1.0f;
    pfx->geometry_axis1.z = 0.0f;
    setup_effect_lights(pfx);
    set_pfx_texture(pfx, 0x00140064, KRYPT_TOMBSTONE_TEXTURE + 0x6);
    pfx_texture_animate(pfx, 0x80, 0x20, 0x2a, 0xa, 1.0f);
    pfx->texture_anim.mode = 0;
}

static void init_tombstone_letters(PfxVm* pfx) {
    pfx->particles.capacity = 0x48;
    pfx->particles.cursor = 0x48;
    pfx->flag150_40 = 1;
    pfx->billboard_size = 0.3f;
    pfx->flag150_80 = 1;
    pfx->flag150_10 = 1;
    pfx->geometry_axis0.x = 1.0f;
    pfx->geometry_axis0.y = 0.0f;
    pfx->geometry_axis0.z = 0.0f;
    pfx->geometry_axis1.x = 0.0f;
    pfx->geometry_axis1.y = 1.0f;
    pfx->geometry_axis1.z = 0.0f;
    setup_effect_lights(pfx);
    set_pfx_texture(pfx, 0x00140064, KRYPT_TOMBSTONE_TEXTURE + 0x5);
    pfx_texture_animate(pfx, 0x100, 0x20, 0x20, 0x40, 1.0f);
    pfx->texture_anim.mode = 0;
}

static void do_update(PfxVm* pfx) {
    Vec* src_position;
    Vec* dst_position;
    float* dst_f;
    float* src_f;
    int stride_f;
    int position_stride;
    int i;

    dst_f = pfx_get_field(pfx, -2, 0x301);
    src_f = pfx_get_field(pfx, -1, 0x301);
    stride_f = pfx_get_struct_size(pfx, 0x301);
    src_position = pfx_get_field(pfx, -1, 0x100);
    dst_position = pfx_get_field(pfx, -2, 0x100);
    position_stride = pfx_get_struct_size(pfx, 0x100);

    for (i = 0; i < pfx->particles.cursor; i++) {
        *dst_position = *src_position;
        src_position = (Vec*)((char*)src_position + position_stride);
        dst_position = (Vec*)((char*)dst_position + position_stride);
        *dst_f = *src_f;
        src_f = (float*)((char*)src_f + stride_f);
        dst_f = (float*)((char*)dst_f + stride_f);
    }
}

static float update_tombstone_koins(void) {
    PfxVm* pfx;

    pfx = &apfx->vm;
    if (krypt_pdata->tombstone_hud_ticks != 0) {
        set_koin_positions_and_colors(pfx);
        krypt_pdata->tombstone_hud_ticks -= 1;
    } else {
        do_update(pfx);
    }
    return 1.0f;
}

static float update_tombstone_numbers(void) {
    PfxVm* pfx;

    pfx = &apfx->vm;
    if (krypt_pdata->tombstone_hud_ticks != 0) {
        set_number_positions_and_values(pfx);
        krypt_pdata->tombstone_hud_ticks -= 1;
    } else {
        do_update(pfx);
    }
    return 1.0f;
}

static float update_tombstone_letters(void) {
    PfxVm* pfx;

    pfx = &apfx->vm;
    if (krypt_pdata->tombstone_hud_ticks != 0) {
        set_letter_positions_and_values(pfx);
        krypt_pdata->tombstone_hud_ticks -= 1;
    } else {
        do_update(pfx);
    }
    return 1.0f;
}
static float p_play_random_noise(void) {
    static unsigned short number_of_sounds_left = 35;
    unsigned short index;
    unsigned int sound;
    int last_sound;
    float pan;
    unsigned int delay;

    index = randu0(number_of_sounds_left);
    sound = background_sounds[index];
    last_sound = background_sounds[number_of_sounds_left - 1];
    background_sounds[number_of_sounds_left - 1] = background_sounds[index];
    background_sounds[index] = last_sound;
    number_of_sounds_left--;
    if (number_of_sounds_left == 0) {
        number_of_sounds_left = 35;
    }

    pan = sfrand(2.0f);
    delay = randu0(180) + 480;
    pan_snd_req(sound, pan);
    return delay;
}
static void run_krypt_character_script(MkObj* object, unsigned int script_index) {
    struct KryptCharacterAnimProcPdata* animation_pdata;
    MkProc* proc;

    animation_pdata = 0;
    proc = _create_mkproc_generic_bigstack(
        0x8240, KRYPT_PROC_PRIORITY, p_run_character_animation,
        sizeof(struct KryptCharacterAnimProcPdata),
        &animation_pdata);
    if (proc != 0 && animation_pdata != 0) {
        zero_pdata_payload(sizeof(struct KryptCharacterAnimProcPdata),
                           &animation_pdata->hdr);
        animation_pdata->obj = object;
        animation_pdata->obj_instance = object->hdr.instance;
        animation_pdata->script_index = script_index;
        set_process_as_scriptable(proc);
        mk_insert(&object->hdr, &proc->pdata_list_b);
    }
}

static float p_monitor_krypt_characters(void) {
    struct KryptCharacterMonitorPdata* pdata;
    CameraPdata* camera;
    char** character_names;
    unsigned int* character_scripts;
    MkObj* object;
    unsigned int script_row;

    pdata = (struct KryptCharacterMonitorPdata*)pdata_of_proc(aproc);
    camera = get_pdata_of_camera();
    if (camera == 0) {
        return -1.0f;
    }
    if (pdata->elapsed_ticks >= pdata->delay_ticks && camera->flags.pos_done != 0) {
        character_names = get_data_table_by_name("krypt_character_names");
        character_scripts =
            get_data_table_by_name("krypt_character_info_table");
        object = load_krypt_character(
            character_names[randu0(get_row_count_for_table_by_pointer(
                g_game_info.cmdscript, character_names))]);
        script_row = randu0(get_row_count_for_table_by_pointer(
                g_game_info.cmdscript, character_scripts));
        if (object != 0) {
            run_krypt_character_script(object, character_scripts[script_row]);
        }
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();
        while (find_mkproc_pid(0x8240) != 0) {
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
        }
        pdata->delay_ticks = randu0(0x12C) + 0x12C;
        pdata->elapsed_ticks = 0;
    } else {
        pdata->elapsed_ticks++;
    }
    return 1.0f;
}

static void reset_krypt_footstep_index(void) {
    krypt_pdata->footstep_frame_index = 0;
}

static void check_krypt_footsteps(void) {
    AnimPdata* animation;
    MkObj* object;
    float frame_delta;
    float volume;

    animation = krypt_pdata->anim_pdata;
    if (animation->high_frame == 76.0f) {
        frame_delta = animation->frame -
                      (float)footstep_frames[0][krypt_pdata->footstep_frame_index];
        frame_delta = MK_FABS(frame_delta);
        if (frame_delta < animation->step) {
            object = MK_HDR_LIVE(animation->obj, animation->obj_instance);

            volume = get_volume_from_distance(&object->pos.value, 40.0f, 10.0f);
            if (volume) {
                pan_vol_pitch_random_snd_req(
                    KRYPT_SINGLE_FOOTSTEP_SOUND, get_pan_value(&object->pos.value), volume, 1.0f);
            }
        }
        krypt_pdata->footstep_frame_index++;
        if (krypt_pdata->footstep_frame_index >= 2) {
            reset_krypt_footstep_index();
        }
    } else if (animation->high_frame == 43.0f) {
        frame_delta = animation->frame -
                      (float)footstep_frames[1][krypt_pdata->footstep_frame_index];
        frame_delta = MK_FABS(frame_delta);
        if (frame_delta < animation->step) {
            object = MK_HDR_LIVE(animation->obj, animation->obj_instance);

            volume = get_volume_from_distance(&object->pos.value, 40.0f, 10.0f);
            if (volume) {
                pan_vol_pitch_random_snd_req(
                    KRYPT_RUNNING_FOOTSTEP_SOUND, get_pan_value(&object->pos.value), volume, 1.0f);
            }
        }
        krypt_pdata->footstep_frame_index++;
        if (krypt_pdata->footstep_frame_index >= 2) {
            reset_krypt_footstep_index();
        }
    }
}

static float p_krypt_animate(void) {
    if (krypt_pdata->anim_pdata->last_exec_tick != (unsigned int)exec_tick_ctr) {
        advance_anim(krypt_pdata->anim_pdata);
        pose_anim(krypt_pdata->anim_pdata, 1);
        check_krypt_footsteps();
    }
    return 1.0f;
}

static void initialize_krypt_character(MkObj* object) {
    MkSobj* sobj;
    Vec scale = {1.7f, 1.7f, 1.7f};

    obj_create_sobjs(object);
    sobj = obj_first_sobj(object);
    if (sobj != 0) {
        sobj->flags.bit09_4 = 0;
        sobj->flags.true_clip = 0;
    }
    object->flags.airborne = 1;
    object->flags.angular_velocity_enabled = 1;
    object->flags.scale_active = 1;
    build_bones_tbl(object, konquest_human_bones);
    object->flipped_bone_map = &flipped_konquest_human_bones;
    object->flags.launched = 1;
    object->flags.bit09_6 = 1;
    object->ground_colls = monk_ground_colls;
    object->light_flags = 4;
    hide_obj(object);
    object->scale.x = scale.x;
    object->scale.y = scale.y;
    object->scale.z = scale.z;
    krypt_pdata->anim_proc =
        create_mkproc_anim(0x5002, p_krypt_animate, &krypt_pdata->anim_pdata);
    if (krypt_pdata->anim_proc != 0) {
        krypt_pdata->anim_pdata->obj = object;
        krypt_pdata->anim_pdata->obj_instance = object->hdr.instance;
        set_root_and_obj_movement_weights(krypt_pdata->anim_pdata, 0.0f, 1.0f);
        krypt_pdata->anim_pdata->step = 1.0f;
        set_anim_script(
            krypt_pdata->anim_pdata,
            bgnd_animations[0], 0);
    }
}

MkObj* load_krypt_character(char* character_name) {
    MkObj* object;
    char section_name[0x40];

    if (find_mkproc_pid(0x8240) != 0) {
        return 0;
    }
    load_ssf(kon_unique_npcs_file_table);
    sprintf(section_name, "kon_%s.sec", character_name);
    strlwr(section_name);
    load_art_section_by_name(0x140065, section_name);
    object = load_named_model_from_slot(0x140065, "NPC", 0x8312, 0);
    if (object != 0) {
        initialize_krypt_character(object);
        insert_ground_me_mkobj(object);
        insert_fgnd_mkobj(object);
        update_mkobj(object);
    }
    return object;
}

static float p_run_character_animation(void) {
    struct KryptCharacterAnimProcPdata* pdata;
    MkObj* obj;

    pdata = (struct KryptCharacterAnimProcPdata*)pdata_of_proc(aproc);
    if (pdata == 0) {
        return -1.0f;
    }
    cmdscript_setup_execution(g_game_info.cmdscript, pdata->script_index);
    cmdscript_execute(g_game_info.cmdscript);

    obj = MK_HDR_LIVE(pdata->obj, pdata->obj_instance);

    if (obj != 0) {
        if (MK_LIVE(((MkProcLatch*)&krypt_pdata->anim_pdata->proc)->proc, ((MkProcLatch*)&krypt_pdata->anim_pdata->proc)->instance)) {
            if (krypt_pdata->anim_pdata->proc->instance != 0) {
                krypt_pdata->anim_pdata->proc->hdr.typed_vtbl->destroy(&krypt_pdata->anim_pdata->proc->hdr);
            }
            krypt_pdata->anim_pdata->proc = 0;
            krypt_pdata->anim_pdata->proc_instance = 0;
        }
        if (krypt_pdata->anim_pdata->hdr.instance != 0) {
            krypt_pdata->anim_pdata->hdr.typed_vtbl->destroy(&krypt_pdata->anim_pdata->hdr);
        }
        krypt_pdata->anim_pdata = 0;
        krypt_pdata->anim_proc = 0;
    }
    return -1.0f;
}
void set_krypt_character_pos(Vec* position) {
    struct KryptCharacterAnimProcPdata* pdata;
    MkObj* obj;

    pdata = (struct KryptCharacterAnimProcPdata*)pdata_of_proc(aproc);
    if (pdata != 0) {
        obj = MK_HDR_LIVE(pdata->obj, pdata->obj_instance);
        if (obj != 0) {
            obj->flags.pin_animation = 0;
            obj->pos.value.x = position->x;
            obj->pos.value.y = position->y;
            obj->pos.value.z = position->z;
            update_mkobj(obj);
        }
    }
}
void set_krypt_character_angle(float angle) {
    struct KryptCharacterAnimProcPdata* pdata;
    MkObj* obj;

    pdata = (struct KryptCharacterAnimProcPdata*)pdata_of_proc(aproc);
    if (pdata != 0) {
        obj = MK_HDR_LIVE(pdata->obj, pdata->obj_instance);
        if (obj != 0) {
            obj->flags.pin_animation = 0;
            obj->ang.y = angle;
            update_mkobj(obj);
        }
    }
}
void set_krypt_character_previous_root_angle(float angle) {
    struct KryptCharacterAnimProcPdata* pdata;
    MkObj* obj;

    pdata = (struct KryptCharacterAnimProcPdata*)pdata_of_proc(aproc);
    if (pdata != 0) {
        obj = MK_HDR_LIVE(pdata->obj, pdata->obj_instance);
        if (obj != 0) {
            obj->bone_angle_68 = angle;
            update_mkobj(obj);
        }
    }
}
void set_krypt_character_anim_script(
    int animation_id, int flags, float step) {
    reset_krypt_footstep_index();
    set_anim_script(
        krypt_pdata->anim_pdata,
        get_animation(animation_id), flags);
    krypt_pdata->anim_pdata->step = step;
}

void transition_to_krypt_character_anim_script(
    int animation_id, int flags, int step) {
    reset_krypt_footstep_index();
    transition_to_anim_script(krypt_pdata->anim_pdata, get_animation(animation_id), flags, 0.1f);
    krypt_pdata->anim_pdata->step = step;
}

int get_krypt_current_row(void) {
    return krypt_pdata->current_row;
}

int get_krypt_current_column(void) {
    return krypt_pdata->current_column;
}

void* get_krypt_character_obj(void) {
    struct KryptCharacterAnimProcPdata* pdata;
    MkObj* obj;

    pdata = (struct KryptCharacterAnimProcPdata*)pdata_of_proc(aproc);
    if (pdata == 0) {
        return 0;
    }

    obj = MK_HDR_LIVE(pdata->obj, pdata->obj_instance);
    if (obj != 0) {
        return obj;
    }
    return 0;
}

void* get_krypt_anim_pdata(void) {
    return krypt_pdata->anim_pdata;
}
float p_kontent(void) {
    MkProc* proc;

    set_section_memory_scheme(7);
    proc = _create_mkproc_generic_bigstack(0x2001, KRYPT_MODE_PROC_PRIORITY, p_kontent_setup, sizeof(struct KontentPdata),
                                           &kontent_pdata);
    if (proc != 0) {
        return -1.0f;
    }
    gamelogic_jump(0, p_atm_loop);
    return -1.0f;
}

static void load_thumbnail_sections(int category) {
    switch (category) {
    case 2:
        load_art_section(0x150068, &sec_ending_thumbs);
        break;
    default:
        load_art_section(0x150068, &sec_krypt_thumbs);
        break;
    }
}

float p_kontent_setup(void) {
    zero_pdata_payload(sizeof(struct KontentPdata), &kontent_pdata->hdr);
    mode_of_play = 5;
    if (menu_player == 0) {
        kontent_pdata->player_port = g_game_info.plyr0.pad_index;
        set_player_state(&g_game_info.plyr0, 2);
        kontent_pdata->profile = &p1_profile;
        kontent_pdata->profile_common = p1_profile_common;
        winner_for_ending = 0;
    } else {
        kontent_pdata->player_port = g_game_info.plyr1.pad_index;
        set_player_state(&g_game_info.plyr1, 2);
        move_profile_p1_to_p2();
        kontent_pdata->profile = &p2_profile;
        kontent_pdata->profile_common = p2_profile_common;
        winner_for_ending = 1;
    }
    gallery_data_loaded = 0;
    kontent_pdata->category = get_menu_mode_sub_var() - 0x2BE;
    load_ssf(galleryart_file_table);
    load_binary_data(
        &sec_kryptdata, &coffin_data, prize_description_block, &gallery_data_loaded, KONTENT_ITEM_COUNT);
    load_thumbnail_sections(kontent_pdata->category);
    load_ssf(krypt_art_file_table);
    load_screen("common/kontent/kontent_main", 0x140064, 0, 1);
    turn_camera_on();
    turn_controllers_on();
    disable_all_ports_but_me(kontent_pdata->player_port);
    wait_for_screen_close();
    unload_binary_data(&coffin_data, &gallery_data_loaded, prize_description_block);
    gamelogic_jump(6, p_main_menu);
    return -1.0f;
}

int get_number_kontent_items(void) {
    int i;

    kontent_pdata->item_count = 0;
    switch (kontent_pdata->category) {
    case 2:
        for (i = 0; i < PLYR_CHARACTER_COUNT; i++) {
            if (is_mark_as_unlocked(kontent_pdata->profile, 6, i) != 0 &&
                get_ending_thumbnail_name(i) != 0) {
                kontent_pdata->items[kontent_pdata->item_count] = i;
                kontent_pdata->item_count++;
            }
        }
        break;
    case 0:
    case 1:
    case 4:
        for (i = 400; i < KONTENT_ITEM_COUNT; i++) {
            if (matches_category_filter(i) != 0) {
                kontent_pdata->items[kontent_pdata->item_count] = i;
                kontent_pdata->item_count++;
            }
        }
    default:
        for (i = 0; i < 400; i++) {
            if (get_coffin_bit(kontent_pdata->profile_common->coffin_bits, i) != 0 &&
                matches_category_filter(i) != 0) {
                kontent_pdata->items[kontent_pdata->item_count] = i;
                kontent_pdata->item_count++;
            }
        }
        break;
    }
    return kontent_pdata->item_count;
}
static unsigned int get_artid_for_thumbnail(int coffin) {
    if (gallery_data_loaded == 0) {
        return 0;
    }
    if (coffin < 0 || coffin > KONTENT_ITEM_COUNT) {
        return 0;
    }
    return coffin_data[coffin].gallery_art | 0x03E90000;
}

void create_gallery_image_list(GVTexturePair out, int count) {
    int i;
    int coffin;
    unsigned int oid;
    const char* name;

    for (i = 0; i < count; i++) {
        if (kontent_pdata->category == 2) {
            coffin = kontent_pdata->items[i];
            name = get_ending_thumbnail_name(coffin);
            out.colors[i] = load_named_tga_from_slot(0x150068, name);
        } else {
            coffin = kontent_pdata->items[i];
            oid = get_artid_for_thumbnail(coffin);
            out.colors[i] = load_tga(0x150068, oid);
        }
    }
}

void kontent_set_current_selection(int selection) {
    kontent_pdata->current_selection = selection;
}

static int kontent_gallery_movie_tapout(void) {
    scan_switches();
    if (check_switch_edge(kontent_pdata->player_port, 0xB) != 0 ||
        check_switch_edge(kontent_pdata->player_port, 6) != 0) {
        return 1;
    }
    return 0;
}

void start_loading_kontent_image(void) {
    int coffin;
    int type;
    int movie;

    coffin = kontent_pdata->items[kontent_pdata->current_selection];
    if (kontent_pdata->item_count == 0) {
        return;
    }
    eat_switch_edge(kontent_pdata->player_port, 6);
    if (kontent_pdata->category == 2) {
        if (kontent_pdata->current_selection < kontent_pdata->item_count) {
            pause_screen_engine(1);
            run_ending(coffin);
#ifdef VERSION_GQNE5D
            eat_switch_edge(kontent_pdata->player_port, 6);
#endif
            pause_screen_engine(0);
            fade_from_black(8, 1);
        }
        return;
    }

    type = get_prize_category(coffin_data, coffin, gallery_data_loaded, KONTENT_ITEM_COUNT);
    if (type == 5 || type == 9) {
        movie = get_movie_number(coffin_data, coffin, gallery_data_loaded, KONTENT_ITEM_COUNT);
        if (movie != -1) {
            play_movie(movie, kontent_gallery_movie_tapout);
        }
    } else if (kontent_pdata->current_selection < kontent_pdata->item_count) {
        load_ssf(krypt_art_file_table);
        load_pix_section_async(0x150067, coffin_data, coffin, gallery_data_loaded);
        fire_screen_studio_event(0x1FEA, 1);
    }
}
void create_fullscreen_gallery_image_list(GVTexturePair out, int count) {
    int coffin;
    unsigned int oid;
    int i;
    StringObj* text;
    CoffinEntry* entry;

    coffin = kontent_pdata->items[kontent_pdata->current_selection];
    oid = load_pix_section(0x150067, coffin_data, coffin, gallery_data_loaded, 2);
    for (i = 0; i < count; i++) {
        out.colors[i] = load_tga(0x150067, oid + i);
    }

    if (kontent_pdata->category == 0) {
        load_ssf(bio_text_file_table);
        load_string_bank(0x20000, "bio_strings_eng.mko");
        load_ssf(bios_file_table);
        load_art_section(0x11005C, &sec_eu_biofont);
        load_font_in_slot(0x10, 0x11005C, 0x1490001, 0x1490000);
        entry = &coffin_data[coffin];
        text = put_bio_text(entry->unlock_or_movie, entry->kontent_type != 0xD);
        if (text != 0) {
            kontent_pdata->bio_text = text;
            kontent_pdata->bio_text_instance = text->instance;
        }
    }
}

const char* get_coffin_blurb(void) {
    int selection;
    int coffin;

    selection = kontent_pdata->current_selection;
    coffin = kontent_pdata->items[selection];
    if (selection < kontent_pdata->item_count) {
        if (kontent_pdata->category == 2) {
            return global_player_data[coffin].name;
        }
        return get_coffin_prize_description(
            coffin_data, coffin, gallery_data_loaded, KONTENT_ITEM_COUNT);
    }
    return "";
}

char* get_long_coffin_description(void) {
    return get_long_prize_description(
        coffin_data, kontent_pdata->items[kontent_pdata->current_selection], gallery_data_loaded,
        KONTENT_ITEM_COUNT);
}

void get_gallery_page_number_string(char* out) {
    sprintf(out, "%d of %d", kontent_pdata->current_selection / 12 + 1,
            (kontent_pdata->item_count - 1) / 12 + 1);
}

void kill_kontent_bio_text(void) {
    StringObj* text;

    text = MK_LIVE(kontent_pdata->bio_text, kontent_pdata->bio_text_instance);
    if (text != 0) {
        if (text->instance != 0) {
            text->typed_vtbl->destroy(text);
        }
        kontent_pdata->bio_text = 0;
        kontent_pdata->bio_text_instance = 0;
    }
}

void unhide_kontent_bio_text(void) {
    StringObj* text;

    text = MK_LIVE(kontent_pdata->bio_text, kontent_pdata->bio_text_instance);
    if (text != 0) {
        unhide_string_obj(text);
    }
}

void hide_kontent_bio_text(void) {
    StringObj* text;

    text = MK_LIVE(kontent_pdata->bio_text, kontent_pdata->bio_text_instance);
    if (text != 0) {
        hide_string_obj(text);
    }
}
