#include "runtime/plyr_anim_pdata.h"
#include "runtime/anims.h"
#include "runtime/mk_cmdscript.h"
#include "runtime/mk_pdata.h"
#include "runtime/mk_vtbl.h"
#include "game/pz_fighters.h"
#include "game/bgnd.h"
#include "game/game_info.h"
#include "game/plyr_globals.h"
#include "game/ejb.h"
#include "game/plyr.h"
#include "game/anim_tables.h"
#include "platform/display_metrics.h"
#include "game/minigames.h"
#include "game/pz_fatality.h"
#include "math/gxMath.h"
#include "math/mk_math.h"
#include "runtime/mk_obj.h"
#include "runtime/image.h"
#include "runtime/plyr_pdata.h"
#include "runtime/asset.h"
#include "runtime/cstring.h"
#include "runtime/utils.h"
#include "game/moves.h"
#include "game/pz_moves.h"
#include "game/pfxscript.h"
#include "game/vect_macros.h"

struct PuzzleObjectMotion {
    MkHdr hdr;
    int complete;
    Vec start;
    Vec target;
    Vec velocity;
    PuzzleObjectArrivalFn arrival;
    ScreenObj* object;
    float gravity_step;
    float gravity_accumulator;
    int minimum_velocity_y;
    int bounce_enabled;
    int rise_ticks;
    int fall_ticks;
    int lifetime;
    int target_ticks;
    AniTextureControl* texture_control;
    int arrived;
};

ScriptSlot* pz_shared_cmo;
struct PuzzleFighterMoveTables g_pz_fighter_tables;
PuzzleFightersEngine g_pz_fighters_engine;
AnimScript* pz_shared_ani[PZ_ANI_COUNT];

static float p_plyr_pz_fighter_loop(void);
static float pz_fighter_move_into_desired_position(void);
static float p_objects_moving(void);
static float pz_fighter_move_into_fighting_position_now(void);

PuzzleFighterMove* pz_get_fighter_move(void) {
    return &g_pz_fighters_engine.fighter_move;
}

PlyrPdata* pz_get_pdata_by_id(unsigned int player) {
    if (player == 0) {
        return g_game_info.plyr0.pdata;
    }
    return g_game_info.plyr1.pdata;
}

MkProc* pz_fighter_get_player_proc(unsigned int player) {
    if (player == 0) {
        return g_game_info.plyr0.idle_proc;
    }
    return g_game_info.plyr1.idle_proc;
}

MkObj* pz_fighter_get_player_obj(unsigned int player) {
    if (player == 0) {
        return g_game_info.plyr0.mirror_a;
    }
    return g_game_info.plyr1.mirror_a;
}

int pz_fighter_close_enough_to_super_move(unsigned int player) {
    if (puzzle_fighter_get_super_bar_level(player) > 0.95f) {
        return 1;
    }
    return 0;
}

static int pz_fighter_really_close_enough_to_super_move(unsigned int player) {
    if (puzzle_fighter_get_super_bar_level(player) > 0.98f) {
        return 1;
    }
    return 0;
}

static int pz_fighter_about_to_super_move_with_other_fighter_not_close(
    unsigned int* player) {
    if (pz_fighter_really_close_enough_to_super_move(0) &&
        !pz_fighter_close_enough_to_super_move(1)) {
        *player = 0;
        return 1;
    }
    if (pz_fighter_really_close_enough_to_super_move(1) &&
        !pz_fighter_close_enough_to_super_move(0)) {
        *player = 1;
        return 1;
    }
    return 0;
}

int pz_fighter_should_he_breakout(void) {
    return g_pz_fighters_engine.breakout;
}

float pz_fighter_check_breakout(void) {
    if (g_pz_fighters_engine.breakout == 1) {
        aproc->vtbl->jump_sleep(pz_fighter_exit, 0.0f);
        return 0.0f;
    }
    return 0.0f;
}

int pz_fighter_is_winning_big(unsigned int player) {
    if (player == 1) {
        if (g_pz_fighters_engine.balance > 0.5f) {
            return 1;
        }
    } else if (g_pz_fighters_engine.balance < -0.5f) {
        return 1;
    }
    return 0;
}

int pz_fighter_is_losing_big(unsigned int player) {
    if (player == 0) {
        if (g_pz_fighters_engine.balance > 0.5f) {
            return 1;
        }
    } else if (g_pz_fighters_engine.balance < -0.5f) {
        return 1;
    }
    return 0;
}

static float p_plyr_pz_fighter_loop(void) {
    rotate_towards_him(0.8f);
    return 1.0f;
}

float p_plyr_pz_fighter_entry(void) {
    int player;

    if (plyr_pdata->fatality_shove_active == 1) {
        plyr_pdata->fatality_shove_active = 0;
        aproc->vtbl->jump_sleep(pz_fighter_dizzy, 0.0f);
        return 0.0f;
    }

    blend_to_stance(0.1f);
    if ((plyr_pdata->state & 0x400) != 0) {
        _mkproc_sleep_ticks = 10.0f;
        aproc->vtbl->sleep();
    }

    player = plyr_pdata->plyr_num;
    if (player == 0) {
        if (plyr_pdata->state != 0x2000 ||
            g_pz_fighters_engine.fighter_state[0] != PZ_FIGHTER_STATE_TARGETED) {
            g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_IDLE;
        }
    } else if (plyr_pdata->state != 0x2000 ||
               g_pz_fighters_engine.fighter_state[1] != PZ_FIGHTER_STATE_TARGETED) {
        g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_IDLE;
    }

    init_ground_move();
    plyr_obj->flags.bit09_4 = 1;
    back_to_normal();
    pz_fighter_set_y_constrain(plyr_obj, 0, 0.0f);
    aproc->vtbl->jump_sleep(p_plyr_pz_fighter_loop, 0.0f);
    return 0.0f;
}

float p_plyr_pz_fighter_start(void) {
    if (g_pz_fighters_engine.start_flag_bits.enabled == 0) {
        return 1.0f;
    }

    face_opponent_now();
    if (plyr_pdata->plyr_num == 1 &&
        plyr_obj->flags.bit0A_6 == 1) {
        plyr_obj->flags.bit0A_6 = 1 - plyr_obj->flags.bit0A_6;
    }
    glitch_to_stance(1.0f);
    _mkproc_sleep_ticks = 1.0f;
    aproc->vtbl->sleep();
    aproc->vtbl->jump_sleep(p_plyr_pz_fighter_entry, 0.0f);
    return 0.0f;
}

static void pz_fighter_get_edge_post(int player, Vec* post) {
    if (player == 0) {
        GX_VECT_COPY(post, &g_pz_fighters_engine.fighter_posts[0]);
    } else {
        GX_VECT_COPY(post, &g_pz_fighters_engine.fighter_posts[1]);
    }
}

float pz_fighter_fetch_plyr_to_home_post_distance(int player) {
    MkObj* fighter;
    Vec post;
    float dx;
    float dz;

    fighter = pz_fighter_get_player_obj(player);
    pz_fighter_get_edge_post(player, &post);
    dx = post.x - fighter->pos.value.x;
    dz = post.z - fighter->pos.value.z;
    return dx * dx + dz * dz;
}

float pz_fighter_fetch_distance_to_center_pos(void) {
    int player = plyr_pdata->plyr_num;
    MkObj* fighter;
    float dx;
    float dz;
    float distance;

    if ((unsigned int)player == 0) {
        fighter = g_game_info.plyr0.mirror_a;
    } else {
        fighter = g_game_info.plyr1.mirror_a;
    }
    dx = g_pz_fighters_engine.center.x - fighter->pos.value.x;
    dz = g_pz_fighters_engine.center.z - fighter->pos.value.z;
    distance = dx * dx + dz * dz;

    if ((player == 0) &&
        (g_pz_fighters_engine.center.x < fighter->pos.value.x)) {
        distance *= -1.0f;
    }
    if ((player == 1) &&
        (g_pz_fighters_engine.center.x > fighter->pos.value.x)) {
        distance *= -1.0f;
    }
    return distance;
}

static void pz_fighter_calculate_start_pos(void) {
    float screen_scale = 1.0f;
    float player1_idle_x;
    float player1_idle_y;
    float player1_idle_z;
    float player2_idle_x;
    float player2_idle_y;
    float player2_idle_z;
    float player1_x_offset;
    float player1_z_offset;
    float player2_x_offset;
    float player2_z_offset;
    float center_x_delta;
    float center_z_delta;
    float post1_scale;
    float post2_scale;

    if (screen_width > 650) {
        screen_scale = 1.1f;
    }

    player1_idle_y = g_game_info.plyr0.mirror_a->pos.value.y;
    player2_idle_y = g_game_info.plyr1.mirror_a->pos.value.y;

    center_x_delta = g_pz_fighters_engine.arena_axis.x *
                     g_pz_fighters_engine.balance;
    center_z_delta = g_pz_fighters_engine.arena_axis.z *
                     g_pz_fighters_engine.balance;
    g_pz_fighters_engine.center.x = 0.0f;
    g_pz_fighters_engine.center.z = 0.0f;
    g_pz_fighters_engine.center.y = 0.0f;
    g_pz_fighters_engine.center.x =
        center_x_delta + g_pz_fighters_engine.center.x;
    g_pz_fighters_engine.center.z =
        center_z_delta + g_pz_fighters_engine.center.z;

    player1_x_offset = 0.5f * g_pz_fighters_engine.arena_axis.x;
    player1_z_offset = 0.5f * g_pz_fighters_engine.arena_axis.z;
    player2_x_offset = -0.5f * g_pz_fighters_engine.arena_axis.x;
    player2_z_offset = -0.5f * g_pz_fighters_engine.arena_axis.z;
    player1_idle_x = player1_x_offset + g_pz_fighters_engine.center.x;
    player1_idle_z = player1_z_offset + g_pz_fighters_engine.center.z;
    player2_idle_x = player2_x_offset + g_pz_fighters_engine.center.x;
    player2_idle_z = player2_z_offset + g_pz_fighters_engine.center.z;
    g_pz_fighters_engine.player1_idle.x = player1_idle_x;
    g_pz_fighters_engine.player1_idle.y = player1_idle_y;
    g_pz_fighters_engine.player1_idle.z = player1_idle_z;
    g_pz_fighters_engine.player2_idle.x = player2_idle_x;
    g_pz_fighters_engine.player2_idle.y = player2_idle_y;
    g_pz_fighters_engine.player2_idle.z = player2_idle_z;

    post1_scale = -1.6f * screen_scale;
    post2_scale = 1.6f * screen_scale;

    g_pz_fighters_engine.fighter_posts[0].x =
        g_pz_fighters_engine.arena_axis.x * post1_scale;
    g_pz_fighters_engine.fighter_posts[0].z =
        g_pz_fighters_engine.arena_axis.z * post1_scale;
    g_pz_fighters_engine.fighter_posts[1].x =
        g_pz_fighters_engine.arena_axis.x * post2_scale;
    g_pz_fighters_engine.fighter_posts[1].z =
        g_pz_fighters_engine.arena_axis.z * post2_scale;
}

static void pz_fighter_snap_players_into_center_pos(void) {
    move_player(
        g_game_info.plyr0.mirror_a,
        &g_pz_fighters_engine.player1_idle,
        &g_game_info.plyr0.mirror_a->ang.value);
    move_player(
        g_game_info.plyr1.mirror_a,
        &g_pz_fighters_engine.player2_idle,
        &g_game_info.plyr1.mirror_a->ang.value);
}

static void pz_fighter_snap_to_distance(
    float desired_distance_squared, float current_distance_squared) {
    Vec my_position;
    Vec my_angle;
    Vec his_position;
    Vec his_angle;
    Vec direction;
    float desired_distance;
    float current_distance;
    float correction;
    float my_x_offset;
    float my_z_offset;
    float his_x_offset;
    float his_z_offset;

    current_distance = gxMathFastSqrt(current_distance_squared);
    desired_distance = gxMathFastSqrt(desired_distance_squared);
    correction = (current_distance - desired_distance) / 2.0f;

    GX_VECT_COPY(&my_position, &plyr_obj->pos.value);
    GX_VECT_COPY(&my_angle, &plyr_obj->ang.value);
    GX_VECT_COPY(&his_position, &his_obj->pos.value);
    GX_VECT_COPY(&his_angle, &his_obj->ang.value);

    xz_unit_vector(&direction, &my_position, &his_position);
    my_angle.y = gxMathArcTanYX(direction.x, direction.z);
    my_angle.y = 0.000005992112f *
                 (float)(((int)(166886.1f * my_angle.y)) & 0xFFFFF);
    his_angle.y = 3.1415927f + my_angle.y;
    his_angle.y = 0.000005992112f *
                  (float)(((int)(166886.1f * his_angle.y)) & 0xFFFFF);
    my_x_offset = direction.x * correction;
    my_z_offset = direction.z * correction;
    my_position.x += my_x_offset;
    my_position.z += my_z_offset;
    his_x_offset = direction.x * (-1.0f * correction);
    his_z_offset = direction.z * (-1.0f * correction);
    his_position.x += his_x_offset;
    his_position.z += his_z_offset;
    move_player(plyr_obj, &my_position, &my_angle);
    move_player(his_obj, &his_position, &his_angle);
    xz_distance_between_players();
}

void pz_fighters_calc_distance_to_desired_idle_pos(
    float* player1_distance, float* player2_distance) {
    float dx;
    float dz;

    dx = g_game_info.plyr0.mirror_a->pos.value.x -
         g_pz_fighters_engine.player1_idle.x;
    dz = g_game_info.plyr0.mirror_a->pos.value.z -
         g_pz_fighters_engine.player1_idle.z;
    *player1_distance = dx * dx + dz * dz;
    if (dx > 0.0f) {
        *player1_distance = -1.0f * *player1_distance;
    }

    dx = g_game_info.plyr1.mirror_a->pos.value.x -
         g_pz_fighters_engine.player2_idle.x;
    dz = g_game_info.plyr1.mirror_a->pos.value.z -
         g_pz_fighters_engine.player2_idle.z;
    *player2_distance = dx * dx + dz * dz;
    if (dx < 0.0f) {
        *player2_distance = -1.0f * *player2_distance;
    }
}

