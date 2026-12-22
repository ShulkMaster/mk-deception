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
#include "runtime/stripped_debug.h"
#include "runtime/utils.h"
#include "gameware/baresour.h"
#include "game/ending.h"
#include "game/latches.h"
#include "game/vect_macros.h"

#ifdef VERSION_GQNE5D
#define KRYPT_PROC_PRIORITY 0x1F
#define KRYPT_MODE_PROC_PRIORITY 0x23
#define KRYPT_SOUND_BASE 0x3B8
#define KRYPT_SINGLE_FOOTSTEP_SOUND 0x2B
#define KRYPT_RUNNING_FOOTSTEP_SOUND 0x2A
#define KRYPT_TOMBSTONE_TEXTURE 0x012A0000
#define KRYPT_DIALOG_PRIORITY 0x4C
#define KRYPT_DIALOG_BUTTON_PRIORITY 0x4B
#define KRYPT_TITLE_Y 0x8A
#define KRYPT_DESCRIPTION_Y 0x87
#define KRYPT_LID_CLOSE_MARGIN 0.08f
#define KRYPT_BIO_FONT 0x10
#define KRYPT_BIO_FONT_ART 0x1490000
#define KRYPT_TITLE_FONT 9
#define KRYPT_DIALOG_FONT 9
#define KRYPT_HUD_TEXT_PRIORITY 0x4D
#define KRYPT_PRIZE_TEXT_PRIORITY 0x4A
#define KRYPT_WALLET_TRIGGER_TEXT "l"
#define KRYPT_USE_KEY_TRIGGER_TEXT "R"
#define KRYPT_DIALOG_PROMPT_SOUND 0x1AA4
#define KRYPT_DIALOG_OK_SOUND 0x1AA8
#define KRYPT_DIALOG_CLOSE_SOUND 0x1AA5
#define KRYPT_USE_KEY_SWITCH 1
#define KRYPT_LABEL_AXIS_X 1.0f
#define KRYPT_OK_PRESSED(port_) (!!check_switch_edge((port_), 6))
#define KRYPT_CANCEL_PRESSED(port_) check_switch_edge((port_), 7)
typedef Vec KryptParticlePosition;
#endif

#ifdef VERSION_SLUS_208_81
#define KRYPT_PROC_PRIORITY 0x1E
#define KRYPT_MODE_PROC_PRIORITY 0x22
#define KRYPT_SOUND_BASE 0x391
#define KRYPT_SINGLE_FOOTSTEP_SOUND 0x28
#define KRYPT_RUNNING_FOOTSTEP_SOUND 0x27
#define KRYPT_TOMBSTONE_TEXTURE 0x012C0000
#define KRYPT_DIALOG_PRIORITY 0x4A
#define KRYPT_DIALOG_BUTTON_PRIORITY 0x49
#define KRYPT_TITLE_Y 0x89
#define KRYPT_DESCRIPTION_Y 0x8A
#define KRYPT_LID_CLOSE_MARGIN 0.07f
#define KRYPT_BIO_FONT 0x12
#define KRYPT_BIO_FONT_ART 0x1480000
#define KRYPT_TITLE_FONT 0xF
#define KRYPT_DIALOG_FONT 0x10
#define KRYPT_HUD_TEXT_PRIORITY 0x4B
#define KRYPT_PRIZE_TEXT_PRIORITY 0x48
#define KRYPT_WALLET_TRIGGER_TEXT "R"
#define KRYPT_USE_KEY_TRIGGER_TEXT "r"
#define KRYPT_DIALOG_PROMPT_SOUND 0x1B6B
#define KRYPT_DIALOG_OK_SOUND 0x1B6F
#define KRYPT_DIALOG_CLOSE_SOUND 0x1B6C
#endif

#if defined(VERSION_SLUS_208_81) && !defined(VERSION_4D570019)
#define KRYPT_USE_KEY_SWITCH 3
#define KRYPT_LABEL_AXIS_X 1.0f
#define KRYPT_OK_PRESSED(port_) (!!check_switch_edge((port_), 6))
#define KRYPT_CANCEL_PRESSED(port_) check_switch_edge((port_), 4)
typedef struct KryptParticlePosition {
    float x;
    float y;
    float z;
    float w;
} KryptParticlePosition;
#endif

#ifdef VERSION_4D570019
#define KRYPT_USE_KEY_SWITCH 1
#define KRYPT_LABEL_AXIS_X -1.0f
#define KRYPT_OK_PRESSED(port_) \
    (check_switch_edge((port_), 6) || check_switch_edge((port_), 0xB))
#define KRYPT_CANCEL_PRESSED(port_) \
    (check_switch_edge((port_), 5) || check_switch_edge((port_), 8))
typedef Vec KryptParticlePosition;
#endif

