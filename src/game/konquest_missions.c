#include "game/game.h"
#include "runtime/anim_transition.h"
#include "runtime/anim_api_ext.h"
#include "runtime/anim_api.h"
#include "game/pfxscript_api.h"
#include "game/konquest_missions.h"
#include "game/anim_tables.h"
#include "game/konquest_pdata.h"
#include "game/konquest_region.h"
#include "game/pwrbar.h"
#include "game/game_info.h"
#include "game/blood.h"
#include "game/controller.h"
#include "game/konquest.h"
#include "game/konquest_items.h"
#include "game/konquest_lipsync.h"
#include "game/konquest_npc.h"
#include "game/trial.h"
#include "math/gxVect.h"
#include "msl/msl_types.h"
#include "platform/io.h"
#include "runtime/anim_pdata.h"
#include "runtime/asset.h"
#include "runtime/cam.h"
#include "runtime/cstring.h"
#include "runtime/cstdio.h"
#include "runtime/fonts.h"
#include "runtime/mk_cmdscript.h"
#include "runtime/mk_obj.h"
#include "runtime/mk_pdata.h"
#include "runtime/mk_particle.h"
#include "runtime/mk_proc.h"
#include "runtime/mk_struct.h"
#include "runtime/mk_vtbl.h"
#include "runtime/plyr_pdata.h"
#include "runtime/section.h"
#include "runtime/sound.h"
#include "game/plyr_globals.h"
#include "runtime/utils.h"
#include "platform/main.h"
#include "game/konquest_save.h"
#include "game/ejb.h"
#include "game/constrain.h"
#include "game/weapon.h"
#include "game/plyr.h"
#include "game/moves.h"
#include "game/nis.h"
#include "runtime/plyr_anim_pdata.h"
#include "platform/display_metrics.h"
#include "runtime/cam_shake.h"
#include "game/mcardmsg.h"
#include "game/ai.h"
#include "game/ncs.h"
#include "game/switch.h"
#include "game/latches.h"
#include "game/vect_macros.h"
#include "runtime/stripped_debug.h"

#define TRIAL_CONDITION_BLEEDING 0x18

#define TRIAL_ANI_MONK 0
#define TRIAL_ANI_LOSER_START 2
#define TRIAL_ANI_LOSER_LOOP 5
#define TRIAL_ANI_MONK_TRANSFORM 6
#define TRIAL_ANI_TRANSFORM 7

#ifdef VERSION_GQNE5D
#define SND_TRIAL_ROUND_WON 0x15E8
#define SND_TRIAL_PROGRESS 0x15EB
#define SND_KOIN_AWARD 0x15EC
#define SND_TEXT_WINDOW_SELECT 0x15ED
#define SND_MONK_TRANSFORM 0x15EF
#define TRIAL_PROC_PRIORITY 0x1F
#define MOVE_PARAM_Y 0x16C
#define MOVE_PARAM_BOX_Y 0x166
#define MOVE_MESSAGE_STRING(message) \
    string_left_xy(0x9007, 6, message, 0x28, 0x16E, 0x22)
#define MOVE_MESSAGE_BOX_X(text_w) 0x1E
#define MOVE_MESSAGE_BOX_Y 0x16C
#define PROGRESS_STRING(text) \
    string_right_xy(0x9007, 6, text, screen_width - 0x28, 0x146, 0x22)
#define PROGRESS_BOX_X(text_w) ((screen_width - 0x32) - (text_w))
#define PROGRESS_BOX_Y 0x144
#define PROGRESS_BOX_H 0x1C
#define TEXT_WINDOW_ACCEPT_SWITCH 6
#define TEXT_WINDOW_CONFIRM_SWITCH 6
#define TEXT_WINDOW_CANCEL_SWITCH 7
#define TEXT_WINDOW_CANCEL_PRESSED(port) \
    check_switch_edge(port, TEXT_WINDOW_CANCEL_SWITCH)
#endif

#ifdef VERSION_SLUS_208_81
#define SND_TRIAL_ROUND_WON 0x163C
#define SND_TRIAL_PROGRESS 0x163F
#define SND_KOIN_AWARD 0x1640
#define SND_TEXT_WINDOW_SELECT 0x1641
#define SND_MONK_TRANSFORM 0x1643
#define TRIAL_PROC_PRIORITY 0x1E
#define MOVE_MESSAGE_BOX_X(text_w) (screen_width / 2 - (text_w) / 2 - 10)
#define PROGRESS_BOX_X(text_w) 0x1E
#define PROGRESS_BOX_H 0x22
#endif

#if defined(VERSION_SLUS_208_81) && !defined(VERSION_4D570019)
#define MOVE_PARAM_Y 0x156
#define MOVE_PARAM_BOX_Y 0x152
#define MOVE_MESSAGE_STRING(message) \
    string_center_xy(0x9007, 6, message, screen_width / 2, 0x158, 0x22)
#define MOVE_MESSAGE_BOX_Y 0x156
#define PROGRESS_STRING(text) string_left_xy(0x9007, 6, text, 0x28, 0x159, 0x22)
#define PROGRESS_BOX_Y 0x152
#define TEXT_WINDOW_ACCEPT_SWITCH 6
#define TEXT_WINDOW_CONFIRM_SWITCH 7
#define TEXT_WINDOW_CANCEL_SWITCH 4
#define TEXT_WINDOW_CANCEL_PRESSED(port) \
    check_switch_edge(port, TEXT_WINDOW_CANCEL_SWITCH)
#endif

#ifdef VERSION_4D570019
#define MOVE_PARAM_Y 0x168
#define MOVE_PARAM_BOX_Y 0x162
#define MOVE_MESSAGE_STRING(message) \
    string_center_xy(0x9007, 6, message, screen_width / 2, 0x16A, 0x22)
#define MOVE_MESSAGE_BOX_Y 0x168
#define PROGRESS_STRING(text) string_left_xy(0x9007, 6, text, 0x28, 0x16B, 0x22)
#define PROGRESS_BOX_Y 0x164
#define TEXT_WINDOW_ACCEPT_SWITCH 6
#define TEXT_WINDOW_CONFIRM_SWITCH 6
#define TEXT_WINDOW_CANCEL_SWITCH 5
#define TEXT_WINDOW_CANCEL_PRESSED(port) \
    (check_switch_edge(port, TEXT_WINDOW_CANCEL_SWITCH) || \
     check_switch_edge(port, 8))
#endif

struct KonquestMissionTuneEntry {
    int round_one_music;
    int later_round_music;
    int end_music;
};

struct KonquestMissionTuneTable {
    int basic_round_one_music[3];
    struct KonquestMissionTuneEntry entries[2];
    int script_music;
};

struct KonquestMissionCondition {
    int value;
    int type;
};

struct KonquestSuccessCondition {
    struct KonquestMissionCondition condition;
    int required_count;
    int current_count;
};

struct KonquestRequiredAttack {
    unsigned char type;
    unsigned char value;
    int flags;
    struct KonquestRequiredAttack* next;
};

struct KonquestRequiredSequence {
    const char* message;
    const char* message_parameter;
    struct KonquestRequiredAttack* current;
    struct KonquestRequiredAttack* first;
};

struct KonquestRequiredSequenceList {
    unsigned char sequence_count;
    unsigned char current_sequence;
    struct KonquestRequiredSequence entries[12];
    struct KonquestRequiredAttack attacks[40];
    int attack_count;
};

struct KonquestComboRequirement {
    int hits;
    float damage;
    int complete;
};

struct KonquestMissionState {
    MkHdr hdr;
    union {
        struct KonquestComboRequirement combo;
        struct KonquestSuccessCondition success_conditions[35];
        struct KonquestRequiredSequenceList required_sequences;
    };
    int display_item_a;
    const char* display_format;
    unsigned char progress_count;
    unsigned char progress_required;
    int display_item_c;
    int move_description_flipped;
    const char* move_message;
    const char* move_message_param;
    int trial_type;
    int condition_value;
    int condition_player;
    int condition_mode;
    int condition_active;
    int condition_ticks;
    int drone_difficulty;
    int field_2E8;
    unsigned int current_setup_function;
    int next_setup_function;
    unsigned int winner_end_function;
    unsigned int loser_end_function;
    unsigned int tick_script_function;
    int display_flags;
    unsigned int player_one_switch_state;
    unsigned int player_two_switch_state;
    int field_30C;
    StringObjLatch move_string;
    StringObjLatch move_param_string;
    StringObjLatch progress_string;
    StringObjLatch countdown_string;
    ScreenObjLatch background_boxes[15];
    MkProcLatch monk_process;
    MkProcLatch script_process;
    MkObjRef monk;
    AniTextureControlItem monk_face_texture;
    PlyrInfo* fight;
    PlyrInfo* drone;
    int num_rounds;
    int round_timer;
    ScriptSlot* tick_script;
    int mission_index;
    int player_one_wrapup_state;
    int player_two_wrapup_state;
    float round_health_restoration;
    struct KonquestMissionTuneTable* tune_table;
    int randomized_side;
    int transform_complete;
    int restriction_phase;
    float damage_scale[2];
    unsigned int restriction_flags;
};


struct KonquestMissionStateLatch {
    struct KonquestMissionState* state;
    unsigned int instance;
};

struct KonquestBloodRushPdata {
    MkHdr hdr;
    int player;
    float rate;
};

struct KonquestTrialScriptAttrs {
    char pad00[0x3C];
    int condition_ticks;
};


struct TrialWrapupEntry {
    int sound_id;
    LipSyncKeyframe* lip_sync;
    float post_sound_delay;
    int animation_id;
};

struct TrialWrapupData {
    struct TrialWrapupEntry* selected_success;
    struct TrialWrapupEntry* success_table;
    struct TrialWrapupEntry* selected_failure;
    struct TrialWrapupEntry* failure_table;
};

static struct KonquestMissionState* mission_state;
static struct KonquestMissionStateLatch mission_state_item;
static AnimPdata* current_anim_pdata;
char danton20_charmap[] = "|][<}=+{.....&.@.";
char movelist_charmap[] = "lrRLYBAX...../.:.";
struct TrialWrapupEntry generic_char_success_table[5] = {
    {0x39, 0, 10.0f, 0x0A}, {0x3A, 0, 10.0f, 0x0B},
    {0x3B, 0, 10.0f, 0x0A}, {0x3C, 0, 10.0f, 0x0C},
    {0x3D, 0, 10.0f, 0x0D}
};
struct TrialWrapupEntry generic_char_failure_table[5] = {
    {0x3E, 0, 10.0f, 0x0E}, {0x3F, 0, 10.0f, 0x0F},
    {0x40, 0, 10.0f, 0x10}, {0x41, 0, 10.0f, 0x11},
    {0x42, 0, 0.0f, 0x12}
};
struct TrialWrapupData generic_char_wrapup_data = {
    0, generic_char_success_table, 0, generic_char_failure_table
};
TextWindowResult text_window_state;

static void enable_lip_synch_anim(void);
static void disable_lip_synch_anim(void);
static float p_run_special_move(void);
static float call_mission_script(void);
static void trial_load_monk(void);
static void increment_required_moves_progress(
    struct KonquestRequiredSequence* sequence,
    struct KonquestRequiredSequenceList* list);
static float failed_trial_drone_wrapup(void);
static float successful_trial_drone_wrapup(void);
static float successful_trial_player_wrapup(void);
static float p_finish_countdown(void);
void load_window_frame(void);
void text_window_fade_in(unsigned char ticks);
void create_string_objects(struct TextWindowPdata* unused);
static float p_transform_into_monk(void);
static float p_transform_into_player(void);
static void set_prompt_items(struct TextWindowPdata* unused);
static void plot_and_show_window_frame(struct TextWindowPdata* unused);
static void text_window_fade_out(unsigned char ticks);
static void increment_progress_count(unsigned char increment);
static void trial_show_move_message(void);
static void show_background_box(
    int style, int x, int y, int priority, int width, int height);
static void ps_konquest_trial_monk(void);
static void pw_konquest_trial_monk(void);
static float p_finish_transform_monk(void);
static float p_finish_transform_player(void);
static void start_hero_transform_effect(MkObj* object);
static float p_blood_rush(void);

static inline void hide_screen_latch(ScreenObjLatch* latch) {
    ScreenObj* object = MK_LIVE(latch->object, latch->instance);

    if (object != 0) {
        object->flag_bits.hidden = 1;
    }
}

static void hide_background_box(int style) {
    ScreenObjLatch* box = &mission_state->background_boxes[style * 5];
    int index;

    for (index = 0; index < 5; index++) {
        hide_screen_latch(&box[index]);
    }
}

static inline ScreenObj* load_prompt(
    struct TextWindowPdata* pdata, ScreenObjLatch* latch,
    const char* name, int insert) {
    ScreenObj* object = MK_LIVE(latch->object, latch->instance);

    if (object == 0) {
        object = load_named_2d_pfxobj(
            pdata->art_slot, 0x9004, name, 0,
            pdata->priority - 1);
        if (object != 0) {
            MK_LATCH_SET(latch->object, latch->instance, object);
            if (insert) {
                mk_insert(&object->hdr, &aproc->pdata_list_b);
            }
        }
    }
    return object;
}

static inline void place_frame_piece(
    ScreenObjLatch* latch, int x, int y,
    float scale_x, float scale_y, int scaled) {
    ScreenObj* object = MK_LIVE(latch->object, latch->instance);

    if (object == 0) {
        return;
    }
    object->flag_bits.hidden = 0;
    if (scaled) {
        object->flag_bits.scaled = 1;
    }
    object->x = x;
    object->y = y;
    if (scaled) {
        object->scale.x = scale_x;
        object->scale.y = scale_y;
    }
}

static void trial_camera_init(void);

static float fn_stub2(void);
static int trial_do_failure(void);
static int trial_do_success(void);
static void trial_announce_success(void);

static int is_active_player_on_the_right(void);
static float p_flip_move_description(void);

static void trial_reset_state(void);
static int register_condition(const struct KonquestMissionCondition* condition);
static float p_trial_tick(void);
static int trial_drone_wins_needed(void);

static struct TrialWrapupEntry* get_wrapup_entry_to_use(
    struct TrialWrapupEntry* table);
static const char* fn_stub3(void);
static struct TrialWrapupEntry* get_generic_success_wrapup_entry_to_use(void);
static struct TrialWrapupEntry* get_generic_failure_wrapup_entry_to_use(void);