void pz_fighters_calc_distance_to_desired_idle_pos_abs(
    float* player1_distance, float* player2_distance,
    float* player1_absolute, float* player2_absolute) {
    MkObj* player1 = g_game_info.plyr0.mirror_a;
    MkObj* player2;
    float dx;
    float dz;

    dx = player1->pos.value.x - g_pz_fighters_engine.player1_idle.x;
    dz = player1->pos.value.z - g_pz_fighters_engine.player1_idle.z;
    *player1_distance = dx * dx + dz * dz;
    *player1_absolute = *player1_distance;
    if (dx > 0.0f) {
        *player1_distance = -1.0f * *player1_distance;
    }

    player2 = g_game_info.plyr1.mirror_a;
    dx = player2->pos.value.x - g_pz_fighters_engine.player2_idle.x;
    dz = player2->pos.value.z - g_pz_fighters_engine.player2_idle.z;
    *player2_distance = dx * dx + dz * dz;
    *player2_absolute = *player2_distance;
    if (dx < 0.0f) {
        *player2_distance = -1.0f * *player2_distance;
    }
}

static float pz_fighter_move_into_fighting_position_now(void) {
    pz_fighter_walk_FB_true(
        pz_fighter_walk_until_fight_distance, 120, 1);
    aproc->vtbl->jump_sleep(pz_fighter_exit, 0.0f);
    return 0.0f;
}

void pz_fighter_move_into_fighting_position(void) {
    if (pz_fighter_walk_until_fight_distance() != 1) {
        if (his_pdata->state == 0 &&
            his_pdata->fatality_shove_active == 0 &&
            his_pdata->previous_state != 0x4203) {
            xfer_proc(
                pz_fighter_get_player_proc(his_pdata->plyr_num),
                pz_fighter_move_into_fighting_position_now);
        }
        pz_fighter_walk_FB_true(
            pz_fighter_walk_until_fight_distance, 120, 1);
    }
}

static float pz_fighter_move_into_desired_position(void) {
    MkObj* player1 = g_game_info.plyr0.mirror_a;
    MkObj* player2;
    float dz;
    float dx;
    float distance1;
    float distance2;
    float distance;

    dx = player1->pos.value.x - g_pz_fighters_engine.player1_idle.x;
    dz = player1->pos.value.z - g_pz_fighters_engine.player1_idle.z;
    distance1 = dx * dx + dz * dz;
    if (dx > 0.0f) {
        distance1 = -1.0f * distance1;
    }

    player2 = g_game_info.plyr1.mirror_a;
    dx = player2->pos.value.x - g_pz_fighters_engine.player2_idle.x;
    dz = player2->pos.value.z - g_pz_fighters_engine.player2_idle.z;
    distance2 = dx * dx + dz * dz;
    if (dx < 0.0f) {
        distance2 = -1.0f * distance2;
    }

    distance = distance2;
    if (plyr_pdata->plyr_num == 0) {
        distance = distance1;
    }
    if (distance < -0.005f) {
        pz_fighter_walk_FB_true(
            pz_fighter_walk_until_danger_or_in_wrong_direction, 120, 0);
    } else if (distance > 0.005f) {
        pz_fighter_walk_FB_true(
            pz_fighter_walk_until_danger_or_in_wrong_direction, 120, 1);
    }
    aproc->vtbl->jump_sleep(p_plyr_pz_fighter_entry, 0.0f);
    return 0.0f;
}

static int pz_fighter_check_in_desired_positions(void) {
    float player1_distance;
    float player2_distance;
    int moved = 0;

    g_pz_fighters_engine.fighters_positioned = 0;
    pz_fighters_calc_distance_to_desired_idle_pos(
        &player1_distance, &player2_distance);
    if (player1_distance < -0.1f || player1_distance > 0.1f) {
        g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_MOVING;
        xfer_proc(
            pz_fighter_get_player_proc(0),
            pz_fighter_move_into_desired_position);
        moved = 1;
    }
    if (player2_distance < -0.1f || player2_distance > 0.1f) {
        g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_MOVING;
        xfer_proc(
            pz_fighter_get_player_proc(1),
            pz_fighter_move_into_desired_position);
        moved = 1;
    }
    return moved;
}

static int pz_fighter_check_in_desired_position(unsigned int player) {
    float player1_distance;
    float player2_distance;
    float distance;
    int moved = 0;

    g_pz_fighters_engine.fighters_positioned = 0;
    pz_fighters_calc_distance_to_desired_idle_pos(
        &player1_distance, &player2_distance);
    distance = player == 0 ? player1_distance : player2_distance;
    if (distance < -0.1f || distance > 0.1f) {
        if (player == 0) {
            g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_MOVING;
        } else if (player == 1) {
            g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_MOVING;
        }
        xfer_proc(
            pz_fighter_get_player_proc(player),
            pz_fighter_move_into_desired_position);
        moved = 1;
    }
    return moved;
}

static int pz_fighter_check_in_desired_position_backwards_only(
    unsigned int player) {
    float player1_distance;
    float player2_distance;
    float distance;
    int moved = 0;

    g_pz_fighters_engine.fighters_positioned = 0;
    pz_fighters_calc_distance_to_desired_idle_pos(
        &player1_distance, &player2_distance);
    distance = player == 0 ? player1_distance : player2_distance;
    if (distance < -0.1f) {
        if (player == 0) {
            g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_MOVING;
        } else if (player == 1) {
            g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_MOVING;
        }
        xfer_proc(
            pz_fighter_get_player_proc(player),
            pz_fighter_move_into_desired_position);
        moved = 1;
    }
    return moved;
}

static int pz_fighter_taunt_the_other_plyr(unsigned int player) {
    if (player == 0) {
        g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_ACTING;
    } else {
        g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_ACTING;
    }
    xfer_proc(pz_fighter_get_player_proc(player), pz_fighter_random_taunt);
    g_pz_fighters_engine.taunt_timer = 300;
    return 1;
}

static int pz_fighter_laught_at_other_plyr(unsigned int player) {
    if (player == 0) {
        g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_ACTING;
    } else {
        g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_ACTING;
    }
    xfer_proc(pz_fighter_get_player_proc(player), pz_fighter_laugh_small);
    g_pz_fighters_engine.taunt_timer = 360;
    return 1;
}

void pz_fighter_startup_attack(
    AnimScript* animation, float frame, float blend_rate, float step,
    float weight, unsigned int voice_event, unsigned int whoosh_event,
    int transition, unsigned int reaction_mode, float desired_distance) {
    float distance;
    float correction;

    if ((g_pz_fighters_engine.fighter_move.active_flags &
         PZ_FIGHTER_DISTANCE_FIXED) == 0) {
        distance = xz_distance_between_players();
        if (desired_distance < 0.65f &&
            g_pz_fighters_engine.force_repel == 0) {
            g_game_info.plyr0.mirror_a->flags.bit09_4 = 0;
            g_game_info.plyr1.mirror_a->flags.bit09_4 = 0;
        }

        if (distance > desired_distance - 0.2f &&
            distance < desired_distance + 0.2f) {
            pz_fighter_snap_to_distance(desired_distance, distance);
        } else if (distance > desired_distance - 1.0f &&
                   distance < desired_distance + 1.75f) {
            correction =
                (gxMathFastSqrt(distance) -
                 gxMathFastSqrt(desired_distance)) /
                5.0f;
            if (correction < 0.0f) {
                force_away(-1.0f * correction, 5, 0.9f, 3);
            } else {
                force_forward(correction, 5, 0.9f, 3);
            }
        }
    }

    if ((g_pz_fighters_engine.fighter_move.active_flags & PZ_FIGHTER_REACTION_BLOCKED) != 0 &&
        reaction_mode != 2) {
        if (reaction_mode == 1 ||
            (reaction_mode == 4 &&
             randu0(100) < 25)) {
            pz_fighter_reaction_xfer_him(PZ_REACT_BLOCK_LO);
        } else {
            pz_fighter_reaction_xfer_him(PZ_REACT_BLOCK_HI);
        }
        if (his_pdata->plyr_num == 0) {
            g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_BLOCKING;
        } else {
            g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_BLOCKING;
        }
    }

    attack_to_frame_x(
        animation, frame, blend_rate, step, weight,
        voice_event, whoosh_event, transition);
}

float pz_fighter_ani_attack(
    float end_frame, float reaction_frame, const int reaction,
    float hit_distance, unsigned int reaction_mode) {
    int frame_clamped = 0;
    int reaction_started;
    reaction_started = 0;

    while (plyr_anim_pdata->frame <= end_frame && frame_clamped == 0) {
        advance_anim(plyr_anim_pdata);
        pose_anim(plyr_anim_pdata, 1);
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();

        if (plyr_anim_pdata->frame >= end_frame) {
            frame_clamped = 1;
            plyr_anim_pdata->frame = end_frame;
        }

        if (reaction_mode != 2 &&
            (g_pz_fighters_engine.fighter_move.active_flags & PZ_FIGHTER_REACTION_ENABLED) != 0 &&
            reaction_started == 0 &&
            plyr_anim_pdata->frame >= reaction_frame &&
            xz_distance_between_players() < hit_distance) {
            reaction_started = 1;
            pz_fighter_reaction_xfer_him(reaction);
        }
    }

    if (reaction_started == 0 &&
        (g_pz_fighters_engine.fighter_move.active_flags & PZ_FIGHTER_REACTION_ENABLED) != 0) {
        if (his_pdata->plyr_num == 0) {
            g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_IDLE;
        } else {
            g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_IDLE;
        }
    } else if (reaction_started == 1) {
        if (his_pdata->plyr_num == 0) {
            g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_HIT;
        } else {
            g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_HIT;
        }
    }
    his_pdata->state &= ~0x800;
    return 0.0f;
}

void pz_fighter_dont_fudge_desired_distance(void) {
    g_pz_fighters_engine.fighter_move.active_flags |= PZ_FIGHTER_DISTANCE_FIXED;
}

void pz_fighter_attack(
    AnimScript* animation, PuzzleAttackParameters* attack, int reaction) {
    float weight = attack->weight;

    if (attack->walk_to_range == 1) {
        pz_fighter_move_into_fighting_position();
        if (g_pz_fighters_engine.breakout == 1) {
            aproc->vtbl->jump_sleep(pz_fighter_exit, 0.0f);
        }
    }

    if (attack->has_followup == 0) {
        g_pz_fighters_engine.fighter_move.has_followup = 0;
    } else {
        g_pz_fighters_engine.fighter_move.has_followup = 1;
    }
    if (g_pz_fighters_engine.fighter_move.continuation_allowed) {
        g_pz_fighters_engine.fighter_move.continuation_enabled = 1;
    } else {
        g_pz_fighters_engine.fighter_move.continuation_enabled = 0;
    }
    if (attack->ignore_distance == 1) {
        weight = 0.0f;
    }

    pz_fighter_startup_attack(
        animation, attack->frame, attack->blend_rate, attack->step,
        weight, attack->voice_event, attack->whoosh_event, attack->transition,
        attack->reaction_mode, attack->desired_distance);
    pz_fighter_ani_attack(
        attack->end_frame, attack->reaction_frame, reaction,
        attack->hit_distance, attack->reaction_mode);
    g_pz_fighters_engine.force_repel = 0;
}

void pz_fighter_force_repel_during_attack(void) {
    g_pz_fighters_engine.force_repel = 1;
}

float pz_fighter_process_random_fatality_event(
    PuzzleFighterMove* move, PuzzleFatalityProcessFn reaction) {
    PlyrPdata* fighter = pz_get_pdata_by_id(move->player);

    if ((fighter->state & 0x200) != 0) {
        return 0.0f;
    }

    if (move->player == 0) {
        g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_ACTING;
        g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_TARGETED;
    } else {
        g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_ACTING;
        g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_TARGETED;
    }

    fighter->state |= 0x1200;
    move->active_flags = PZ_FIGHTER_REACTION_ENABLED;
    g_pz_fighters_engine.move_active = 1;
    xfer_proc(pz_fighter_get_player_proc(move->player), reaction);
    return 0.0f;
}

static float pz_fighter_handle_move(PuzzleFighterMove* move) {
    PlyrPdata* pdata;
    unsigned int script_move;
    float distance;
    int opponent;

    script_move = move->script_move;
    distance = pz_fighter_fetch_plyr_to_home_post_distance(move->player);
    pdata = pz_get_pdata_by_id(move->player);
    if (distance < 2.45f) {
        move->distance_class = PZ_DISTANCE_CLOSE;
    } else if (distance < 6.2f) {
        move->distance_class = PZ_DISTANCE_MEDIUM;
    } else {
        move->distance_class = PZ_DISTANCE_FAR;
    }
    if (script_move == 3) {
        opponent = 0;
        if (move->player == 0) {
            opponent = 1;
        }
        if (pz_fighter_close_enough_to_super_move(opponent) == 1) {
            script_move = 5;
        }
    }
    if (move->player == 0) {
        g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_ACTING;
        g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_TARGETED;
    } else {
        g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_ACTING;
        g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_TARGETED;
    }
    pdata->state |= 0x1200;
    move->active_flags = PZ_FIGHTER_REACTION_ENABLED;
    if (script_move >= PZ_SCRIPT_MOVE_COUNT) {
        return 0.0f;
    }
    move->script_move = script_move;
    xfer_proc(
        pz_fighter_get_player_proc(move->player),
        pz_fighter_perform_scripted_move);
    return 0.0f;
}

#define PZ_PREPARE_FIGHTER_EVENT(move)                                        \
    do {                                                                     \
        float distance =                                                     \
            pz_fighter_fetch_plyr_to_home_post_distance((move)->player);     \
        PlyrPdata* pdata = pz_get_pdata_by_id((move)->player);               \
        if (distance < 2.45f) {                                              \
            (move)->distance_class = PZ_DISTANCE_CLOSE;                      \
        } else if (distance < 6.2f) {                                        \
            (move)->distance_class = PZ_DISTANCE_MEDIUM;                     \
        } else {                                                             \
            (move)->distance_class = PZ_DISTANCE_FAR;                        \
        }                                                                    \
        if ((move)->player == 0) {                                           \
            g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_ACTING; \
            g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_TARGETED; \
        } else {                                                             \
            g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_ACTING; \
            g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_TARGETED; \
        }                                                                    \
        pdata->state |= 0x1200;                                              \
        (move)->active_flags = PZ_FIGHTER_REACTION_ENABLED;                  \
    } while (0)