#define KRYPT_SOUND(index_) (KRYPT_SOUND_BASE + (index_))
#define KRYPT_COUNTING_SOUND KRYPT_SOUND(2)
#define KRYPT_FIRE_POT_SOUND KRYPT_SOUND(0xB)
#define KRYPT_SINGLE_FOOTSTEP_END_SOUND KRYPT_SOUND(0x14)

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
    MkObjRef obj;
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
static int award_sound_table[3] = {KRYPT_SOUND(0xC), KRYPT_SOUND(0xD), KRYPT_SOUND(0xE)};
static int background_sounds[35] = {
    KRYPT_SOUND(0x19), KRYPT_SOUND(0x1A), KRYPT_SOUND(0x1B), KRYPT_SOUND(0x1C), KRYPT_SOUND(0x1D),
    KRYPT_SOUND(0x1E), KRYPT_SOUND(0x1F), KRYPT_SOUND(0x20), KRYPT_SOUND(0x21), KRYPT_SOUND(0x22),
    KRYPT_SOUND(0x23), KRYPT_SOUND(0x24), KRYPT_SOUND(0x25), KRYPT_SOUND(0x26), KRYPT_SOUND(0x27),
    KRYPT_SOUND(0x28), KRYPT_SOUND(0x29), KRYPT_SOUND(0x2A), KRYPT_SOUND(0x2B), KRYPT_SOUND(0x2C),
    KRYPT_SOUND(0x2D), KRYPT_SOUND(0x2E), KRYPT_SOUND(0x2F), KRYPT_SOUND(0x30), KRYPT_SOUND(0x31),
    KRYPT_SOUND(0x32), KRYPT_SOUND(0x33), KRYPT_SOUND(0x34), KRYPT_SOUND(0x35), KRYPT_SOUND(0x36),
    KRYPT_SOUND(0x37), KRYPT_SOUND(0x38), KRYPT_SOUND(0x39), KRYPT_SOUND(0x3A), KRYPT_SOUND(0x3B),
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
static void reset_krypt_footstep_index(void);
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

static const char* get_coffin_prize_description(
    CoffinEntry* entries, int index, int available, int last_index) {
    if (!available) {
        STRIPPED_DEBUG_STATEMENT();
        return 0;
    }
    if (index < 0 || index > last_index) {
        STRIPPED_DEBUG_STATEMENT();
        return 0;
    }
    return entries[index].blurb;
}

static char* get_long_prize_description(
    CoffinEntry* entries, int index, int available, int last_index) {
    if (!available) {
        STRIPPED_DEBUG_STATEMENT();
        return 0;
    }
    if (index < 0 || index > last_index) {
        STRIPPED_DEBUG_STATEMENT();
        return 0;
    }
    return entries[index].long_description;
}

static int get_prize_category(CoffinEntry* entries, int index, int available, int last_index) {
    if (!available) {
        STRIPPED_DEBUG_STATEMENT();
        return -1;
    }
    if (index < 0 || index > last_index) {
        STRIPPED_DEBUG_STATEMENT();
        return -1;
    }
    return entries[index].kontent_type;
}

static int get_movie_number(CoffinEntry* entries, int index, int available, int last_index) {
    if (!available) {
        STRIPPED_DEBUG_STATEMENT();
        return -1;
    }
    if (index < 0 || index > last_index) {
        STRIPPED_DEBUG_STATEMENT();
        return -1;
    }
    if (entries[index].movie_kind == 0x14) {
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
        STRIPPED_DEBUG_STATEMENT();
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

static void set_koin_values(void) {
    StringObj* string_obj = 0;
    char buffer[8];
    int i = 0;

    for (i = 0; i < 6; i++) {
        format_value_to_display(buffer, krypt_pdata->profile_common->koins[i]);
        string_obj = MK_LIVE(krypt_pdata->wallet_text[i].object, krypt_pdata->wallet_text[i].instance);
        if (string_obj != 0) {
            update_string_obj(string_obj, 0, buffer);
        } else {
            string_obj = string_center_xy(
                0x8310, 0, buffer, screen_width / 2 + koin_position_offsets[i], 0x22, KRYPT_DIALOG_BUTTON_PRIORITY);
            MK_LATCH_SET(
                krypt_pdata->wallet_text[i].object,
                krypt_pdata->wallet_text[i].instance,
                string_obj);
        }
    }
}

static void award_koins(void) {
    CoffinEntry* coffin = 0;
    int koin_index;
    int amount;
    unsigned int* koins;
    unsigned int* lifetime_koins;
    int old_koins;

    if (krypt_pdata->award_applied != 0) {
        return;
    }
    coffin = &coffin_data[krypt_pdata->current_row * 20 + krypt_pdata->current_column];
    if (coffin->movie_kind >= 100U) {
        koin_index = coffin->movie_kind - 100;
        amount = coffin->unlock_or_movie;
        koins = krypt_pdata->profile_common->koins;
        lifetime_koins = krypt_pdata->profile_common->lifetime_koins;
        old_koins = koins[koin_index];
        koins[koin_index] += amount;
        lifetime_koins[koin_index] += amount;
        if (!save_profile(menu_player, 2)) {
            koins[koin_index] -= amount;
            lifetime_koins[koin_index] -= amount;
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
            return;
        }
        start_counting_noise();
        display_numerical_change(
            MK_LIVE(krypt_pdata->wallet_text[koin_index].object, krypt_pdata->wallet_text[koin_index].instance),
            0, old_koins, amount, 1, 0x14);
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
    MkProc* proc;
    MkHdr* noise_pdata;

    proc = _create_mkproc_generic_tinystack(
        0x823E, KRYPT_PROC_PRIORITY, p_play_random_noise, sizeof(MkHdr), &noise_pdata);
}

static void start_pfx_tombstone_labeller(void) {
    MkPfx* koin_pfx;
    MkPfx* pfx_letter;
    MkPfx* number_pfx;

    koin_pfx = pfx_create_raw_userdata(0, 0, 0x24, 0x202, 2, (PfxInitCb)init_tombstone_koins, 0x823B,
                            update_tombstone_koins, (void**)&krypt_pdata->pfx_koins);
    krypt_pdata->pfx_koins->flag_bits.visible = 1;
    pfx_letter = pfx_create_raw_userdata(0, 0, 0x48, 0x202, 2, (PfxInitCb)init_tombstone_letters, 0x823C,
                            update_tombstone_letters, (void**)&krypt_pdata->pfx_letters);
    krypt_pdata->pfx_letters->flag_bits.visible = 1;
    number_pfx = pfx_create_raw_userdata(0, 0, 0x90, 0x202, 2, (PfxInitCb)init_tombstone_numbers, 0x823D,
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
    MkProc* proc = 0;
    struct KryptCharacterMonitorPdata* monitor_pdata = 0;

    proc = _create_mkproc_generic_bigstack(
        0x8241, KRYPT_PROC_PRIORITY, p_monitor_krypt_characters,
        sizeof(struct KryptCharacterMonitorPdata), &monitor_pdata);
    if (proc != 0 && monitor_pdata != 0) {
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
#ifdef VERSION_GQNE5D
    load_font(9);
#endif
#ifdef VERSION_SLUS_208_81
    load_font(0xF);
    load_font(0x10);
#endif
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

    reset_krypt_footstep_index();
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
    int column;
    int row;

    row = coffin / 20;
    column = coffin % 20;
    sprintf(letters, "%c%c", row + 'A', column + 'A');
}

static int coffin_already_opened(int row, int column) {
    int coffin;

    coffin = row * 20 + column;
    return coffin_n_already_opened(coffin);
}

static int get_konquest_key_bit(int cost) {
    if (cost > krypt_pdata->konquest_key_max) {
        STRIPPED_DEBUG_STATEMENT();
        return -1;
    }
    return krypt_pdata->konquest_key_table[cost] - krypt_pdata->konquest_key_table[0] - 1;
}

static int scan_for_next_available_key_coffin(void) {
    int key_bit;
    int index;

    for (index = 1; index < 400; index++) {
        if (coffin_data[index].prize_kind == 6) {
            key_bit = get_konquest_key_bit(coffin_data[index].cost);
            if (get_u8_bit(krypt_pdata->profile_konquest->inventory_bits,
                           krypt_pdata->konquest_key_bit_count, key_bit) != 0) {
                if (coffin_n_already_opened(index) == 0) {
                    return index;
                }
            }
        }
    }
    return 0;
}

static void update_use_key_string(void) {
    StringObj* right_text;
    const char* use_key_label;
    char use_key_letters[4];
    char text[32];

    right_text = MK_LIVE(krypt_pdata->use_key_string.object, krypt_pdata->use_key_string.instance);

    krypt_pdata->available_key_coffin = scan_for_next_available_key_coffin();
    if (krypt_pdata->available_key_coffin != 0) {
        use_key_label = get_string_by_id(0x20012);
        get_coffin_letters(krypt_pdata->available_key_coffin, use_key_letters);
        sprintf(text, "%s %s", use_key_label, use_key_letters);
        update_string_obj(right_text, 0, text);
    }
}

static void init_konquest_keys(void) {
    krypt_pdata->konquest_key_table = get_data_table_by_name("konquest_keys");
    if (krypt_pdata->konquest_key_table == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return;
    }
    krypt_pdata->konquest_key_max = get_row_count_for_table_by_pointer(
        g_game_info.cmdscript, krypt_pdata->konquest_key_table);
    krypt_pdata->konquest_key_bit_count =
        krypt_pdata->konquest_key_table[krypt_pdata->konquest_key_max - 1] -
        krypt_pdata->konquest_key_table[0] - 1;
    krypt_pdata->konquest_key_max -= 2;

    krypt_pdata->available_key_coffin = scan_for_next_available_key_coffin();
}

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
    const MkFileEntry* file = 0;
    int entries_read;
    int strings_result;
    int file_size;
    int table_size;
    size_t string_bytes;
    int i;

    if (*loaded != 0) {
        return 1;
    } else {
        file = mk_file_open_language(file_info, "rb", (void*)1);
        if (file == 0) {
            STRIPPED_DEBUG_STATEMENT();
            return 0;
        }

        file_size = mk_file_length(file);
        table_size = entry_count * sizeof(CoffinEntry);
        string_bytes = file_size - table_size;
        strings = get_mem(string_bytes);
        if (strings == 0) {
            STRIPPED_DEBUG_STATEMENT();
            return 0;
        }

        *entries = get_mem(entry_count * sizeof(CoffinEntry));
        if (*entries == 0) {
            STRIPPED_DEBUG_STATEMENT();
            return 0;
        }

        entries_read = mk_file_read(*entries, sizeof(CoffinEntry), entry_count, file);
        strings_result = mk_file_read(strings, 1, string_bytes, file);
        mk_file_close(file);

        for (i = 0; i < entry_count; i++) {
            (*entries)[i].blurb = strings + (unsigned int)(*entries)[i].blurb;
            (*entries)[i].long_description =
                strings + (unsigned int)(*entries)[i].long_description;
        }

        *loaded = 1;
        return 1;
    }
}
int load_pix_section(
    int slot, const CoffinEntry* entries, int index, int enabled, int flags) {
    MkFileInfo* section;
    int section_index;
    int art_id;

    if (enabled == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return 0;
    }

    section_index = entries[index].gallery_art;
    section = get_mk_file_info_from_current_ssf(section_index);
    if (is_section_loading_or_loaded(slot, section) == 0) {
        unload_section_slot(slot);
    }
    load_art_section(slot, section);
    art_id = ((section_index + 0x3EA) << 16) | flags;
    return art_id;
}

static void load_pix_section_async(
    int slot, const CoffinEntry* entries, int index, int enabled) {
    int section_index;
    MkFileInfo* section;

    if (enabled == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return;
    }
    section_index = entries[index].gallery_art;
    section = get_mk_file_info_from_current_ssf(section_index);
    unload_section_slot(slot);
    load_art_section_async(slot, section);
}

static float p_follow_camera(void) {
    MkObj* camera;
    MkxRpLight* pdata;
    MkObj* obj;

    camera = MK_LIVE(camera_item.obj, camera_item.instance);

    pdata = (MkxRpLight*)pdata_of_proc(aproc);
    if (pdata == 0) {
        return -1.0f;
    }

    obj = MK_LIVE(pdata->object.obj, pdata->object.instance);

    if (obj == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return -1.0f;
    }

    if (pdata != 0 && obj != 0 && camera != 0) {
        GX_VECT_COPY(&obj->pos.value, &camera->pos.value);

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

struct KryptFogPdata {
    MkHdr hdr;
    MkSobj* fog;
    unsigned int fog_instance;
};

static float p_fog_follow_camera(void) {
    MkObj* camera;
    struct KryptFogPdata* pdata;
    MkSobj* fog_sobj;

    pdata = (struct KryptFogPdata*)pdata_of_proc(aproc);
    camera = MK_LIVE(camera_item.obj, camera_item.instance);

    if (pdata != 0 && camera != 0) {
        fog_sobj = MK_LIVE(pdata->fog, pdata->fog_instance);
        if (fog_sobj != 0) {
            fog_sobj->pos.z = camera->pos.value.z;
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
        GX_VECT_COPY(&krypt_pdata->fire_pot_sounds[i]->pos, &pots->pebbles[i].matrix.pos);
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
    MkProc* proc = 0;
    struct KryptFogPdata* fog_pdata = 0;

    proc = _create_mkproc_generic_tinystack(
        0x823a, KRYPT_PROC_PRIORITY, p_fog_follow_camera, sizeof(*fog_pdata), &fog_pdata);
    if (proc != 0 && fog_pdata != 0) {
        MK_LATCH_SET(fog_pdata->fog, fog_pdata->fog_instance, sobj);
    }
}

void setup_tombstones(void) {
    MkSobj* sobj;
    MkSobj* sobj_b;
    int i;
    int row;
    int tombstone_column;

    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x15);
    if (sobj != 0) {
        sobj->flags.bit09_4 = 1;
        krypt_pdata->pebble_wall_a = create_pebble_userdata(sobj, 5, 0);
        for (i = 0; i < 5; i++) {
            krypt_pdata->pebble_wall_a->pebbles[i].matrix.pos.z = 50.0f - i * 4.0f * 5.0f;
        }
    }

    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x16);
    if (sobj != 0) {
        sobj->flags.bit09_4 = 1;
        krypt_pdata->pebble_wall_b = create_pebble_userdata(sobj, 5, 0);
        for (i = 0; i < 5; i++) {
            krypt_pdata->pebble_wall_b->pebbles[i].matrix.pos.z = 45.0f - i * 4.0f * 5.0f;
        }
    }

    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x17);
    if (sobj != 0) {
        sobj->flags.bit09_4 = 1;
        krypt_pdata->pebble_wall_c = create_pebble_userdata(sobj, 5, 0);
        for (i = 0; i < 5; i++) {
            krypt_pdata->pebble_wall_c->pebbles[i].matrix.pos.z = 40.0f - i * 4.0f * 5.0f;
        }
    }

    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x18);
    if (sobj != 0) {
        sobj->flags.bit09_4 = 1;
        krypt_pdata->pebble_wall_d = create_pebble_userdata(sobj, 5, 0);
        for (i = 0; i < 5; i++) {
            krypt_pdata->pebble_wall_d->pebbles[i].matrix.pos.z = 35.0f - i * 4.0f * 5.0f;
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
                row = (i / 3 + 1) * 4 - 1;
                tombstone_column = (i % 3 + 1) * 5 - 1;
                get_row_and_column_position(
                    row, tombstone_column, (Vec*)&krypt_pdata->pebble_grid_a->pebbles[i].matrix.pos);
                GX_VECT_COPY(&krypt_pdata->pebble_grid_b->pebbles[i].matrix.pos, &krypt_pdata->pebble_grid_a->pebbles[i].matrix.pos);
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
    int pattern_column = col % 4;

    return tombstone_pattern[pattern_row][pattern_column];
}

void set_pebble_positions_for_row(int start_row, int start_col, int columns, Vec* origin) {
    int row = start_row;
    int coffin_idx;
    int cur_column = start_col;
    PebbleData* pebble = 0;
    Vec coffin_lid_offset = {0.0f, 0.0f, 1.75f};
    RwV3d* pos = 0;
    int count = 0;
    int tombstone_type;

    for (coffin_idx = 0; coffin_idx < columns; coffin_idx++) {
        tombstone_type = get_tombstone_type(row, cur_column);
        switch (tombstone_type) {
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
            count = pebble->count;
            pos = &pebble->pebbles[count].matrix.pos;
            if (pos == 0) {
                STRIPPED_DEBUG_STATEMENT();
                return;
            }
            pos->x = coffin_idx * 3.0f + origin->x;
            pos->y = 0.0f;
            pos->z = origin->z;
            pebble->count++;
        }
        if (coffin_already_opened(row, cur_column)) {
            pebble = krypt_pdata->lid_open_pebbles;
        } else {
            pebble = krypt_pdata->lid_closed_pebbles;
        }
        if (pebble != 0) {
            count = pebble->count;
            GX_VECT_ADD(&pebble->pebbles[count].matrix.pos, pos, &coffin_lid_offset);
            pebble->pebbles[count].matrix.pos.y = 0.0f;
            pebble->count++;
        }
        cur_column++;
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
    int key_bit;
    unsigned int* koins;
    unsigned int* spent_koins;
    int old_koins;

    if (koin_type == 6) {
        key_bit = get_konquest_key_bit(amount);
        if (key_bit < 0) {
            return 0;
        }
        set_u8_bit(krypt_pdata->profile_konquest->inventory_bits,
                   krypt_pdata->konquest_key_bit_count, key_bit, 0);
        if (save_profile(menu_player, 2) == 0) {
            set_u8_bit(krypt_pdata->profile_konquest->inventory_bits,
                       krypt_pdata->konquest_key_bit_count, key_bit, 1);
            return 0;
        }
        update_use_key_string();
        snd_req(KRYPT_SOUND(0xA));
        _mkproc_sleep_ticks = 60.0f;
        aproc->vtbl->sleep();
        return 1;
    }

    koins = krypt_pdata->profile_common->koins;
    spent_koins = krypt_pdata->profile_common->spent_koins;
    old_koins = koins[koin_type];
    koins[koin_type] -= amount;
    spent_koins[koin_type] += amount;
    if (save_profile(menu_player, 2) == 0) {
        koins[koin_type] += amount;
        spent_koins[koin_type] -= amount;
        return 0;
    }

    start_counting_noise();
    display_numerical_change(
        MK_LIVE(krypt_pdata->wallet_text[koin_type].object, krypt_pdata->wallet_text[koin_type].instance),
        0, old_koins, -amount, 1, 0x14);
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
    MkProc* proc = 0;
    MkHdr* pdata = 0;

    proc = _create_mkproc_generic_tinystack(0x8242, KRYPT_PROC_PRIORITY, p_single_move_footstep_proc, sizeof(MkHdr), &pdata);
}

static float p_running_footstep_proc(void) {
    while (1) {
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
    MkProc* proc = 0;
    MkHdr* pdata = 0;

    if (find_mkproc_pid(0x8243) != 0 || krypt_pdata->move_blocked != 0) {
        return;
    }
    proc = _create_mkproc_generic_tinystack(0x8243, KRYPT_PROC_PRIORITY, p_running_footstep_proc, sizeof(MkHdr), &pdata);
}

static void stop_running_footstep_process(void) {
    destroy_mkprocs_pid(0x8243);
    if (!find_mkproc_pid(0x8242) && !krypt_pdata->move_blocked) {
        play_single_move_footsteps();
    }
}
static int do_dialog(int dialog_type) {
    int result = 0;
    ScreenObj* dialog_left = 0;
    ScreenObj* dialog_right = 0;
    ScreenObj* dialog_bottom = 0;
    StringObj* message = 0;
    ScreenObj* yes_button = 0;
    ScreenObj* no_button = 0;
    ScreenObj* ok_button = 0;
    ScreenObj* open_button;
    ScreenObj* exit_button;
    const char* string;

    open_button = MK_LIVE(krypt_pdata->open_button.object, krypt_pdata->open_button.instance);
    exit_button = MK_LIVE(krypt_pdata->exit_button.object, krypt_pdata->exit_button.instance);
    string = 0;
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
        yes_button->x = dialog_left->x + 0x180 - yes_button->pfx2d->tex_w - 0x1D;
        yes_button->y = dialog_left->y - 3;
        no_button = load_named_2d_pfxobj(0x140066, 0x830F, "NO_BUTTON", 0, KRYPT_DIALOG_BUTTON_PRIORITY);
        no_button->x = dialog_left->x + 0x1C;
        no_button->y = dialog_left->y - 3;
        string = get_string_by_id(0x20018);
        snd_req(KRYPT_DIALOG_PROMPT_SOUND);
        break;
    case 1:
        ok_button = load_named_2d_pfxobj(0x140066, 0x830F, "OK_BUTTON", 0, KRYPT_DIALOG_BUTTON_PRIORITY);
        if (ok_button != 0) {
            ok_button->x = dialog_left->x + 0x180 - ok_button->pfx2d->tex_w - 0x1D;
            ok_button->y = dialog_left->y - 3;
        }
        string = get_string_by_id(0x20019);
        snd_req(KRYPT_DIALOG_OK_SOUND);
        break;
    case 2:
        ok_button = load_named_2d_pfxobj(0x140066, 0x830F, "OK_BUTTON", 0, KRYPT_DIALOG_BUTTON_PRIORITY);
        if (ok_button != 0) {
            ok_button->x = dialog_left->x + 0x180 - ok_button->pfx2d->tex_w - 0x1D;
            ok_button->y = dialog_left->y - 3;
        }
        string = get_string_by_id(0x2001A);
        snd_req(KRYPT_DIALOG_OK_SOUND);
        break;
    }
    message = create_wrapped_string(
        0x8310, load_font(KRYPT_DIALOG_FONT), string, screen_width / 2 - 0x96,
        dialog_left->y + 0x5A, 0x12C, 0, 1, 0);
    if (message != 0) {
        message->priority = KRYPT_DIALOG_BUTTON_PRIORITY;
        insert_2d_obj((ScreenObj*)message);
    }
    hide_screen_obj(open_button);
    hide_screen_obj(exit_button);

    while (1) {
        if (KRYPT_OK_PRESSED(krypt_pdata->player_port)) {
            if (dialog_type == 0) {
                snd_req(KRYPT_DIALOG_CLOSE_SOUND);
            } else {
                snd_req(KRYPT_DIALOG_CLOSE_SOUND);
                unhide_screen_obj(open_button);
                unhide_screen_obj(exit_button);
            }
            result = 1;
            eat_switch_edge(krypt_pdata->player_port, 6);
            eat_switch_edge(krypt_pdata->player_port, 0xB);
            break;
        }
        if (KRYPT_CANCEL_PRESSED(krypt_pdata->player_port)) {
            if (dialog_type == 0) {
                result = 0;
                unhide_screen_obj(open_button);
                unhide_screen_obj(exit_button);
                break;
            }
            eat_switch_edge(krypt_pdata->player_port, 5);
#ifdef VERSION_GQNE5D
            eat_switch_edge(krypt_pdata->player_port, 7);
#endif
            eat_switch_edge(krypt_pdata->player_port, 4);
            eat_switch_edge(krypt_pdata->player_port, 8);
        }
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();
    }

    if (dialog_left->hdr.instance != 0) dialog_left->hdr.vtbl->destroy(&dialog_left->hdr);
    if (dialog_right->hdr.instance != 0) dialog_right->hdr.vtbl->destroy(&dialog_right->hdr);
    if (dialog_bottom != 0 && dialog_bottom->hdr.instance != 0)
        dialog_bottom->hdr.vtbl->destroy(&dialog_bottom->hdr);
    if (message->hdr.instance != 0) message->hdr.vtbl->destroy(&message->hdr);
    if (yes_button != 0 && yes_button->hdr.instance != 0)
        yes_button->hdr.vtbl->destroy(&yes_button->hdr);
    if (no_button != 0 && no_button->hdr.instance != 0)
        no_button->hdr.vtbl->destroy(&no_button->hdr);
    if (ok_button != 0 && ok_button->hdr.instance != 0)
        ok_button->hdr.vtbl->destroy(&ok_button->hdr);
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

    index = krypt_pdata->current_column + krypt_pdata->current_row * 20;
    set_coffin_bit(krypt_pdata->profile_common->coffin_bits, index, 0);
    if (coffin_data[index].movie_kind > 0 && coffin_data[index].movie_kind < 20) {
        mark_as_locked(krypt_pdata->player_profile,
                       coffin_data[index].movie_kind, coffin_data[index].unlock_or_movie);
    }
}

static void mark_coffin_as_opened(void) {
    int index;

    index = krypt_pdata->current_column + krypt_pdata->current_row * 20;
    set_coffin_bit(krypt_pdata->profile_common->coffin_bits, index, 1);
    if (coffin_data[index].movie_kind > 0 && coffin_data[index].movie_kind < 20) {
        mark_as_unlocked(krypt_pdata->player_profile,
                         coffin_data[index].movie_kind, coffin_data[index].unlock_or_movie);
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
    snd_req(KRYPT_SOUND(9));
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
    ScreenObj* open_button_obj;
    ScreenObj* exit_button_obj;
    int cost;
    int cost_kind;
    int sound_num;
    CameraPdata* cam_pdata;

    cam_pdata = get_pdata_of_camera();
    if (cam_pdata != 0) {
    if (right_button_down != 0) {
        if (check_switch(krypt_pdata->player_port, 0xD) != 0) {
            if (++counter > 30) {
                counter = 25;
                move_right(cam_pdata);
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
            if (++counter > 30) {
                counter = 25;
                move_left(cam_pdata);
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
            if (++counter > 30) {
                counter = 25;
                move_forward(cam_pdata);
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
            if (++counter > 30) {
                counter = 25;
                move_backward(cam_pdata);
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
        move_right(cam_pdata);
        play_single_move_footsteps();
    } else if (check_switch_edge(krypt_pdata->player_port, 0xF) != 0) {
        left_button_down = 1;
        move_left(cam_pdata);
        play_single_move_footsteps();
    } else if (check_switch_edge(krypt_pdata->player_port, 0xC) != 0) {
        up_button_down = 1;
        move_forward(cam_pdata);
        play_single_move_footsteps();
    } else if (check_switch_edge(krypt_pdata->player_port, 0xE) != 0) {
        down_button_down = 1;
        move_backward(cam_pdata);
        play_single_move_footsteps();
    } else if (KRYPT_OK_PRESSED(krypt_pdata->player_port)) {
        cost = coffin_data[krypt_pdata->current_row * 20 + krypt_pdata->current_column].cost;
        cost_kind = coffin_data[krypt_pdata->current_row * 20 + krypt_pdata->current_column].prize_kind;
#ifdef VERSION_GQNE5D
        if (coffin_already_opened(krypt_pdata->current_row, krypt_pdata->current_column)) {
            snd_req(KRYPT_DIALOG_OK_SOUND);
        } else
#endif
        if (can_afford(krypt_pdata->profile_common->koins, cost, cost_kind) != 0) {
            krypt_pdata->award_applied = 0;
#ifdef VERSION_SLUS_208_81
            if (coffin_already_opened(krypt_pdata->current_row, krypt_pdata->current_column)) {
                krypt_pdata->award_applied = 1;
            }
#endif
            if (do_dialog(0) != 0) {
                load_ssf(krypt_art_file_table);
                load_pix_section_async(
                    0x150067, coffin_data, krypt_pdata->current_row * 20 + krypt_pdata->current_column,
                    krypt_data_loaded);
                mark_coffin_as_opened();
                if (deduct_koins(cost, cost_kind) != 0) {
                    aproc->vtbl->jump_sleep(p_move_camera_and_open_coffin, 0.0f);
                    return 0.0f;
                }
                open_button_obj = MK_LIVE(krypt_pdata->open_button.object, krypt_pdata->open_button.instance);
                exit_button_obj = MK_LIVE(krypt_pdata->exit_button.object, krypt_pdata->exit_button.instance);
                if (krypt_pdata->award_applied == 0) {
                    mark_coffin_as_unopened();
                }
                snd_req(KRYPT_DIALOG_PROMPT_SOUND);
                if (open_button_obj != 0) unhide_screen_obj(open_button_obj);
                if (exit_button_obj != 0) unhide_screen_obj(exit_button_obj);
                return 0.0f;
            }
        } else {
            if (cost_kind == 6) {
                do_dialog(2);
            } else {
                do_dialog(1);
            }
        }
    } else if (KRYPT_CANCEL_PRESSED(krypt_pdata->player_port)) {
        for (sound_num = 0; sound_num < 6; sound_num++) {
            if (krypt_pdata->fire_pot_sounds[sound_num] != 0) {
                if (krypt_pdata->fire_pot_sounds[sound_num]->hdr.instance != 0) {
                    krypt_pdata->fire_pot_sounds[sound_num]->hdr.vtbl->destroy(&krypt_pdata->fire_pot_sounds[sound_num]->hdr);
                }
                krypt_pdata->fire_pot_sounds[sound_num] = 0;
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
            snd_req(KRYPT_SOUND(0));
        }
        move_wallet(6);
    } else if (krypt_pdata->wallet_open_ticks != 0) {
        krypt_pdata->wallet_open_ticks--;
    } else {
        if (krypt_pdata->wallet_open != 0) {
            krypt_pdata->wallet_open = 0;
            snd_req(KRYPT_SOUND(1));
        }
        move_wallet(-6);
    }
    if (check_switch_edge(krypt_pdata->player_port, KRYPT_USE_KEY_SWITCH) != 0 &&
        krypt_pdata->available_key_coffin != 0) {
        set_camera_position_for_coffin(krypt_pdata->available_key_coffin, &cam_pdata->target_pos);
    }
    }
    return 1.0f;
}

static void move_coffin_to_position(Vec* position) {
    MkSobj* coffin = 0;
    Vec offset = {-0.582f, -0.503f, 1.4008f};

    coffin = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x3C);
    if (coffin != 0) {
        GX_VECT_ADD(&coffin->pos, position, &offset);
    }
}
static void start_opening_coffin_effects(Vec* origin) {
    Vec emitter_offsets[5] = {
        {-0.1f, 0.0f, 0.8f},
        {-0.1f, 0.0f, 2.2f},
        {0.0f, 0.0f, 2.5f},
        {0.1f, 0.0f, 2.2f},
        {0.1f, 0.0f, 0.8f},
    };
    float emitter_angles[5] = {-1.5707964f, -1.5707964f, 0.0f, 1.5707964f, 1.5707964f};
    Vec dust_offset = {0.0f, 0.25f, 2.0f};
    Vec dust_origin = {0.0f, 0.0f, 0.0f};
    MkObj* object = 0;
    int emitter;
    MkPfx* pfx = 0;
    int emitter_id = 0;
    int i;
    int handle;

    handle = fx_by_owner("dirt_fountain", 4);
    fx_reset(handle);
    fx_set(handle, 0x204, 0.0f);
    for (i = 0; i < 5; i++) {
        object = get_mkobj_frame(0x8311, 0);
        if (object != 0) {
            GX_VECT_ADD(&object->pos.value, origin, &emitter_offsets[i]);
            object->ang.value.y = emitter_angles[i];
            insert_particle_mkobj(object);
            update_mkobj(object != 0 ? as_mkhdr(&object->hdr) : 0);
            emitter = fx_next_emitter(handle);
            pfx = pfx_from_emitter(emitter);
            if (pfx == 0) {
                return;
            }
            emitter_id = emitter_id_from_handle(emitter);
            pfx_bind_emitter_num_to_obj(pfx, object, 0, emitter_id);
            fx_restart_emit(emitter);
        }
    }
    handle = fx_by_owner("coffin_dust_pfx", 4);
    fx_reset(handle);
    GX_VECT_ADD(&dust_origin, origin, &dust_offset);
    fx_set_param_v3(handle, 0x202, dust_origin.x, dust_origin.y, dust_origin.z);
    fx_restart_emit(handle);
}

static void start_closing_coffin_effects(Vec* origin) {
    Vec dust_offset = {0.0f, 0.25f, 2.0f};
    Vec effect_position = {0.0f, 0.0f, 0.0f};
    int handle;

    handle = fx_by_owner("coffin_dust_pfx", 4);
    fx_reset(handle);
    GX_VECT_ADD(&effect_position, origin, &dust_offset);
    fx_set_param_v3(
        handle, 0x202, effect_position.x, effect_position.y,
        effect_position.z);
    fx_restart_emit(handle);

    handle = fx_by_owner("dirt_fountain", 4);
    if (handle != 0) {
        fx_set(handle, 0x204, 1.0f);
    }
}
void move_picture_to_camera(ScreenObjLatch* picture_latch) {
    ScreenObj* picture;

    picture = MK_LIVE(picture_latch->object, picture_latch->instance);
    unhide_screen_obj(picture);
    picture->scale.x = 0.1f;
    picture->scale.y = 0.1f;
    picture->x = screen_width / 2;
    picture->y = screen_height / 2;
    while (picture->scale.x < 2.0f) {
        picture->scale.x += 0.1f;
        picture->scale.y += 0.1f;
        picture->x = screen_width / 2 -
            (int)(picture->scale.x * 256.0f / 2.0f);
        picture->y = screen_height / 2 -
            (int)(picture->scale.y * 256.0f / 2.0f);
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();
    }
    hide_screen_obj(picture);
    picture->scale.x = 1.0f;
    picture->scale.y = 1.0f;
}
static void show_coffin_pic(void) {
    ScreenObj* picture_top_obj;
    ScreenObj* picture_left_obj;
    ScreenObj* picture_right_obj;
    ScreenObj* picture_bottom_obj;
    unsigned int coffin_oid;

    picture_top_obj = MK_LIVE(krypt_pdata->award_notice_top.object, krypt_pdata->award_notice_top.instance);
    picture_left_obj = MK_LIVE(krypt_pdata->award_notice_left.object, krypt_pdata->award_notice_left.instance);
    picture_right_obj = MK_LIVE(krypt_pdata->award_notice_right.object, krypt_pdata->award_notice_right.instance);
    picture_bottom_obj = MK_LIVE(krypt_pdata->award_notice_bottom.object, krypt_pdata->award_notice_bottom.instance);
    unhide_screen_obj(picture_top_obj);
    unhide_screen_obj(picture_left_obj);
    unhide_screen_obj(picture_right_obj);
    unhide_screen_obj(picture_bottom_obj);
    if (krypt_pdata->award_image_left == 0) {
        load_ssf(krypt_art_file_table);
        coffin_oid = load_pix_section(0x150067, coffin_data, krypt_pdata->current_column + krypt_pdata->current_row * 20,
            krypt_data_loaded, 0);
        krypt_pdata->award_image_left = load_2d_pfxobj_xy(
            0x150067, 0x830F, coffin_oid, 0,
            screen_width / 2 - 0xC0, screen_height / 2 - 0x80, KRYPT_DIALOG_PRIORITY);
        krypt_pdata->award_image_right = load_2d_pfxobj_xy(
            0x150067, 0x830F, (coffin_oid + 1), 0,
            screen_width / 2 + 0x40, screen_height / 2 - 0x80, KRYPT_DIALOG_PRIORITY);
    }
}

static void hide_coffin_pic(void) {
    ScreenObj* picture_top_obj;
    ScreenObj* picture_left_obj;
    ScreenObj* picture_right_obj;
    ScreenObj* picture_bottom_obj;

    picture_top_obj = MK_LIVE(krypt_pdata->award_notice_top.object, krypt_pdata->award_notice_top.instance);
    picture_left_obj = MK_LIVE(krypt_pdata->award_notice_left.object, krypt_pdata->award_notice_left.instance);
    picture_right_obj = MK_LIVE(krypt_pdata->award_notice_right.object, krypt_pdata->award_notice_right.instance);
    picture_bottom_obj = MK_LIVE(krypt_pdata->award_notice_bottom.object, krypt_pdata->award_notice_bottom.instance);
    hide_screen_obj(picture_top_obj);
    hide_screen_obj(picture_left_obj);
    hide_screen_obj(picture_right_obj);
    hide_screen_obj(picture_bottom_obj);
    hide_screen_obj(krypt_pdata->award_image_left);
    if (krypt_pdata->award_image_left->hdr.instance != 0) {
        krypt_pdata->award_image_left->hdr.vtbl->destroy(&krypt_pdata->award_image_left->hdr);
    }
    krypt_pdata->award_image_left = 0;
    hide_screen_obj(krypt_pdata->award_image_right);
    if (krypt_pdata->award_image_right->hdr.instance != 0) {
        krypt_pdata->award_image_right->hdr.vtbl->destroy(&krypt_pdata->award_image_right->hdr);
    }
    krypt_pdata->award_image_right = 0;
}

void display_prize_description(CoffinEntry* entries, int index, int last_index, int available,
                               unsigned int string_bank, int priority) {
    const char* title;
    char* blurb = 0;
    StringObj* description_obj = 0;

    title = get_string_by_id(string_bank | get_prize_category(entries, index, available, last_index));
    string_center_xy(
        0xA00F, KRYPT_TITLE_FONT, title, screen_width / 2,
        screen_height / 2 + KRYPT_TITLE_Y, priority);
    blurb = (char*)get_coffin_prize_description(entries, index, available, last_index);
#ifdef VERSION_GQNE5D
    if (entries[index].kontent_type == 0xC &&
        (get_language() == 0 || get_language() == 5)) {
        char* separator = strchr(blurb, ':');
        if (separator != 0) *separator = '\n';
    }
#endif
#ifdef VERSION_SLUS_208_81
    if (entries[index].kontent_type == 0xC) {
        blurb[0x13] = '\n';
    }
#endif
    if (blurb != 0) {
        description_obj = create_wrapped_string(
            0xA00F, load_font(KRYPT_DIALOG_FONT), blurb, screen_width / 2 - 0xC0,
            screen_height / 2 - KRYPT_DESCRIPTION_Y, 0x180, 0, 1, 0);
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
    MkProc* proc = 0;
    struct KryptFogFadePdata* pdata = 0;

    proc = _create_mkproc_generic_tinystack(
        0x823F, KRYPT_PROC_PRIORITY, p_fade_fog, sizeof(struct KryptFogFadePdata), &pdata);
    if (proc != 0 && pdata != 0) {
        pdata->alpha_step = alpha_step;
    }
}

static float p_fade_fog(void) {
    struct KryptFogFadePdata* pdata;
    MkSobj* sobj;
    unsigned int alpha;
    int step;

    pdata = (struct KryptFogFadePdata*)pdata_of_proc(aproc);
    sobj = 0;
    if (pdata == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return -1.0f;
    }

    step = pdata->alpha_step;
    sobj = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x46);
    if (sobj != 0) {
        if (step < 0) {
            alpha = 0xFF;
        } else {
            alpha = 0;
        }

        while (alpha >= 0 && alpha <= 0xFF) {
            obj_set_sobj_alpha(g_game_info.bgnd_obj, 0x46, alpha);
            alpha += step;
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
        }
    }

    return -1.0f;
}

static void play_award_sound(void) {
    int sound_index;

    sound_index = coffin_data[krypt_pdata->current_row * 20 + krypt_pdata->current_column].award_sound_index;
    snd_req(award_sound_table[sound_index]);
}

static void push_coffin_out_of_ground(void) {
    MkSobj* coffin = 0;

    coffin = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x3C);
    if (coffin != 0) {
        snd_req(KRYPT_SOUND(3));
        snd_req(KRYPT_SOUND(4));
        coffin->pos_vel.y = 0.02f;
        while (coffin->pos.y < 0.5f) {
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
        }
        coffin->pos_vel.y = 0.0f;
    }
}

static void open_coffin(void) {
    MkSobj* lid = 0;

    lid = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x3D);
    if (lid != 0) {
        snd_req(KRYPT_SOUND(5));
        lid->ang_vel.z = 0.06f;
        while (lid->ang.z < 2.3561945f) {
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
        }
        lid->ang_vel.z = 0.0f;
    }
}

static void close_coffin(void) {
    MkSobj* lid = 0;

    lid = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x3D);
    if (lid != 0) {
        snd_req(KRYPT_SOUND(6));
        lid->ang_vel.z = -0.06f;
        while (lid->ang.z - KRYPT_LID_CLOSE_MARGIN > 0.0f) {
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
        }
        lid->ang_vel.z = 0.0f;
        lid->ang.z = 0.0f;
        snd_req(KRYPT_SOUND(7));
    }
}

static void push_coffin_into_ground(void) {
    MkSobj* coffin = 0;

    coffin = obj_find_sobj_by_id(g_game_info.bgnd_obj, 0x3C);
    if (coffin != 0) {
        snd_req(KRYPT_SOUND(8));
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
    Vec camera_target_ang = {1.0f, 3.4415927f, 0.0f};
    Vec camera_position_offset = {0.8f, 5.0f, 4.0f};
    CameraPdata* camera;
    ScreenObj* object;
    int coffin_num;

    coffin_num = krypt_pdata->current_column + krypt_pdata->current_row * 20;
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

    GX_VECT_ADD(&camera->target_pos, &coffin_position, &camera_position_offset);
    GX_VECT_COPY(&camera->target_ang, &camera_target_ang);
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
        coffin_data, coffin_num, 0x190, krypt_data_loaded, 0x20000, KRYPT_PRIZE_TEXT_PRIORITY);
    play_award_sound();

    object = load_named_2d_pfxobj(0x140066, 0x830F, "OK_BUTTON", 0, KRYPT_DIALOG_PRIORITY);
    if (object != 0) {
        object->x = screen_width - 0x32 - object->pfx2d->tex_w;
        object->y = 0x32;
    }
    while (1) {
        if (KRYPT_OK_PRESSED(krypt_pdata->player_port)) {
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
            break;
        }
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();
    }
    if (object->hdr.instance != 0) {
        object->hdr.vtbl->destroy(&object->hdr);
    }

    destroy_mkobjs_oid(0x8311);
    hide_coffin_pic();
    remove_prize_description();

    close_coffin();

    GX_VECT_COPY(&camera->target_pos, &coffin_position);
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
    ScreenObj* open_button;
    ScreenObj* exit_button;
    ScreenObj* wallet_a;
    ScreenObj* wallet_b;
    ScreenObj* picture_top_obj;
    ScreenObj* picture_left_obj;
    ScreenObj* picture_right_obj;
    char* use_key_string;
    ScreenObj* picture_bottom_obj;
    ScreenObj* award_frame;
    char* label;
    StringObj* wallet_trigger;
    StringObj* left_text;
    StringObj* right_trigger;
    StringObj* right_text;

    open_button = load_named_2d_pfxobj(0x140066, 0x830F, "OPEN_BUTTON", 0, KRYPT_DIALOG_PRIORITY);
    if (open_button != 0) {
        open_button->x = screen_width - 0x32 - open_button->pfx2d->tex_w;
        open_button->y = screen_height - 0x52;
        MK_LATCH_SET(
            krypt_pdata->open_button.object, krypt_pdata->open_button.instance, open_button);
    }
    exit_button = load_named_2d_pfxobj_xy(
        0x140066, 0x830F, "EXIT_BUTTON", 0, 0x32, screen_height - 0x52, KRYPT_DIALOG_PRIORITY);
    MK_LATCH_SET(
        krypt_pdata->exit_button.object, krypt_pdata->exit_button.instance, exit_button);

    wallet_trigger = string_left_xy(
        0x8310, 7, KRYPT_WALLET_TRIGGER_TEXT, 0x32, 0x32, KRYPT_HUD_TEXT_PRIORITY);
    MK_LATCH_SET(
        krypt_pdata->hud_label_l.object, krypt_pdata->hud_label_l.instance, wallet_trigger);
    label = get_string_by_id(0x20011);
    left_text = string_left_xy(0x8310, 0, label, 0x56, 0x37, KRYPT_HUD_TEXT_PRIORITY);
    MK_LATCH_SET(
        krypt_pdata->hud_string_20011.object,
        krypt_pdata->hud_string_20011.instance,
        left_text);
    right_trigger = string_right_xy(
        0x8310, 7, KRYPT_USE_KEY_TRIGGER_TEXT, screen_width - 0x32, 0x32, KRYPT_HUD_TEXT_PRIORITY);
    MK_LATCH_SET(
        krypt_pdata->hud_label_r.object, krypt_pdata->hud_label_r.instance, right_trigger);
    use_key_string = get_string_by_id(0x20012);
    right_text = string_right_xy(
        0x8310, 0, use_key_string, screen_width - 0x5A, 0x37, KRYPT_HUD_TEXT_PRIORITY);
    MK_LATCH_SET(
        krypt_pdata->use_key_string.object, krypt_pdata->use_key_string.instance, right_text);

    wallet_a = load_named_2d_pfxobj_xy(
        0x140066, 0x830F, "WALLET_A", 0, screen_width / 2 - 0x140, 0, KRYPT_DIALOG_PRIORITY);
    MK_LATCH_SET(
        krypt_pdata->wallet_back.object, krypt_pdata->wallet_back.instance, wallet_a);
    wallet_b = load_named_2d_pfxobj_xy(
        0x140066, 0x830F, "WALLET_B", 0, screen_width / 2 + 0xC0, 0, KRYPT_DIALOG_PRIORITY);
    MK_LATCH_SET(
        krypt_pdata->wallet_front.object, krypt_pdata->wallet_front.instance, wallet_b);

    set_koin_values();

    picture_top_obj = load_named_2d_pfxobj_xy(
        0x140066, 0x830F, "AWARD_NOTICE_TOP", 0,
        screen_width / 2 - 0x100, screen_height / 2 + 0x80, KRYPT_DIALOG_PRIORITY);
    MK_LATCH_SET(
        krypt_pdata->award_notice_top.object,
        krypt_pdata->award_notice_top.instance,
        picture_top_obj);
    picture_left_obj = load_named_2d_pfxobj_xy(
        0x140066, 0x830F, "AWARD_NOTICE_LEFT", 0,
        screen_width / 2 - 0xD0, screen_height / 2 - 0x80, KRYPT_DIALOG_PRIORITY);
    MK_LATCH_SET(
        krypt_pdata->award_notice_left.object,
        krypt_pdata->award_notice_left.instance,
        picture_left_obj);
    picture_right_obj = load_named_2d_pfxobj_xy(
        0x140066, 0x830F, "AWARD_NOTICE_RIGHT", 0,
        screen_width / 2 + 0xC0, screen_height / 2 - 0x80, KRYPT_DIALOG_PRIORITY);
    MK_LATCH_SET(
        krypt_pdata->award_notice_right.object,
        krypt_pdata->award_notice_right.instance,
        picture_right_obj);
    picture_bottom_obj = load_named_2d_pfxobj_xy(
        0x140066, 0x830F, "AWARD_NOTICE_BOTTOM", 0,
        screen_width / 2 - 0x100, screen_height / 2 - 0xC0, KRYPT_DIALOG_PRIORITY);
    MK_LATCH_SET(
        krypt_pdata->award_notice_bottom.object,
        krypt_pdata->award_notice_bottom.instance,
        picture_bottom_obj);
    award_frame = load_named_2d_pfxobj_xy(
        0x140066, 0x830F, "AWARDFRAME", 0,
        screen_width / 2 - 0x80, screen_height / 2 - 0x80, KRYPT_DIALOG_PRIORITY);
    MK_LATCH_SET(
        krypt_pdata->award_frame.object, krypt_pdata->award_frame.instance, award_frame);

    krypt_pdata->wallet_open_ticks = 0x78;
    krypt_pdata->wallet_open = 1;
    hide_screen_obj(picture_top_obj);
    hide_screen_obj(picture_left_obj);
    hide_screen_obj(picture_right_obj);
    hide_screen_obj(picture_bottom_obj);
    hide_screen_obj(award_frame);
    if (krypt_pdata->available_key_coffin != 0) {
        update_use_key_string();
    } else {
        hide_string_obj(right_trigger);
        hide_string_obj(right_text);
    }
}

static void display_koin_strings(int visible) {
    StringObj* wallet_text = 0;
    int i = 0;

    for (i = 0; i < 6; i++) {
        wallet_text = MK_LIVE(krypt_pdata->wallet_text[i].object, krypt_pdata->wallet_text[i].instance);
        if (wallet_text != 0) {
            if (visible) unhide_string_obj(wallet_text); else hide_string_obj(wallet_text);
        }
    }
}

void heads_up_display_visible(int visible) {
    ScreenObj* wallet_a;
    ScreenObj* wallet_b;
    ScreenObj* open_button;
    ScreenObj* exit_button;
    StringObj* wallet_trigger;
    StringObj* right_trigger;
    StringObj* left_text;
    StringObj* right_text;

    wallet_a = MK_LIVE(krypt_pdata->wallet_back.object, krypt_pdata->wallet_back.instance);

    wallet_b = MK_LIVE(krypt_pdata->wallet_front.object, krypt_pdata->wallet_front.instance);

    open_button = MK_LIVE(krypt_pdata->open_button.object, krypt_pdata->open_button.instance);

    exit_button = MK_LIVE(krypt_pdata->exit_button.object, krypt_pdata->exit_button.instance);

    wallet_trigger = MK_LIVE(krypt_pdata->hud_label_l.object, krypt_pdata->hud_label_l.instance);

    left_text = MK_LIVE(krypt_pdata->hud_string_20011.object, krypt_pdata->hud_string_20011.instance);

    right_trigger = MK_LIVE(krypt_pdata->hud_label_r.object, krypt_pdata->hud_label_r.instance);

    right_text = MK_LIVE(krypt_pdata->use_key_string.object, krypt_pdata->use_key_string.instance);

    if (wallet_a != 0) {
        if (visible) unhide_screen_obj(wallet_a); else hide_screen_obj(wallet_a);
    }
    if (wallet_b != 0) {
        if (visible) unhide_screen_obj(wallet_b); else hide_screen_obj(wallet_b);
    }
    if (open_button != 0) {
        if (visible) unhide_screen_obj(open_button); else hide_screen_obj(open_button);
    }
    if (exit_button != 0) {
        if (visible) unhide_screen_obj(exit_button); else hide_screen_obj(exit_button);
    }
    if (wallet_trigger != 0 && left_text != 0) {
        if (visible) {
            unhide_string_obj(wallet_trigger);
            unhide_string_obj(left_text);
        } else {
            hide_string_obj(wallet_trigger);
            hide_string_obj(left_text);
        }
    }
    if (right_trigger != 0 && right_text != 0) {
        if (krypt_pdata->available_key_coffin && visible) {
            unhide_string_obj(right_trigger);
            unhide_string_obj(right_text);
        } else {
            hide_string_obj(right_trigger);
            hide_string_obj(right_text);
        }
    }
    display_koin_strings(visible);
}

static void move_koin_values(int delta) {
    StringObj* wallet_text = 0;
    int i = 0;

    for (i = 0; i < 6; i++) {
        wallet_text = MK_LIVE(krypt_pdata->wallet_text[i].object, krypt_pdata->wallet_text[i].instance);
        if (wallet_text != 0) {
            if ((delta > 0 && wallet_text->y < 34) || (delta < 0 && wallet_text->y > -66)) {
                wallet_text->y += delta;
                wallet_text->render_y += delta;
            } else if (delta > 0) {
                wallet_text->y = 34;
            } else {
                wallet_text->y = -66;
            }
        }
    }
}

static void force_koin_position(int y) {
    StringObj* wallet_text = 0;
    int i = 0;

    for (i = 0; i < 6; i++) {
        wallet_text = MK_LIVE(krypt_pdata->wallet_text[i].object, krypt_pdata->wallet_text[i].instance);
        if (wallet_text != 0) {
            wallet_text->y = y + 0x22;
        }
    }
    set_koin_values();
}

static void move_wallet(int delta) {
    ScreenObj* wallet_a;
    ScreenObj* wallet_b;

    wallet_a = MK_LIVE(krypt_pdata->wallet_back.object, krypt_pdata->wallet_back.instance);

    wallet_b = MK_LIVE(krypt_pdata->wallet_front.object, krypt_pdata->wallet_front.instance);

    if (wallet_a != 0 && wallet_b != 0) {
        if ((delta > 0 && wallet_a->y + delta < 0) ||
            (delta < 0 && wallet_a->y + delta > -100)) {
            wallet_a->y += delta;
            wallet_b->y += delta;
        } else if (delta > 0) {
            wallet_a->y = 0;
            wallet_b->y = 0;
        } else {
            wallet_a->y = -100;
            wallet_b->y = -100;
        }
    }
    move_koin_values(delta);
}

void force_wallet_to_open_position(void) {
    ScreenObj* wallet_a;
    ScreenObj* wallet_b;

    wallet_a = MK_LIVE(krypt_pdata->wallet_back.object, krypt_pdata->wallet_back.instance);

    wallet_b = MK_LIVE(krypt_pdata->wallet_front.object, krypt_pdata->wallet_front.instance);

    if (wallet_a != 0 && wallet_b != 0) {
        wallet_a->y = 0;
        wallet_b->y = 0;
    }

    force_koin_position(0);
    krypt_pdata->wallet_open_ticks = 0x78;
    krypt_pdata->wallet_open = 1;
}

static void setup_effect_lights(PfxVm* pfx) {
    pfx_native_set_rgba(&pfx->color1B4, 0.0f, 0.0f, 0.0f, 255.0f);
    pfx->flag150_08 = 1;
    pfx->light_attenuation[0] = 1.0f;
    pfx->light_attenuation[1] = 0.0f;
    pfx->light_attenuation[2] = 5.0f / (20.0f * 20.0f);
    pfx_native_set_rgba(&pfx->light_color, 255.0f, 255.0f, 255.0f, 0.0f);
}

static void set_koin_positions_and_colors(PfxVm* pfx) {
    int num_rows = 4;
    int num_columns = 9;
    int row;
    int column;
    Vec* pos;
    float* uv;
    int pos_stride;
    int texel_stride;
    int front_row;
    int leftmost_column;
    Vec base_position;
    Vec current_position;

    uv = pfx_get_field(pfx, -2, 0x301);
    texel_stride = pfx_get_struct_size(pfx, 0x301);
    pos = pfx_get_field(pfx, -2, 0x100);
    pos_stride = pfx_get_struct_size(pfx, 0x100);
    front_row = get_front_row();
    leftmost_column = get_leftmost_column(9);
    get_row_and_column_position(front_row, leftmost_column, &base_position);
    GX_VECT_COPY(&current_position, &base_position);

    for (row = 0; row < num_rows; row++) {
        for (column = 0; column < num_columns; column++) {
            pos->x = current_position.x;
            pos->y = current_position.y + s_tomb_koin_y;
            if (is_gold_tombstone(front_row + row, leftmost_column + column)) {
                pos->z = current_position.z + s_tomb_koin_z_near;
            } else {
                pos->z = current_position.z + s_tomb_koin_z_far;
            }
            *uv = coffin_data[(front_row + row) * 20 + (leftmost_column + column)].prize_kind;
            if (coffin_data[(front_row + row) * 20 + (leftmost_column + column)].prize_kind == 6U &&
                coffin_already_opened(front_row + row, leftmost_column + column)) {
                *uv += 1.0f;
            }
            uv = (float*)((char*)uv + texel_stride);
            pos = (Vec*)((char*)pos + pos_stride);
            current_position.x += s_tomb_col_spacing;
        }
        current_position.x = base_position.x;
        current_position.z -= s_tomb_row_spacing;
    }
}

static void set_number_positions_and_values(PfxVm* pfx) {
    int row;
    int column;
    Vec* pos;
    Vec base_position;
    unsigned int cost = 0;
    unsigned int ones_digit = 0;
    Vec current_position;
    int num_columns;
    float* uv;
    int i;
    int leftmost_column;
    unsigned int tens_digit;
    unsigned int hundreds_digit;
    int front_row;
    int pos_stride;
    unsigned int thousands_digit;
    int texel_stride;
    int num_rows;
    unsigned int num_digits;
    int particle;

    tens_digit = 0;
    hundreds_digit = 0;
    thousands_digit = 0;
    num_digits = 0;
    particle = 0;
    num_rows = 4;
    num_columns = 9;

    uv = pfx_get_field(pfx, -2, 0x301);
    texel_stride = pfx_get_struct_size(pfx, 0x301);
    pos = pfx_get_field(pfx, -2, 0x100);
    pos_stride = pfx_get_struct_size(pfx, 0x100);
    front_row = get_front_row();
    leftmost_column = get_leftmost_column(9);
    get_row_and_column_position(front_row, leftmost_column, &base_position);
    GX_VECT_COPY(&current_position, &base_position);

    for (row = 0; row < num_rows; row++) {
        for (column = 0; column < num_columns; column++) {
            cost = coffin_data[(front_row + row) * 20 + (leftmost_column + column)].cost;
            thousands_digit = cost / 1000;
            hundreds_digit = cost / 100 - thousands_digit * 10;
            tens_digit = cost / 10 - thousands_digit * 100 - hundreds_digit * 10;
            ones_digit = cost - thousands_digit * 1000 - hundreds_digit * 100 - tens_digit * 10;
            num_digits = 0;

            if (thousands_digit != 0) {
                pos->x = current_position.x - s_tomb_digit_x_outer;
                if (is_key_tombstone(front_row + row, leftmost_column + column)) {
                    pos->y = -10.0f;
                } else {
                    pos->y = current_position.y + 1.6f;
                }
                if (is_gold_tombstone(front_row + row, leftmost_column + column)) {
                    pos->z = current_position.z + s_tomb_z_near;
                } else {
                    pos->z = current_position.z + s_tomb_z_far;
                }
                *uv = thousands_digit;
                uv = (float*)((char*)uv + texel_stride);
                pos = (Vec*)((char*)pos + pos_stride);
                num_digits = 4;
                particle++;
            }

            if (num_digits == 4) {
                pos->x = current_position.x - s_tomb_digit_x_inner;
            } else if (hundreds_digit != 0) {
                pos->x = current_position.x - s_tomb_digit_x_mid;
                num_digits = 3;
            }

            if (num_digits >= 3) {
                if (is_key_tombstone(front_row + row, leftmost_column + column)) {
                    pos->y = -10.0f;
                } else {
                    pos->y = current_position.y + 1.6f;
                }
                if (is_gold_tombstone(front_row + row, leftmost_column + column)) {
                    pos->z = current_position.z + s_tomb_z_near;
                } else {
                    pos->z = current_position.z + s_tomb_z_far;
                }
                *uv = hundreds_digit;
                uv = (float*)((char*)uv + texel_stride);
                pos = (Vec*)((char*)pos + pos_stride);
                particle++;
            }

            if (num_digits == 4) {
                pos->x = current_position.x + s_tomb_digit_x_inner;
            } else if (num_digits == 3) {
                pos->x = current_position.x;
            } else if (tens_digit != 0) {
                pos->x = current_position.x - s_tomb_digit_x_inner;
                num_digits = 2;
            }

            if (num_digits >= 2) {
                if (is_key_tombstone(front_row + row, leftmost_column + column)) {
                    pos->y = -10.0f;
                } else {
                    pos->y = current_position.y + 1.6f;
                }
                if (is_gold_tombstone(front_row + row, leftmost_column + column)) {
                    pos->z = current_position.z + s_tomb_z_near;
                } else {
                    pos->z = current_position.z + s_tomb_z_far;
                }
                *uv = tens_digit;
                uv = (float*)((char*)uv + texel_stride);
                pos = (Vec*)((char*)pos + pos_stride);
                particle++;
            }

            if (num_digits == 4) {
                pos->x = current_position.x + s_tomb_digit_x_outer;
            } else if (num_digits == 3) {
                pos->x = current_position.x + s_tomb_digit_x_mid;
            } else if (num_digits == 2) {
                pos->x = current_position.x + s_tomb_digit_x_inner;
            } else {
                pos->x = current_position.x;
                num_digits = 1;
            }

            if (num_digits >= 1) {
                if (is_key_tombstone(front_row + row, leftmost_column + column)) {
                    pos->y = -10.0f;
                } else {
                    pos->y = current_position.y + 1.6f;
                }
                if (is_gold_tombstone(front_row + row, leftmost_column + column)) {
                    pos->z = current_position.z + s_tomb_z_near;
                } else {
                    pos->z = current_position.z + s_tomb_z_far;
                }
                *uv = ones_digit;
                uv = (float*)((char*)uv + texel_stride);
                pos = (Vec*)((char*)pos + pos_stride);
                particle++;
            }

            current_position.x += s_tomb_col_spacing;
        }
        current_position.x = base_position.x;
        current_position.z -= s_tomb_row_spacing;
    }

    for (i = particle; i < pfx->particles.cursor; i++) {
        pos->x = 0.0f;
        pos->y = -1.0f;
        pos->z = 0.0f;
        *uv = 0.0f;
        uv = (float*)((char*)uv + texel_stride);
        pos = (Vec*)((char*)pos + pos_stride);
    }
}

static void set_letter_positions_and_values(PfxVm* pfx) {
    int cur_coffin;
    Vec* pos;
    int leftmost_column;
    Vec current_position;
    float* uv;
    int pos_stride;
    int num_rows = 4;
    int num_columns = 9;
    int front_row;
    int offset = 0;
    int texel_stride;
    int row;
    int column;
    Vec base_position;

    uv = pfx_get_field(pfx, -2, 0x301);
    texel_stride = pfx_get_struct_size(pfx, 0x301);
    pos = pfx_get_field(pfx, -2, 0x100);
    pos_stride = pfx_get_struct_size(pfx, 0x100);
    front_row = get_front_row();
    leftmost_column = get_leftmost_column(9);
    get_row_and_column_position(front_row, leftmost_column, &base_position);
    GX_VECT_COPY(&current_position, &base_position);

    for (row = 0; row < num_rows; row++) {
        for (column = 0; column < num_columns; column++) {
            cur_coffin = (front_row + row) * 20 + leftmost_column + column;
            if (get_coffin_bit(krypt_pdata->profile_common->coffin_bits, cur_coffin)) {
                offset = 0x20;
            } else {
                offset = 0;
            }

            pos->x = current_position.x - 0.14f;
            pos->y = current_position.y + 1.9f;
            if (is_gold_tombstone(front_row + row, leftmost_column + column)) {
                pos->z = current_position.z + s_tomb_z_near;
            } else {
                pos->z = current_position.z + s_tomb_z_far;
            }
            *uv = front_row + row + offset;
            uv = (float*)((char*)uv + texel_stride);
            pos = (Vec*)((char*)pos + pos_stride);

            pos->x = current_position.x + 0.14f;
            pos->y = current_position.y + 1.9f;
            if (is_gold_tombstone(front_row + row, leftmost_column + column)) {
                pos->z = current_position.z + s_tomb_z_near;
            } else {
                pos->z = current_position.z + s_tomb_z_far;
            }
            *uv = leftmost_column + column + offset;
            uv = (float*)((char*)uv + texel_stride);
            pos = (Vec*)((char*)pos + pos_stride);

            current_position.x += s_tomb_col_spacing;
        }
        current_position.x = base_position.x;
        current_position.z -= s_tomb_row_spacing;
    }
}

static void init_tombstone_koins(PfxVm* pfx) {
    pfx->particles.capacity = 0x24;
    pfx->particles.cursor = 0x24;
    pfx->flag150_40 = 1;
    pfx->billboard_size = 0.4f;
    pfx->flag150_80 = 1;
    pfx->flag150_10 = 1;
    pfx->geometry_axis0.x = KRYPT_LABEL_AXIS_X;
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
    pfx->geometry_axis0.x = KRYPT_LABEL_AXIS_X;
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
    pfx->geometry_axis0.x = KRYPT_LABEL_AXIS_X;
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
    KryptParticlePosition* old_xyz;
    KryptParticlePosition* xyz;
    float* uv;
    float* old_uv;
    int i;
    int xyz_stride;
    int texel_stride;

    uv = pfx_get_field(pfx, -2, 0x301);
    old_uv = pfx_get_field(pfx, -1, 0x301);
    texel_stride = pfx_get_struct_size(pfx, 0x301);
    old_xyz = pfx_get_field(pfx, -1, 0x100);
    xyz = pfx_get_field(pfx, -2, 0x100);
    xyz_stride = pfx_get_struct_size(pfx, 0x100);

    for (i = 0; i < pfx->particles.cursor; i++) {
        *xyz = *old_xyz;
        *uv = *old_uv;
        xyz = (KryptParticlePosition*)((char*)xyz + xyz_stride);
        old_xyz = (KryptParticlePosition*)((char*)old_xyz + xyz_stride);
        uv = (float*)((char*)uv + texel_stride);
        old_uv = (float*)((char*)old_uv + texel_stride);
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
    unsigned int cur_sound;
    int last_sound;
    int index;
    float pan;
    unsigned int sound_delay;

    index = randu0(number_of_sounds_left);
    cur_sound = background_sounds[index];
    last_sound = background_sounds[number_of_sounds_left - 1];
    background_sounds[number_of_sounds_left - 1] = background_sounds[index];
    background_sounds[index] = last_sound;
    number_of_sounds_left--;
    if (number_of_sounds_left == 0) {
        number_of_sounds_left = 35;
    }

    pan = sfrand(2.0f);
    sound_delay = randu0(180) + 480;
    pan_snd_req(cur_sound, pan);
    return sound_delay;
}
static void run_krypt_character_script(MkObj* object, unsigned int script_index) {
    MkProc* proc = 0;
    struct KryptCharacterAnimProcPdata* animation_pdata = 0;

    proc = _create_mkproc_generic_bigstack(
        0x8240, KRYPT_PROC_PRIORITY, p_run_character_animation,
        sizeof(struct KryptCharacterAnimProcPdata),
        &animation_pdata);
    if (proc != 0 && animation_pdata != 0) {
        zero_pdata_payload(sizeof(struct KryptCharacterAnimProcPdata),
                           &animation_pdata->hdr);
        MK_LATCH_SET(animation_pdata->obj.obj, animation_pdata->obj.instance, object);
        animation_pdata->script_index = script_index;
        set_process_as_scriptable(proc);
        mk_insert(&object->hdr, &proc->pdata_list_b);
    }
}

static float p_monitor_krypt_characters(void) {
    CameraPdata* cam_pdata;
    struct KryptCharacterMonitorPdata* pdata;
    char** name_table;
    unsigned int* script_table;
    MkObj* object;
    int rand_index;
    int table_count;

    pdata = (struct KryptCharacterMonitorPdata*)pdata_of_proc(aproc);
    cam_pdata = get_pdata_of_camera();
    if (cam_pdata == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return -1.0f;
    }
    if (pdata->elapsed_ticks >= pdata->delay_ticks && cam_pdata->flags.pos_done != 0) {
        name_table = get_data_table_by_name("krypt_character_names");
        script_table =
            get_data_table_by_name("krypt_character_info_table");
        table_count = get_row_count_for_table_by_pointer(g_game_info.cmdscript, name_table);
        rand_index = randu0(table_count);
        object = load_krypt_character(name_table[rand_index]);
        table_count = get_row_count_for_table_by_pointer(g_game_info.cmdscript, script_table);
        rand_index = randu0(table_count);
        if (object != 0) {
            run_krypt_character_script(object, script_table[rand_index]);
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
    float pan = 0.0f;
    float vol = 1.0f;

    if (krypt_pdata->anim_pdata->high_frame == 76.0f) {
        if (MK_FABS(krypt_pdata->anim_pdata->frame - footstep_frames[0][krypt_pdata->footstep_frame_index]) <
            krypt_pdata->anim_pdata->step) {
            MkObj* object = MK_LIVE(krypt_pdata->anim_pdata->object.obj, krypt_pdata->anim_pdata->object.instance);
            vol = get_volume_from_distance(&object->pos.value, 40.0f, 10.0f);
            if (vol) {
                pan = get_pan_value(&object->pos.value);
                pan_vol_pitch_random_snd_req(KRYPT_SINGLE_FOOTSTEP_SOUND, pan, vol, 1.0f);
            }
        }
        krypt_pdata->footstep_frame_index++;
        if (krypt_pdata->footstep_frame_index >= 2) {
            krypt_pdata->footstep_frame_index = 0;
        }
    } else if (krypt_pdata->anim_pdata->high_frame == 43.0f) {
        if (MK_FABS(krypt_pdata->anim_pdata->frame - footstep_frames[1][krypt_pdata->footstep_frame_index]) <
            krypt_pdata->anim_pdata->step) {
            MkObj* object = MK_LIVE(krypt_pdata->anim_pdata->object.obj, krypt_pdata->anim_pdata->object.instance);
            vol = get_volume_from_distance(&object->pos.value, 40.0f, 10.0f);
            if (vol) {
                pan = get_pan_value(&object->pos.value);
                pan_vol_pitch_random_snd_req(KRYPT_RUNNING_FOOTSTEP_SOUND, pan, vol, 1.0f);
            }
        }
        krypt_pdata->footstep_frame_index++;
        if (krypt_pdata->footstep_frame_index >= 2) {
            krypt_pdata->footstep_frame_index = 0;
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
    GX_VECT_COPY(&object->scale.value, &scale);
    krypt_pdata->anim_proc =
        create_mkproc_anim(0x5002, p_krypt_animate, &krypt_pdata->anim_pdata);
    if (krypt_pdata->anim_proc) {
        MK_LATCH_SET(
            krypt_pdata->anim_pdata->object.obj,
            krypt_pdata->anim_pdata->object.instance,
            object);
        set_root_and_obj_movement_weights(krypt_pdata->anim_pdata, 0.0f, 1.0f);
        krypt_pdata->anim_pdata->step = 1.0f;
        set_anim_script(
            krypt_pdata->anim_pdata,
            bgnd_animations[0], 0);
    } else {
        STRIPPED_DEBUG_STATEMENT();
    }
}

MkObj* load_krypt_character(char* character_name) {
    int slot;
    MkObj* object = 0;
    char section[0x40];

    if (find_mkproc_pid(0x8240) != 0) {
        return 0;
    }
    slot = 0x140065;
    load_ssf(kon_unique_npcs_file_table);
    sprintf(section, "kon_%s.sec", character_name);
    strlwr(section);
    load_art_section_by_name(slot, section);
    object = load_named_model_from_slot(slot, "NPC", 0x8312, 0);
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
    obj = 0;
    if (pdata == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return -1.0f;
    }
    CMDSCRIPT_RUN_FUNCTION(g_game_info.cmdscript, pdata->script_index);

    obj = MK_LIVE(pdata->obj.obj, pdata->obj.instance);

    if (obj != 0) {
        MK_LATCH_DESTROY(krypt_pdata->anim_pdata->process.proc, krypt_pdata->anim_pdata->process.instance);
        if (krypt_pdata->anim_pdata->hdr.instance != 0) {
            krypt_pdata->anim_pdata->hdr.vtbl->destroy(&krypt_pdata->anim_pdata->hdr);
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
    obj = 0;
    if (pdata == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return;
    }
    obj = MK_LIVE(pdata->obj.obj, pdata->obj.instance);
    if (obj == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return;
    }
    obj->flags.pin_animation = 0;
    GX_VECT_COPY(&obj->pos.value, position);
    update_mkobj(obj);
}
void set_krypt_character_angle(float angle) {
    struct KryptCharacterAnimProcPdata* pdata;
    MkObj* obj;

    pdata = (struct KryptCharacterAnimProcPdata*)pdata_of_proc(aproc);
    obj = 0;
    if (pdata == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return;
    }
    obj = MK_LIVE(pdata->obj.obj, pdata->obj.instance);
    if (obj == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return;
    }
    obj->flags.pin_animation = 0;
    obj->ang.value.y = angle;
    update_mkobj(obj);
}
void set_krypt_character_previous_root_angle(float angle) {
    struct KryptCharacterAnimProcPdata* pdata;
    MkObj* obj;

    pdata = (struct KryptCharacterAnimProcPdata*)pdata_of_proc(aproc);
    obj = 0;
    if (pdata == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return;
    }
    obj = MK_LIVE(pdata->obj.obj, pdata->obj.instance);
    if (obj == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return;
    }
    obj->bone_angle_68 = angle;
    update_mkobj(obj);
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
    krypt_pdata->anim_pdata->step = (float)step;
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
    obj = 0;
    if (pdata == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return 0;
    }

    obj = MK_LIVE(pdata->obj.obj, pdata->obj.instance);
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
    int gallery_art;
    unsigned int oid;

    if (gallery_data_loaded == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return 0;
    }
    if (coffin < 0 || coffin > KONTENT_ITEM_COUNT) {
        STRIPPED_DEBUG_STATEMENT();
        return 0;
    }
    gallery_art = coffin_data[coffin].gallery_art;
    oid = gallery_art | 0x03E90000;
    return oid;
}

void create_gallery_image_list(GVTextureOut out, int count) {
    int i = 0;

    for (i = 0; i < count; i++) {
        if (kontent_pdata->category == 2) {
            GV_TEXTURE_OUT_COLORS(out)[i] = load_named_tga_from_slot(
                0x150068, get_ending_thumbnail_name(kontent_pdata->items[i]));
        } else {
            GV_TEXTURE_OUT_COLORS(out)[i] = load_tga(0x150068, get_artid_for_thumbnail(kontent_pdata->items[i]));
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
    int index;
    int type;
    int movie;

    index = kontent_pdata->items[kontent_pdata->current_selection];
    if (kontent_pdata->item_count == 0) {
        return;
    }
    eat_switch_edge(kontent_pdata->player_port, 6);
    if (kontent_pdata->category == 2) {
        if (kontent_pdata->current_selection < kontent_pdata->item_count) {
            pause_screen_engine(1);
            run_ending(index);
#ifdef VERSION_GQNE5D
            eat_switch_edge(kontent_pdata->player_port, 6);
#endif
            pause_screen_engine(0);
            fade_from_black(8, 1);
        }
        return;
    }

    type = get_prize_category(coffin_data, index, gallery_data_loaded, KONTENT_ITEM_COUNT);
    if (type == 5 || type == 9) {
        movie = get_movie_number(coffin_data, index, gallery_data_loaded, KONTENT_ITEM_COUNT);
        if (movie != -1) {
            play_movie(movie, kontent_gallery_movie_tapout);
        }
    } else if (kontent_pdata->current_selection < kontent_pdata->item_count) {
        load_ssf(krypt_art_file_table);
        load_pix_section_async(0x150067, coffin_data, index, gallery_data_loaded);
        fire_screen_studio_event(0x1FEA, 1);
    }
}
void create_fullscreen_gallery_image_list(GVTextureOut out, int count) {
    int i = 0;
    int item = kontent_pdata->items[kontent_pdata->current_selection];
    StringObj* string = 0;
    unsigned int art_id;

    art_id = load_pix_section(0x150067, coffin_data, item, gallery_data_loaded, 2);
    for (i = 0; i < count; i++) {
        GV_TEXTURE_OUT_COLORS(out)[i] = load_tga(0x150067, art_id + i);
    }

    if (kontent_pdata->category == 0) {
        load_ssf(bio_text_file_table);
        load_string_bank(0x20000, "bio_strings_eng.mko");
        load_ssf(bios_file_table);
        load_art_section(0x11005C, &sec_eu_biofont);
        load_font_in_slot(KRYPT_BIO_FONT, 0x11005C, KRYPT_BIO_FONT_ART | 1, KRYPT_BIO_FONT_ART);
        string = put_bio_text(coffin_data[item].unlock_or_movie, coffin_data[item].kontent_type != 0xD ? 1 : 0);
        if (string != 0) {
            MK_LATCH_SET(
                kontent_pdata->bio_text.object, kontent_pdata->bio_text.instance, string);
        }
    }
}

const char* get_coffin_blurb(void) {
    int coffin;

    coffin = kontent_pdata->items[kontent_pdata->current_selection];
    if (kontent_pdata->current_selection < kontent_pdata->item_count) {
        if (kontent_pdata->category == 2) {
            return global_player_data[coffin].name;
        }
        return get_coffin_prize_description(
            coffin_data, coffin, gallery_data_loaded, KONTENT_ITEM_COUNT);
    }
    return "";
}

char* get_long_coffin_description(void) {
    int coffin;

    coffin = kontent_pdata->items[kontent_pdata->current_selection];
    return get_long_prize_description(coffin_data, coffin, gallery_data_loaded, KONTENT_ITEM_COUNT);
}

void get_gallery_page_number_string(char* out) {
    int page;
    int last_page;

    page = kontent_pdata->current_selection / 12 + 1;
    last_page = (kontent_pdata->item_count - 1) / 12 + 1;
    sprintf(out, "%d of %d", page, last_page);
}

void kill_kontent_bio_text(void) {
    StringObj* text;

    text = MK_LIVE(kontent_pdata->bio_text.object, kontent_pdata->bio_text.instance);
    if (text != 0) {
        if (text->hdr.instance != 0) {
            text->hdr.vtbl->destroy(&text->hdr);
        }
        MK_LATCH_CLEAR(kontent_pdata->bio_text.object, kontent_pdata->bio_text.instance);
    }
}

void unhide_kontent_bio_text(void) {
    StringObj* text;

    text = MK_LIVE(kontent_pdata->bio_text.object, kontent_pdata->bio_text.instance);
    if (text != 0) {
        unhide_string_obj(text);
    }
}

void hide_kontent_bio_text(void) {
    StringObj* text;

    text = MK_LIVE(kontent_pdata->bio_text.object, kontent_pdata->bio_text.instance);
    if (text != 0) {
        hide_string_obj(text);
    }
}