MkObj* trial_get_monk(void) {
    MkObj* monk;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return 0;
    }
    monk = MK_LIVE(mission_state->monk.obj, mission_state->monk.instance);
    return monk;
}

void konquest_map_setup_fight(
    int mission, int pair_a_low, int pair_a_high,
    int pair_b_low, int pair_b_high, int value_a, int value_b,
    int background_root, const char* fight_name) {
    konquest_save_data.player_a =
        pair_a_low | (pair_a_high << 16);
    konquest_save_data.player_b =
        pair_b_low | (pair_b_high << 16);
    konquest_save_data.display_flags = value_a;
    konquest_save_data.drone_difficulty = value_b;
    konquest_save_data.next_mission = mission;
    konquest_save_data.background_and_flags =
        konquest_pdata->region_table->background_id |
        (background_root << 16);
    if (fight_name != 0) {
        strncpy(
            konquest_save_data.script_name, fight_name,
            sizeof(konquest_save_data.script_name));
    } else {
        konquest_save_data.script_name[0] = '\0';
    }
}

static void pw_konquest_trial_monk(void) {
    MkProc* process;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    process = MK_LIVE(mission_state->monk_process.proc, mission_state->monk_process.instance);
    if (process != 0) {
        current_anim_pdata = (AnimPdata*)pdata_of_proc(process);
    }
}

static void ps_konquest_trial_monk(void) {
    current_anim_pdata = 0;
}

static const char* fn_stub3(void) {
    return "konquest_trial_anims.sec";
}

static void trial_load_monk(void) {
    MkObj* monk;
    const Vec* start_pos;
    const Vec* start_ang;
    AniTextureControl* atc;
    MkProc* hero_model_proc;
    AnimPdata* animation;
    MkProc* monk_script_process;
    MkObj* player_object;
    int character;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    character = mission_state->fight->player_index;
    if (character == 0x1A || character == 0x19) {
        return;
    }
    if (mission_state->fight->plyr_num == 0) {
        start_pos = &g_game_info.misc->player0.position;
        start_ang = &g_game_info.misc->player0.angles;
    } else {
        start_pos = &g_game_info.misc->player1.position;
        start_ang = &g_game_info.misc->player1.angles;
    }

    hero_model_proc = load_hero_model(bgnd_animations[TRIAL_ANI_MONK]);
    if (hero_model_proc != 0) {
        player_object = mission_state->fight->mirror_a;
        player_object->flags.hidden = 1;
        xfer_proc(hero_model_proc, p_animate);
        animation = (AnimPdata*)pdata_of_proc(hero_model_proc);
        MK_LATCH_SET(
            mission_state->monk_process.proc,
            mission_state->monk_process.instance,
            hero_model_proc);

        monk = (MkObj*)MK_LIVE((MkHdr*)animation->object.obj, animation->object.instance);

        if (monk != 0) {
            monk->light_flags = player_object->light_flags;
            GX_VECT_COPY(&monk->pos.value, start_pos);
            GX_VECT_COPY(&monk->ang.value, start_ang);
            monk->flags.scale_active = 1;
            monk->scale.value.x = 1.1f;
            monk->scale.value.y = 1.1f;
            monk->scale.value.z = 1.1f;
            monk->flags.pin_animation = 0;
            MK_LATCH_SET(mission_state->monk.obj, mission_state->monk.instance, monk);
            insert_ground_me_mkobj(monk);
            monk->flags.launched = 1;
            monk->flags.bit09_6 = 1;
        }

        monk_script_process = _create_mkproc_generic_bigstack(0x9007, TRIAL_PROC_PRIORITY, p_idle, 0, 0);
        if (monk_script_process != 0) {
            set_process_as_scriptable(monk_script_process);
            MK_LATCH_SET(
                mission_state->script_process.proc,
                mission_state->script_process.instance,
                monk_script_process);
            monk_script_process->pre_destroy = pw_konquest_trial_monk;
            monk_script_process->destroy_cb = ps_konquest_trial_monk;
        }
        atc = konquest_create_monk_face_ani_texture(monk);
        if (atc != 0) {
            MK_LATCH_SET(
                mission_state->monk_face_texture.atc,
                mission_state->monk_face_texture.instance,
                atc);
        }
        return;
    }
}

static void start_hero_transform_effect(MkObj* hero) {
    int emitter;
    MkObj* effect_object;
    int fx_list;
    MkPfx* particle;

    fx_list = fx_by_owner("hero_transform_smoke", 4);
    emitter = fx_next_emitter(fx_list);
    particle = pfx_from_emitter(emitter);
    effect_object = pfx_bind_emitter_num_to_new_obj(particle, 0x6015, 0);
    get_bone_world_pos(hero, 0x10, &effect_object->pos.value);
    effect_object->flags.airborne = 1;
    update_mkobj(effect_object != 0 ? as_mkhdr(&effect_object->hdr) : 0);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x00, 1);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x14, 2);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x15, 3);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x18, 4);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x19, 5);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x04, 6);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x05, 7);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x0A, 8);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x0B, 9);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x09, 10);
    fx_restart_emit(emitter);

    fx_list = fx_by_owner("hero_transform_explode", 4);
    emitter = fx_next_emitter(fx_list);
    particle = pfx_from_emitter(emitter);
    effect_object = pfx_bind_emitter_num_to_new_obj(particle, 0x6015, 0);
    get_bone_world_pos(hero, 0x10, &effect_object->pos.value);
    effect_object->flags.airborne = 1;
    update_mkobj(effect_object != 0 ? as_mkhdr(&effect_object->hdr) : 0);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x00, 1);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x14, 2);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x15, 3);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x18, 4);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x19, 5);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x04, 6);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x05, 7);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x0A, 8);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x0B, 9);
    fx_restart_emit(emitter);
    emitter = fx_next_emitter(emitter);
    pfx_bind_emitter_num_to_obj_bone(particle, hero, 0x09, 10);
    fx_restart_emit(emitter);
}

static float p_finish_transform_monk(void) {
    Vec position = {4000.0f, 0.0f, 4000.0f};
    Vec angles = {0.0f, 0.0f, 0.0f};
    MkObj* sidekick;
    MkObj* monk_object;
    MkProc* monk_process;
    AnimPdata* anim_pdata;
    MkObj* player_obj;

    player_obj = mission_state->fight->mirror_a;
    sidekick = MK_LIVE(
        mission_state->fight->pdata->sidekick.obj,
        mission_state->fight->pdata->sidekick.instance);
    monk_process = monk_process = (MkProc*)MK_LIVE(
        mission_state->monk_process.proc,
        mission_state->monk_process.instance);
    if (monk_process != 0) {
        anim_pdata = (AnimPdata*)pdata_of_proc(monk_process);
        anim_pdata->step = -0.8f;
    } else {
        aproc->vtbl
            ->jump_sleep(p_idle, 0.0f);
        return 0.0f;
    }
    monk_object = trial_get_monk();
    xfer_proc(monk_process, p_anim_idle);
    set_anim_script_frame(
        anim_pdata, bgnd_animations[TRIAL_ANI_MONK_TRANSFORM], 0x43, 32.0f);
    GX_VECT_COPY(&monk_object->pos.value, &player_obj->pos.value);
    GX_VECT_COPY(&monk_object->ang.value, &player_obj->ang.value);
    update_mkobj(monk_object != 0 ? as_mkhdr(&monk_object->hdr) : 0);
    start_hero_transform_effect(player_obj);
    shake_camera(3, 0.03f);
    _mkproc_sleep_ticks = 15.0f;
    aproc->vtbl->sleep();

    xfer_camera(p_idle, 1);
    hide_player(mission_state->fight->pdata, 1);
    move_player(player_obj, &position, &angles);
    if (sidekick != 0) {
        GX_VECT_COPY(&sidekick->pos.value, &position);
    }
    monk_object->flags.hidden = 0;
    while (anim_pdata->frame > 0.0f) {
        animpdata_ani_1_frame(anim_pdata);
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();
    }
    anim_pdata->step = 1.0f;
    xfer_proc(monk_process, p_animate);
    transition_to_anim_script(
        anim_pdata, bgnd_animations[TRIAL_ANI_MONK], 0x40, 0.1f);
    aproc->vtbl
        ->jump_sleep(p_idle, 0.0f);
    return 0.0f;
}

static float p_finish_transform_player(void) {
    MkProc* animation_process;
    AnimPdata* animation;
    MkObj* monk_obj;

    monk_obj = trial_get_monk();
    animation_process = MK_LIVE(mission_state->fight->pdata->anim.proc, mission_state->fight->pdata->anim.instance);
    animation = (AnimPdata*)pdata_of_proc(animation_process);
    monk_obj = trial_get_monk();

    xfer_proc(animation_process, p_anim_idle);
    set_anim_script_frame(
        animation, bgnd_animations[TRIAL_ANI_TRANSFORM], 0x43, 63.0f);
    GX_VECT_COPY(&plyr_obj->pos.value, &monk_obj->pos.value);
    update_mkobj(
        plyr_obj != 0 ? as_mkhdr(&plyr_obj->hdr) : 0);
    start_hero_transform_effect(plyr_obj);
    shake_camera(3, 0.03f);
    _mkproc_sleep_ticks = 15.0f;
    aproc->vtbl->sleep();

    plyr_obj->flags.scale_active = 1;
    plyr_obj->scale.value.z = 1.0f;
    plyr_obj->scale.value.x = 1.0f;
    plyr_obj->scale.value.y = 0.8f;
    plyr_obj->flags.hidden = 0;
    monk_obj->flags.hidden = 1;

    while (animation->frame < animation->high_frame - 10.0f) {
        animpdata_ani_1_frame(animation);
        if (plyr_obj->scale.value.y < 1.0f) {
            plyr_obj->scale.value.y += 0.02f;
        } else {
            plyr_obj->scale.value.y = 1.0f;
        }
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();
    }
    plyr_obj->scale.value.y = 1.0f;
    update_mkobj(
        plyr_obj != 0 ? as_mkhdr(&plyr_obj->hdr) : 0);
    plyr_obj->flags.scale_active = 0;
    aproc->vtbl
        ->jump_sleep(j_exit_blend_stance, 0.0f);
    return 0.0f;
}

static float p_transform_into_player(void) {
    MkProc* monk_process;
    AnimPdata* animation;
    MkProc* player_process;

    monk_process = MK_LIVE(mission_state->monk_process.proc, mission_state->monk_process.instance);
    if (monk_process != 0) {
        animation = (AnimPdata*)pdata_of_proc(monk_process);
        animation->step = 0.8f;
        xfer_proc(monk_process, p_anim_idle);
        transition_to_anim_script(
            animation, bgnd_animations[TRIAL_ANI_MONK_TRANSFORM], 0x43, 0.05f);
        animpdata_ani_to_frame_x(animation, 32.0f);
        snd_req(SND_MONK_TRANSFORM);
        player_process = mission_state->fight->idle_proc;
        xfer_player_proc(player_process, p_finish_transform_player);
        while (player_process->entry == p_finish_transform_player) {
            animpdata_ani_1_frame(animation);
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
        }
    }
    aproc->vtbl
        ->jump_sleep(p_idle, 0.0f);
    return 0.0f;
}

static float p_transform_into_monk(void) {
    MkProc* script_proc;
    MkProc* player_anim_proc = plyr_anim_proc;
    AnimPdata* animation = plyr_anim_pdata;

    script_proc = MK_LIVE(mission_state->script_process.proc, mission_state->script_process.instance);
    if (player_anim_proc != 0 && animation != 0) {
        xfer_proc(player_anim_proc, p_anim_idle);
        animation->step = -1.0f;
        transition_to_anim_script_frame(
            animation, bgnd_animations[TRIAL_ANI_TRANSFORM], 0x43, 0.05f,
            105.0f);
        plyr_obj->flags.scale_active = 1;
        plyr_obj->scale.value.z = 1.0f;
        plyr_obj->scale.value.x = 1.0f;
        plyr_obj->scale.value.y = 1.0f;
        while (animation->frame > 63.0f) {
            animpdata_ani_1_frame(animation);
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
        }
        snd_req(SND_MONK_TRANSFORM);
        xfer_proc(script_proc, p_finish_transform_monk);
        while (script_proc->entry == p_finish_transform_monk) {
            animpdata_ani_1_frame(animation);
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
        }
    }
    aproc->vtbl
        ->jump_sleep(j_exit_blend_stance, 0.0f);
    return 0.0f;
}

static void trial_transform_monk(int into_monk) {
    MkObj* monk_obj;
    MkProc* script_proc;
    MkProc* player_process;

    monk_obj = trial_get_monk();
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    if (monk_obj != 0) {
        if (into_monk == 0) {
            script_proc = MK_LIVE(
                mission_state->script_process.proc,
                mission_state->script_process.instance);
            if (script_proc == 0) {
                return;
            }
            if (mission_state->transform_complete == 0) {
                xfer_proc(script_proc, p_transform_into_player);
                while (script_proc->entry == p_transform_into_player) {
                    _mkproc_sleep_ticks = 1.0f;
                    aproc->vtbl->sleep();
                }
            }
        } else {
            player_process = mission_state->fight->idle_proc;
            xfer_proc(player_process, p_transform_into_monk);
            while (player_process->entry == p_transform_into_monk) {
                _mkproc_sleep_ticks = 1.0f;
                aproc->vtbl->sleep();
            }
        }
    }
    mission_state->transform_complete = 1;
}

void trial_setup_fight(void) {
    PlyrInfo* player;
    PlyrInfo* drone;

    if (g_game_info.plyr0.player_state == 2) {
        player = &g_game_info.plyr1;
        drone = &g_game_info.plyr0;
    } else {
        player = &g_game_info.plyr0;
        drone = &g_game_info.plyr1;
    }
    drone->player_index =
        konquest_save_data.player_a & 0xFFFF;
    drone->flags_word =
        (int)konquest_save_data.player_a >> 16;
    player->player_index =
        konquest_save_data.player_b & 0xFFFF;
    player->flags_word =
        (int)konquest_save_data.player_b >> 16;
    force_bgnd_num =
        konquest_save_data.background_and_flags & 0xFFFF;
}

PlyrInfo* trial_get_drone_info(void) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return 0;
    }
    return mission_state->drone;
}