static float pz_fighter_handle_special_move(PuzzleFighterMove* move) {
    PZ_PREPARE_FIGHTER_EVENT(move);
    xfer_proc(
        pz_fighter_get_player_proc(move->player),
        pz_fighter_perform_special_move);
    return 0.0f;
}

static float pz_fighter_handle_relief_move(PuzzleFighterMove* move) {
    PZ_PREPARE_FIGHTER_EVENT(move);
    xfer_proc(
        pz_fighter_get_player_proc(move->player),
        pz_fighter_perform_relief_move);
    return 0.0f;
}

static float pz_fighter_handle_peak_move(PuzzleFighterMove* move) {
    PZ_PREPARE_FIGHTER_EVENT(move);
    xfer_proc(
        pz_fighter_get_player_proc(move->player),
        pz_fighter_perform_peak_move);
    return 0.0f;
}

static float pz_fighter_handle_ohno_move(PuzzleFighterMove* move) {
    PZ_PREPARE_FIGHTER_EVENT(move);
    xfer_proc(
        pz_fighter_get_player_proc(move->player),
        pz_fighter_perform_ohno_move);
    if (move->player == 0) {
        xfer_proc(
            g_game_info.plyr1.idle_proc,
            pz_fighter_perform_other_guy_ohno);
    } else {
        xfer_proc(
            g_game_info.plyr0.idle_proc,
            pz_fighter_perform_other_guy_ohno);
    }
    return 0.0f;
}

static float pz_fighter_handle_in_super_move(PuzzleFighterMove* move) {
    PZ_PREPARE_FIGHTER_EVENT(move);
    xfer_proc(
        pz_fighter_get_player_proc(move->player),
        pz_fighter_perform_holding_onto_super_move);
    if (move->player == 0) {
        xfer_proc(
            g_game_info.plyr1.idle_proc,
            pz_fighter_perform_other_guy_holding_onto_super_move);
    } else {
        xfer_proc(
            g_game_info.plyr0.idle_proc,
            pz_fighter_perform_other_guy_holding_onto_super_move);
    }
    return 0.0f;
}

static float pz_fighter_handle_ohyeah_move(PuzzleFighterMove* move) {
    PZ_PREPARE_FIGHTER_EVENT(move);
    xfer_proc(
        pz_fighter_get_player_proc(move->player),
        pz_fighter_perform_ohyeah_move);
    if (move->player == 0) {
        xfer_proc(
            g_game_info.plyr1.idle_proc,
            pz_fighter_perform_other_guy_ohyeah);
    } else {
        xfer_proc(
            g_game_info.plyr0.idle_proc,
            pz_fighter_perform_other_guy_ohyeah);
    }
    return 0.0f;
}

static float pz_fighter_handle_super_move_available(PuzzleFighterMove* move) {
    PZ_PREPARE_FIGHTER_EVENT(move);
    xfer_proc(
        pz_fighter_get_player_proc(move->player),
        pz_fighter_perform_super_move_just_enabled);
    if (move->player == 0) {
        xfer_proc(
            g_game_info.plyr1.idle_proc,
            pz_fighter_perform_other_guy_super_move_just_enabled);
    } else {
        xfer_proc(
            g_game_info.plyr0.idle_proc,
            pz_fighter_perform_other_guy_super_move_just_enabled);
    }
    return 0.0f;
}

static float pz_fighter_handle_winning_big_based_on_score_move(
    PuzzleFighterMove* move) {
    PZ_PREPARE_FIGHTER_EVENT(move);
    g_pz_fighters_engine.fighter_move.has_followup = 0;
    xfer_proc(
        pz_fighter_get_player_proc(move->player),
        pz_fighter_give_present);
    return 0.0f;
}

static int pz_fighter_handle_bomb_reaction(void) {
    int handled = 0;

    pz_fighter_shake_camera(3, 0.02f);
    g_pz_fighters_engine.fighter_move.priority = PZ_PRIORITY_IMMEDIATE;
    if (g_game_info.plyr0.pdata->state != 0x605 ||
        g_pz_fighters_engine.fighter_move.bomb_reaction) {
        g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_TARGETED;
        g_game_info.plyr0.pdata->state |= 0x1200;
        xfer_proc(
            g_game_info.plyr0.idle_proc,
            pz_fighters_react_to_bomb_explosion);
        handled = 1;
    }
    if (g_game_info.plyr1.pdata->state != 0x605 ||
        g_pz_fighters_engine.fighter_move.bomb_reaction) {
        g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_TARGETED;
        g_game_info.plyr1.pdata->state |= 0x1200;
        xfer_proc(
            g_game_info.plyr1.idle_proc,
            pz_fighters_react_to_bomb_explosion);
        handled = 1;
    }
    return handled;
}

static int pz_fighter_handle_bomb_reaction_on_ground(unsigned int player) {
    PlyrPdata* pdata = pz_get_pdata_by_id(player);
    PlyrPdata* other_pdata = pdata->his_plyr_pdata;
    int handled = 0;

    pz_fighter_shake_camera(3, 0.02f);
    g_pz_fighters_engine.fighter_move.priority = PZ_PRIORITY_IMMEDIATE;
    if (pdata->state != 0x605) {
        g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_ACTING;
        pdata->state |= 0x1200;
        xfer_proc(
            pz_fighter_get_player_proc(player), pz_fighter_big_time_happy);
        handled = 1;
    }
    if (other_pdata->state != 0x605) {
        g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_HIT;
        other_pdata->state |= 0x1200;
        xfer_proc(
            pz_fighter_get_player_proc(other_pdata->plyr_num),
            pz_fighter_whatever2);
        handled = 1;
    }
    return handled;
}

static float pz_fighter_handle_off_wall_attack(PuzzleFighterMove* move) {
    PZ_PREPARE_FIGHTER_EVENT(move);
    xfer_proc(
        pz_fighter_get_player_proc(move->player),
        pz_fighter_perform_off_wall_attack);
    return 0.0f;
}

float pz_fighter_handle_distance_attack(PuzzleFighterMove* move) {
    PZ_PREPARE_FIGHTER_EVENT(move);
    xfer_proc(
        pz_fighter_get_player_proc(move->player),
        pz_fighter_perform_dist_attack);
    return 0.0f;
}

static float pz_fighter_handle_center_pos_range_attack(PuzzleFighterMove* move) {
    PZ_PREPARE_FIGHTER_EVENT(move);
    xfer_proc(
        pz_fighter_get_player_proc(move->player),
        pz_fighter_perform_center_pos_range_attack);
    return 0.0f;
}

static float pz_fighter_handle_center_pos_single_range_move(
    PuzzleFighterMove* move) {
    PZ_PREPARE_FIGHTER_EVENT(move);
    xfer_proc(
        pz_fighter_get_player_proc(move->player),
        pz_fighter_perform_center_pos_single_range_move);
    return 0.0f;
}

static float pz_fighter_handle_center_pos_single_close_move(
    PuzzleFighterMove* move) {
    PZ_PREPARE_FIGHTER_EVENT(move);
    xfer_proc(
        pz_fighter_get_player_proc(move->player),
        pz_fighter_perform_center_pos_single_close_move);
    return 0.0f;
}

static float pz_fighter_handle_center_pos_minor_adjustment(
    PuzzleFighterMove* move) {
    PZ_PREPARE_FIGHTER_EVENT(move);
    xfer_proc(
        pz_fighter_get_player_proc(move->player),
        pz_fighter_perform_center_pos_minor_adjustement);
    return 0.0f;
}

#undef PZ_PREPARE_FIGHTER_EVENT

static float pz_fighter_handle_dual_off_center_Move(PuzzleFighterMove* move) {
    PlyrPdata* pdata;
    float distance;
    unsigned int roll;
    unsigned int other_player;

    distance = pz_fighter_fetch_plyr_to_home_post_distance(move->player);
    pdata = pz_get_pdata_by_id(move->player);
    roll = randu0(100);
    other_player = 0;
    if (distance < 2.45f) {
        move->distance_class = PZ_DISTANCE_CLOSE;
    } else if (distance < 6.2f) {
        move->distance_class = PZ_DISTANCE_MEDIUM;
    } else {
        move->distance_class = PZ_DISTANCE_FAR;
    }
    if (move->player == 0) {
        g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_ACTING;
        other_player = 1;
        g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_TARGETED;
    } else {
        g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_ACTING;
        g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_TARGETED;
    }
    pdata->state |= 0x1200;
    move->active_flags = PZ_FIGHTER_REACTION_ENABLED;

    if (roll < 50) {
        xfer_proc(
            pz_fighter_get_player_proc(move->player),
            pz_fighter_light_propell);
        xfer_proc(
            pz_fighter_get_player_proc(other_player),
            pz_fighter_dummy_propell);
    } else if (roll < 75) {
        xfer_proc(
            pz_fighter_get_player_proc(move->player),
            pz_fighter_light_propell);
        xfer_proc(
            pz_fighter_get_player_proc(other_player),
            pz_fighter_smart_flippy);
    } else {
        xfer_proc(
            pz_fighter_get_player_proc(move->player),
            pz_fighter_smart_flippy);
        xfer_proc(
            pz_fighter_get_player_proc(other_player),
            pz_fighter_smart_flippy);
    }
    return 0.0f;
}

static int pz_fighter_perform_warmup(void) {
    g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_WARMUP;
    g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_WARMUP;
    g_game_info.plyr0.pdata->state |= 0x4201;
    g_game_info.plyr1.pdata->state |= 0x4201;
    if (g_pz_fighters_engine.warmup_type == 0) {
        xfer_proc(pz_fighter_get_player_proc(0), pz_fighter_bow_warmup);
        xfer_proc(pz_fighter_get_player_proc(1), pz_fighter_bow_warmup);
    } else if (g_pz_fighters_engine.warmup_type == 1) {
        if (randu0(100) < 50) {
            xfer_proc(pz_fighter_get_player_proc(0), pz_fighter_active_warmup1);
            xfer_proc(pz_fighter_get_player_proc(1), pz_fighter_active_warmup2);
        } else {
            xfer_proc(pz_fighter_get_player_proc(0), pz_fighter_active_warmup2);
            xfer_proc(pz_fighter_get_player_proc(1), pz_fighter_active_warmup1);
        }
    } else if (g_pz_fighters_engine.warmup_type == 2) {
        if (randu0(100) < 50) {
            xfer_proc(pz_fighter_get_player_proc(0), pz_fighter_showoff_warmup1);
            xfer_proc(pz_fighter_get_player_proc(1), pz_fighter_showoff_warmup2);
        } else {
            xfer_proc(pz_fighter_get_player_proc(0), pz_fighter_showoff_warmup2);
            xfer_proc(pz_fighter_get_player_proc(1), pz_fighter_showoff_warmup1);
        }
    }
    return 1;
}

static void pz_fighter_prepare_for_warmup(void) {
    if (g_pz_fighters_engine.warmup_type != 0) {
        Vec player1_position;
        Vec player2_position;
        Vec separation = {0.46f, 0.0f, 0.0f};

        GX_VECT_SUB(&player1_position, &g_game_info.plyr0.mirror_a->pos.value, &separation);
        GX_VECT_ADD(&player2_position, &g_game_info.plyr1.mirror_a->pos.value, &separation);
        move_player(g_game_info.plyr0.mirror_a, &player1_position,
                    &g_game_info.plyr0.mirror_a->ang.value);
        move_player(g_game_info.plyr1.mirror_a, &player2_position,
                    &g_game_info.plyr1.mirror_a->ang.value);
    }
}

static int pz_fighter_perform_victory(unsigned int player) {
    PlyrPdata* pdata = pz_get_pdata_by_id(player);

    if ((pdata->state & 0x200) != 0) {
        return 0;
    }
    if (player == 0) {
        g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_ROUND_WON;
    } else {
        g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_ROUND_WON;
    }
    pdata->state |= 0x4201;
    xfer_proc(pz_fighter_get_player_proc(player), pz_fighter_round_victory);
    return 1;
}

static int pz_fighter_perform_whew(unsigned int player) {
    PlyrPdata* pdata = pz_get_pdata_by_id(player);

    if ((pdata->state & 0x200) != 0) {
        return 0;
    }
    if (player == 0) {
        g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_ROUND_WON;
    } else {
        g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_ROUND_WON;
    }
    pdata->state |= 0x4201;
    xfer_proc(pz_fighter_get_player_proc(player), pz_fighter_round_whew);
    return 1;
}

static int pz_fighter_perform_big_time_happy(unsigned int player) {
    PlyrPdata* pdata = pz_get_pdata_by_id(player);

    if ((pdata->state & 0x200) != 0) {
        return 0;
    }
    if (player == 0) {
        g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_ROUND_WON;
    } else {
        g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_ROUND_WON;
    }
    pdata->state |= 0x4201;
    xfer_proc(pz_fighter_get_player_proc(player), pz_fighter_big_time_happy);
    return 1;
}

static int pz_fighter_perform_victory_punch(unsigned int player) {
    PuzzleFighterMove* move = pz_get_fighter_move();
    PlyrPdata* pdata = pz_get_pdata_by_id(player);
    MkProc* proc = g_game_info.plyr0.idle_proc;
    CmdScript* script;

    if (player == 1) {
        proc = g_game_info.plyr1.idle_proc;
    }
    if (player == 0) {
        g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_ROUND_WON;
    } else {
        g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_ROUND_WON;
    }
    pdata->state |= 0x4201;
    move->active_flags = PZ_FIGHTER_REACTION_ENABLED;
    move->player = player;
    script = get_cmdscript_for_proc(proc);
    script->unk28 = 0x2E;
    xfer_player_proc(proc, r_pz_call_script_function);
    return 1;
}

static int pz_fighter_perform_ground_pound(unsigned int player) {
    PlyrPdata* pdata = pz_get_pdata_by_id(player);

    if ((pdata->state & 0x200) != 0) {
        return 0;
    }
    if (player == 0) {
        g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_ROUND_LOST;
    } else {
        g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_ROUND_LOST;
    }
    pdata->state |= 0x4201;
    xfer_proc(pz_fighter_get_player_proc(player), pz_fighter_round_ground_pound);
    return 1;
}

static int pz_fighter_perform_WTF(unsigned int player) {
    PlyrPdata* pdata = pz_get_pdata_by_id(player);

    if ((pdata->state & 0x200) != 0) {
        return 0;
    }
    if (player == 0) {
        g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_ROUND_LOST;
    } else {
        g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_ROUND_LOST;
    }
    pdata->state |= 0x4201;
    xfer_proc(pz_fighter_get_player_proc(player), pz_fighter_WTF);
    return 1;
}

static int pz_fighter_perform_failure(unsigned int player) {
    PlyrPdata* pdata = pz_get_pdata_by_id(player);

    if ((pdata->state & 0x200) != 0) {
        return 0;
    }
    if (player == 0) {
        g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_ROUND_LOST;
    } else {
        g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_ROUND_LOST;
    }
    pdata->state |= 0x4201;
    xfer_proc(pz_fighter_get_player_proc(player), pz_fighter_round_failure);
    return 1;
}

static struct PuzzleProcessTable fistMoveMadeTable = {
    3,
    {
        {pz_fighter_back_and_forth_showoff, 30, 6},
        {pz_fighter_punch_dizzyfall, 60, 6},
        {pz_fighter_footstomp, 100, 0xFF},
    },
};

static void pz_fighter_first_block_has_been_placed(unsigned int player) {
    unsigned int roll = randu0(100);
    PuzzleFighterMove* move = &g_pz_fighters_engine.fighter_move;
    unsigned int index;

    move->player = player;
    move->priority = PZ_PRIORITY_IMMEDIATE;
    for (index = 0; index < fistMoveMadeTable.count; index++) {
        if (roll < fistMoveMadeTable.entries[index].chance) {
            pz_fighter_process_random_fatality_event(
                move, fistMoveMadeTable.entries[index].process);
            return;
        }
    }
}

static void pz_fighter_perform_end_of_round_anims(
    unsigned int winner, unsigned int loser) {
    unsigned int roll = randu0(100);

    if (roll < 20) {
        pz_fighter_perform_victory(winner);
        pz_fighter_perform_failure(loser);
    } else if (roll < 65 && xz_distance_between_players() < 1.2f) {
        pz_fighter_perform_victory_punch(winner);
    } else if (roll < 85) {
        pz_fighter_perform_whew(winner);
        pz_fighter_perform_ground_pound(loser);
    } else {
        pz_fighter_perform_big_time_happy(winner);
        pz_fighter_perform_WTF(loser);
    }
}

static float pz_fighters_handle_next_pending_move_simplified(void) {
    unsigned int pending_index;

    g_pz_fighters_engine.fighters_positioned = 0;
    memcpy(
        &g_pz_fighters_engine.fighter_move,
        &g_pz_fighters_engine.pending_moves[0], sizeof(PuzzleFighterMove));
    for (pending_index = 1;
         pending_index < g_pz_fighters_engine.pending_move_count;
         pending_index++) {
        memcpy(
            &g_pz_fighters_engine.pending_moves[pending_index - 1],
            &g_pz_fighters_engine.pending_moves[pending_index],
            sizeof(PuzzleFighterMove));
    }
    g_pz_fighters_engine.pending_move_count--;
    g_pz_fighters_engine.fighter_move.has_followup = 1;
    g_pz_fighters_engine.move_active = 0;
    g_pz_fighters_engine.breakout = 0;
    g_pz_fighters_engine.fighter_move.policy_word = 0;
    switch (g_pz_fighters_engine.fighter_move.request_type) {
    case PZ_MOVE_REQUEST_SCRIPTED_MOVE:
        {
            unsigned int script_move;

            script_move = g_pz_fighters_engine.fighter_move.script_move;
            g_pz_fighters_engine.move_active = 1;
            if (script_move > 2) {
                if (script_move < 5) {
                    g_pz_fighters_engine.fighter_move.script_move = 5;
                }
            } else if (script_move == 6) {
                g_pz_fighters_engine.fighter_move.script_move = script_move + 1;
            } else if (script_move == 8) {
                g_pz_fighters_engine.fighter_move.script_move = script_move + 1;
            } else if (script_move == 10) {
                g_pz_fighters_engine.fighter_move.script_move = script_move + 2;
            } else if (script_move == 11) {
                g_pz_fighters_engine.fighter_move.script_move = script_move + 1;
            }
            pz_fighter_handle_move(&g_pz_fighters_engine.fighter_move);
            break;
        }
    case PZ_MOVE_REQUEST_END_OF_ROUND:
        {
            unsigned int other_player;

            g_pz_fighters_engine.move_active = 1;
            other_player = 0;
            if (g_pz_fighters_engine.fighter_move.player == 0) {
                other_player = 1;
            }
            pz_fighter_perform_end_of_round_anims(
                g_pz_fighters_engine.fighter_move.player, other_player);
            g_pz_fighters_engine.balance = 0.0f;
            pz_fighters_fatality_round_over();
            pz_fighter_calculate_start_pos();
            g_pz_fighters_engine.round_running = 0;
            break;
        }
    case PZ_MOVE_REQUEST_SPECIAL_MOVE:
        g_pz_fighters_engine.move_active = 1;
        pz_fighter_handle_special_move(&g_pz_fighters_engine.fighter_move);
    case PZ_MOVE_REQUEST_RELIEF:
        g_pz_fighters_engine.move_active = 1;
        pz_fighter_handle_relief_move(&g_pz_fighters_engine.fighter_move);
        break;
    case PZ_MOVE_REQUEST_PEAK:
        g_pz_fighters_engine.move_active = 1;
        pz_fighter_handle_peak_move(&g_pz_fighters_engine.fighter_move);
        break;
    case PZ_MOVE_REQUEST_OHNO:
        g_pz_fighters_engine.move_active = 1;
        pz_fighter_handle_ohno_move(&g_pz_fighters_engine.fighter_move);
        break;
    case PZ_MOVE_REQUEST_OHYEAH:
        g_pz_fighters_engine.move_active = 1;
        pz_fighter_handle_ohyeah_move(&g_pz_fighters_engine.fighter_move);
        break;
    case PZ_MOVE_REQUEST_WINNING_BIG:
        g_pz_fighters_engine.move_active = 1;
        pz_fighter_handle_winning_big_based_on_score_move(&g_pz_fighters_engine.fighter_move);
        break;
    case PZ_MOVE_REQUEST_BOMB_REACTION:
        g_pz_fighters_engine.move_active = 1;
        pz_fighter_handle_bomb_reaction();
    case PZ_MOVE_REQUEST_BOMB_REACTION_ON_GROUND:
        g_pz_fighters_engine.move_active = 1;
        pz_fighter_handle_bomb_reaction_on_ground(g_pz_fighters_engine.fighter_move.player);
        break;
    }
    return 0.0f;
}

static float pz_fighters_handle_next_pending_move(void) {
    unsigned int pending_index;

    g_pz_fighters_engine.fighters_positioned = 0;
    memcpy(
        &g_pz_fighters_engine.fighter_move,
        &g_pz_fighters_engine.pending_moves[0], sizeof(PuzzleFighterMove));
    for (pending_index = 1;
         pending_index < g_pz_fighters_engine.pending_move_count;
         pending_index++) {
        memcpy(
            &g_pz_fighters_engine.pending_moves[pending_index - 1],
            &g_pz_fighters_engine.pending_moves[pending_index],
            sizeof(PuzzleFighterMove));
    }
    g_pz_fighters_engine.pending_move_count--;
    g_pz_fighters_engine.fighter_move.has_followup = 1;
    g_pz_fighters_engine.move_active = 0;
    g_pz_fighters_engine.breakout = 0;
    g_pz_fighters_engine.fighter_move.policy_word = 0;
    switch (g_pz_fighters_engine.fighter_move.request_type) {
    case PZ_MOVE_REQUEST_END_OF_ROUND:
        {
            unsigned int other_player;

            g_pz_fighters_engine.move_active = 1;
            other_player = 0;
            if (g_pz_fighters_engine.fighter_move.player == 0) {
                other_player = 1;
            }
            pz_fighter_perform_end_of_round_anims(
                g_pz_fighters_engine.fighter_move.player, other_player);
            g_pz_fighters_engine.balance = 0.0f;
            pz_fighters_fatality_round_over();
            pz_fighter_calculate_start_pos();
            g_pz_fighters_engine.round_running = 0;
            break;
        }
    case PZ_MOVE_REQUEST_SCRIPTED_MOVE:
        g_pz_fighters_engine.move_active = 1;
        pz_fighter_handle_move(&g_pz_fighters_engine.fighter_move);
        break;
    case PZ_MOVE_REQUEST_SPECIAL_MOVE:
        g_pz_fighters_engine.move_active = 1;
        pz_fighter_handle_special_move(&g_pz_fighters_engine.fighter_move);
        break;
    case PZ_MOVE_REQUEST_RELIEF:
        g_pz_fighters_engine.move_active = 1;
        pz_fighter_handle_relief_move(&g_pz_fighters_engine.fighter_move);
        break;
    case PZ_MOVE_REQUEST_PEAK:
        g_pz_fighters_engine.move_active = 1;
        pz_fighter_handle_peak_move(&g_pz_fighters_engine.fighter_move);
        break;
    case PZ_MOVE_REQUEST_OHNO:
        g_pz_fighters_engine.move_active = 1;
        pz_fighter_handle_ohno_move(&g_pz_fighters_engine.fighter_move);
        break;
    case PZ_MOVE_REQUEST_OHYEAH:
        g_pz_fighters_engine.move_active = 1;
        pz_fighter_handle_ohyeah_move(&g_pz_fighters_engine.fighter_move);
        break;
    case PZ_MOVE_REQUEST_WINNING_BIG:
        g_pz_fighters_engine.move_active = 1;
        pz_fighter_handle_winning_big_based_on_score_move(&g_pz_fighters_engine.fighter_move);
        break;
    case PZ_MOVE_REQUEST_BOMB_REACTION:
        g_pz_fighters_engine.move_active = 1;
        pz_fighter_handle_bomb_reaction();
    case PZ_MOVE_REQUEST_BOMB_REACTION_ON_GROUND:
        g_pz_fighters_engine.move_active = 1;
        pz_fighter_handle_bomb_reaction_on_ground(g_pz_fighters_engine.fighter_move.player);
        break;
    }
    return 0.0f;
}

static void pz_fighter_process_immediate_request(void) {
    if (g_pz_fighters_engine.move_active != 0 &&
        g_pz_fighters_engine.fighter_move.bomb_reaction &&
        g_pz_fighters_engine.immediate_request_type != PZ_MOVE_REQUEST_BOMB_REACTION &&
        g_pz_fighters_engine.immediate_request_type != PZ_MOVE_REQUEST_BOMB_REACTION_ON_GROUND &&
        (g_game_info.plyr0.pdata->state == 0x605 ||
         g_game_info.plyr1.pdata->state == 0x605)) {
        return;
    }

    g_pz_fighters_engine.immediate_request_active = 0;
    if (g_pz_fighters_engine.immediate_request_type == PZ_MOVE_REQUEST_BOMB_REACTION) {
        if (pz_fighter_handle_bomb_reaction() == 1) {
            g_pz_fighters_engine.move_active = 1;
            g_pz_fighters_engine.fighter_move.policy_word = 0;
            g_pz_fighters_engine.fighter_move.bomb_reaction = 1;
        }
        return;
    }

    if (g_pz_fighters_engine.immediate_request_type == PZ_MOVE_REQUEST_BOMB_REACTION_ON_GROUND) {
        if (g_pz_fighters_engine.fighter_move.bomb_reaction) {
            if (pz_fighter_handle_bomb_reaction() == 1) {
                g_pz_fighters_engine.fighter_move.policy_word = 0;
                g_pz_fighters_engine.move_active = 1;
                g_pz_fighters_engine.fighter_move.bomb_reaction = 1;
            }
        } else {
            if (pz_fighter_handle_bomb_reaction_on_ground(g_pz_fighters_engine.immediate_request_player) == 1) {
                g_pz_fighters_engine.fighter_move.policy_word = 0;
                g_pz_fighters_engine.move_active = 1;
                g_pz_fighters_engine.fighter_move.bomb_reaction = 1;
            }
        }
        return;
    }

    if (g_pz_fighters_engine.immediate_request_type == PZ_MOVE_REQUEST_SUPER_MOVE_AVAILABLE) {
        pz_fighter_set_y_constrain(g_game_info.plyr0.mirror_a, 0, 0.0f);
        pz_fighter_set_y_constrain(g_game_info.plyr1.mirror_a, 0, 0.0f);
        g_pz_fighters_engine.move_active = 1;
        g_pz_fighters_engine.fighter_move.policy_word = 0;
        g_pz_fighters_engine.fighter_move.priority = 6;
        g_pz_fighters_engine.fighter_move.player =
            g_pz_fighters_engine.immediate_request_player;
        pz_fighter_handle_super_move_available(&g_pz_fighters_engine.fighter_move);
        return;
    }

    if (pz_fighter_should_handle_special_move(
            g_pz_fighters_engine.immediate_request_player,
            g_pz_fighters_engine.immediate_request_type) == 1) {
        pz_fighter_set_y_constrain(g_game_info.plyr0.mirror_a, 0, 0.0f);
        pz_fighter_set_y_constrain(g_game_info.plyr1.mirror_a, 0, 0.0f);
        g_pz_fighters_engine.fighter_move.priority = PZ_PRIORITY_IMMEDIATE;
        g_pz_fighters_engine.fighter_move.policy_word = 0;
        g_pz_fighters_engine.fighter_move.special_move = 1;
        g_pz_fighters_engine.fighter_move.script_move =
            g_pz_fighters_engine.immediate_request_type;
        g_pz_fighters_engine.fighter_move.player =
            g_pz_fighters_engine.immediate_request_player;
        g_pz_fighters_engine.move_active = 1;
        pz_fighter_handle_special_move(&g_pz_fighters_engine.fighter_move);
    }
}