void trial_game_init(void) {
    char mission_name[64];
    mission_state = (struct KonquestMissionState*)get_mkhdr(
        &vtbl_mkpdata_generic, sizeof(struct KonquestMissionState));
    if (mission_state == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return;
    }
    konquest_save_data.passed_last_mission = 0;
    konquest_save_data.progression = 0;
    zero_pdata_payload(sizeof(*mission_state), &mission_state->hdr);
    MK_LATCH_SET(mission_state_item.state, mission_state_item.instance, mission_state);
    if (g_game_info.plyr0.player_state == 2) {
        mission_state->fight =
            &g_game_info.plyr0;
        mission_state->drone =
            &g_game_info.plyr1;
    } else {
        mission_state->fight =
            &g_game_info.plyr1;
        mission_state->drone =
            &g_game_info.plyr0;
    }
    unassign_player(mission_state->drone);
    g_game_info.pads[CONTROLLER_PORT_COUNT].flag_bits.connected = 1;
    assign_player(CONTROLLER_PORT_COUNT);
    g_game_info.pads[CONTROLLER_PORT_COUNT].flag_bits.connected = 0;
    set_game_switch_maps();
    mission_state->display_flags =
        konquest_save_data.display_flags | 4;
    mission_state->drone_difficulty = konquest_save_data.drone_difficulty;
    mission_state->mission_index = konquest_save_data.next_mission;
    mission_state->current_setup_function = 1;
    mission_state->damage_scale[0] = 1.0f;
    mission_state->damage_scale[1] = 1.0f;
    if (mission_state->display_flags & 1) {
        mission_state->trial_type = 2;
    }
    load_ssf(konquest_region_data[konquest_save_data.region].art_files);
    load_string_bank(
        0x20000,
        konquest_region_data[konquest_save_data.region].string_bank);
    sprintf(
        mission_name, "mission_%03d.mko",
        mission_state->mission_index);
    mission_state->tick_script =
        cmdscript_loadfile_by_name(0x10, mission_name);
    trial_load_monk();
    add_art_section_by_name_async_language(
        0x2001E, "trial_sprites.sec");
    wait_for_slot_load(0x2001E);
    load_font(6);
    load_font(7);
    mission_state->tune_table =
        get_data_table_by_name("bgnd_music");
    if (mission_state->tune_table == 0) {
        STRIPPED_DEBUG_STATEMENT();
    }
    g_game_info.plyr0.life = 1.0f;
    g_game_info.plyr1.life = 1.0f;
    g_game_info.plyr0.max_life = 1.0f;
    g_game_info.plyr1.max_life = 1.0f;
}

void trial_round_init(void) {
    int i;
    struct KonquestRequiredSequenceList* list;
    MkProc* proc;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }

    trial_camera_init();

    push_game_state(6);

    trial_transform_monk(0);

    mission_state->player_one_wrapup_state = 0;
    mission_state->player_two_wrapup_state = 0;
    mission_state->restriction_phase = 0;
    if (mission_state->display_flags & 4) {
        turn_controllers_on();
        mission_state->display_flags &= ~4;
        memset(
            &mission_state->required_sequences, 0,
            sizeof(mission_state->required_sequences));
        mission_state->progress_count = 0;
        mission_state->progress_required = 0;
        mission_state->field_2E8 = 0;
        mission_state->tick_script_function = 0;
        g_game_info.plyr0.pdata->breaker_strength = 3;
        g_game_info.plyr1.pdata->breaker_strength = 3;
        if (mission_state->current_setup_function == 0) {
            g_game_info.round_number = 1;
            mission_state->fight->field_40 = 0;
            mission_state->drone->field_40 = 0;
            mission_state->current_setup_function = 1;
        }
        CMDSCRIPT_RUN_FUNCTION(
            mission_state->tick_script, mission_state->current_setup_function);
        if (trial_show_standard_fight_messages()) {
            turn_controllers_off();
        }
        init_pwr_bars();
        if (are_powerbars_retracted()) {
            extend_powerbars();
        }
    } else {
        if (are_powerbars_retracted()) {
            init_pwr_bars();
            extend_powerbars();
        }
        start_powerbar_monitor();
    }
    pop_game_state();

    if (mission_state->trial_type == 1) {
        list = &mission_state->required_sequences;
        for (i = 0; i < list->sequence_count; i++) {
            list->entries[i].current = list->entries[i].first;
        }
        mission_state->progress_required = list->sequence_count;
        list->current_sequence = 0;
        trial_set_move_message(
            mission_state->required_sequences.entries[0].message,
            mission_state->required_sequences.entries[0].message_parameter);
    }

    if (mission_state->tick_script_function != 0) {
        proc = _create_mkproc_generic_bigstack(
            0x9003, 6, p_trial_tick, 0, 0);
        if (proc != 0) {
            set_process_as_scriptable(proc);
        }
    }
    if (mission_state->display_item_c != 0) {
        _create_mkproc_generic_nostack(
            0x9004, TRIAL_PROC_PRIORITY, p_flip_move_description, 0, 0);
        mission_state->move_description_flipped =
            is_active_player_on_the_right();
    }
    trial_show_move_message();
    increment_progress_count(0);
    if (mission_state->drone_difficulty == 8 &&
        mission_state->drone->pad_index >= 0) {
        turn_port_off(mission_state->drone->pad_index);
    }
    mission_state->field_2E8 = 0;
    g_game_info.round_timer = mission_state->round_timer;
}

static struct TrialWrapupEntry* get_wrapup_entry_to_use(
    struct TrialWrapupEntry* table) {
    struct TrialWrapupEntry* entry = 0;
    int num = 0;
    int i = 0;

    num = get_row_count_for_table_by_pointer(plyr_pdata->cmo, table);
    num = randu0(num);
    entry = table;
    for (i = 0; i < num; i++) {
        entry++;
    }
    return entry;
}

static struct TrialWrapupEntry* get_generic_success_wrapup_entry_to_use(void) {
    struct TrialWrapupEntry* entry = 0;
    int num = 0;
    int i = 0;

    num = 5;
    num = randu0(num);
    entry = generic_char_success_table;
    for (i = 0; i < num; i++) {
        entry++;
    }
    return entry;
}

static struct TrialWrapupEntry* get_generic_failure_wrapup_entry_to_use(void) {
    struct TrialWrapupEntry* entry = 0;
    int num = 0;
    int i = 0;

    num = 5;
    num = randu0(num);
    entry = generic_char_failure_table;
    for (i = 0; i < num; i++) {
        entry++;
    }
    return entry;
}

static float successful_trial_player_wrapup(void) {
    set_ani_speed(1.0f);
    blend_to_stance(0.1f);
    _mkproc_sleep_ticks = 10.0f;
    aproc->vtbl->sleep();
    mission_state->player_one_wrapup_state = 2;
    aproc->vtbl
        ->jump_sleep(j_exit_blend_stance, 0.0f);
    return 0.0f;
}

static float successful_trial_drone_wrapup(void) {
    float script_frames;
    int anim_id;
    AnimScript* animation;
    int sound_id = 0;
    LipSyncKeyframe* lipsync = 0;
    float total_time = 0.0f;
    struct TrialWrapupEntry* entry = 0;
    struct TrialWrapupData* trial_wrapup = 0;
    float sound_delay_time = 0.0f;
    int generic_char = 1;

    trial_wrapup = mission_state->drone->pdata->runtime_data->trial_wrapup_data;
    if (trial_wrapup != 0) {
        entry = get_wrapup_entry_to_use(trial_wrapup->success_table);
        trial_wrapup->selected_success = entry;
        generic_char = 0;
    } else {
        entry = get_generic_success_wrapup_entry_to_use();
        generic_char_wrapup_data.selected_success = entry;
        generic_char = 1;
    }
    sound_id = entry->sound_id;
    lipsync = entry->lip_sync;
    sound_delay_time = entry->post_sound_delay;
    set_ani_speed(1.0f);
    rotate_towards_him(0.2f);
    blend_to_stance(0.1f);
    _mkproc_sleep_ticks = 30.0f;
    aproc->vtbl->sleep();
    if (is_weapon_style(plyr_pdata->fighter_definition)) {
        plyr_weapon_hide(plyr_pdata, 0, plyr_pdata->mirror_slots);
    }
    enable_lip_synch_anim();
    total_time = duration_of_lip_sync(lipsync);
    animation = 0;
    anim_id = 0;
    script_frames = 0.0f;
    anim_id = entry->animation_id;
    if (anim_id >= 3000) {
        animation = get_animation(anim_id);
    } else {
        animation = get_animation(anim_id + 3000);
    }
    if (animation != 0 && plyr_anim_pdata != 0) {
        transition_to_anim_script(
            plyr_anim_pdata, animation, 0x4003, 0.1f);
        script_frames = animation->frame_count;
        if (script_frames > 10.0f) {
            script_frames -= 10.0f;
        }
        if (script_frames > total_time) {
            total_time = script_frames;
        }
    }
    _mkproc_sleep_ticks = sound_delay_time;
    aproc->vtbl->sleep();
    if (generic_char != 0) {
        plyr_snd_req(sound_id);
    } else {
        drone_lip_synch(sound_id, lipsync);
    }
    total_time -= sound_delay_time;
    if (total_time < 0.0f) {
        total_time = 0.0f;
    }
    _mkproc_sleep_ticks = total_time;
    aproc->vtbl->sleep();
    disable_lip_synch_anim();
    if (is_weapon_style(plyr_pdata->fighter_definition)) {
        plyr_weapon_show(plyr_pdata, 0, plyr_pdata->mirror_slots);
    }
    mission_state->player_two_wrapup_state = 2;
    aproc->vtbl->jump_sleep(j_exit_blend_stance, 0.0f);
    return 0.0f;
}

static float failed_trial_drone_wrapup(void) {
    float script_frames;
    AnimScript* failure_animation;
    int anim_id;
    int sound_id = 0;
    LipSyncKeyframe* lipsync = 0;
    float total_time = 0.0f;
    struct TrialWrapupEntry* entry = 0;
    struct TrialWrapupData* trial_wrapup = 0;
    float sound_delay_time = 0.0f;
    int generic_char = 1;

    trial_wrapup = mission_state->drone->pdata->runtime_data->trial_wrapup_data;
    if (trial_wrapup != 0) {
        entry = get_wrapup_entry_to_use(trial_wrapup->failure_table);
        trial_wrapup->selected_failure = entry;
        generic_char = 0;
    } else {
        entry = get_generic_failure_wrapup_entry_to_use();
        generic_char_wrapup_data.selected_failure = entry;
        generic_char = 1;
    }
    sound_id = entry->sound_id;
    lipsync = entry->lip_sync;
    set_ani_speed(1.0f);
    rotate_towards_him(0.2f);
    blend_to_stance(0.1f);
    _mkproc_sleep_ticks = 30.0f;
    aproc->vtbl->sleep();
    enable_lip_synch_anim();
    total_time = duration_of_lip_sync(lipsync);
    failure_animation = 0;
    anim_id = 0;
    script_frames = 0.0f;
    anim_id = entry->animation_id;
    if (anim_id >= 3000) {
        failure_animation = get_animation(anim_id);
    } else {
        failure_animation = get_animation(anim_id + 3000);
    }
    if (failure_animation != 0 && plyr_anim_pdata != 0) {
        transition_to_anim_script(
            plyr_anim_pdata, failure_animation, 3, 0.1f);
        script_frames = failure_animation->frame_count;
        if (script_frames > 10.0f) {
            script_frames -= 10.0f;
        }
        if (script_frames > total_time) {
            total_time = script_frames;
        }
    }
    _mkproc_sleep_ticks = sound_delay_time;
    aproc->vtbl->sleep();
    if (generic_char != 0) {
        plyr_snd_req(sound_id);
    } else {
        drone_lip_synch(sound_id, lipsync);
    }
    total_time -= sound_delay_time;
    if (total_time < 0.0f) {
        total_time = 0.0f;
    }
    _mkproc_sleep_ticks = total_time;
    aproc->vtbl->sleep();
    disable_lip_synch_anim();
    mission_state->player_two_wrapup_state = 2;
    aproc->vtbl->jump_sleep(j_exit_blend_stance, 0.0f);
    return 0.0f;
}

float end_of_trial_wrapup(int winner) {
    PLYR_NUM plyr_num = PLYR_NUM_PLYR1;

    if (mission_state->display_flags & 1) {
        mission_state->player_one_wrapup_state = 2;
        mission_state->player_two_wrapup_state = 2;
        return 0.0f;
    }
    if (aproc->pid == PLYR1_ID) {
        plyr_num = PLYR_NUM_PLYR1;
    } else {
        plyr_num = PLYR_NUM_PLYR2;
    }
    if (mission_state->fight->plyr_num == plyr_num) {
        if (mission_state->player_one_wrapup_state != 0) {
            mission_state->player_one_wrapup_state = 2;
            return 0.0f;
        }
        mission_state->player_one_wrapup_state = 1;
        if (winner != 0) {
            aproc->vtbl->jump_sleep(successful_trial_player_wrapup, 0.0f);
            return 0.0f;
        }
        aproc->vtbl->jump_sleep(successful_trial_player_wrapup, 0.0f);
        return 0.0f;
    }
    if (mission_state->player_two_wrapup_state != 0) {
        mission_state->player_two_wrapup_state = 2;
        return 0.0f;
    }
    mission_state->player_two_wrapup_state = 1;
    if (winner != 0) {
        aproc->vtbl->jump_sleep(failed_trial_drone_wrapup, 0.0f);
        return 0.0f;
    }
    aproc->vtbl->jump_sleep(successful_trial_drone_wrapup, 0.0f);
    return 0.0f;
}