void pz_fighter_set_y_constrain(MkObj* fighter, int enabled, float y) {
    int player;

    player = 0;
    if (fighter->oid == PLYR2_ID) {
        player = 1;
    }
    if (enabled == 0) {
        fighter->flags.launched = 1;
        g_pz_fighters_engine.y_constraint_enabled[player] = 0;
        return;
    }

    fighter->flags.launched = 0;
    g_pz_fighters_engine.y_constraint_enabled[player] = 1;
    g_pz_fighters_engine.y_constraint[player] = y;
}

static void check_fighter_constraints(void) {
    unsigned int player;
    Vec offset;

    for (player = 0; player < 2; player++) {
        MkObj* fighter = pz_fighter_get_player_obj(player);
        float distance;

        GX_VECT_SUB_XZ(
            &offset, &g_pz_fighters_engine.fighter_posts[0],
            &fighter->pos.value);
        distance = g_pz_fighters_engine.constraint_axis.x * offset.x +
                   g_pz_fighters_engine.constraint_axis.z * offset.z;

        if (distance > 0.01) {
            GX_VECT_COPY(&offset, &g_pz_fighters_engine.constraint_axis);
            offset.x *= distance / 5.0f;
            offset.z *= distance / 5.0f;
            GX_VECT_ADD_XZ(
                &fighter->pos.value, &fighter->pos.value, &offset);
        } else if (distance < 0.002) {
            GX_VECT_COPY(&offset, &g_pz_fighters_engine.constraint_axis);
            offset.x *= distance;
            offset.z *= distance;
            GX_VECT_ADD_XZ(
                &fighter->pos.value, &fighter->pos.value, &offset);
        }

        if (g_pz_fighters_engine.y_constraint_enabled[player] == 1 &&
            fighter->pos.value.y > g_pz_fighters_engine.y_constraint[player]) {
            fighter->pos.value.y -= 0.02f;
        }
    }

    GX_VECT_SUB_XZ(
        &offset, &g_game_info.plyr0.mirror_a->pos.value,
        &g_game_info.plyr1.mirror_a->pos.value);
    if (offset.x > 1.0f) {
        GX_VECT_COPY(&offset, &g_game_info.plyr0.mirror_a->pos.value);
        GX_VECT_COPY(
            &g_game_info.plyr0.mirror_a->pos.value,
            &g_game_info.plyr1.mirror_a->pos.value);
        GX_VECT_COPY(&g_game_info.plyr1.mirror_a->pos.value, &offset);
    }
}

static float p_objects_moving(void) {
    struct PuzzleObjectMotion* motion;

    motion = (struct PuzzleObjectMotion*)apdata;
    if (motion->complete == 1) {
        return -1.0f;
    }

    if (--motion->lifetime <= 0) {
        pull_screen_obj(motion->object);
        pull_ani_texture_control(motion->texture_control);
        return -1.0f;
    }

    if (motion->target_ticks > 0) {
        motion->velocity.x =
            (motion->target.x - (float)motion->object->x) /
            (float)motion->target_ticks;
        motion->velocity.y =
            (motion->target.y - (float)motion->object->y) /
            (float)motion->target_ticks;
    }
    motion->object->x += (int)motion->velocity.x;
    motion->object->y += (int)motion->velocity.y;
    motion->target_ticks--;

    if (motion->bounce_enabled == 1) {
        if (motion->rise_ticks > 0) {
            motion->rise_ticks--;
            motion->object->y++;
        } else if (motion->rise_ticks == 0) {
            motion->fall_ticks = 8;
            motion->rise_ticks = -1;
        }
        if (motion->fall_ticks > 0) {
            motion->fall_ticks--;
            motion->object->y--;
        } else if (motion->fall_ticks == 0) {
            motion->rise_ticks = 10;
            motion->fall_ticks = -1;
        }
    }

    motion->gravity_accumulator += motion->gravity_step;
    if (motion->gravity_accumulator > 100.0f) {
        motion->gravity_accumulator = 0.0f;
        motion->velocity.y -= 1.0f;
    }
    if (motion->velocity.y < (float)motion->minimum_velocity_y) {
        motion->velocity.y = motion->minimum_velocity_y;
    }

    if (motion->arrived == 0 &&
        (((float)motion->object->x >= motion->target.x &&
          motion->velocity.x > 0.0f) ||
         ((float)motion->object->x <= motion->target.x &&
          motion->velocity.x < 0.0f) ||
         ((float)motion->object->y >= motion->target.y &&
          motion->velocity.y > 0.0f) ||
        ((float)motion->object->y <= motion->target.y &&
          motion->velocity.y < 0.0f))) {
        if (motion->arrival != 0) {
            motion->arrival(motion->object->x, motion->object->y);
        }
        motion->lifetime = 30;
        motion->arrived = 1;
    }

    return 1.0f;
}

void pz_fighter_anim_object_to(
    unsigned int object, int mirror, float frame_rate, int frame,
    Vec* start, Vec* target, Vec* velocity, float gravity_step,
    int minimum_velocity_y, unsigned int target_ticks, int bounce,
    PuzzleObjectArrivalFn arrival) {
    struct PuzzleObjectMotion* motion;

    if (object >= 2) {
        return;
    }

    insert_screen_obj(g_pz_fighters_engine.screen_objects[object]);
    set_ani_texture_frame(
        g_pz_fighters_engine.texture_controls[object], frame);
    insert_ani_texture_control(
        g_pz_fighters_engine.texture_controls[object]);
    set_ani_texture_framerate(
        g_pz_fighters_engine.texture_controls[object], frame_rate);

    if (_create_mkproc_generic_tinystack(
            PZ_FIGHTER_PROC_PID, 0x1F, p_objects_moving,
            sizeof(struct PuzzleObjectMotion), &motion) != 0 &&
        motion != 0) {
        GX_VECT_COPY(&motion->start, start);
        GX_VECT_COPY(&motion->target, target);
        motion->arrival = arrival;
        motion->object = g_pz_fighters_engine.screen_objects[object];
        motion->texture_control =
            g_pz_fighters_engine.texture_controls[object];
        if (velocity == 0) {
            motion->velocity.x =
                (target->x - start->x) / (float)target_ticks;
            motion->velocity.y =
                (target->y - start->y) / (float)target_ticks;
        } else {
            motion->velocity.x = velocity->x;
            motion->velocity.y = velocity->y;
        }

        motion->object->flag_bits.flip_u = mirror;
        if (mirror == 1 && motion->object->scale.x > 0.0f) {
            motion->object->scale.x *= -1.0f;
            motion->object->pfx2d->mirror = 1;
        } else if (mirror == 0 && motion->object->scale.x < 0.0f) {
            motion->object->scale.x *= -1.0f;
            motion->object->pfx2d->mirror = 1;
        }

        motion->gravity_step = gravity_step;
        motion->gravity_accumulator = 0.0f;
        motion->object->x = start->x;
        motion->object->y = start->y;
        motion->minimum_velocity_y = minimum_velocity_y;
        motion->bounce_enabled = bounce;
        motion->rise_ticks = -1;
        motion->fall_ticks = 0;
        motion->lifetime = 1200;
        motion->target_ticks = target_ticks;
        motion->complete = 0;
        motion->arrived = 0;
    }
}

static int is_special_move_pending(void) {
    unsigned int index;

    for (index = 0; index < g_pz_fighters_engine.pending_move_count; index++) {
        if (g_pz_fighters_engine.pending_moves[index].request_type == PZ_MOVE_REQUEST_SPECIAL_MOVE) {
            return 1;
        }
    }
    return 0;
}

static int are_any_fighters_doing_anything_useful(void) {
    switch (g_pz_fighters_engine.fighter_state[0]) {
    case 0:
    case 1:
    case 5:
        break;
    default:
        return 1;
    }
    switch (g_pz_fighters_engine.fighter_state[1]) {
    default:
        return 1;
    case 0:
    case 1:
    case 5:
        return 0;
    }
}

static void pz_fighter_go_into_idle_stances_now(void) {
    xfer_proc(pz_fighter_get_player_proc(0), p_plyr_pz_fighter_entry);
    xfer_proc(pz_fighter_get_player_proc(1), p_plyr_pz_fighter_entry);
    g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_GOING_IDLE;
    g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_GOING_IDLE;
}

static void fn_stub2(float* values) {
    values[0] = 2.45f;
    values[1] = 6.2f;
}

static int pz_fighters_inside_super_move_scenerio(void) {
    unsigned int player;

    if (g_pz_fighters_engine.positioning_active == 0 &&
        pz_fighter_check_in_desired_positions() == 1) {
        g_pz_fighters_engine.positioning_active = 1;
        return 1;
    }

    g_pz_fighters_engine.positioning_active = 0;
    g_pz_fighters_engine.fighters_positioned = 1;
    if (pz_fighter_check_fatality_random_event() == 1) {
        return 1;
    }
    if (g_pz_fighters_engine.pending_move_count != 0) {
        pz_fighters_handle_next_pending_move_simplified();
        return 1;
    }
    if (g_pz_fighters_engine.super_move_request_pending == 1 &&
        pz_fighter_about_to_super_move_with_other_fighter_not_close(&player)) {
        g_pz_fighters_engine.move_active = 1;
        g_pz_fighters_engine.fighter_move.priority = 2;
        g_pz_fighters_engine.fighter_move.player = player;
        pz_fighter_handle_in_super_move(&g_pz_fighters_engine.fighter_move);
        g_pz_fighters_engine.super_move_request_pending = 0;
    }
    return 0;
}

static int pz_fighters_idle_process(void) {
    if (g_pz_fighters_engine.positioning_active == 0 &&
        pz_fighter_check_in_desired_positions() == 1) {
        g_pz_fighters_engine.positioning_active = 1;
        return 1;
    }
    g_pz_fighters_engine.positioning_active = 0;
    g_pz_fighters_engine.fighters_positioned = 1;
    if (pz_fighter_check_fatality_random_event() == 1) {
        return 1;
    }
    return 1;
}

static int pz_fighter_individual_plyr_do_something(
    unsigned int player, unsigned int other_state) {
    float player1_distance;
    float player2_distance;
    float distance;
    float player_distance = xz_distance_between_players();

    g_pz_fighters_engine.fighters_positioned = 0;
    pz_fighters_calc_distance_to_desired_idle_pos(
        &player1_distance, &player2_distance);
    distance = player == 0 ? player1_distance : player2_distance;
    if (player_distance > 1.45f && distance < 1.0f && distance > -1.0f) {
        if (g_pz_fighters_engine.taunt_timer <= 0 &&
            other_state == PZ_FIGHTER_STATE_HIT && randu0(100) < 50) {
            return pz_fighter_laught_at_other_plyr(player);
        }
        if (g_pz_fighters_engine.taunt_timer <= 60) {
            return pz_fighter_taunt_the_other_plyr(player);
        }
    }
    if (other_state == PZ_FIGHTER_STATE_HIT) {
        return pz_fighter_check_in_desired_position_backwards_only(player);
    }
    return pz_fighter_check_in_desired_position(player);
}

static void pz_fighter_get_overall_request_pending(
    unsigned int* player1_busy, unsigned int* player2_busy) {
    if (g_pz_fighters_engine.fighter_state[0] == PZ_FIGHTER_STATE_IDLE ||
        g_pz_fighters_engine.fighter_state[0] == PZ_FIGHTER_STATE_MOVING) {
        *player1_busy = 0;
    } else {
        *player1_busy = 10;
    }
    if (g_pz_fighters_engine.fighter_state[1] == PZ_FIGHTER_STATE_IDLE ||
        g_pz_fighters_engine.fighter_state[1] == PZ_FIGHTER_STATE_MOVING) {
        *player2_busy = 0;
    } else {
        *player2_busy = 10;
    }
}

static int pz_fighter_check_for_player_to_center_position_control(void) {
    float player1_distance;
    float player2_distance;
    float player1_absolute;
    float player2_absolute;
    float player_distance;
    float player1_wall;
    float player2_wall;
    float dx;
    float dz;
    float wall_dx;
    float wall_dz;
    unsigned int player1_busy;
    unsigned int player2_busy;

    if (g_pz_fighters_engine.fighter_state[0] == PZ_FIGHTER_STATE_WARMUP ||
        g_pz_fighters_engine.fighter_state[1] == PZ_FIGHTER_STATE_WARMUP ||
        g_pz_fighters_engine.fighter_state[0] == PZ_FIGHTER_STATE_ACTING ||
        g_pz_fighters_engine.fighter_state[1] == PZ_FIGHTER_STATE_ACTING ||
        pz_fighter_really_close_enough_to_super_move(0) == 1 ||
        pz_fighter_really_close_enough_to_super_move(1) == 1 ||
        g_pz_fighters_engine.super_move_active == 1 ||
        g_game_info.plyr0.pdata->state == 0x605 ||
        g_game_info.plyr1.pdata->state == 0x605) {
        return 0;
    }

    pz_fighter_get_overall_request_pending(&player1_busy, &player2_busy);
    if (player1_busy == 0 || player2_busy == 0) {
        dx = g_game_info.plyr0.mirror_a->pos.value.x;
        dx -= g_pz_fighters_engine.player1_idle.x;
        dz = g_game_info.plyr0.mirror_a->pos.value.z -
             g_pz_fighters_engine.player1_idle.z;
        player1_distance = dx * dx + dz * dz;
        player1_absolute = player1_distance;
        if (dx > 0.0f) {
            player1_distance = -1.0f * player1_distance;
        }
        dx = g_game_info.plyr1.mirror_a->pos.value.x -
             g_pz_fighters_engine.player2_idle.x;
        dz = g_game_info.plyr1.mirror_a->pos.value.z -
             g_pz_fighters_engine.player2_idle.z;
        player2_distance = dx * dx + dz * dz;
        player2_absolute = player2_distance;
        if (dx < 0.0f) {
            player2_distance = -1.0f * player2_distance;
        }

        if (player1_absolute > 0.8f && player2_absolute > 0.8f) {
            player_distance = xz_distance_between_players();
            if (player_distance < 2.0f) {
                wall_dx = g_pz_fighters_engine.fighter_posts[0].x -
                          g_game_info.plyr0.mirror_a->pos.value.x;
                wall_dz = g_pz_fighters_engine.fighter_posts[0].z -
                          g_game_info.plyr0.mirror_a->pos.value.z;
                player1_wall = wall_dx * wall_dx + wall_dz * wall_dz;
                wall_dx = g_pz_fighters_engine.fighter_posts[1].x -
                          g_game_info.plyr1.mirror_a->pos.value.x;
                wall_dz = g_pz_fighters_engine.fighter_posts[1].z -
                          g_game_info.plyr1.mirror_a->pos.value.z;
                player2_wall = wall_dx * wall_dx + wall_dz * wall_dz;

                if (player1_wall > 6.8f && player1_busy == 0 &&
                    player1_distance > 0.0f) {
                    g_pz_fighters_engine.fighter_move.player = 0;
                    pz_fighter_handle_off_wall_attack(
                        &g_pz_fighters_engine.fighter_move);
                    return 1;
                }
                if (player2_wall > 6.8f && player2_busy == 0 &&
                    player2_distance > 0.0f) {
                    g_pz_fighters_engine.fighter_move.player = 1;
                    pz_fighter_handle_off_wall_attack(
                        &g_pz_fighters_engine.fighter_move);
                    return 1;
                }
                if (player1_wall <= 6.8f && player1_busy == 0 &&
                    player1_distance > 0.0f) {
                    g_pz_fighters_engine.fighter_move.player = 0;
                    pz_fighter_handle_distance_attack(
                        &g_pz_fighters_engine.fighter_move);
                    return 1;
                }
                if (player2_wall <= 6.8f && player2_busy == 0 &&
                    player2_distance > 0.0f) {
                    g_pz_fighters_engine.fighter_move.player = 1;
                    pz_fighter_handle_distance_attack(
                        &g_pz_fighters_engine.fighter_move);
                    return 1;
                }
            } else {
                if (player1_busy == 0 && player1_distance > 0.0f) {
                    g_pz_fighters_engine.fighter_move.player = 0;
                    pz_fighter_handle_center_pos_range_attack(
                        &g_pz_fighters_engine.fighter_move);
                    return 1;
                }
                if (player2_busy == 0 && player2_distance > 0.0f) {
                    g_pz_fighters_engine.fighter_move.player = 1;
                    pz_fighter_handle_center_pos_range_attack(
                        &g_pz_fighters_engine.fighter_move);
                    return 1;
                }
            }
        } else if (player1_absolute > 1.45f) {
            if (xz_distance_between_players() > 1.7f) {
                if (player1_busy == 0) {
                    g_pz_fighters_engine.fighter_move.player = 0;
                    pz_fighter_handle_center_pos_single_range_move(
                        &g_pz_fighters_engine.fighter_move);
                    return 1;
                }
            } else if (player1_busy == 0) {
                g_pz_fighters_engine.fighter_move.player = 0;
                pz_fighter_handle_center_pos_single_close_move(
                    &g_pz_fighters_engine.fighter_move);
                return 1;
            }
        } else if (player2_absolute > 1.45f) {
            if (xz_distance_between_players() > 1.7f) {
                if (player2_busy == 0) {
                    g_pz_fighters_engine.fighter_move.player = 1;
                    pz_fighter_handle_center_pos_single_range_move(
                        &g_pz_fighters_engine.fighter_move);
                    return 1;
                }
            } else if (player2_busy == 0) {
                g_pz_fighters_engine.fighter_move.player = 1;
                pz_fighter_handle_center_pos_single_close_move(
                    &g_pz_fighters_engine.fighter_move);
                return 1;
            }
        } else if (player2_distance > 0.4f &&
                   g_pz_fighters_engine.balance_out_of_range == 1) {
            if (player2_busy == 0) {
                g_pz_fighters_engine.fighter_move.player = 1;
                pz_fighter_handle_center_pos_minor_adjustment(
                    &g_pz_fighters_engine.fighter_move);
                g_pz_fighters_engine.balance_out_of_range = 0;
                return 1;
            }
        } else if (player1_distance > 0.4f &&
                   g_pz_fighters_engine.balance_out_of_range == 1) {
            if (player1_busy == 0) {
                g_pz_fighters_engine.fighter_move.player = 0;
                pz_fighter_handle_center_pos_minor_adjustment(
                    &g_pz_fighters_engine.fighter_move);
                g_pz_fighters_engine.balance_out_of_range = 0;
                return 1;
            }
        } else if ((player1_distance > 0.08f &&
                    player2_distance > 0.15f) ||
                   (player1_distance > 0.15f &&
                    player2_distance > 0.08f)) {
            int result = 0;

            if (player1_busy == 0 && player2_busy == 0) {
                g_pz_fighters_engine.fighter_move.player =
                    randu0(1);
                pz_fighter_handle_dual_off_center_Move(
                    &g_pz_fighters_engine.fighter_move);
                result = 1;
            }
            return result;
        }
    }
    return 0;
}

static float p_puzzle_fighter_master(void) {
    int state1;
    int state2;
    int pending_active;
    int invalid_state;
    unsigned int balance_timer;
    unsigned int i;

    if (g_pz_fighters_engine.round_running == 0) {
        if (g_pz_fighters_engine.fatality_abort == 1) {
            if (g_pz_fighters_engine.fatality_active == 0) {
                pz_fighters_fatality_prep_chores();
            } else {
                g_pz_fighters_engine.fatality_timer--;
                if (g_pz_fighters_engine.fatality_timer == 0) {
                    g_pz_fighters_engine.fatality_abort = 0;
                    return -1.0f;
                }
                pz_fighters_fatality_in_progress();
            }
        }

        if (g_game_info.plyr1.pdata->state == 0 &&
            g_game_info.plyr1.pdata->fatality_shove_active == 1) {
            xfer_proc(
                g_game_info.plyr1.idle_proc,
                p_plyr_pz_fighter_entry);
        }
        if (g_game_info.plyr0.pdata->state == 0 &&
            g_game_info.plyr0.pdata->fatality_shove_active == 1) {
            xfer_proc(
                g_game_info.plyr0.idle_proc,
                p_plyr_pz_fighter_entry);
        }
        return 1.0f;
    }

    g_pz_fighters_engine.fatality_timer = 0;
    g_pz_fighters_engine.taunt_timer--;
    check_fighter_constraints();

    if (g_pz_fighters_engine.immediate_request_active == 1) {
        if (g_game_info.plyr0.pdata->state == 0 &&
            g_game_info.plyr1.pdata->state == 0) {
            pz_fighter_process_immediate_request();
        } else {
            g_pz_fighters_engine.immediate_request_timer--;
            if (g_pz_fighters_engine.immediate_request_timer == 0) {
                pz_fighter_process_immediate_request();
            }
        }
        return 1.0f;
    }

    balance_timer = g_pz_fighters_engine.balance_update_timer - 1;
    g_pz_fighters_engine.balance_update_timer = balance_timer;
    if ((float)balance_timer == 0.0f) {
        int balance_step =
            g_pz_fighters_engine.balance -
            g_pz_fighters_engine.pending_balance;

        g_pz_fighters_engine.balance_update_timer = 360;
        if (balance_step > 0.1f ||
            balance_step < -0.1f) {
            g_pz_fighters_engine.balance_out_of_range = 1;
        } else {
            g_pz_fighters_engine.balance_out_of_range = 0;
        }
        g_pz_fighters_engine.balance = g_pz_fighters_engine.pending_balance;
        pz_fighter_calculate_start_pos();
    }

    if (pz_fighter_check_for_player_to_center_position_control() == 1) {
        return 1.0f;
    }

    state1 = g_pz_fighters_engine.fighter_state[0];
    if (state1 != 0 || g_pz_fighters_engine.fighter_state[1] != PZ_FIGHTER_STATE_IDLE) {
        if (g_game_info.plyr0.pdata->state == 0 &&
            g_game_info.plyr1.pdata->state == 0) {
            g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_IDLE;
            g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_IDLE;
        } else if (state1 == 0 &&
                   g_pz_fighters_engine.fighter_state[1] == PZ_FIGHTER_STATE_HIT) {
            pz_fighter_individual_plyr_do_something(
                0, g_pz_fighters_engine.fighter_state[1]);
        } else if ((state2 = g_pz_fighters_engine.fighter_state[1]) == 0 &&
                   state1 == 4) {
            pz_fighter_individual_plyr_do_something(1, state1);
        } else {
            pending_active = is_special_move_pending();
            if (pending_active == 1 &&
                are_any_fighters_doing_anything_useful() == 0) {
                pz_fighter_go_into_idle_stances_now();
            } else if (state1 == 0 && state2 == 1) {
                pz_fighter_individual_plyr_do_something(0, state2);
            } else if (state1 == 1 && state2 == 0) {
                pz_fighter_individual_plyr_do_something(1, state1);
            }
        }
        return 1.0f;
    }

    g_pz_fighters_engine.move_active = 0;
    g_pz_fighters_engine.breakout = 0;
    g_pz_fighters_engine.balance_out_of_range = 0;
    g_pz_fighters_engine.fighter_move.policy_word = 0;

    if ((pz_fighter_close_enough_to_super_move(0) == 1 ||
         pz_fighter_close_enough_to_super_move(1) == 1) &&
        g_pz_fighters_engine.super_move_active == 0) {
        pz_fighters_inside_super_move_scenerio();
    } else if (g_pz_fighters_engine.pending_move_count != 0) {
        pz_fighters_handle_next_pending_move();
    } else {
        pz_fighters_idle_process();
    }
    return 1.0f;
}

void pz_fighter_classify_move_8012260C(
    unsigned int block_count, int chain_count, unsigned int* move,
    unsigned int* priority, unsigned int fight_request) {
    unsigned int roll;

    if (fight_request == PZ_FIGHT_REQUEST_FLOOR_CLEAR) {
        *move = PZ_SCRIPT_MOVE_FLOOR_CLEAR;
        *priority = PZ_PRIORITY_END_OF_ROUND;
        return;
    }
    if (fight_request == PZ_FIGHT_REQUEST_SPECIAL_MOVE) {
        *move = 0;
        *priority = 13;
        return;
    }
    if ((fight_request - 5 <= 3) || fight_request == PZ_FIGHT_REQUEST_WINNING_BIG) {
        *move = 0;
        *priority = PZ_PRIORITY_IMMEDIATE;
        return;
    }

    switch (chain_count) {
    case 0:
        *move = 1;
        if (block_count == 0) {
            *move = 0;
            *priority = 1;
            return;
        }
        if (block_count <= 11) {
            roll = randu0(100);
            if (block_count <= 4) {
                *priority = 2;
            } else if (block_count <= 8) {
                *priority = 3;
            } else {
                *priority = 4;
            }
            if (roll < 30) {
                *move = 2;
            } else if (roll < 60 && *priority <= 2) {
                *move = 3;
            } else if (roll < 60 && *priority >= 3) {
                *move = 4;
            }
            return;
        }
        if (block_count <= 12) {
            roll = randu0(100);
            if (roll < 60) {
                *move = 4;
            } else {
                *move = 8;
                if (randu0(100) < 25) {
                    (*move)++;
                }
            }
            *priority = 6;
            return;
        }
        if (block_count <= 20) {
            *move = 8;
            if (randu0(100) < 25) {
                (*move)++;
            }
            *priority = 8;
            return;
        }
        if (block_count <= 30) {
            *move = 10;
            if (randu0(100) < 40) {
                (*move)++;
            }
            *priority = 9;
            return;
        }
        *priority = 13;
        *move = 11;
        if (randu0(100) < 70) {
            (*move)++;
        }
        return;
    case 1:
        *move = 5;
        if (block_count <= 5) {
            *priority = 5;
        } else if (block_count <= 7) {
            *priority = 6;
        } else if (block_count <= 9) {
            *priority = 7;
            (*move)++;
        } else {
            *move += 2;
            *priority = 10;
        }
        return;
    case 2:
        *move = 7;
        if (block_count <= 8) {
            *priority = 8;
        } else if (block_count <= 10) {
            *priority = 8;
            (*move)++;
        } else {
            *priority = 11;
            *move += 2;
        }
        return;
    case 3:
        *move = 9;
        if (block_count <= 11) {
            *priority = 9;
        } else {
            *priority = 10;
            (*move)++;
        }
        return;
    case 4:
        *move = 10;
        *priority = 12;
        return;
    case 5:
        *move = 11;
        *priority = 13;
        return;
    default:
        *move = 12;
        *priority = PZ_PRIORITY_IMMEDIATE;
        return;
    }
}

static void pz_fighter_buffer_new_move(
    unsigned int request_type, unsigned int player, unsigned int move,
    unsigned int priority) {
    PuzzleFighterMove pending;
    int found;
    unsigned int index;
    unsigned int insert;
    unsigned int shift_index;

    found = 0;
    pending.request_type = request_type;
    pending.player = player;
    pending.priority = priority;
    pending.script_move = move;

    if (g_pz_fighters_engine.pending_move_count == 0) {
        memcpy(
            &g_pz_fighters_engine.pending_moves[
                g_pz_fighters_engine.pending_move_count],
            &pending, sizeof(PuzzleFighterMove));
        g_pz_fighters_engine.pending_move_count++;
        return;
    }

    insert = 0;
    for (index = 0; index < g_pz_fighters_engine.pending_move_count; index++) {
        if (g_pz_fighters_engine.pending_moves[index].priority < priority) {
            found = 1;
            break;
        }
        insert++;
    }

    if (found == 1) {
        shift_index = g_pz_fighters_engine.pending_move_count - 1;
        while (shift_index > insert) {
            memcpy(
                &g_pz_fighters_engine.pending_moves[shift_index],
                &g_pz_fighters_engine.pending_moves[shift_index - 1],
                sizeof(PuzzleFighterMove));
            shift_index--;
        }
        memcpy(
            &g_pz_fighters_engine.pending_moves[insert], &pending,
            sizeof(PuzzleFighterMove));
        g_pz_fighters_engine.pending_move_count++;
        if (g_pz_fighters_engine.pending_move_count > PZ_PENDING_MOVE_COUNT) {
            g_pz_fighters_engine.pending_move_count = PZ_PENDING_MOVE_COUNT;
        }
    } else if (g_pz_fighters_engine.pending_move_count < PZ_PENDING_MOVE_COUNT) {
        memcpy(
            &g_pz_fighters_engine.pending_moves[
                g_pz_fighters_engine.pending_move_count],
            &pending, sizeof(PuzzleFighterMove));
        g_pz_fighters_engine.pending_move_count++;
    }
}