void skip_end_of_trial_wrapup(void) {
    PLYR_NUM plyr_num = PLYR_NUM_PLYR1;

    if (aproc->pid == PLYR1_ID) {
        plyr_num = PLYR_NUM_PLYR1;
    } else {
        plyr_num = PLYR_NUM_PLYR2;
    }
    if (mission_state->fight->plyr_num == plyr_num) {
        mission_state->player_one_wrapup_state = 2;
    } else {
        mission_state->player_two_wrapup_state = 2;
    }
}
int trial_end_round(void) {
    int drone_round_limit;
    int retry;
    int mission_wins;
    int player_round_wins;
    int drone_rounds;
    int count = 0x168;
    int won = 0;

    g_game_info.flag_bits.field_bit6 = 0;
    g_game_info.flag_bits.field_bit0 = 1;
    g_game_info.plyr0.mirror_a->flags.tightrope_restricted = 0;
    g_game_info.plyr1.mirror_a->flags.tightrope_restricted = 0;
    destroy_mkprocs_pid(0x9003);
    destroy_mkprocs_pid(0x9004);
    del_string_obj_by_id(0x9005);
    del_string_obj_by_id(0x9007);
    delete_screen_obj_oid(0x9006);
    mission_state->player_one_switch_state = 0;
    mission_state->player_two_switch_state = 0;
    mission_state->field_30C = 0;

    drone_round_limit = trial_drone_wins_needed();

    if (round_winner == ROUND_WINNER_PLYR1) {
        g_game_info.plyr0.field_40++;
        if (mission_state->fight->plyr_num == PLYR_NUM_PLYR1) {
            won = 1;
        }
    } else if (round_winner == ROUND_WINNER_PLYR2) {
        g_game_info.plyr1.field_40++;
        if (mission_state->fight->plyr_num == PLYR_NUM_PLYR2) {
            won = 1;
        }
    }

    turn_controllers_off();
    g_game_info.plyr0.mirror_a->flags.face_opponent = 0;
    g_game_info.plyr1.mirror_a->flags.face_opponent = 0;
    g_game_info.plyr0.mirror_a->pos_vel.value.z = 0.0f;
    g_game_info.plyr0.mirror_a->pos_vel.value.y = 0.0f;
    g_game_info.plyr0.mirror_a->pos_vel.value.x = 0.0f;
    g_game_info.plyr1.mirror_a->pos_vel.value.z = 0.0f;
    g_game_info.plyr1.mirror_a->pos_vel.value.y = 0.0f;
    g_game_info.plyr1.mirror_a->pos_vel.value.x = 0.0f;

    if (trial_show_standard_fight_messages()) {
        end_music();
    }
    if (!trial_show_standard_fight_messages()) {
        while ((mission_state->player_one_wrapup_state < 2 ||
                mission_state->player_two_wrapup_state < 2) &&
               count != 0) {
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
            count--;
        }
    }

    player_round_wins = mission_state->fight->field_40;
    drone_rounds = mission_state->drone->field_40;
    if (trial_show_standard_fight_messages()) {
        update_plyr_medals();
        do_win_effect();
    }
    if (player_round_wins >= mission_state->num_rounds ||
        drone_rounds >= drone_round_limit) {
        winner = round_winner == ROUND_WINNER_PLYR1 ? PLYR_NUM_PLYR1
                                                    : PLYR_NUM_PLYR2;
        g_game_info.flag_bits.fatality_window = 1;
        f_fatality_finished = 1;
    }
    f_fatality_finished = 1;

    if (!trial_show_standard_fight_messages()) {
        if (won != 0 &&
            player_round_wins < mission_state->num_rounds) {
            trial_announce_success();
            trial_do_success();
        }
        f_fatality_finished = 1;
    }

    winner = -1;
    g_game_info.round_number++;
    if (player_round_wins >= mission_state->num_rounds) {
        mission_wins = get_konq_profile_value(5, mission_state->mission_index);
        mission_wins++;
        if (mission_wins >= 0xFF) {
            mission_wins = 0xFF;
        }
        set_konq_profile_value(5, mission_state->mission_index, mission_wins);

        trial_do_success();

        trial_transform_monk(1);
        _mkproc_sleep_ticks = 30.0f;
        aproc->vtbl->sleep();
        return 0;
    }

    if (drone_rounds >= drone_round_limit) {
        turn_controllers_on();
        retry = trial_do_failure();
        turn_controllers_off();
        if (retry != 0) {
            mission_state->field_2E8 = 2;
            return 0;
        }
        g_game_info.flag_bits.fatality_window = 0;
        mission_state->display_flags |= 4;
    }

    if (!trial_show_standard_fight_messages()) {
        mission_state->display_flags |= 4;
    }
    if (mission_state->display_flags & 4) {
        destroy_onscreen_fight_2d_objects();
    }

    trial_reset_state();
    if (trial_show_standard_fight_messages() ||
        (mission_state->display_flags & 8)) {
        reset_fight(1);
    } else {
        reset_fight(0);
    }
    return 1;
}

void trial_start_new_round(void) {
    g_game_info.flag_bits.field_bit0 = 0;
    if (mission_state->round_health_restoration > 0.0) {
        mission_state->fight->life +=
            mission_state->round_health_restoration;
    } else {
        mission_state->fight->life =
            mission_state->fight->max_life;
    }
    if (mission_state->fight->life > 1.0) {
        mission_state->fight->life = 1.0f;
    }
    mission_state->drone->life =
        mission_state->drone->max_life;
}

static RoundWinner trial_player_wins(int won) {
    if (won) {
        if (mission_state->fight->plyr_num == PLYR_NUM_PLYR1) {
            return ROUND_WINNER_PLYR1;
        }
        return ROUND_WINNER_PLYR2;
    }
    if (mission_state->fight->plyr_num == PLYR_NUM_PLYR1) {
        return ROUND_WINNER_PLYR2;
    }
    return ROUND_WINNER_PLYR1;
}

static int trial_drone_wins_needed(void) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return 0;
    }
    if (mission_state->display_flags & 1) {
        return mission_state->num_rounds;
    }
    return 1;
}

static float p_trial_tick(void) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return -1.0f;
    }
    if (mission_state->tick_script_function == 0) {
        return -1.0f;
    }
    CMDSCRIPT_RUN_FUNCTION(
        mission_state->tick_script, mission_state->tick_script_function);
    return 1.0f;
}

float p_konquest_register_bleeding(void) {
    PlyrPdata* pdata;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return -1.0f;
    }
    if (mode_of_play != 8 ||
        !g_game_info.flag_bits.lens_flare_enabled) {
        return -1.0f;
    }
    if (mission_state->trial_type != 0 ||
        mission_state->success_conditions[TRIAL_CONDITION_BLEEDING].required_count <= 0) {
        return -1.0f;
    }
    pdata = mission_state->drone->pdata;
    if (pdata->postround_value == 0.0f) {
        return -1.0f;
    }
    if (mission_state->fight->plyr_num == 0) {
        become_plyr2_proc();
    } else {
        become_plyr1_proc();
    }
    trial_increment_state_value(
        plyr_pdata->plyr_num, TRIAL_CONDITION_BLEEDING, 1);
    return 30.0f;
}

void trial_increment_state_value(
    int player, int state_index, int opponent_event) {
    struct KonquestSuccessCondition* conditions;
    struct KonquestSuccessCondition* entry;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    if (mode_of_play != 8 || !g_game_info.flag_bits.lens_flare_enabled) {
        return;
    }
    if (opponent_event == 0 && player != mission_state->fight->plyr_num) {
        return;
    }
    if (opponent_event == 1 && player == mission_state->fight->plyr_num) {
        return;
    }
    if (mission_state->trial_type == 0) {
        conditions = mission_state->success_conditions;
        entry = &conditions[state_index];
        if (entry->required_count <= 0 ||
            entry->current_count >= entry->required_count) {
            return;
        }
        if (register_condition(&entry->condition)) {
            increment_progress_count(1);
            conditions[state_index].current_count++;
        }
    }
}

static void increment_required_moves_progress(
    struct KonquestRequiredSequence* sequence,
    struct KonquestRequiredSequenceList* list) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    sequence->current = sequence->current->next;
    if (sequence->current == 0) {
        sequence->current = sequence->first;
        increment_progress_count(1);
        list->current_sequence++;
        if (list->current_sequence == list->sequence_count) {
            list->current_sequence = 0;
            trial_set_move_message(0, 0);
        } else {
            sequence++;
            trial_set_move_message(
                sequence->message, sequence->message_parameter);
        }
        trial_show_move_message();
    }
}

static int register_condition(
    const struct KonquestMissionCondition* condition) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return 0;
    }
    switch (condition->type) {
    case 0:
        mission_state->condition_active = 0;
        return 1;
    case 1:
        mission_state->condition_value = condition->value;
        mission_state->condition_player =
            mission_state->fight->plyr_num;
        mission_state->condition_mode = 1;
        mission_state->condition_active = 1;
        break;
    case 2:
        mission_state->condition_value = condition->value;
        mission_state->condition_player =
            mission_state->drone->plyr_num;
        mission_state->condition_mode = 1;
        mission_state->condition_active = 1;
        break;
    case 3:
        mission_state->condition_value = condition->value;
        mission_state->condition_player =
            mission_state->fight->plyr_num;
        mission_state->condition_mode = 0;
        mission_state->condition_active = 1;
        break;
    case 4:
        mission_state->condition_value = condition->value;
        mission_state->condition_player =
            mission_state->drone->plyr_num;
        mission_state->condition_mode = 2;
        mission_state->condition_active = 1;
        break;
    case 5:
        mission_state->condition_value = condition->value;
        mission_state->condition_player =
            mission_state->drone->plyr_num;
        mission_state->condition_mode = 3;
        mission_state->condition_active = 1;
        break;
    }
    return 0;
}

void trial_state_collision_check(int collision_result, int player) {
    struct KonquestSuccessCondition* success_conditions;
    int airborne;
    int damage_boost;
    struct KonquestRequiredSequenceList* sequences;
    struct KonquestRequiredSequence* move_sequence;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    if (mode_of_play != 8 || !g_game_info.flag_bits.lens_flare_enabled) {
        return;
    }
    if (mission_state->condition_active == 0) {
        return;
    }
    mission_state->condition_ticks--;
    if (mission_state->condition_ticks < 0) {
        mission_state->condition_ticks = 0;
    }
    if (mission_state->trial_type == 0) {
        success_conditions = mission_state->success_conditions;
        if (mission_state->condition_player == player) {
            airborne = is_pX_airborn(player);
            damage_boost = player == 0
                ? g_game_info.plyr1.pdata->damage_boost_until > game_tick_ctr
                : g_game_info.plyr0.pdata->damage_boost_until > game_tick_ctr;
            if ((mission_state->condition_mode == 1 &&
                 collision_result == 1) ||
                (mission_state->condition_mode == 2 && airborne != 0 &&
                 collision_result == 1) ||
                (mission_state->condition_mode == 3 && damage_boost != 0 &&
                 collision_result == 1) ||
                (mission_state->condition_mode == 0 &&
                 collision_result == 0)) {
                increment_progress_count(1);
                success_conditions[mission_state->condition_value]
                    .current_count++;
                mission_state->condition_active = 0;
            }
        }
    } else if (mission_state->trial_type == 1) {
        sequences = &mission_state->required_sequences;
        move_sequence = &sequences->entries[mission_state->condition_value];
        if (move_sequence == 0 || sequences == 0) {
            return;
        }
        if (mission_state->condition_player != player) {
            return;
        }
        if (collision_result == 0) {
            if (mission_state->condition_ticks == 0) {
                move_sequence->current = move_sequence->first;
                mission_state->condition_active = 0;
                return;
            }
        } else {
            increment_required_moves_progress(move_sequence, sequences);
            mission_state->condition_active = 0;
        }
    }
}

static void trial_reset_state(void) {
    int i;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    if (mission_state->trial_type == 0) {
        for (i = 0; i < 35; i++) {
            mission_state->success_conditions[i].current_count = 0;
        }
    } else if (mission_state->trial_type == 1) {
        for (i = 0; i < 12; i++) {
            if (mission_state->required_sequences.entries[i].first == 0) {
                break;
            }
            mission_state->required_sequences.entries[i].current =
                mission_state->required_sequences.entries[i].first;
        }
        mission_state->required_sequences.current_sequence = 0;
    } else if (mission_state->trial_type == 3) {
        mission_state->combo.complete = 0;
    }
    mission_state->condition_active = 0;
    mission_state->progress_count = 0;
    mission_state->move_message = 0;
    mission_state->move_message_param = 0;
}

void trial_add_success_condition(int index, int value, int required_count) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    mission_state->success_conditions[index].required_count = required_count;
    mission_state->success_conditions[index].condition.type = value;
    mission_state->success_conditions[index].condition.value = index;
    mission_state->progress_required = mission_state->progress_required + (unsigned char)required_count;
}

int trial_check_state(void) {
    float player_life_remaining;
    float drone_energy;
    int won = 0;
    int idx;
    struct KonquestSuccessCondition* conditions;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return 0;
    }
    if (!g_game_info.flag_bits.lens_flare_enabled) {
        return 0;
    }
    player_life_remaining = mission_state->fight->life;
    drone_energy = mission_state->drone->life;
    switch (mission_state->trial_type) {
    case 0:
        idx = 0;
        conditions = mission_state->success_conditions;
        won = 1;
        while (idx < 35 && won) {
            if (conditions[idx].current_count < conditions[idx].required_count) {
                won = 0;
            }
            idx++;
        }
        break;
    case 2:
        if (drone_energy == 0.0f) {
            won = 1;
        }
        if (g_game_info.round_timer <= 0 && is_timer_off() == 0) {
            won = 0;
        }
        break;
    case 1:
        if (mission_state->progress_count >= mission_state->progress_required) {
            won = 1;
        }
        break;
    case 3:
        won = mission_state->combo.complete;
        break;
    }
    if (mission_state->field_2E8 != 2) {
        if (won) {
            mission_state->current_setup_function =
                mission_state->next_setup_function;
            mission_state->next_setup_function = 0;
            return trial_player_wins(1);
        }
        if (drone_energy == 0.0f || player_life_remaining == 0.0f) {
            return trial_player_wins(0);
        }
        if (g_game_info.round_timer != 0 || is_timer_off() != 0) {
            return 0;
        }
    }
    if (g_game_info.round_timer <= 0) {
        return trial_player_wins(won);
    }
    return 0;
}

void trial_set_type(int type) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    mission_state->trial_type = type;
    if (type == 2) {
        mission_state->display_flags = 9;
        mission_state->randomized_side = randu0(2);
    }
}