static int pz_fighter_accept_new_move(
    unsigned int player, unsigned int move, unsigned int priority)
{
    unsigned int index;
    if (move == PZ_SCRIPT_MOVE_FLOOR_CLEAR) {
        if (g_pz_fighters_engine.move_active == 1 &&
            g_pz_fighters_engine.fighter_move.script_move == 13) {
            return 0;
        }
        for (index = 0;
             index < g_pz_fighters_engine.pending_move_count; index++) {
            if (g_pz_fighters_engine.pending_moves[index].script_move == 13) {
                return 0;
            }
        }
    } else if (g_pz_fighters_engine.move_active == 1 &&
               g_pz_fighters_engine.fighter_move.priority != PZ_PRIORITY_IMMEDIATE &&
               g_pz_fighters_engine.fighter_move.priority > priority + 3) {
        return 0;
    }
    return 1;
}

static void pz_fighter_clear_out_buffered_msgs(
    unsigned int player, unsigned int move, unsigned int priority)
{
    unsigned int index;
    unsigned int copy_index;
    index = 0;
    if (priority == PZ_PRIORITY_IMMEDIATE) {
        g_pz_fighters_engine.pending_move_count = 0;
        return;
    }
    while (index < g_pz_fighters_engine.pending_move_count) {
        if (g_pz_fighters_engine.pending_moves[index].priority == 1) {
            for (copy_index = index;
                 copy_index <
                 g_pz_fighters_engine.pending_move_count;
                 copy_index++) {
                memcpy(
                    &g_pz_fighters_engine.pending_moves[copy_index],
                    &g_pz_fighters_engine.pending_moves[copy_index + 1],
                    sizeof(PuzzleFighterMove));
            }
            g_pz_fighters_engine.pending_move_count--;
        } else {
            index++;
        }
    }
}

static void pz_fighter_should_issue_move_breakout(
    unsigned int player, unsigned int move, unsigned int priority)
{
    if (g_pz_fighters_engine.move_active == 1) {
        if (g_pz_fighters_engine.fighter_move.player != player) {
            if (priority == 11) {
                if (g_pz_fighters_engine.fighter_move.priority <= 9) {
                    g_pz_fighters_engine.breakout = 1;
                }
            } else if (priority == 12 || priority == 13) {
                if (g_pz_fighters_engine.fighter_move.priority <= 11) {
                    g_pz_fighters_engine.breakout = 1;
                }
            } else if (priority == 14 || priority == PZ_PRIORITY_IMMEDIATE) {
                if (g_pz_fighters_engine.fighter_move.priority <= 13) {
                    g_pz_fighters_engine.breakout = 1;
                }
            }
        } else if ((priority == 14 || priority == PZ_PRIORITY_IMMEDIATE) &&
                   g_pz_fighters_engine.fighter_move.priority <= 13) {
            g_pz_fighters_engine.breakout = 1;
        }
    }
}

static int pz_fighter_continuation_move(
    unsigned int player, unsigned int move, unsigned int priority,
    unsigned int fight_request)
{
    if (g_pz_fighters_engine.move_active == 1 &&
        (priority > 14 || pz_fighter_close_enough_to_super_move(0) ||
         pz_fighter_close_enough_to_super_move(1) ||
         g_pz_fighters_engine.immediate_request_active != 0)) {
        pz_fighter_disallow_continuation();
        return 0;
    }
    if (g_pz_fighters_engine.move_active == 1 &&
        g_pz_fighters_engine.fighter_move.player == player &&
        g_pz_fighters_engine.fighter_move.continuation_enabled == 1 &&
        (fight_request == PZ_FIGHT_REQUEST_BLOCKS || fight_request == PZ_FIGHT_REQUEST_CHAIN) &&
        (priority > 1 || move == 1 ||
         g_pz_fighters_engine.fighter_move.easy_continuation)) {
        return 1;
    }
    return 0;
}

static void pz_fighter_fight_request(
    unsigned int player, unsigned int block_count, int chain_count,
    unsigned int fight_request) {
    unsigned int move;
    unsigned int priority;
    int continuation;
    int accepted;

    pz_fighter_classify_move_8012260C(
        block_count, chain_count, &move, &priority, fight_request);
    continuation = pz_fighter_continuation_move(
        player, move, priority, fight_request);

    if (continuation == 1) {
        g_pz_fighters_engine.fighter_move.continuation_move = move;
        g_pz_fighters_engine.fighter_move.continuation_priority = priority;
        g_pz_fighters_engine.fighter_move.continuation_pending = 1;
        return;
    }

    accepted = pz_fighter_accept_new_move(player, move, priority);

    if (!accepted) {
        return;
    }

    if (g_pz_fighters_engine.move_active == 1) {
        if (priority > 1 &&
            g_pz_fighters_engine.fighter_move.has_followup == 1 &&
            g_pz_fighters_engine.fighter_move.player != player &&
            (g_pz_fighters_engine.fighter_move.priority == 1 ||
             priority > g_pz_fighters_engine.fighter_move.priority + 1)) {
            g_pz_fighters_engine.move_active = 0;
            g_pz_fighters_engine.fighter_move.policy_word = 0;
            g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_IDLE;
            g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_IDLE;
        } else if ((fight_request > 4 || priority > 2) &&
                   g_pz_fighters_engine.fighter_move.has_followup == 1 &&
                   g_pz_fighters_engine.fighter_move.player == player &&
                   g_pz_fighters_engine.fighter_move.priority == 1) {
            g_pz_fighters_engine.move_active = 0;
            g_pz_fighters_engine.fighter_move.policy_word = 0;
            g_pz_fighters_engine.fighter_state[0] = PZ_FIGHTER_STATE_IDLE;
            g_pz_fighters_engine.fighter_state[1] = PZ_FIGHTER_STATE_IDLE;
        }
    }

    if (g_pz_fighters_engine.move_active == 1 &&
        fight_request > 4) {
        return;
    }

    pz_fighter_clear_out_buffered_msgs(player, move, priority);

    pz_fighter_should_issue_move_breakout(player, move, priority);

    if (fight_request == PZ_FIGHT_REQUEST_SPECIAL_MOVE) {
        pz_fighter_buffer_new_move(
            PZ_MOVE_REQUEST_SPECIAL_MOVE, player, move, priority);
    } else if (fight_request == PZ_FIGHT_REQUEST_OHYEAH) {
        pz_fighter_buffer_new_move(
            PZ_MOVE_REQUEST_OHYEAH, player, 8, PZ_PRIORITY_IMMEDIATE);
    } else if (fight_request == PZ_FIGHT_REQUEST_WINNING_BIG) {
        pz_fighter_buffer_new_move(
            PZ_MOVE_REQUEST_WINNING_BIG, player, 9, PZ_PRIORITY_IMMEDIATE);
    } else if (fight_request == PZ_FIGHT_REQUEST_OHNO) {
        pz_fighter_buffer_new_move(
            PZ_MOVE_REQUEST_OHNO, player, 6, PZ_PRIORITY_IMMEDIATE);
    } else if (fight_request == PZ_FIGHT_REQUEST_PEAK) {
        pz_fighter_buffer_new_move(
            PZ_MOVE_REQUEST_PEAK, player, 7, PZ_PRIORITY_IMMEDIATE);
    } else if (fight_request == PZ_FIGHT_REQUEST_RELIEF) {
        pz_fighter_buffer_new_move(
            PZ_MOVE_REQUEST_RELIEF, player, 5, PZ_PRIORITY_IMMEDIATE);
    } else {
        pz_fighter_buffer_new_move(
            PZ_MOVE_REQUEST_SCRIPTED_MOVE, player, move, priority);
    }
}

static void pz_fighter_state_change_move_check(
    unsigned int player, unsigned int block_count,
    unsigned int chain_count) {
    static unsigned int block_line;
    static int old_position_state_in_center;
    unsigned int player1_blocks;
    unsigned int player2_blocks;
    unsigned int favored_player;
    int difference;

    favored_player = 0;
    puzzle_fighter_get_num_blocks_on_screen(
        &player1_blocks, &player2_blocks);
    if (player2_blocks < player1_blocks) {
        favored_player = 1;
    }
    difference = player1_blocks - player2_blocks;
    if (difference < 0) {
        difference *= -1;
    }
    if (difference < 8) {
        block_line = player1_blocks;
        old_position_state_in_center = 1;
    } else if (difference >= 12 && old_position_state_in_center == 1) {
        old_position_state_in_center = 0;
        if (block_line > 25 && block_line < 65 &&
            player == favored_player &&
            (block_count > 6 || chain_count > 2)) {
            old_position_state_in_center = 0;
            pz_fighter_fight_request(player, 0, 0, PZ_FIGHT_REQUEST_OHYEAH);
        }
    }
}

static void pz_fighter_buffer_move(
    unsigned int request_type, unsigned int player, float block_count,
    float chain_count) {
    PuzzleFighterMove pending;

    if (g_pz_fighters_engine.pending_move_count >= PZ_PENDING_MOVE_COUNT) {
        return;
    }
    pending.request_type = request_type;
    pending.player = player;
    pending.block_count = block_count;
    pending.chain_count = chain_count;
    pending.priority = PZ_PRIORITY_END_OF_ROUND;
    memcpy(
        &g_pz_fighters_engine.pending_moves[
            g_pz_fighters_engine.pending_move_count],
        &pending, sizeof(pending));
    g_pz_fighters_engine.pending_move_count++;
}

static int pz_fighter_request_immediate_action(
    unsigned int player, unsigned int type, unsigned int unused_move, int timer) {
    if (g_pz_fighters_engine.immediate_request_active == 1) {
        return 0;
    }
    g_pz_fighters_engine.immediate_request_active = 1;
    g_pz_fighters_engine.immediate_request_player = player;
    g_pz_fighters_engine.immediate_request_type = type;
    g_pz_fighters_engine.immediate_request_timer = timer;
    g_pz_fighters_engine.breakout = 1;
    return 1;
}

static void load_pz_shared_scripts(void) {
    set_process_as_scriptable(aproc);
    pz_shared_cmo = cmdscript_loadfile_by_name(17, "pz_moves.mko");
    cmdscript_setup_execution(pz_shared_cmo, 91);
    cmdscript_execute(pz_shared_cmo);
}

static void pz_fighter_round_ended(void) {
    g_pz_fighters_engine.super_move_active = 1;
    g_pz_fighters_engine.super_move_request_pending = randu0(100) < 75;
    pz_fighter_kill_present();
    pz_fighter_kill_global_projectile();
}