void trial_register_attack(
    int player, unsigned char attack_type, unsigned char attack_value) {
    struct KonquestRequiredSequenceList* list;
    struct KonquestRequiredSequence* sequence;
    struct KonquestRequiredAttack* required_move;
    struct KonquestTrialScriptAttrs* attributes;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    if (mode_of_play != 8 ||
        !g_game_info.flag_bits.lens_flare_enabled) {
        return;
    }
    if (active_cmdscript != 0 && plyr_pdata != 0 &&
        active_cmdscript->mko == plyr_pdata->cmo) {
        attack_type = 3;
    }
    if (mission_state->trial_type == 1 &&
        player == mission_state->fight->plyr_num) {
        list = &mission_state->required_sequences;
        sequence = &list->entries[list->current_sequence];
        required_move = sequence->current;
        if (sequence == 0 || required_move == 0 || list == 0) {
            return;
        }
        if ((required_move->type == attack_type ||
             required_move->type == 0xFF) &&
            (required_move->value == attack_value ||
             required_move->value == 0xFF)) {
            if (required_move->flags == 0) {
                increment_required_moves_progress(sequence, list);
            } else {
                mission_state->condition_value = list->current_sequence;
                mission_state->condition_player =
                    mission_state->drone->plyr_num;
                mission_state->condition_mode = 1;
                mission_state->condition_active = 1;
                if (active_cmdscript != 0 && active_cmdscript->attrs_table != 0) {
                    attributes = active_cmdscript->attrs_table;
                    mission_state->condition_ticks = attributes->condition_ticks;
                } else {
                    mission_state->condition_ticks = 1;
                }
            }
        }
    } else if (mission_state->trial_type == 0 &&
               player == mission_state->fight->plyr_num) {
        trial_increment_state_value(player, 5, 0);
    }
}

void trial_add_required_sequence(
    const char* message, const char* message_parameter) {
    struct KonquestRequiredSequenceList* list =
        &mission_state->required_sequences;
    struct KonquestRequiredSequence* sequence =
        &list->entries[list->current_sequence];

    if (sequence == 0 || list == 0) {
        return;
    }
    sequence->message_parameter = message_parameter;
    sequence->message = message;
    list->current_sequence++;
    list->sequence_count++;
    mission_state->progress_required++;
}

void trial_add_required_attack(
    unsigned char attack, unsigned char count, int flags) {
    struct KonquestRequiredSequenceList* sequence_list =
        &mission_state->required_sequences;
    struct KonquestRequiredSequence* sequence =
        &sequence_list->entries[sequence_list->current_sequence - 1];
    struct KonquestRequiredAttack* required_attack =
        &sequence_list->attacks[sequence_list->attack_count];

    if (sequence == 0 || required_attack == 0 || sequence_list == 0) {
        return;
    }
    required_attack->type = attack;
    required_attack->value = count;
    required_attack->flags = flags;
    required_attack->next = 0;
    if (sequence->current != 0) {
        sequence->current->next = required_attack;
    } else {
        sequence->first = required_attack;
    }
    sequence->current = required_attack;
    sequence_list->attack_count++;
}

void trial_set_combo_requirement(int hits, float damage) {
    mission_state->combo.hits = hits;
    mission_state->combo.damage = damage;
}

void trial_register_combo(
    int player, int hit_count, float damage) {
    struct KonquestRequiredSequenceList* sequences;
    struct KonquestRequiredSequence* move_sequence;
    int complete;
    struct KonquestComboRequirement* combo;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    if (mode_of_play != 8 || mission_state->fight == 0 ||
        player == mission_state->fight->plyr_num ||
        !g_game_info.flag_bits.lens_flare_enabled) {
        return;
    }
    if (mission_state->trial_type == 3) {
        complete = 0;
        combo = &mission_state->combo;
        if (combo->damage > 0.0f && damage >= combo->damage) {
            complete = 1;
        }
        if (combo->hits > 0) {
            if (hit_count >= combo->hits) {
                complete = 1;
            } else {
                complete = 0;
            }
        }
        combo->complete = complete;
    } else if (mission_state->trial_type == 1) {
        if (player != mission_state->fight->plyr_num) {
            sequences = &mission_state->required_sequences;
            move_sequence = &sequences->entries[sequences->current_sequence];
            if (move_sequence != 0) {
                move_sequence->current = move_sequence->first;
            }
        }
    }
}

void trial_clear_provision(void) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    if (plyr_obj != mission_state->fight->mirror_a) {
        return;
    }
    mission_state->condition_active = 0;
}

void trial_set_move_message(
    const char* message, const char* parameter) {
    mission_state->move_message = message;
    mission_state->move_message_param = parameter;
}

static void create_backdrop_item(
    ScreenObjLatch* latch, unsigned int art_id, int x, int y,
    int priority, int width, int height) {
    ScreenObj* object = MK_LIVE(latch->object, latch->instance);

    if (object == 0) {
        object = load_2d_pfxobj(0x2001E, 0x9006, art_id, 0, priority);
        if (object != 0) {
            MK_LATCH_SET(latch->object, latch->instance, object);
        }
    }
    if (object != 0) {
        object->x = x;
        object->y = y;
        object->flag_bits.scaled = 1;
        object->flag_bits.hidden = 0;
        object->scale.x = width;
        object->scale.y = height;
        pfx_2d_obj_set_alpha(object, 0xA5);
    }
}

static void show_background_box(
    int style, int x, int y, int priority, int width, int height) {
    ScreenObjLatch* box = &mission_state->background_boxes[style * 5];

    create_backdrop_item(
        &box[0], 0x0A93000D, x + 1, y + 1, priority, width - 2,
        height - 2);
    create_backdrop_item(
        &box[1], 0x0A93000E, x, y, priority, width, 1);
    create_backdrop_item(
        &box[2], 0x0A93000E, x, y + height, priority, width, 1);
    create_backdrop_item(
        &box[3], 0x0A93000E, x, y, priority, 1, height);
    create_backdrop_item(
        &box[4], 0x0A93000E, x + width, y, priority, 1, height);
}

static void trial_show_move_message(void) {
    StringObj* string;
    char buf[36];
    SwitchMapEntry* button_map;

    if (mission_state->display_item_c != 0) {
        if (mission_state->move_message != 0) {
            string = MK_LIVE(mission_state->move_string.object, mission_state->move_string.instance);
            if (string != 0) {
                update_string_obj(string, 6, mission_state->move_message);
            } else {
                string = MOVE_MESSAGE_STRING(mission_state->move_message);
                if (string != 0) {
                    MK_LATCH_SET(
                        mission_state->move_string.object,
                        mission_state->move_string.instance,
                        string);
                }
            }
            if (*mission_state->move_message != ' ') {
                show_background_box(
                    1, MOVE_MESSAGE_BOX_X(string->text_w), MOVE_MESSAGE_BOX_Y, 0x24,
                    string->text_w + 0x14, 0x1A);
            } else {
                hide_background_box(1);
            }
        }

        if (mission_state->move_message_param != 0) {
            strcpy(buf, mission_state->move_message_param);
            button_map =
                g_game_info.pads[mission_state->fight->pad_index].switch_map;
            rewrite_button_string(
                movelist_charmap, buf,
                mission_state->move_description_flipped, button_map);
            string = MK_LIVE(mission_state->move_param_string.object, mission_state->move_param_string.instance);
            if (string != 0) {
                update_string_obj(string, 7, buf);
            } else {
                string = string_right_xy(
                    0x9007, 7, buf, screen_width - 0x28,
                    MOVE_PARAM_Y, 0x22);
                if (string != 0) {
                    MK_LATCH_SET(
                        mission_state->move_param_string.object,
                        mission_state->move_param_string.instance,
                        string);
                }
            }
            if (*mission_state->move_message_param != ' ') {
                show_background_box(
                    0, screen_width - 0x28 - string->text_w - 10,
                    MOVE_PARAM_BOX_Y, 0x24, string->text_w + 0x14, 0x22);
            } else {
                hide_background_box(0);
            }
        }
    }
}

static void increment_progress_count(unsigned char increment) {
    StringObj* string;
    char text[44];

    mission_state->progress_count = mission_state->progress_count + increment;
    if (mission_state->progress_count >=
        mission_state->progress_required) {
        mission_state->progress_count =
            mission_state->progress_required;
    }
    if (increment > 0) {
        snd_req(SND_TRIAL_PROGRESS);
    }
    if (increment > 0 && (mission_state->display_flags & 2)) {
        mission_state->drone->life = 1.0f;
    }
    if (mission_state->display_item_a != 0) {
        sprintf(
            text, mission_state->display_format,
            mission_state->progress_count,
            mission_state->progress_required);
        string = MK_LIVE(mission_state->progress_string.object,
            mission_state->progress_string.instance);
        if (string != 0) {
            update_string_obj(string, 6, text);
        } else {
            string = PROGRESS_STRING(text);
            if (string != 0) {
                MK_LATCH_SET(
                    mission_state->progress_string.object,
                    mission_state->progress_string.instance,
                    string);
            }
        }
        show_background_box(
            2, PROGRESS_BOX_X(string->text_w), PROGRESS_BOX_Y, 0x24,
            string->text_w + 0x14, PROGRESS_BOX_H);
    }
}

int get_konquest_drone_switch_state(int player) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return 0;
    }
    if (player == 0) {
        return mission_state->player_one_switch_state;
    }
    return mission_state->player_two_switch_state;
}

void drone_set_switch_state(int player, unsigned int switch_state) {
    MkObj* player_object;
    MkObj* second;
    unsigned int* switch_ptr;

    if ((player == 0 && mission_state->fight->plyr_num == 0) ||
        (player == 1 && mission_state->fight->plyr_num == 1)) {
        player_object = g_game_info.plyr0.mirror_a;
        second = g_game_info.plyr1.mirror_a;
        switch_ptr = &mission_state->player_one_switch_state;
    } else {
        player_object = g_game_info.plyr1.mirror_a;
        second = g_game_info.plyr0.mirror_a;
        switch_ptr = &mission_state->player_two_switch_state;
    }
    if (is_a_to_the_right_of_b(player_object, second) != 0) {
        *switch_ptr = (switch_state & 0xFFFF5FFF) |
            ((switch_state & 0x8000) >> 2) |
            ((switch_state & 0x2000) << 2);
    } else {
        *switch_ptr = switch_state;
    }
}

void drone_dispatch_switches(int player) {
    int switch_index;
    unsigned int switch_flag;
    SwitchMapEntry* map;
    unsigned int sw_state;
    PlyrInfo* info;
    int controller;
    SwitchPdata* proc_pdata;
    MkProc* switch_process;

    if ((player == 0 && mission_state->fight->plyr_num == 0) ||
        (player == 1 && mission_state->fight->plyr_num == 1)) {
        map = g_game_info.pads[0].switch_map;
        controller = 0;
        sw_state = mission_state->player_one_switch_state;
        info = &g_game_info.plyr0;
    } else {
        map = g_game_info.pads[1].switch_map;
        controller = 1;
        sw_state = mission_state->player_two_switch_state;
        info = &g_game_info.plyr1;
    }
    for (switch_index = 0, switch_flag = 1; switch_index < 16; switch_index++, switch_flag <<= 1) {
        if ((sw_state & switch_flag) != 0) {
            switch_process = _create_mkproc_generic_tinystack(
                0x3002, 6, map[switch_index].proc_fn, sizeof(SwitchPdata), &proc_pdata);
            if (switch_process != 0) {
                switch_process->pre_destroy = pre_switchp;
                switch_process->destroy_cb = post_switchp;
                proc_pdata->player = info;
            }
        }
    }
}

static void wait_for_player_to_stand(int player) {
    MkProc* idle_process;
    int timeout = 0xF0;

    if ((player == 0 && mission_state->fight->plyr_num == 0) ||
        (player == 1 && mission_state->fight->plyr_num == 1)) {
        idle_process = g_game_info.plyr0.idle_proc;
    } else {
        idle_process = g_game_info.plyr1.idle_proc;
    }
    if (idle_process == 0) {
        return;
    }
    while (timeout && idle_process->entry == getup_from_ground) {
        timeout--;
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();
    }
}

static float p_run_special_move(void) {
    CMDSCRIPT_CALL_PLAYER_FUNCTION(
        plyr_pdata->cmo, active_cmdscript->unk28);
    return -1.0f;
}

void drone_do_special_move(int player, int script_function) {
    PlyrInfo* fighter;
    CmdScript* script;

    if ((player == 0 && mission_state->fight->plyr_num == 0) ||
        (player == 1 && mission_state->fight->plyr_num == 1)) {
        fighter = mission_state->fight;
    } else {
        fighter = mission_state->drone;
    }
    script = get_cmdscript_for_proc(fighter->idle_proc);
    if (script == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return;
    }
    script->unk28 = script_function;
    xfer_proc(fighter->idle_proc, p_run_special_move);
}

void drone_change_to_style(int player, int style) {
    int attempts = 0;
    PlyrInfo* info;
    PlyrPdata* fighter;
    int* current_style;
    MkProc* process;
    SwitchPdata* data;

    if ((player == 0 && mission_state->fight->plyr_num == 0) ||
        (player == 1 && mission_state->fight->plyr_num == 1)) {
        info = mission_state->fight;
    } else {
        info = mission_state->drone;
    }
    fighter = info->pdata;
    current_style = &fighter->player_slot;
    wait_for_player_to_stand(player);
    while (*current_style != style && attempts < 5) {
        process = _create_mkproc_generic_tinystack(
            0x3002, 6, switch_proc_advance_moveset,
            sizeof(SwitchPdata), &data);
        if (process != 0) {
            process->pre_destroy = pre_switchp;
            process->destroy_cb = post_switchp;
            data->player = info;
        }
        _mkproc_sleep_ticks = 15.0f;
        aproc->vtbl->sleep();
        attempts++;
    }
}

void drone_set_position(
    int player, float x, float y, float z) {
    PlyrInfo* fighter;
    Vec position;

    position.x = x;
    position.y = y;
    position.z = z;
    if (mission_state->fight->plyr_num == 1) {
        GX_VECT_NEGATE_XZ(&position);
    }
    if (player == 0) {
        fighter = mission_state->fight;
    } else {
        fighter = mission_state->drone;
    }
    move_player(
        fighter->mirror_a, &position,
        &fighter->mirror_a->ang.value);
    force_midpoint_calculation_update = 1;
}

void drone_set_health(int player, float health) {
    float* current_health;

    if ((player == 0 && mission_state->fight->plyr_num == 0) ||
        (player == 1 && mission_state->fight->plyr_num == 1)) {
        current_health = &g_game_info.plyr0.life;
    } else {
        current_health = &g_game_info.plyr1.life;
    }
    *current_health = health;
}

void drone_apply_damage(int player, float damage) {
    if ((player == 0 && mission_state->fight->plyr_num == 0) ||
        (player == 1 && mission_state->fight->plyr_num == 1)) {
        adjust_p1_life(damage);
    } else {
        adjust_p2_life(damage);
    }
}

static float call_mission_script(void) {
    if ((unsigned int)active_cmdscript->unk28 != 0) {
        CMDSCRIPT_RUN_FUNCTION(
            mission_state->tick_script, active_cmdscript->unk28);
    }
    if (aproc->pid == 0x1001 || aproc->pid == 0x1002) {
        aproc->vtbl
            ->jump_sleep(j_exit, 0.0f);
        return 0.0f;
    }
    for (;;) {
        _mkproc_sleep_ticks = 60.0f;
        aproc->vtbl->sleep();
    }
}

void drone_set_script(int player, int script_function) {
    MkProc* proc;
    CmdScript* script;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    if (player == 2) {
        proc = MK_LIVE(mission_state->script_process.proc, mission_state->script_process.instance);
        if (proc != 0) {
            script = get_cmdscript_for_proc(proc);
            script->unk28 = script_function;
            xfer_proc(proc, call_mission_script);
        }
    } else if ((player == 0 && mission_state->fight->plyr_num == 0) ||
               (player == 1 && mission_state->fight->plyr_num == 1)) {
        proc = g_game_info.plyr0.idle_proc;
        script = get_cmdscript_for_proc(proc);
        script->unk28 = script_function;
        xfer_player_proc(proc, call_mission_script);
    } else {
        proc = g_game_info.plyr1.idle_proc;
        script = get_cmdscript_for_proc(proc);
        script->unk28 = script_function;
        xfer_player_proc(proc, call_mission_script);
    }
}

float trial_run_loser_animation_script(void) {
    plyr_anim_pdata->step = 1.0f;
    face_opponent_now();
    plyr_pdata->death_type = 0xA;
    blend_to_ani(bgnd_animations[TRIAL_ANI_LOSER_START], 3, 0.1f);
    ani_to_blend_frame(10.0f);
    blend_to_ani(bgnd_animations[TRIAL_ANI_LOSER_LOOP], 0, 0.1f);
    xfer_proc(plyr_anim_proc, p_animate);
    aproc->vtbl
        ->jump_sleep(j_stay_down_dead, 0.0f);
    return 0.0f;
}

void trial_show_monk(int show) {
    MkObj* monk = trial_get_monk();

    if (monk != 0) {
        monk->flags.hidden = !show;
    }
}

void drone_face_monk(void) {
    MkObj* monk = trial_get_monk();

    if (monk != 0) {
        rotate_towards_position(0.05f, &monk->pos.value);
    }
}

void drone_blend_to_ani(
    AnimScript* animation, int transition, float blend) {
    transition_to_anim_script(
        current_anim_pdata, animation, transition, blend);
    _mkproc_sleep_ticks = 1.0f;
    aproc->vtbl->sleep();
}

void trial_set_next_setup_function(int setup_function) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    mission_state->next_setup_function = setup_function;
    mission_state->display_flags |= 4;
}

void drone_set_difficulty_level(int difficulty) {
    PlyrInfo* drone_info = mission_state->drone;
    PlyrPdata* fighter = drone_info->pdata;
    int* player_state = &drone_info->player_state;

    wait_for_player_to_stand(1);
    if (difficulty == 8) {
        if (drone_info->player_state == 0) {
            fighter->drone_handoff_pending = 1;
        }
        *player_state = 3;
    } else if (difficulty != 8) {
        if (drone_info->player_state == 3) {
            fighter->drone_handoff_pending = 1;
        }
        *player_state = 0;
    }
    mission_state->drone_difficulty = difficulty;
}

void drone_set_special_directions(int unused, int flags) {
    struct DroneOverrideInfo info;

    info.flags = flags;
    info.likelihood_scale = (flags & 1) ? 0.0f : 1.0f;
    setDroneOverrideSwitch(unused, &info);
}

static int is_active_player_on_the_right(void) {
    MkObj* fighter_obj;
    MkObj* drone_obj;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (!mission_state) {
        return 0;
    }
    fighter_obj = mission_state->fight->mirror_a;
    drone_obj = mission_state->drone->mirror_a;
    return is_a_to_the_right_of_b(fighter_obj, drone_obj);
}

static float p_flip_move_description(void) {
    int flipped;

    if (mission_state->display_item_c == 0) {
        return -1.0f;
    }
    flipped = is_active_player_on_the_right();
    if (flipped != mission_state->move_description_flipped) {
        mission_state->move_description_flipped = flipped;
        trial_show_move_message();
    }
    return 1.0f;
}

void trial_set_num_rounds(int rounds) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    mission_state->num_rounds = rounds;
}

void trial_set_round_timer(int ticks) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    mission_state->round_timer = ticks;
}

void trial_set_ending_functions(
    int winner_function, int loser_function) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    mission_state->winner_end_function = winner_function;
    mission_state->loser_end_function = loser_function;
}

void trial_show_text_window(
    int color, float x, float y, float width_scale, int string_id, int flags) {
    struct TextWindowPdata* text_pdata;
    const char* string;
    int swap_buttons = 0;
    MkProc* text_proc;
    int scaled_left;
    int pixel_y;
    int window_width;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }

    string = get_string_by_id(string_id);
    if (is_active_player_on_the_right()) {
        swap_buttons = 1;
    }

    text_proc = _create_mkproc_generic_bigstack(
        0x9002, aproc->priority + 1, p_show_text_window, sizeof(*text_pdata), &text_pdata);
    if (text_proc == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return;
    }
    zero_pdata_payload(sizeof(*text_pdata), &text_pdata->hdr);
    text_window_state = TEXT_WINDOW_OPEN;
    scaled_left = screen_width * x;
    pixel_y = DISPLAY_HEIGHT - (DISPLAY_HEIGHT * y);
    window_width = screen_width * width_scale;
    text_pdata->visible_item_count = 0;
    text_pdata->top = 0;
    text_pdata->left = scaled_left;
    text_pdata->bottom = pixel_y;
    text_pdata->priority = 0x24;
    text_pdata->width = window_width;
    text_pdata->prompt_flags = flags | 0x10;
    text_pdata->font = 6;
    text_pdata->timeout = -1;
    text_pdata->color = color;
    text_pdata->controller_port = mission_state->fight->pad_index;
    text_pdata->button_charmap = danton20_charmap;
    text_pdata->swap_buttons = swap_buttons;
    text_pdata->art_slot = 0x2001E;
    strcpy(text_pdata->text, string);
    if (text_pdata->button_charmap != 0) {
        rewrite_button_string(
            danton20_charmap, text_pdata->text, swap_buttons,
            g_game_info.pads[text_pdata->controller_port].switch_map);
    }
    set_default_switch_maps();
    while (text_window_state == TEXT_WINDOW_OPEN) {
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();
    }
    set_game_switch_maps();
}

void trial_show_spoken_text_window(
    int color, float x, float y, float width_scale,
    int string_id, int sound, int unused0, int unused1, int flags) {
    MslSoundHandle voice = 0;

    if (sound >= 0) {
        voice = snd_req(sound);
    }
    trial_show_text_window(color, x, y, width_scale, string_id, flags);
    if (voice != 0) {
        snd_stop(voice);
        return;
    }
}

void trial_do_dialog(
    int unused, int string_id,
    float unused_x, float unused_y, float unused_scale,
    unsigned int ticks, int wait) {
    unsigned int instance;
    MkProc* dialog;
    int scaled_ticks = ticks * inverse_game_speed;

    dialog = konquest_set_dialog_text(
        get_string_by_id(string_id), 0);
    calc_print_speed_for_nis_dialog(dialog, scaled_ticks);
    if (dialog != 0) {
        instance = dialog->hdr.instance;
        if (wait != 0) {
            while (MK_LIVE(&dialog->hdr, instance) != 0) {
                _mkproc_sleep_ticks = 1.0f;
                aproc->vtbl->sleep();
            }
        }
    }
}

static float p_finish_countdown(void) {
    StringObj* string;

    aproc->flags.bits.use_game_speed = 1;
    string = MK_LIVE(mission_state->countdown_string.object, mission_state->countdown_string.instance);
    if (string != 0) {
        update_string_obj(string, 1, "0");
        _mkproc_sleep_ticks = 60.0f;
        aproc->vtbl->sleep();
    }

    MK_LATCH_DESTROY(mission_state->countdown_string.object, mission_state->countdown_string.instance);
    return -1.0f;
}

void trial_start_countdown(int countdown, float x, float y) {
    char text[2];
    int change;
    int screen_x;
    int screen_y;
    StringObj* string;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    text[0] = (char)countdown + '0';
    text[1] = '\0';
    change = countdown * -1;
    screen_x = screen_width * x;
    screen_y = DISPLAY_HEIGHT * y;
    load_font(1);
    destroy_mkprocs_pid(0x900D);
    MK_LATCH_DESTROY(mission_state->countdown_string.object, mission_state->countdown_string.instance);
    string = string_center_xy(0x9005, 1, text, screen_x, screen_y, 0x22);
    if (string != 0) {
        MK_LATCH_SET(mission_state->countdown_string.object, mission_state->countdown_string.instance, string);
        display_numerical_change(string, 1, countdown, change, 60, 0x98967F);
    }
    if (_create_mkproc_generic_tinystack(
            0x900D, TRIAL_PROC_PRIORITY, p_finish_countdown, 0, 0) == 0) {
        MK_LATCH_DESTROY(mission_state->countdown_string.object, mission_state->countdown_string.instance);
    }
}

void trial_setup_onscreen_display_items(
    int item_c, int enabled, const char* format) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    mission_state->display_item_c = item_c;
    mission_state->display_item_a = enabled;
    mission_state->display_format = format;
}

void trial_set_tick_function(unsigned int script_enabled) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    mission_state->tick_script_function = script_enabled;
}

int trial_get_round_length(void) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return 0;
    }
    return mission_state->round_timer;
}

int trial_get_drone_difficulty(void) {
    int index;
    int completed;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return 0;
    }
    if (mission_state->drone_difficulty == 9) {
        completed = 0;
        for (index = 0; index < 0x1C2; index++) {
            if (p1_profile_konquest->trained_characters[index] != 0) {
                completed++;
            }
        }
        mission_state->drone_difficulty =
            7.0f * (completed / 106.0f) + 0.5f;
    }
    return mission_state->drone_difficulty;
}

void trial_set_next_mission(
    int mission, int pair_a_low, int pair_a_high,
    int pair_b_low, int pair_b_high, int value_a, int value_b,
    int background_root) {
    konquest_save_data.player_a =
        pair_a_low | (pair_a_high << 16);
    konquest_save_data.player_b =
        pair_b_low | (pair_b_high << 16);
    konquest_save_data.display_flags = value_a;
    konquest_save_data.drone_difficulty = value_b;
    konquest_save_data.next_mission = mission;
    konquest_save_data.background_and_flags =
        (konquest_save_data.background_and_flags & 0xFFFF) |
        (background_root << 16);
    fade_to_black(8, 1);
    gamelogic_jump(2, p_gamelogic);
}

float p_show_text_window(void) {
    TextWindowResult result = TEXT_WINDOW_OPEN;
    int pressed_switch = 0;
    struct TextWindowPdata* window = (struct TextWindowPdata*)apdata;

    if (window->prompt_flags & 0x10) {
        load_window_frame();
    }
    create_string_objects(window);
    set_prompt_items(window);
    if (window->prompt_flags & 0x10) {
        plot_and_show_window_frame(window);
        push_game_state(0x15);
    }

    if (window->prompt_flags & 0x20) {
        text_window_fade_in(30);
    } else if (window->prompt_flags & 0x100) {
        text_window_fade_in(10);
    }

    while (result == TEXT_WINDOW_OPEN) {
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();
        if (mcard_msg_active == 0) {
            if (((window->prompt_flags & 1) ||
                 (window->prompt_flags & 4)) &&
                check_switch_edge(
                    window->controller_port, TEXT_WINDOW_ACCEPT_SWITCH)) {
                pressed_switch = TEXT_WINDOW_ACCEPT_SWITCH;
                result = TEXT_WINDOW_ACCEPTED;
                snd_req(SND_TEXT_WINDOW_SELECT);
            }
            if ((window->prompt_flags & 0x80) &&
                check_switch_edge(
                    window->controller_port, TEXT_WINDOW_CONFIRM_SWITCH)) {
                result = TEXT_WINDOW_ACCEPTED;
                snd_req(SND_TEXT_WINDOW_SELECT);
            }
            if (((window->prompt_flags & 8) ||
                 (window->prompt_flags & 2)) &&
                TEXT_WINDOW_CANCEL_PRESSED(window->controller_port)) {
                pressed_switch = TEXT_WINDOW_CANCEL_SWITCH;
                result = TEXT_WINDOW_CANCELLED;
                snd_req(SND_TEXT_WINDOW_SELECT);
            }
            if (window->timeout > 0) {
                window->timeout--;
            }
            if (window->timeout == 0) {
                result = TEXT_WINDOW_TIMED_OUT;
            }
        }
    }

    if (window->prompt_flags & 0x10) {
        pop_game_state();
    }
    if (window->prompt_flags & 0x40) {
        text_window_fade_out(30);
    } else if (window->prompt_flags & 0x200) {
        text_window_fade_out(10);
    }

    MK_LATCH_DESTROY(window->prompt_ok.object, window->prompt_ok.instance);
    MK_LATCH_DESTROY(window->prompt_retry.object, window->prompt_retry.instance);
    MK_LATCH_DESTROY(window->prompt_548.object, window->prompt_548.instance);
    MK_LATCH_DESTROY(window->prompt_550.object, window->prompt_550.instance);
    MK_LATCH_DESTROY(window->prompt_cancel.object, window->prompt_cancel.instance);
    text_window_state = result;
    return -1.0f;
}