void pz_fighter_event(PuzzleFighterEvent* event) {
    unsigned int block_count;
    unsigned int chain_count;

    switch (event->type) {
    case PZ_EVENT_UNLOAD:
        g_pz_fighters_engine.start_flag_bits.enabled = 0;
        pz_fighters_fatality_unload();
        break;
    case PZ_EVENT_LOAD:
    {
        LoadBgndCtx effect_context;
        unsigned int index;

        g_pz_fighters_engine.balance = 0.0f;
        g_pz_fighters_engine.immediate_request_active = 0;
        if (g_pz_fighters_engine.start_flag_bits.enabled == 0) {
            load_reduced_shared_and_hand_anims();
            load_pz_shared_anims();
            load_pz_shared_scripts();
            g_pz_fighters_engine.start_flag_bits.enabled = 1;
        }

        g_pz_fighters_engine.projectile_objects[0] =
            load_model_from_slot(0x10005, 0x20002, 0x6026);
        hide_obj(g_pz_fighters_engine.projectile_objects[0]);
        g_pz_fighters_engine.projectile_objects[0]->light_flags = 20;
        g_pz_fighters_engine.projectile_objects[1] =
            load_model_from_slot(0x10005, 0x20002, 0x6026);
        hide_obj(g_pz_fighters_engine.projectile_objects[1]);
        g_pz_fighters_engine.projectile_objects[1]->light_flags = 20;
        g_pz_fighters_engine.reactions_disabled = 0;
        obj_create_sobjs(g_pz_fighters_engine.projectile_objects[0]);
        obj_create_sobjs(g_pz_fighters_engine.projectile_objects[1]);

        g_pz_fighters_engine.y_constraint_enabled[0] = 0;
        g_pz_fighters_engine.y_constraint_enabled[1] = 0;
        g_pz_fighters_engine.pending_move_count = 0;
        g_pz_fighters_engine.move_active = 0;
        g_pz_fighters_engine.breakout = 0;
        g_pz_fighters_engine.fighters_positioned = 0;
        xz_unit_vector(
            &g_pz_fighters_engine.arena_axis,
            &g_game_info.plyr1.mirror_a->pos.value,
            &g_game_info.plyr0.mirror_a->pos.value);
        g_pz_fighters_engine.constraint_axis.y = 0.0f;
        g_pz_fighters_engine.constraint_axis.x =
            -1.0f * g_pz_fighters_engine.arena_axis.z;
        g_pz_fighters_engine.constraint_axis.z =
            g_pz_fighters_engine.arena_axis.x;
        g_pz_fighters_engine.random_event_cooldown = 0;
        g_pz_fighters_engine.master_proc = _create_mkproc_generic_bigstack(
            0x600E, 31, p_puzzle_fighter_master, 0, 0);
        g_pz_fighters_engine.positioning_active = 0;
        g_pz_fighters_engine.force_repel = 0;
        g_pz_fighters_engine.fatality_abort = 0;
        g_pz_fighters_engine.taunt_timer = 180;
        g_pz_fighters_engine.left_arm =
            load_model_from_slot(0x10005, 0x20006, 0x8227);
        if (g_pz_fighters_engine.left_arm == 0) {
            break;
        }
        g_pz_fighters_engine.left_arm->light_flags = 4;
        g_pz_fighters_engine.left_arm->flags.airborne = 1;
        insert_fgnd_mkobj(g_pz_fighters_engine.left_arm);
        hide_obj(g_pz_fighters_engine.left_arm);
        effect_context.art_id = 0x70038;
        effect_context.bgnd_obj = 0;
        effect_context.field_08 = 0;
        load_effect_bank_with_context("pz_mini_fx.mko", &effect_context);

        g_pz_fighters_engine.right_arm =
            load_model_from_slot(0x10005, 0x20006, 0x8227);
        if (g_pz_fighters_engine.right_arm == 0) {
            break;
        }
        g_pz_fighters_engine.right_arm->light_flags = 20;
        g_pz_fighters_engine.right_arm->flags.airborne = 1;
        insert_fgnd_mkobj(g_pz_fighters_engine.right_arm);
        hide_obj(g_pz_fighters_engine.right_arm);
        g_pz_fighters_engine.heart =
            load_model_from_slot(0x10005, 0x20002, 0x6026);
        if (g_pz_fighters_engine.heart == 0) {
            break;
        }
        g_pz_fighters_engine.heart->light_flags = 20;
        g_pz_fighters_engine.heart->flags.airborne = 1;
        insert_fgnd_mkobj(g_pz_fighters_engine.heart);
        hide_obj(g_pz_fighters_engine.heart);
        g_pz_fighters_engine.chunk1 =
            load_model_from_slot(0x10005, 0x20003, 0x6027);
        if (g_pz_fighters_engine.chunk1 == 0) {
            break;
        }
        g_pz_fighters_engine.chunk1->light_flags = 20;
        g_pz_fighters_engine.chunk1->flags.airborne = 1;
        insert_fgnd_mkobj(g_pz_fighters_engine.chunk1);
        hide_obj(g_pz_fighters_engine.chunk1);
        g_pz_fighters_engine.chunk2 =
            load_model_from_slot(0x10005, 0x20004, 0x6028);
        if (g_pz_fighters_engine.chunk2 == 0) {
            break;
        }
        g_pz_fighters_engine.chunk2->light_flags = 20;
        g_pz_fighters_engine.chunk2->flags.airborne = 1;
        insert_fgnd_mkobj(g_pz_fighters_engine.chunk2);
        hide_obj(g_pz_fighters_engine.chunk2);
        g_pz_fighters_engine.bloodyrib =
            load_model_from_slot(0x10005, 0x20005, 0x6029);
        if (g_pz_fighters_engine.bloodyrib == 0) {
            break;
        }
        g_pz_fighters_engine.bloodyrib->light_flags = 20;
        g_pz_fighters_engine.bloodyrib->flags.airborne = 1;
        insert_fgnd_mkobj(g_pz_fighters_engine.bloodyrib);
        hide_obj(g_pz_fighters_engine.bloodyrib);
        g_pz_fighters_engine.left_eye =
            load_model_from_slot(0x70038, 0x08160001, 0x6029);
        if (g_pz_fighters_engine.left_eye == 0) {
            break;
        }
        g_pz_fighters_engine.left_eye->light_flags = 20;
        g_pz_fighters_engine.left_eye->flags.airborne = 1;
        insert_fgnd_mkobj(g_pz_fighters_engine.left_eye);
        hide_obj(g_pz_fighters_engine.left_eye);
        g_pz_fighters_engine.right_eye =
            load_model_from_slot(0x70038, 0x08160001, 0x6029);
        if (g_pz_fighters_engine.right_eye == 0) {
            break;
        }
        g_pz_fighters_engine.right_eye->light_flags = 20;
        g_pz_fighters_engine.right_eye->flags.airborne = 1;
        insert_fgnd_mkobj(g_pz_fighters_engine.right_eye);
        hide_obj(g_pz_fighters_engine.right_eye);

        g_pz_fighters_engine.screen_objects[0] = load_wiff_screen_pfxobj(
            0x70038, 0x08160000, 0x601F,
            &g_pz_fighters_engine.texture_controls[0], 0, 57);
        set_ani_texture_framerate(g_pz_fighters_engine.texture_controls[0], 1.0f);
        pull_screen_obj(g_pz_fighters_engine.screen_objects[0]);
        pull_ani_texture_control(g_pz_fighters_engine.texture_controls[0]);
        g_pz_fighters_engine.screen_objects[0]->flag_bits.scaled = 1;
        g_pz_fighters_engine.screen_objects[0]->scale.x = 0.5f;
        g_pz_fighters_engine.screen_objects[0]->scale.y = 0.5f;

        g_pz_fighters_engine.present_object =
            load_model_from_slot(0x70038, 0x08160002, 0x6029);
        if (g_pz_fighters_engine.present_object == 0) {
            break;
        }
        g_pz_fighters_engine.present_object->light_flags = 20;
        g_pz_fighters_engine.present_object->flags.airborne = 1;
        g_pz_fighters_engine.present_object->flags.scale_active = 1;
        g_pz_fighters_engine.present_object->scale.value.x = 0.045f;
        g_pz_fighters_engine.present_object->scale.value.y = 0.045f;
        g_pz_fighters_engine.present_object->scale.value.z = 0.045f;
        insert_fgnd_mkobj(g_pz_fighters_engine.present_object);
        hide_obj(g_pz_fighters_engine.present_object);

        g_pz_fighters_engine.pending_balance = 0.0f;
        g_pz_fighters_engine.balance_update_timer = 180;
        g_pz_fighters_engine.field_1B4 = 0;
        g_pz_fighters_engine.present = 0;
        g_global_projectile = 0;
        g_pz_fighters_engine.super_move_request_pending = 1;
        for (index = 0; index < 6; index++) {
            g_pz_fighters_engine.reaction_slots[index] = 0;
        }
        pz_fighter_calculate_start_pos();
        pz_fighter_snap_players_into_center_pos();
        g_pz_fighters_engine.start_flag_bits.player0_started = 0;
        g_pz_fighters_engine.start_flag_bits.player1_started = 0;
        g_pz_fighters_engine.start_flag_bits.player0_scored = 0;
        g_pz_fighters_engine.start_flag_bits.player1_scored = 0;
        g_pz_fighters_engine.round_running = 0;
        break;
    }
    case PZ_EVENT_LOAD_FATALITY:
        pz_fighter_load_place_fatality_elements(
            event->block_count);
        break;
    case PZ_EVENT_ROUND_START:
        g_pz_fighters_engine.round_running = 1;
        g_pz_fighters_engine.super_move_active = 0;
        g_pz_fighters_engine.balance_update_timer = 180;
        pz_fighters_fatality_normal_fighting(1);
        g_pz_fighters_engine.field_1B4 = 0;
        g_pz_fighters_engine.field_1D8 = 0;
        g_pz_fighters_engine.start_flag_bits.player0_started = 0;
        g_pz_fighters_engine.start_flag_bits.player1_started = 0;
        g_pz_fighters_engine.taunt_timer = 0;
        break;
    case PZ_EVENT_ROUND_STOP:
        g_pz_fighters_engine.round_running = 0;
        pz_fighters_fatality_normal_fighting(0);
        break;
    case PZ_EVENT_EXIT:
        pz_fighters_fatality_unload();
        _mkproc_sleep_ticks = 2.0f;
        aproc->vtbl->sleep();
        break;
    case PZ_EVENT_ROUND_WON:
        g_pz_fighters_engine.round_running = 1;
        g_pz_fighters_engine.pending_move_count = 0;
        pz_fighter_buffer_move(
            PZ_MOVE_REQUEST_END_OF_ROUND, event->player, 0.0f, 0.0f);
        pz_fighter_should_issue_move_breakout(0, 0, 11);
        pz_fighter_should_issue_move_breakout(1, 0, 11);
        pz_fighter_round_ended();
        break;
    case PZ_EVENT_MATCH_WON:
        g_pz_fighters_engine.pending_move_count = 0;
        pz_fighter_should_issue_move_breakout(0, 0, 11);
        pz_fighter_should_issue_move_breakout(1, 0, 11);
        pz_fighter_round_ended();
        if (event->player == 0) {
            g_pz_fighters_engine.fatality_attacker = 1;
            g_game_info.plyr1.pdata->fatality_shove_active = 1;
        } else {
            g_pz_fighters_engine.fatality_attacker = 0;
            g_game_info.plyr0.pdata->fatality_shove_active = 1;
        }
        break;
    case PZ_EVENT_FATALITY:
        pz_fighter_should_issue_move_breakout(0, 0, 11);
        pz_fighter_should_issue_move_breakout(1, 0, 11);
        g_pz_fighters_engine.round_running = 0;
        g_pz_fighters_engine.fatality_abort = 1;
        g_pz_fighters_engine.fatality_active = 0;
        g_pz_fighters_engine.fatality_victim = event->player;
        g_pz_fighters_engine.fatality_ready = 0;
        pz_fighters_fatality_start(
            event->player, g_pz_fighters_engine.fatality_attacker);
        break;
    case PZ_EVENT_BALANCE:
        g_pz_fighters_engine.pending_balance = event->block_count;
        if (event->block_count - g_pz_fighters_engine.balance > 0.75f ||
            event->block_count - g_pz_fighters_engine.balance < -0.75f) {
            g_pz_fighters_engine.balance_update_timer = 1;
        }
        break;
    case PZ_EVENT_FLOOR_CLEAR:
        if (randu0(100) < 20) {
            pz_fighter_fight_request(
                event->player, randu0(10),
                randu0(4) + 1, PZ_FIGHT_REQUEST_CHAIN);
        } else {
            pz_fighter_fight_request(event->player, 0, 0, PZ_FIGHT_REQUEST_FLOOR_CLEAR);
        }
        break;
    case PZ_EVENT_BOARD_HIGH:
        pz_fighter_fight_request(event->player, 0, 0, PZ_FIGHT_REQUEST_OHNO);
        break;
    case PZ_EVENT_BOARD_LOW:
        pz_fighter_fight_request(event->player, 0, 0, PZ_FIGHT_REQUEST_RELIEF);
        break;
    case PZ_EVENT_BOARD_PEAK:
        pz_fighter_fight_request(event->player, 0, 0, PZ_FIGHT_REQUEST_PEAK);
        break;
    case PZ_EVENT_CHAIN:
        chain_count = event->chain_count;
        block_count = event->block_count;
        pz_fighter_state_change_move_check(
            event->player, block_count, chain_count);
        pz_fighter_fight_request(
            event->player, event->block_count,
            (unsigned int)event->chain_count, PZ_FIGHT_REQUEST_CHAIN);
        g_pz_fighters_engine.start_flag_bits.player0_started = 1;
        g_pz_fighters_engine.start_flag_bits.player1_started = 1;
        break;
    case PZ_EVENT_BLOCKS_CLEARED:
        if (event->block_count > 0.0f) {
            int winner;

            winner = puzzle_fighter_plyr_winning_big_based_on_points();
            if ((int)event->player == winner) {
                if (event->player == 0 &&
                    g_pz_fighters_engine.start_flag_bits.player0_scored == 0) {
                    pz_fighter_fight_request(event->player, 0, 0, PZ_FIGHT_REQUEST_WINNING_BIG);
                    g_pz_fighters_engine.start_flag_bits.player0_scored = 1;
                    break;
                }
                if (event->player == 1 &&
                    g_pz_fighters_engine.start_flag_bits.player1_scored == 0) {
                    pz_fighter_fight_request(event->player, 0, 0, PZ_FIGHT_REQUEST_WINNING_BIG);
                    g_pz_fighters_engine.start_flag_bits.player1_scored = 1;
                    break;
                }
            }
            block_count = event->block_count;
            pz_fighter_state_change_move_check(
                event->player, block_count, 0);
            pz_fighter_fight_request(
                event->player, event->block_count, 0, PZ_FIGHT_REQUEST_BLOCKS);
            g_pz_fighters_engine.start_flag_bits.player0_started = 1;
            g_pz_fighters_engine.start_flag_bits.player1_started = 1;
        }
        break;
    case PZ_EVENT_SUPER_MOVE_READY:
        pz_fighter_request_immediate_action(
            event->player, PZ_MOVE_REQUEST_SUPER_MOVE_AVAILABLE, 0, 1);
        break;
    case PZ_EVENT_SUPER_MOVE_START:
        pz_fighter_request_immediate_action(
            event->player, PZ_MOVE_REQUEST_SPECIAL_MOVE, 0, 6);
        break;
    case PZ_EVENT_SUPER_MOVE_WINDUP:
        pz_fighter_request_immediate_action(
            event->player, PZ_MOVE_REQUEST_SUPER_MOVE_WINDUP, 0, 1);
        break;
    case PZ_EVENT_SUPER_MOVE_DONE:
        pz_fighter_request_immediate_action(
            event->player, PZ_MOVE_REQUEST_SUPER_MOVE_DONE, 0, 1);
        break;
    case PZ_EVENT_WARMUP:
        pz_fighter_perform_warmup();
        pz_fighters_fatality_preround_event();
        break;
    case PZ_EVENT_PREPARE_WARMUP:
        g_pz_fighters_engine.warmup_type = event->block_count;
        pz_fighter_prepare_for_warmup();
        break;
    case PZ_EVENT_PREROUND:
        pz_fighters_fatality_preround_event();
        break;
    case PZ_EVENT_NEW_PIECE:
        if (g_pz_fighters_engine.start_flag_bits.player0_started == 0) {
            pz_fighter_first_block_has_been_placed(event->player);
        } else {
            pz_fighter_fight_request(event->player, 0, 0, PZ_FIGHT_REQUEST_BLOCKS);
        }
        g_pz_fighters_engine.start_flag_bits.player0_started = 1;
        break;
    case PZ_EVENT_SUPERBREAKER:
        pz_fighter_request_immediate_action(
            event->player, PZ_MOVE_REQUEST_BOMB_REACTION, 0, 1);
        break;
    case PZ_EVENT_SUPERBREAKER_ON_GROUND:
        pz_fighter_request_immediate_action(
            event->player, PZ_MOVE_REQUEST_BOMB_REACTION_ON_GROUND, 0, 1);
        break;
    default:
        break;
    }
}

int pz_fighter_is_round_over(void) {
    if (pz_get_pdata_by_id(0)->state == 0 &&
        pz_get_pdata_by_id(1)->state == 0 &&
        pz_fighter_fatality_during_round_stuff_over() == 1) {
        return 1;
    }
    return 0;
}

int pz_fighter_fatality_over(void) {
    return g_pz_fighters_engine.fatality_abort == 0;
}

static void* fn_stub1(float* value) {
    *value = 0.02f;
    return &pz_shared_ani;
}