void text_window_fade_in(unsigned char ticks) {
    unsigned char alpha = 0;
    unsigned char step;
    unsigned char target;
    struct TextWindowPdata* window_pdata = (struct TextWindowPdata*)apdata;

    if (window_pdata == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return;
    }
    target = (unsigned char)window_pdata->color & 0xFF;
    step = target / ticks;
    do {
        pfx_2d_obj_set_alpha_by_id(0x9002, alpha);
        if (window_pdata->prompt_flags & 0x10) {
            pfx_2d_obj_set_alpha_by_id(0x9004, alpha);
        }
        if (target - step < alpha) {
            alpha = target;
        } else {
            alpha = alpha + step;
        }
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();
    } while (alpha < target);
    pfx_2d_obj_set_alpha_by_id(0x9002, target);
    if (window_pdata->prompt_flags & 0x10) {
        pfx_2d_obj_set_alpha_by_id(0x9004, target);
    }
}
static void text_window_fade_out(unsigned char ticks) {
    unsigned char alpha = 0xFF;
    unsigned char fade_rate = alpha / ticks;
    int index;
    struct TextWindowPdata* text_pdata = (struct TextWindowPdata*)apdata;
    ScreenObj* object;

    if (text_pdata == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return;
    }
    while (ticks) {
        pfx_2d_obj_set_alpha_by_id(0x9002, alpha);
        if (text_pdata->prompt_flags & 0x10) {
            pfx_2d_obj_set_alpha_by_id(0x9004, alpha);
        }
        alpha = alpha - fade_rate;
        ticks--;
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();
    }
    if (text_pdata->prompt_flags & 0x10) {
        alpha = 0xFF;
        pfx_2d_obj_set_alpha_by_id(0x9004, alpha);
        for (index = 0; index < 9; index++) {
            object = MK_LIVE(text_pdata->frame[index].object, text_pdata->frame[index].instance);
            if (object != 0) {
                object->flag_bits.hidden = 1;
            }
        }
        object = MK_LIVE(text_pdata->prompt_ok.object, text_pdata->prompt_ok.instance);
        if (object != 0) {
            object->flag_bits.hidden = 1;
        }
        object = MK_LIVE(text_pdata->prompt_retry.object, text_pdata->prompt_retry.instance);
        if (object != 0) {
            object->flag_bits.hidden = 1;
        }
        object = MK_LIVE(text_pdata->prompt_548.object, text_pdata->prompt_548.instance);
        if (object != 0) {
            object->flag_bits.hidden = 1;
        }
        object = MK_LIVE(text_pdata->prompt_cancel.object, text_pdata->prompt_cancel.instance);
        if (object != 0) {
            object->flag_bits.hidden = 1;
        }
        object = MK_LIVE(text_pdata->prompt_550.object, text_pdata->prompt_550.instance);
        if (object != 0) {
            object->flag_bits.hidden = 1;
        }
    }
    _mkproc_sleep_ticks = 1.0f;
    aproc->vtbl->sleep();
}

void plot_and_show_window_frame(struct TextWindowPdata* unused) {
    struct TextWindowPdata* pdata =
        (struct TextWindowPdata*)apdata;
    int left;
    int right;
    int bottom;
    int top;
    int font_height;
    float height_scale;
    float width_scale;

    if (pdata == 0) {
        return;
    }
    font_height = get_font_height(pdata->font);
    left = pdata->left - 0xF;
    right = pdata->left + pdata->width + 0xF;
    bottom = pdata->bottom + font_height + 3;
    top = (pdata->bottom - pdata->top) - font_height / 2;
    width_scale = ((right - left) - 3) / 16.0f;
    height_scale = ((bottom - top) - 3) / 16.0f;

    place_frame_piece(&pdata->frame[0], left, bottom, 1.0f, 1.0f, 0);
    place_frame_piece(
        &pdata->frame[1], left + 3, bottom,
        width_scale, 1.0f, 1);
    place_frame_piece(&pdata->frame[2], right, bottom, 1.0f, 1.0f, 0);
    place_frame_piece(
        &pdata->frame[3], left, top + 3,
        1.0f, height_scale, 1);
    place_frame_piece(
        &pdata->frame[4], left + 3, top + 3,
        width_scale, height_scale, 1);
    place_frame_piece(
        &pdata->frame[5], right, top + 3,
        1.0f, height_scale, 1);
    place_frame_piece(&pdata->frame[6], left, top, 1.0f, 1.0f, 0);
    place_frame_piece(
        &pdata->frame[7], left + 3, top,
        width_scale, 1.0f, 1);
    place_frame_piece(&pdata->frame[8], right, top, 1.0f, 1.0f, 0);
}

void set_prompt_items(struct TextWindowPdata* unused) {
    int y;
    struct TextWindowPdata* pdata =
        (struct TextWindowPdata*)apdata;
    ScreenObj* object;

    if (pdata == 0) {
        return;
    }
    get_font_height(pdata->font);
    y = (pdata->bottom - pdata->top) - 8;

    if (pdata->prompt_flags & 1) {
        object = MK_LIVE(pdata->prompt_ok.object, pdata->prompt_ok.instance);
        if (object == 0) {
            object = load_named_2d_pfxobj(pdata->art_slot, 0x9004, "OK_BUTTON", 0, pdata->priority - 1);
            if (object != 0) {
                MK_LATCH_SET(pdata->prompt_ok.object, pdata->prompt_ok.instance, object);
                mk_insert(&object->hdr, &aproc->pdata_list_b);
            }
        }
        if (object != 0) {
            object->flag_bits.hidden = 0;
            object->x =
                pdata->left + pdata->width - object->pfx2d->tex_w;
            object->y = y;
            pdata->visible_item_count++;
        }
    }
    if (pdata->prompt_flags & 4) {
        object = load_prompt(
            pdata, &pdata->prompt_retry, "TRY_AGAIN_BUTTON", 1);
        if (object != 0) {
            object->flag_bits.hidden = 0;
            object->x =
                pdata->left + pdata->width - object->pfx2d->tex_w;
            object->y = y;
            pdata->visible_item_count++;
        }
    }
    if (pdata->prompt_flags & 2) {
        object = load_prompt(
            pdata, &pdata->prompt_cancel, "BUTTONCANCEL", 1);
        if (object != 0) {
            object->flag_bits.hidden = 0;
            object->x = pdata->left;
            object->y = y;
            pdata->visible_item_count++;
        }
    }
    if (pdata->prompt_flags & 8) {
        object = load_prompt(
            pdata, &pdata->prompt_cancel, "RETURN_BUTTON", 0);
        if (object != 0) {
            object->flag_bits.hidden = 0;
            object->x = pdata->left;
            object->y = y;
            pdata->visible_item_count++;
        }
    }
}

void create_string_objects(struct TextWindowPdata* unused) {
    int alignment;
    StringObj* string;
    PfxColor color;
    struct TextWindowPdata* pdata;

    pdata = (struct TextWindowPdata*)apdata;
    if (pdata != 0) {
        if (pdata->prompt_flags & 0x800) {
            alignment = 1;
        } else if (pdata->prompt_flags & 0x1000) {
            alignment = 2;
        } else {
            alignment = 0;
        }
        string = create_wrapped_string(
            0x9002, load_font(pdata->font), pdata->text,
            pdata->left, pdata->bottom, pdata->width,
            0, alignment, 2);
        string->priority = pdata->priority - 2;
        color.r = (unsigned char)((pdata->color & 0xFF000000) >> 24);
        color.g = (unsigned char)((pdata->color & 0x00FF0000) >> 16);
        color.b = (unsigned char)((pdata->color & 0x0000FF00) >> 8);
        color.a = (unsigned char)pdata->color;
        pfxfont_set_string_color(&string->pfx, &color);
        pdata->top = string->text_h;
        mk_insert(&string->hdr, &aproc->pdata_list_b);
        insert_2d_obj((ScreenObj*)string);
    }
}

void load_window_frame(void) {
    int flags;
    int index;
    unsigned int artid;
    ScreenObj* screen_obj;
    struct TextWindowPdata* pdata = (struct TextWindowPdata*)apdata;

    if (pdata == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return;
    }
    flags = 0;
    ((ScreenObjFlags*)&flags)->hidden = 1;
    for (index = 0; index < 9; index++) {
        artid = get_artid_of_named_item_in_slot(
            pdata->art_slot, "JNY_WINDOW01", 1);
        screen_obj = load_2d_pfxobj(
            pdata->art_slot, 0x9004, artid + index, flags, pdata->priority);
        MK_LATCH_SET(
            pdata->frame[index].object, pdata->frame[index].instance,
            screen_obj);
        mk_insert(&screen_obj->hdr, &aproc->pdata_list_b);
    }
}

int trial_show_standard_fight_messages(void) {
    if (mission_state->display_flags & 1) {
        return 1;
    }
    return 0;
}

static void trial_announce_success(void) {
    static unsigned int sign_list[3] = {
        0x0A93000F, 0x0A930010, 0x0A930011
    };
    unsigned char alpha;
    unsigned short sign_index;
    ScreenObj* sign;

    if (trial_show_standard_fight_messages()) {
        return;
    }

    _mkproc_sleep_ticks = 15.0f;
    aproc->vtbl->sleep();
    snd_req(SND_TRIAL_ROUND_WON);
    sign_index = randu0(3);
    sign = load_2d_pfxobj_xy(
        0x2001E, 0x9009,
        sign_list[sign_index], 0,
        ((screen_width - 0x280) / 2) + 0xC0,
        0x138, 0x24);
    if (sign != 0) {
        for (alpha = 0; alpha < 0xF0; alpha += 8) {
            pfx_2d_obj_set_alpha(sign, alpha);
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
        }
        _mkproc_sleep_ticks = 60.0f;
        aproc->vtbl->sleep();
        for (alpha = 0xF0; alpha > 0; alpha -= 8) {
            pfx_2d_obj_set_alpha(sign, alpha);
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
        }
        if (sign->hdr.instance != 0) {
            sign->hdr.vtbl->destroy(&sign->hdr);
        }
    }
    _mkproc_sleep_ticks = 30.0f;
    aproc->vtbl->sleep();
}

static int trial_do_success(void) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return 0;
    }
    konquest_save_data.passed_last_mission = 1;
    if (mission_state->winner_end_function != 0) {
        CMDSCRIPT_RUN_FUNCTION(
            mission_state->tick_script, mission_state->winner_end_function);
    }
    return 1;
}

static int trial_do_failure(void) {
    konquest_save_data.passed_last_mission = 0;
    _mkproc_sleep_ticks = 60.0f;
    aproc->vtbl->sleep();
    if (mission_state->loser_end_function != 0) {
        CMDSCRIPT_RUN_FUNCTION(
            mission_state->tick_script, mission_state->loser_end_function);
    }
    if (text_window_state == TEXT_WINDOW_ACCEPTED) {
        if (trial_show_standard_fight_messages()) {
            g_game_info.plyr0.field_40 = g_game_info.plyr1.field_40 = 0;
            g_game_info.flag_bits.level_fatality_done = 1;
            g_game_info.round_number = 1;
            update_plyr_medals();
        } else {
            mission_state->drone->field_40 = 0;
        }
        return 0;
    }
    return 1;
}

void trial_register_script_function(unsigned int function) {
    PlyrPdata* pdata;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    if (mode_of_play != 8 ||
        !g_game_info.flag_bits.lens_flare_enabled) {
        return;
    }
    if (aproc->pid != 0x1001 && aproc->pid != 0x1002) {
        return;
    }
    pdata = plyr_pdata;
    if (pdata == 0) {
        return;
    }
    trial_register_attack(pdata->plyr_num, pdata->player_slot, function);
}

void trial_register_special_move(unsigned int move) {
    PlyrPdata* pdata;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    if (mode_of_play != 8 ||
        !g_game_info.flag_bits.lens_flare_enabled) {
        return;
    }
    if (aproc->pid != 0x1001 && aproc->pid != 0x1002) {
        return;
    }
    pdata = plyr_pdata;
    if (pdata == 0) {
        return;
    }
    trial_register_attack(pdata->plyr_num, 3, move);
}

static float fn_stub2(void) {
    return 60.0f;
}

static void enable_lip_synch_anim(void) {
    AnimPdata* anim_pdata = 0;
    PlyrPdata* pdata = (PlyrPdata*)apdata;
    MkProc* proc = 0;

    if (pdata != 0) {
        proc = MK_LIVE(pdata->anim.proc, pdata->anim.instance);
        if (proc != 0) {
            anim_pdata = (AnimPdata*)pdata_of_proc(proc);
            if (anim_pdata != 0) {
                anim_pdata->flags |= 0x4000;
            }
        }
    }
}

static void disable_lip_synch_anim(void) {
    AnimPdata* anim_pdata = 0;
    PlyrPdata* pdata = (PlyrPdata*)apdata;
    MkProc* proc = 0;

    if (pdata != 0) {
        proc = MK_LIVE(pdata->anim.proc, pdata->anim.instance);
        if (proc != 0) {
            anim_pdata = (AnimPdata*)pdata_of_proc(proc);
            if (anim_pdata != 0) {
                anim_pdata->flags &= ~0x4000;
            }
        }
    }
}

void drone_lip_synch(int sound_id, LipSyncKeyframe* keyframes) {
    KonquestLipSyncPdata* lip;
    MkProc* process;
    MkProc* face_anim_proc;
    AnimPdata* animation;

    process = _create_mkproc_generic_nostack(
        0x8232, TRIAL_PROC_PRIORITY, p_do_lip_synch, sizeof(*lip), &lip);
    if (process == 0) {
        return;
    }
    zero_pdata_payload(sizeof(*lip), &lip->hdr);
    lip->sound_handle = sound_id;
    lip->keyframes = keyframes;
    if (aproc->pid == 0x9007) {
        mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
        if (mission_state == 0) {
            return;
        }
        lip->mode = 2;
        lip->texture_latch = mission_state->monk_face_texture;
    } else if (aproc->pid == PLYR1_ID || aproc->pid == PLYR2_ID) {
        face_anim_proc = MK_LIVE(plyr_pdata->face_anim.proc, plyr_pdata->face_anim.instance);
        if (face_anim_proc != 0) {
            animation = (AnimPdata*)pdata_of_proc(face_anim_proc);
            if (animation != 0) {
                set_anim_script(animation, plyr_pdata->face_animations[0], 3);
                animation->step = 1.0f;
                animation->transition_step = 0.2f;
                animation->hand_transition = 1.0f;
                xfer_proc(face_anim_proc, p_animate);
            }
            lip->mode = 3;
            lip->player.animation = animation;
            lip->player.table = plyr_pdata->face_animations;
        }
    } else {
        STRIPPED_DEBUG_STATEMENT();
        if (process->hdr.instance != 0) {
            process->vtbl->destroy(process);
        }
    }
}

int current_player_is_drone(void) {
    PlyrPdata* drone = 0;

    if (plyr_pdata == 0) {
        return 0;
    }
    if (g_game_info.plyr0.player_state == 2) {
        drone = g_game_info.plyr1.pdata;
    } else {
        drone = g_game_info.plyr0.pdata;
    }
    if (plyr_pdata == drone) {
        return 1;
    }
    return 0;
}

void trial_restart_round(void) {
    start_mkpfx_FadeSnapShot();
    move_plyrs_to_round_start();
    start_constrain_proc();
    skip_camera_intro();
    stop_tunes();
    bgnd_music_ptr1 = snd_req(
        g_game_info.section->music_id_round_0_1);
    set_camera_destination(&camera_obj->pos.value);
    set_camera_target_angle(&camera_obj->ang.value);
    force_midpoint_calculation_update = 0;
    xfer_camera(p_camera_proc, 1);
    trial_show_monk(0);
}

static const Vec trial_stripped_vector = {0.3f, 1.32f, 7.32f};

void trial_setup_nis_scene(int setup) {
    Vec monk_pos = {1.0f, 0.0f, 6.0f};
    Vec monk_angle = {0.0f, 3.1415927f, 0.0f};
    Vec camera_pos = {0.0f, 1.5478f, 3.129f};
    Vec camera_angle = {0.0f, 3.1415927f, 0.0f};

    if (mission_state->fight ==
        &g_game_info.plyr1) {
        monk_pos.x = -1.0f;
    }

    if (setup != 0) {
        MkObj* monk = trial_get_monk();

        if (monk != 0) {
            monk->flags.pin_animation = 0;
            GX_VECT_COPY(&monk->pos.value, &monk_pos);
            GX_VECT_COPY(&monk->ang.value, &monk_angle);
            monk->flags.hidden = 0;
        }
        set_camera_position(&camera_pos);
        set_camera_angle(&camera_angle);
        start_mkpfx_FadeSnapShot();
        move_plyrs_to_round_start();
        xfer_player_proc(g_game_info.plyr0.idle_proc, j_exit);
        xfer_player_proc(g_game_info.plyr1.idle_proc, j_exit);
    }
    xfer_camera(p_idle, 0);
}

void play_background_music(int sound) {
    if (sound >= 0) {
        if (bgnd_music_ptr1 != 0) {
            snd_stop(bgnd_music_ptr1);
        }
        bgnd_music_ptr1 = snd_req(sound);
    }
}

void trial_start_tunes(void) {
    int music = 0;
    unsigned int func;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    func = check_script_function_exists(
        mission_state->tick_script, "use_scene_music");
    if (func != 0) {
        CMDSCRIPT_RUN_FUNCTION(
            mission_state->tick_script, func);
        music = active_cmdscript->registers[0].u;
    }

    if (music != 0) {
        play_background_music(
            mission_state->tune_table->script_music);
    } else if (trial_show_standard_fight_messages()) {
        if (g_game_info.round_number == 1) {
            mission_state->randomized_side = randu0(2);
            play_background_music(
                mission_state->tune_table->entries[mission_state->randomized_side].round_one_music);
        } else {
            play_background_music(
                mission_state->tune_table->entries[mission_state->randomized_side].later_round_music);
        }
    } else if (g_game_info.round_number == 1) {
        mission_state->randomized_side = randu0(3);
        play_background_music(
            mission_state->tune_table->basic_round_one_music[mission_state->randomized_side]);
    }
}

void trial_end_tunes(void) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    if (trial_show_standard_fight_messages()) {
        play_background_music(
            mission_state->tune_table->entries[mission_state->randomized_side]
                .end_music);
    }
}

void drone_set_anim_step(float step) {
    if (current_anim_pdata != 0) {
        current_anim_pdata->step = step;
    }
}

int konquest_passed_last_mission(void) {
    return konquest_save_data.passed_last_mission;
}

void trial_mirror_anims_if_needed(void) {
    if (mission_state->fight->plyr_num == 1) {
        camera_set_animation_mirror_plane(3);
    }
}

void cleanup_mission_state(void) {
    mission_state = 0;
    mission_state_item.state = 0;
    mission_state_item.instance = 0;
    current_anim_pdata = 0;
}

void trial_set_round_health_restoration(float restoration) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    if (restoration < -1.0 || restoration > 1.0) {
        STRIPPED_DEBUG_STATEMENT();
        restoration = 1.0f;
    }
    mission_state->round_health_restoration = restoration;
}

void konquest_run_ending(void) {
    fade_to_black(8, 1);
    gamelogic_jump(2, p_konquest_ending);
}

void give_koin_award(int amount, int type) {
    static const char* mission_complete[6] = {
        "MISSION COMPLETE", "MISI\323N COMPLETA", "AUFTRAG ERFOLGREICH",
        "MISSION ACCOMPLIE", "MISSIONE COMPIUTA", "MISSION COMPLETE"
    };
    static unsigned int koin_list[6] = {
        0x0A930013, 0x0A930014, 0x0A930015,
        0x0A930016, 0x0A930017, 0x0A930018
    };
    char buf[8];
    ScreenObj* sign;
    ScreenObj* koin;
    StringObj* complete_string;
    unsigned char alpha;
    StringObj* amount_string;

    duck_sounds(0.5f);
    _mkproc_sleep_ticks = 15.0f;
    aproc->vtbl->sleep();
    snd_req(SND_KOIN_AWARD);
    add_to_konq_profile_value(type + 7, amount);
    sign = load_2d_pfxobj_xy(
        0x2001E, 0x9008, 0x0A930012, 0,
        screen_width / 2 - 0x80, 0x66, 0x24);
    complete_string = create_wrapped_string(
        0x9008, load_font(3),
        mission_complete[get_language_setting()],
        screen_width / 2 - 0x71, 0x138, 0xE2, 0, 1, 0);
    complete_string->priority = 0x22;
    insert_string_obj((ScreenObj*)complete_string);
    if (type > 6) {
        STRIPPED_DEBUG_STATEMENT();
        type = 2;
    }
    koin = load_2d_pfxobj_xy(
        0x2001E, 0x9008, koin_list[type], 0,
        screen_width / 2 - 0x40, 0xB6, 0x23);
    load_font(3);
    if (amount > 99999) {
        STRIPPED_DEBUG_STATEMENT();
        amount = 99999;
    }
    sprintf(buf, "%d", amount);
    amount_string = string_center_xy(
        0x9008, 3, buf,
        screen_width / 2 + 0x17, 0xC9, 0x23);

    if (sign != 0) {
        for (alpha = 0; alpha < 0xF0; alpha += 8) {
            pfx_2d_obj_set_alpha_by_id(0x9008, alpha);
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
        }
        pfx_2d_obj_set_alpha_by_id(0x9008, 0xFF);
        _mkproc_sleep_ticks = 120.0f;
        aproc->vtbl->sleep();
        for (alpha = 0xF0; alpha > 0; alpha -= 8) {
            pfx_2d_obj_set_alpha_by_id(0x9008, alpha);
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
        }
        if (sign->hdr.instance != 0) {
            sign->hdr.vtbl->destroy(&sign->hdr);
        }
        if (koin->hdr.instance != 0) {
            koin->hdr.vtbl->destroy(&koin->hdr);
        }
        if (amount_string->hdr.instance != 0) {
            amount_string->hdr.vtbl->destroy(&amount_string->hdr);
        }
        if (complete_string->hdr.instance != 0) {
            complete_string->hdr.vtbl->destroy(&complete_string->hdr);
        }
    }
    duck_sounds(1.0f);
}

static void trial_camera_init(void) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    turn_camera_on();
    if (g_game_info.round_number == 1) {
        turn_camera_on();
        skip_camera_intro();
        if (mission_state->transform_complete == 0) {
            fade_from_black(20, 0);
        }
    } else if (trial_show_standard_fight_messages()) {
        _mkproc_sleep_ticks = 90.0f;
        aproc->vtbl->sleep();
    }
}

int trial_get_background_root(void) {
    return (int)konquest_save_data.background_and_flags >> 16;
}

void trial_debug_mission_list(int unused) {
}

void show_text(
    int font, unsigned int color, unsigned int string_id, float x, float y,
    float scale, unsigned int prompt_flags, int duration) {
    struct TextWindowPdata* pdata;
    MkProc* proc;

    if (duration <= 0x18) {
        STRIPPED_DEBUG_STATEMENT();
    }
    proc = _create_mkproc_generic_bigstack(
        0x9002, aproc->priority + 1, p_show_text_window, sizeof(*pdata), &pdata);
    if (proc == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return;
    }
    zero_pdata_payload(sizeof(*pdata), &pdata->hdr);
    pdata->visible_item_count = 0;
    pdata->top = 0;
    pdata->left = screen_width * x;
    pdata->bottom = DISPLAY_HEIGHT - (DISPLAY_HEIGHT * y);
    pdata->priority = 4;
    pdata->width = screen_width * scale;
    pdata->prompt_flags = prompt_flags;
    pdata->font = font;
#ifdef VERSION_SLUS_208_81
    pdata->timeout = duration - 0x18;
#endif
    pdata->color = color;
    pdata->button_charmap = 0;
    pdata->swap_buttons = 0;
    pdata->art_slot = 0x2001E;
#ifdef VERSION_GQNE5D
    if (prompt_flags & 0x400) {
        duration = duration * inverse_game_speed;
    }
    pdata->timeout = duration - 0x18;
#endif
    strcpy(pdata->text, get_string_by_id(string_id));
    text_window_state = TEXT_WINDOW_OPEN;
    while (text_window_state == TEXT_WINDOW_OPEN) {
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();
    }
}

void drone_set_damage_multiplier(int player, float multiplier) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    if ((player == 0 && mission_state->fight->plyr_num == 0) ||
        (player == 1 && mission_state->fight->plyr_num == 1)) {
        mission_state->damage_scale[0] = multiplier;
    } else {
        mission_state->damage_scale[1] = multiplier;
    }
}

float trial_damage_callback(int player, float damage, int damage_type) {
    PLYR_NUM opponent =
        player == PLYR_NUM_PLYR1 ? PLYR_NUM_PLYR2 : PLYR_NUM_PLYR1;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return damage;
    }
    damage *= mission_state->damage_scale[player];
    if (mission_state->restriction_flags & 4) {
        if (opponent == mission_state->fight->plyr_num &&
            !is_weapon_style(
                (&g_game_info.plyr0)[opponent]
                    .pdata->fighter_definition)) {
            damage = 0.0f;
        }
    } else if (mission_state->restriction_flags & 8) {
        if (opponent == mission_state->fight->plyr_num) {
            if (mission_state->restriction_phase == 0) {
                if (mission_state->fight->pdata->state == 0x120C) {
                    mission_state->restriction_phase = 1;
                } else {
                    damage = 0.0f;
                }
            } else if (mission_state->drone->pdata->state == 0) {
                damage = 0.0f;
                mission_state->restriction_phase = 0;
            }
        }
    } else if (mission_state->restriction_flags & 0x10) {
        if (opponent == mission_state->fight->plyr_num &&
            damage_type != 1) {
            damage = 0.0f;
        }
    }
    return damage;
}

void trial_set_special_restrictions(unsigned int restrictions) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    mission_state->restriction_flags = restrictions;
}

int trial_block_callback(int player) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return 1;
    }
    if (((player == 0 && mission_state->fight->plyr_num == 0) ||
         (player == 1 && mission_state->fight->plyr_num == 1)) &&
        (mission_state->restriction_flags & 1)) {
        return 0;
    }
    return 1;
}

int trial_change_style_callback(int player) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return 1;
    }
    if (((player == 0 && mission_state->fight->plyr_num == 0) ||
         (player == 1 && mission_state->fight->plyr_num == 1)) &&
        (mission_state->restriction_flags & 2)) {
        return 0;
    }
    return 1;
}

int trial_invisible_callback(PlyrPdata* player) {
    int player_number = player->plyr_num;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return 1;
    }
    if (player_number != mission_state->fight->plyr_num &&
        (mission_state->restriction_flags & 0x20)) {
        return 0;
    }
    return 1;
}

float p_blood_rush(void) {
    struct KonquestBloodRushPdata* pdata =
        (struct KonquestBloodRushPdata*)apdata;
    int player = pdata->player;
    float rate = pdata->rate;

    if (g_game_info.flag_bits.lens_flare_enabled) {
        if (player == 0) {
            adjust_p1_life(rate);
        } else {
            adjust_p2_life(rate);
        }
    }
    return 30.0f;
}

void drone_start_bleeding(int player, float rate) {
    struct KonquestBloodRushPdata* blood_rush;
    PlyrPdata* fighter;
    MkProc* proc;
    MkObj* obj;
    Vec velocity = {0.0f, 0.0f, 0.0f};
    Vec gush_dir = {1.0f, 0.0f, 0.0f};

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }

    if ((player == 0 && mission_state->fight->plyr_num == 0) ||
        (player == 1 && mission_state->fight->plyr_num == 1)) {
        obj = g_game_info.plyr0.mirror_a;
        fighter = g_game_info.plyr0.pdata;
        gush_dir.x = 1.0f;
    } else {
        obj = g_game_info.plyr1.mirror_a;
        fighter = g_game_info.plyr1.pdata;
        gush_dir.x = -1.0f;
    }

    start_gusher(
        heart_beat, fighter, obj, 9, &velocity, &gush_dir);

    proc = _create_mkproc_generic_nostack(
        0x501B, TRIAL_PROC_PRIORITY, p_blood_rush,
        sizeof(struct KonquestBloodRushPdata), &blood_rush);
    if (proc != 0) {
        blood_rush->player = fighter->plyr_num;
        blood_rush->rate = -1.0f * rate;
    }
}

void drone_set_handicap(int player, float handicap) {
    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return;
    }
    if ((player == 0 && mission_state->fight->plyr_num == 0) ||
        (player == 1 && mission_state->fight->plyr_num == 1)) {
        g_game_info.plyr0.max_life = handicap;
        if (g_game_info.plyr0.life > handicap) {
            g_game_info.plyr0.life = handicap;
        }
    } else {
        g_game_info.plyr1.max_life = handicap;
        if (g_game_info.plyr1.life > handicap) {
            g_game_info.plyr1.life = handicap;
        }
    }
}

int trial_never_passed_this_mission(void) {
    int times_passed;

    mission_state = MK_LIVE(mission_state_item.state, mission_state_item.instance);
    if (mission_state == 0) {
        return 0;
    }
    times_passed = get_konq_profile_value(5, mission_state->mission_index);
    if (times_passed > 0) {
        return 0;
    }
    return 1;
}
