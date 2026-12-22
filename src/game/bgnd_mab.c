#include "game/collision.h"
#include "game/moves.h"
#include "runtime/anim_api_ext.h"
#include "game/blood.h"
#include "game/game_info.h"
#include "platform/display.h"
#include "math/mk_math.h"
#include "runtime/cmath.h"
#include "platform/main.h"
#include "platform/io.h"
#include "runtime/mk_obj.h"
#include "runtime/mk_pdata.h"
#include "runtime/image.h"
#include "runtime/cam.h"
#include "runtime/cam_shake.h"
#include "runtime/utils.h"
#include "runtime/asset.h"
#include "runtime/cstdio.h"
#include "game/plyr_globals.h"
#include "game/plyr.h"
#include "runtime/sound.h"
#include "runtime/light.h"
#include "game/bgnd.h"
#include "game/bgnd_mab.h"
#include "runtime/anim_pdata.h"

#define MAB_CAMERA_BOUNCE_PROC_PID 0x2092

#ifdef VERSION_GQNE5D
#define MAB_PROC_PRIORITY 0x1F
#define MAB_SND_ROCK_BOUNCE_1 0x12C
#define MAB_SND_ROCK_BOUNCE_2 0x12D
#define MAB_SND_ROCK_BOUNCE_3 0x12E
#define MAB_SND_ROCK_BOUNCE_4 0x12F
#define MAB_SND_FISH_SPLASH_1 0x14D
#define MAB_SND_FISH_SPLASH_2 0x14E
#define MAB_SND_FISH_ATTACK 0x154
#define MAB_SND_YY_GOOD_TUNE_1 0x1BEC
#define MAB_SND_YY_GOOD_TUNE_2 0x1BED
#define MAB_SND_YY_GOOD_TUNE_3 0x1BEE
#define MAB_SND_YY_GOOD_TUNE_4 0x1BEF
#define MAB_SND_YY_GOOD_FINISH 0x1BF0
#define MAB_SND_YY_GOOD_STOP 0x1BF1
#define MAB_SND_YY_EVIL_TUNE_1 0x1BF3
#define MAB_SND_YY_EVIL_TUNE_2 0x1BF4
#define MAB_SND_YY_EVIL_TUNE_3 0x1BF5
#define MAB_SND_YY_EVIL_FINISH 0x1BF6
#define MAB_SND_YY_EVIL_STOP 0x1BF7
#endif

#ifdef VERSION_SLUS_208_81
#define MAB_PROC_PRIORITY 0x1E
#define MAB_SND_ROCK_BOUNCE_1 0x143
#define MAB_SND_ROCK_BOUNCE_2 0x144
#define MAB_SND_ROCK_BOUNCE_3 0x145
#define MAB_SND_ROCK_BOUNCE_4 0x146
#define MAB_SND_FISH_SPLASH_1 0x164
#define MAB_SND_FISH_SPLASH_2 0x165
#define MAB_SND_FISH_ATTACK 0x16B
#define MAB_SND_YY_GOOD_TUNE_1 0x1B5E
#define MAB_SND_YY_GOOD_TUNE_2 0x1B5F
#define MAB_SND_YY_GOOD_TUNE_3 0x1B60
#define MAB_SND_YY_GOOD_TUNE_4 0x1B61
#define MAB_SND_YY_GOOD_FINISH 0x1B62
#define MAB_SND_YY_GOOD_STOP 0x1B63
#define MAB_SND_YY_EVIL_TUNE_1 0x1B65
#define MAB_SND_YY_EVIL_TUNE_2 0x1B66
#define MAB_SND_YY_EVIL_TUNE_3 0x1B67
#define MAB_SND_YY_EVIL_FINISH 0x1B68
#define MAB_SND_YY_EVIL_STOP 0x1B69
#endif

struct MiscBgndData {
    int collision_object_id;
    int collision_object_id2;
    void* object;
    float test_float;
    unsigned int test_value;
};

struct PlayerBodyExplodePdata {
    MkHdr hdr;
    PlyrInfo* player;
    Vec direction;
    float scale;
};

struct FishScreamPdata {
    MkHdr hdr;
    int player_index;
};

struct FishAttackPdata {
    MkHdr hdr;
    int fish_index;
    int lifetime;
    int state_ticks;
    int state;
    int turn_step;
    int turn_limit;
    int turning_left;
    int active;
    struct YinyangFishPair* pairs;
    int use_bad_fish;
    MkObjRef target;
    MkObjRef fish;
};

struct FishAttackData {
    int target_bone;
    int model_index;
    int lifetime;
    Vec offset;
    float field_18;
};

struct MabGenericPositionPdata {
    MkHdr hdr;
    char pad08[0x10];
    Vec position;
};

struct CameraBounceConfig {
    MkObjRef object;
    float saved_gravity;
    float trigger_distance;
    float velocity_scale;
    float direction_scale;
};

struct CameraBouncePdata {
    MkHdr hdr;
    struct CameraBounceConfig bounce;
};

struct SkyTempleExplodeMonitorPdata {
    MkHdr hdr;
    PlyrInfo* player;
};

struct FenceSection {
    float offset_z;
    char pad04[4];
    float offset_x;
    char pad0C[4];
    void* marker;
    float x;
    float z;
};

struct ObjectMonitorThresholds {
    Vec min_pos;
    Vec min_vel;
};

struct ObjectMonitorPdata {
    MkHdr hdr;
    int state;
    struct ObjectMonitorThresholds thresholds;
    float velocity_scale;
    float vertical_step;
    float settle_height;
    void (*callback)(MkSobj* object);
    MkObjRef target;
};

struct ObjectMonitorConfig {
    MkObj* target;
    struct ObjectMonitorThresholds thresholds;
    float velocity_scale;
    float vertical_step;
    float settle_height;
    void (*callback)(MkSobj* object);
};

struct YinyangFishPair {
    MkObj* good_fish;
    MkObj* bad_fish;
    AnimPdata* active_fish;
};

static MkObjRef debug_p1_axis_item;
static MkObjRef debug_p2_axis_item;
static MslSoundHandle yinyang_current_music;
static unsigned int yinyang_evil_music_index;
static unsigned int yinyang_good_music_index;
static int yinyang_ok_to_switch;
static int yy_evil_time_active;
struct MiscBgndData misc_bgnd_data;
static CollisionShape fortress_exclusion_zone;

static float p_player_body_explode(void);
static void random_splat_sound(void);
static void monitor_sobj_explosion(struct ObjectMonitorConfig* config);
static float p_xpd_obj_monitor(void);
static float p_monitor_objs_sobjs(void);
static void p_statue_xpd_callback(MkSobj* object);
static float p_fish_attack_sounds(void);
static float p_fish_attack(void);
static float p_fish_attack_bloodsplat(void);
static float p_cam_bounce_monitor(void);
void bounce_obj_off_camera(struct CameraBounceConfig* config);
static float p_fish_attack_scream_sounds(void);
static float p_skytemple_bodysplat(void);
void reflection_vector(Vec* vector, Vec* normal);

const char* rock_xpd_effects[6] = {
    "rock_explode_effect", "rock_explode_effect1", "rock_explode_effect2",
    "rock_explode_effect3", "rock_explode_effect4", "rock_explode_effect5",
};
const char* rock_dust_effects[6] = {
    "dust_gnd_pnd", "dust_gnd_pnd1", "dust_gnd_pnd2",
    "dust_gnd_pnd3", "dust_gnd_pnd4", "dust_gnd_pnd5",
};

struct FishAttackData fish_data_tbl[13] = {
    {0x19, 1, 0xDC, 0.0f, 0.0f, 0.0f, 0.0f},
    {0x18, 4, 0xE2, 0.0f, 0.0f, 0.0f, 0.0f},
    {0x08, 7, 0xE0, 0.0f, 0.0f, 0.0f, 0.0f},
    {0x07, 0xA, 0xE8, 0.0f, 0.0f, 0.0f, 0.0f},
    {0x15, 3, 0xF6, 0.0f, 0.0f, 0.0f, 0.0f},
    {0x14, 6, 0x100, 0.0f, 0.0f, 0.0f, 0.0f},
    {0x04, 0xB, 0xFB, 0.0f, 0.0f, 0.0f, 0.0f},
    {0x05, 8, 0x10A, 0.0f, 0.0f, 0.0f, 0.0f},
    {0x02, 9, 0x117, 0.0f, 0.0f, 0.0f, 0.0f},
    {0x01, 0xC, 0xF8, 0.0f, 0.0f, 0.0f, 0.0f},
    {0x03, 0xD, 0xEC, 0.0f, 0.0f, 0.0f, 0.0f},
    {0x10, 0, 0xEE, -0.05f, 0.0f, 0.0f, 0.0f},
    {0, 0x0E, 0xFF, -0.25f, 1.57f, 0.0f, 0.0f},
};

static struct LightDefDirectional skinned_obj_light_def = {
    {3, p_track_cam_ang_y_light, 0, {1.0f, 1.0f, 1.0f, 1.0f}},
    {6.010f, 3.190f, 0.0f},
};

int fish_bones[2] = {1, 0};

int evil_tune_tbl[3] = {
    MAB_SND_YY_EVIL_TUNE_1, MAB_SND_YY_EVIL_TUNE_2, MAB_SND_YY_EVIL_TUNE_3,
};
int good_tune_tbl[4] = {
    MAB_SND_YY_GOOD_TUNE_1, MAB_SND_YY_GOOD_TUNE_2,
    MAB_SND_YY_GOOD_TUNE_3, MAB_SND_YY_GOOD_TUNE_4,
};

void init_misc_bgnd_data(void) {
    misc_bgnd_data.collision_object_id = 0;
    misc_bgnd_data.collision_object_id2 = 0;
    misc_bgnd_data.object = 0;
}

int misc_data_get_col_obj_id(void) {
    return misc_bgnd_data.collision_object_id;
}

int misc_data_get_col_obj_id2(void) {
    return misc_bgnd_data.collision_object_id2;
}

void misc_data_set_col_obj_id(int object_id) {
    misc_bgnd_data.collision_object_id = object_id;
}

void misc_data_set_col_obj_id2(int object_id) {
    misc_bgnd_data.collision_object_id2 = object_id;
}

void misc_data_set_test_u32(unsigned int value) {
    char message[120];

    misc_bgnd_data.test_value = value;
    sprintf(message, "Test u32 value is: %d", value);
    debug_print_message(message);
}

void misc_data_set_test_float(float value) {
    char message[120];

    misc_bgnd_data.test_float = value;
    sprintf(message, "Test float value is: %f", value);
    debug_print_message(message);
}

void mab_script_trace_func(const char* message) {
    debug_print_message(message);
}

void* misc_data_get_obj_ptr1(void) {
    return misc_bgnd_data.object;
}

void misc_data_set_obj_ptr1(void* object) {
    misc_bgnd_data.object = object;
}

void skytemple_make_scream_sound(int player) {
    plyr_snd_req(0x46);
}

void skytemple_player_explode(
    unsigned int player_index, float x, float y, float z) {
    int limb_index;
    PlyrInfo* player;
    MkProc* anim_proc;
    MkProc* bounce_proc;
    MkObj* limb;
    struct SkyTempleExplodeMonitorPdata* monitor_pdata;
    ScreenObj* splat_effect;
    float limb_y;
    float saved_facial_damage;

    if (player_index == 0) {
        player = &g_game_info.plyr0;
    } else {
        player = &g_game_info.plyr1;
    }

    if (player->mirror_a == 0) {
        return;
    }

    player->mirror_a->flags.head_tracking = 0;
    player->mirror_a->pos.value.x = x;
    player->mirror_a->pos.value.y = y;
    player->mirror_a->pos.value.z = z;
    bgnd_launch_fx_at_position("meat_chunk_explode", x, y, z);
    bgnd_hide_mirror_guys();

    init_plyr_severed_limb_list(player);

    limb_sever_show_z_meat_chunks_all(player->mirror_a);
    anim_proc = MK_LIVE(player->pdata->anim.proc, player->pdata->anim.instance);

    xfer_proc(anim_proc, p_anim_idle);

    saved_facial_damage = player->pdata->facial_damage;
    add_facial_damage(1.0f);

    limb_y = y + 0.35f;
    for (limb_index = 0; limb_index < 15; limb_index++) {
        limb = MK_LIVE(
            player->pdata->severed_limbs[limb_index].obj,
            player->pdata->severed_limbs[limb_index].instance);
        if (limb == 0) {
            continue;
        }

        limb->pos.value.x = x;
        limb->pos.value.y = limb_y;
        limb->pos.value.z = z;
        limb->flags.gravity_enabled = 1;
        limb->flags.angular_velocity_enabled = 1;
        limb->flags.rotation_enabled = 1;
        limb->flags.moving = 1;
        limb->gravity = -0.003f;

        if (limb_index == 0) {
            struct CameraBounceConfig bounce;
            Vec gusher_position;
            Vec gusher_direction;
            MkHdr* gusher;

            mkobj_zero_bone_rots(limb);
            limb->ang_vel.value.x = 0.09f;
            limb->ang_vel.value.y = 0.08f;
            limb->ang.value.x = 3.1415927f;
            limb->ang.value.y = 3.1415927f;
            limb->ang.value.z = 0.0f;
            bounce.trigger_distance = 0.59f;
            bounce.saved_gravity = limb->gravity;
            bounce.direction_scale = 0.025f;
            bounce.velocity_scale = 0.95f;
            bounce.object.obj = limb;
            bounce.object.instance = limb->hdr.instance;
            bounce_obj_off_camera(&bounce);

            gusher_position.x = 0.0f;
            gusher_position.y = 0.0f;
            gusher_position.z = 0.0f;
            gusher_direction.x = 0.8f;
            gusher_direction.y = -1.0f;
            gusher_direction.z = 0.0f;
            gusher = (MkHdr*)start_gusher(
                heart_beat, player->pdata, limb, 0x10,
                &gusher_position, &gusher_direction);
            if (gusher != 0) {
                mk_insert(gusher, &gusher_list);
            }
        } else {
            float velocity;

            limb->pos_vel.value.y = 0.03f + frand(0.03f);
            velocity = sfrand(0.02f);
            if (velocity > 0.0f) {
                velocity += 0.03f;
            } else {
                velocity -= 0.03f;
            }
            limb->pos_vel.value.x = velocity;
            velocity = sfrand(0.02f);
            if (velocity > 0.0f) {
                velocity += 0.03f;
            } else {
                velocity -= 0.03f;
            }
            limb->pos_vel.value.z = velocity;
            limb->ang_vel.value.x = sfrand(0.1f);
            limb->ang_vel.value.y = sfrand(0.1f);
            limb->ang_vel.value.z = sfrand(0.1f);
        }
    }

    if (_create_mkproc_generic_tinystack(
            0x208E, MAB_PROC_PRIORITY, p_xpd_obj_monitor,
            sizeof(struct SkyTempleExplodeMonitorPdata),
            &monitor_pdata) == 0) {
        return;
    }
    monitor_pdata->player = player;

    splat_effect = load_named_2d_pfxobj(
        0x2001E, 0x2094, "ST_BLOODSPLAT", 0, 0x29);
    if (splat_effect != 0) {
        splat_effect->x = 0;
        splat_effect->y = 0x48;
        splat_effect->flag_bits.scaled = 1;
        splat_effect->scale.x = 2.0f;
        splat_effect->scale.y = 2.0f;
    }

    if (proc_create(p_skytemple_bodysplat, 0x208F) != 0) {
        ((struct MabGenericPositionPdata*)mab_generic_pdata)->position.x = x;
        ((struct MabGenericPositionPdata*)mab_generic_pdata)->position.y = y;
        ((struct MabGenericPositionPdata*)mab_generic_pdata)->position.z = z;
    }

    _mkproc_sleep_ticks = 8.0f;
    aproc->vtbl->sleep();
    bgnd_launch_fx_at_position("meat_chunk_explode2", x, y, z);
    _mkproc_sleep_ticks = 8.0f;
    aproc->vtbl->sleep();
    bgnd_launch_fx_at_position("meat_chunk_explode3", x, y, z);

    bounce_proc = find_mkproc_pid(MAB_CAMERA_BOUNCE_PROC_PID);
    while (bounce_proc != 0) {
        bounce_proc = find_mkproc_pid(MAB_CAMERA_BOUNCE_PROC_PID);
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();
    }

    limb = MK_LIVE(player->pdata->severed_limbs[0].obj,
        player->pdata->severed_limbs[0].instance);
    if (limb != 0) {
        ScreenObj* effect;

        limb->gravity = -0.003f;
        limb->flags.moving = 1;
        shake_camera(3, 0.01f);
        effect = load_named_2d_pfxobj(
            0x2001E, 0x2094, "ST_BLOODSPLAT", 0, 0x29);
        if (effect != 0) {
            effect->x = 0xA0;
            effect->y = 0x5A;
            effect->flag_bits.scaled = 1;
            effect->scale.x = 2.0f;
            effect->scale.y = 2.0f;
            effect->flag_bits.flip_u = 1;
        }
    }

    _mkproc_sleep_ticks = 120.0f;
    aproc->vtbl->sleep();
    player->pdata->facial_damage = saved_facial_damage;
}

void bounce_obj_off_camera(struct CameraBounceConfig* config) {
    struct CameraBouncePdata* bounce_pdata;
    MkObj* camera;
    MkObj* object;
    float camera_delta_y;
    float camera_delta_z;
    float camera_delta_x;

    object = MK_LIVE(config->object.obj, config->object.instance);
    camera = camera_obj;
    if (camera != 0 && object != 0) {
        camera_delta_y = camera->pos.value.y - object->pos.value.y;
        camera_delta_z = camera->pos.value.z - object->pos.value.z;
        camera_delta_x = camera->pos.value.x - object->pos.value.x;
        object->pos_vel.value.x = camera_delta_x * config->direction_scale;
        object->pos_vel.value.y = camera_delta_y * config->direction_scale;
        object->pos_vel.value.z = camera_delta_z * config->direction_scale;
        if (_create_mkproc_generic_tinystack(
                MAB_CAMERA_BOUNCE_PROC_PID, MAB_PROC_PRIORITY, p_cam_bounce_monitor,
                sizeof(struct CameraBouncePdata),
                &bounce_pdata) != 0) {
            bounce_pdata->bounce.object.obj = object;
            bounce_pdata->bounce.object.instance = object->hdr.instance;
            bounce_pdata->bounce.trigger_distance = config->trigger_distance;
            bounce_pdata->bounce.saved_gravity = config->saved_gravity;
            bounce_pdata->bounce.direction_scale = config->direction_scale;
            bounce_pdata->bounce.velocity_scale = config->velocity_scale;
            bounce_pdata->bounce.saved_gravity = object->gravity;
            object->gravity = 0.0f;
        }
    }
}

static float p_cam_bounce_monitor(void) {
    struct CameraBouncePdata* pdata;
    MkObj* object;
    Vec saved_velocity;
    Vec saved_angular_velocity;
    Vec* camera_normal;
    float distance;

    pdata = (struct CameraBouncePdata*)apdata;
    object = MK_LIVE(pdata->bounce.object.obj, pdata->bounce.object.instance);
    if (camera_obj == 0 || object == 0) {
        return -1.0f;
    }

    distance = dist_v3_to_v3(
        &camera_obj->pos.value, &object->pos.value);
    while (__fabs(distance) > pdata->bounce.trigger_distance) {
        object = MK_LIVE(pdata->bounce.object.obj, pdata->bounce.object.instance);
        if (object == 0) {
            return -1.0f;
        }
        distance = dist_v3_to_v3(
            &camera_obj->pos.value, &object->pos.value);
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();
    }

    object = MK_LIVE(pdata->bounce.object.obj, pdata->bounce.object.instance);
    if (object == 0) {
        return -1.0f;
    }

    saved_velocity = object->pos_vel.value;
    saved_angular_velocity = object->ang_vel.value;
    zero_v3(&object->pos_vel.value);
    zero_v3(&object->ang_vel.value);
    snd_req(MAB_SND_ROCK_BOUNCE_4);
    _mkproc_sleep_ticks = 4.0f;
    aproc->vtbl->sleep();
    object->pos_vel.value = saved_velocity;
    object->ang_vel.value = saved_angular_velocity;

    camera_normal =
        (Vec*)&((RwFrame*)Camera->object.object.parent)->modelling.at;
    normalize_v3(camera_normal);
    reflection_vector(&object->pos_vel.value, camera_normal);
    v3_add_v3(&object->pos.value, &object->pos.value, &object->pos_vel.value);
    scale_v3(
        &object->pos_vel.value, &object->pos_vel.value, pdata->bounce.velocity_scale);
    return -1.0f;
}

static float p_skytemple_bodysplat(void) {
    MkObjRef splat;
    MkObj* object;
    struct MabGenericPositionPdata* pdata;
    float scale;

    splat.obj = 0;
    splat.instance = 0;
    pdata = (struct MabGenericPositionPdata*)apdata;
    object = load_named_model_from_slot(0x2001E, "BODYSPLAT", 0x2094, 0);
    if (object != 0) {
        insert_fgnd_mkobj(object);
        splat.obj = object;
        object->pos.value.x = pdata->position.x;
        object->pos.value.y = pdata->position.y;
        object->pos.value.z = pdata->position.z;
        object->flags.scale_active = 1;
        object->scale.value.x = 1.0f;
#ifdef VERSION_GQNE5D
        object->scale.value.y = 1.0f;
#endif
        object->scale.value.z = 1.0f;
        splat.instance = object->hdr.instance;
    }

    scale = 1.0f;
    while (scale < 2.5f) {
        object = MK_LIVE(splat.obj, splat.instance);
        if (object != 0) {
            object->scale.value.x = scale;
            object->scale.value.z = scale;
            scale += 0.2f;
        }
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();
    }
    return -1.0f;
}

static float p_xpd_obj_monitor(void) {
    Vec ground_normal = {0.0f, 1.0f, 0.0f};
    int limb;
    int frame;
    int sound_delay;
    struct SkyTempleExplodeMonitorPdata* pdata;

    pdata = (struct SkyTempleExplodeMonitorPdata*)apdata;
    frame = 0;
    sound_delay = 0;

    do {
        for (limb = 0; limb < 15; limb++) {
            MkObj* object;

            object = MK_LIVE(pdata->player->pdata->severed_limbs[limb].obj, pdata->player->pdata->severed_limbs[limb].instance);

            if (object != 0) {
                if (object->pos.value.y < 0.35f + g_game_info.ground_height) {
                    object->pos.value.y = 0.35f + g_game_info.ground_height;
                    reflection_vector(&object->pos_vel.value, &ground_normal);
                    scale_v3(
                        &object->pos_vel.value, &object->pos_vel.value, 0.45f);

                    if (__fabs(object->pos_vel.value.x) < 0.004f &&
                        __fabs(object->pos_vel.value.y) < 0.004f &&
                        __fabs(object->pos_vel.value.z) < 0.004f) {
                        zero_v3(&object->pos_vel.value);
                        object->gravity = 0.0f;
                        zero_v3(&object->ang_vel.value);
                    } else {
                        object->ang_vel.value.x *= 0.6f;
                        if (object->ang_vel.value.x < 0.005f) {
                            object->ang_vel.value.x = 0.0f;
                        }
                        object->ang_vel.value.y *= 0.6f;
                        if (object->ang_vel.value.y < 0.005f) {
                            object->ang_vel.value.y = 0.0f;
                        }
                        object->ang_vel.value.z *= 0.6f;
                        if (object->ang_vel.value.z < 0.005f) {
                            object->ang_vel.value.z = 0.0f;
                        }
                    }
                }
            }
        }

        if (frame > 10 && frame < 100) {
            sound_delay--;
            if (sound_delay < 0) {
                sound_delay = randu0(30);
                random_splat_sound();
            }
        }
        _mkproc_sleep_ticks = 1.0f;
        frame++;
        aproc->vtbl->sleep();
    } while (frame < 120);

    return -1.0f;
}

static void random_splat_sound(void) {
    int sound = randu0(4);

    if (sound == 0) {
        snd_req(MAB_SND_ROCK_BOUNCE_1);
    } else if (sound == 1) {
        snd_req(MAB_SND_ROCK_BOUNCE_2);
    } else if (sound == 2) {
        snd_req(MAB_SND_ROCK_BOUNCE_3);
    } else {
        snd_req(MAB_SND_ROCK_BOUNCE_4);
    }
}

static void p_statue_xpd_callback(MkSobj* object) {
    Vec* position;

    position = sobj_get_world_pos(object);
    hide_sobj(object);
    zero_v3(&object->pos_vel);
    object->flags.pos_enabled = 0;
    object->flags.pos_vel_enabled = 0;
    zero_v3(&object->ang_vel);
    object->flags.ang_enabled = 0;
    object->flags.angular_velocity_enabled = 0;

    if (object->id_flags < 7 && object->id_flags != 0) {
        bgnd_launch_fx_at_position(
            rock_xpd_effects[object->id_flags - 1],
            position->x, position->y, position->z);
        bgnd_launch_fx_at_position(
            rock_dust_effects[object->id_flags - 1],
            position->x, position->y, position->z);
    }
}

void do_yinyang_statue_explosion(MkObj* statue) {
    struct ObjectMonitorConfig config;

    if (statue == 0) {
        return;
    }

    config.target = statue;
    config.velocity_scale = 0.45f;
    config.thresholds.min_pos.x = 0.01f;
    config.thresholds.min_pos.y = 0.03f;
    config.thresholds.min_pos.z = 0.01f;
    config.thresholds.min_vel.x = 0.01f;
    config.thresholds.min_vel.y = 0.01f;
    config.thresholds.min_vel.z = 0.01f;
    config.vertical_step = 0.003f;
    config.settle_height = 0.15f;
    config.callback = p_statue_xpd_callback;
    monitor_sobj_explosion(&config);
}

static void monitor_sobj_explosion(struct ObjectMonitorConfig* config) {
    struct ObjectMonitorPdata* pdata;

    if (_create_mkproc_generic_nostack(
            0x2095, MAB_PROC_PRIORITY, p_monitor_objs_sobjs,
            sizeof(struct ObjectMonitorPdata), &pdata) != 0) {
        pdata->velocity_scale = config->velocity_scale;
        pdata->target.obj = config->target;
        pdata->target.instance = config->target->hdr.instance;
        pdata->thresholds.min_pos = config->thresholds.min_pos;
        pdata->thresholds.min_vel = config->thresholds.min_vel;
        pdata->vertical_step = config->vertical_step;
        pdata->settle_height = config->settle_height;
        pdata->callback = config->callback;
    }
}

static float p_monitor_objs_sobjs(void) {
    Vec ground_normal = {0.0f, 1.0f, 0.0f};
    int all_settled;
    MkSobj* object;
    MkPtr* iterator;
    struct ObjectMonitorPdata* pdata;
    MkObj* target;

    pdata = (struct ObjectMonitorPdata*)apdata;
    all_settled = 1;
    target = MK_LIVE(pdata->target.obj, pdata->target.instance);

    if (target != 0) {
        iterator = first_mkptr(&target->sobj_list);
        while (iterator != 0) {
            object = (MkSobj*)iterator->hdr;
            if ((object->id_flags & 0xFFF) != 0) {
                if (object->pos.y <
                    g_game_info.ground_height + pdata->settle_height) {
                    pdata->callback(object);
                    object->pos.y = g_game_info.ground_height +
                        pdata->settle_height + pdata->vertical_step;
                    reflection_vector(&object->pos_vel, &ground_normal);
                    scale_v3(
                        &object->pos_vel, &object->pos_vel,
                        pdata->velocity_scale);

                    if (__fabs(object->pos_vel.x) < pdata->thresholds.min_pos.x) {
                        object->pos_vel.x = 0.0f;
                    }
                    if (__fabs(object->pos_vel.y) < pdata->thresholds.min_pos.y) {
                        object->pos_vel.y = 0.0f;
                    }
                    if (__fabs(object->pos_vel.z) < pdata->thresholds.min_pos.z) {
                        object->pos_vel.z = 0.0f;
                    }
                    if (__fabs(object->ang_vel.x) < pdata->thresholds.min_vel.x) {
                        object->ang_vel.x = 0.0f;
                    }
                    if (__fabs(object->ang_vel.y) < pdata->thresholds.min_vel.y) {
                        object->ang_vel.y = 0.0f;
                    }
                    if (__fabs(object->ang_vel.z) < pdata->thresholds.min_vel.z) {
                        object->ang_vel.z = 0.0f;
                    }
                }

                if (length_v3(&object->pos_vel) != 0.0f ||
                    object->pos.y >
                        g_game_info.ground_height + pdata->settle_height +
                            2.0f * pdata->vertical_step) {
                    all_settled = 0;
                    object->pos_vel.y -= pdata->vertical_step;
                } else if (length_v3(&object->ang_vel) != 0.0f) {
                    zero_v3(&object->ang_vel);
                    all_settled = 0;
                }
            }
            iterator = next_mkptr(iterator);
        }
        if (all_settled != 0) {
            return -1.0f;
        }
    }
    return 1.0f;
}

void yinyang_make_fish_jump(struct YinyangFishPair* fish, int count) {
    Vec* camera_at = (Vec*)&((RwFrame*)Camera->object.object.parent)->modelling.at;
    Vec cylinder_position = {0.0f, 0.0f, 0.0f};
    Vec cylinder_axis = {0.0f, 1.0f, 0.0f};
    Vec camera_direction;
    Vec jump_direction;
    Vec camera_position;
    Vec jump_position;
    Vec random_angles = {0.0f, 0.0f, 0.0f};
    float intersection_a;
    float intersection_b;
    float intersection;
    struct YinyangFishPair* current;
    int index;

    camera_direction.x = camera_at->x;
    camera_direction.y = 0.0f;
    camera_direction.z = camera_at->z;
    ray_cyl_intersection(
        &camera_obj->pos.value, &camera_direction,
        &cylinder_position, &cylinder_axis,
        29.0f + sfrand(2.0f), &intersection_a, &intersection_b);
    intersection = intersection_a > 0.0f ? intersection_a : intersection_b;

    camera_position.x = camera_obj->pos.value.x;
    camera_position.y = 0.0f;
    camera_position.z = camera_obj->pos.value.z;
    scale_xz(&jump_position, &camera_direction, intersection);
    v3_add_v3(&jump_position, &jump_position, &camera_position);
    uv_v3_to_v3(
        &jump_direction, &jump_position, &cylinder_position);

    index = 0;
    while (index < count) {
        unsigned char bad_hidden;
        float angle;

        if (camera_obj == 0) {
            continue;
        }

        random_angles.x += sfrand(0.06f);
        random_angles.y += sfrand(0.02f);
        random_angles.z += sfrand(0.06f);
        current = &fish[index];

        current->good_fish->pos.value.x = jump_position.x;
        current->good_fish->pos.value.y = -1.25f;
        current->good_fish->pos.value.z = jump_position.z;
        angle = 0.63f + (1.57f + xz_to_y_ang(&jump_direction));
        index++;
        current->good_fish->ang.value.y = norm_angle_inline(angle);
        current->good_fish->flags.angular_velocity_enabled = 1;
        current->good_fish->flags.airborne = 1;

        current->active_fish->frame = 0.0f;
        current->active_fish->flags |= 3;
        jump_position.y = 2.0f;
        current->bad_fish->pos.value = current->good_fish->pos.value;
        current->bad_fish->ang.value = current->good_fish->ang.value;
        bad_hidden = current->bad_fish->flags.hidden;
        current->bad_fish->flags_word_08 =
            current->good_fish->flags_word_08;
        current->bad_fish->flags.hidden = bad_hidden;
        current->active_fish->frame = 0.0f;
    }
}

void obj_setup_for_animation(
    MkObj* object, const int* tags, MkFlippedBoneMap* flipped_bone_map,
    void* ground_colls) {
    if (tags != 0) {
        build_bones_tbl(object, tags);
    }
    object->flipped_bone_map = flipped_bone_map;
    object->ground_colls = ground_colls;
}

void yinyang_set_good_fish_hide_flag(
    struct YinyangFishPair* fish, int hide, int count) {
    int index;

    for (index = 0; index < count; index++) {
        MkObj* object = fish[index].good_fish;

        if (object != 0) {
            object->flags.hidden = hide;
        }
        if (hide == 0) {
            fish[index].active_fish->object.obj = fish[index].good_fish;
            fish[index].active_fish->object.instance =
                fish[index].good_fish->hdr.instance;
        }
    }
}

void yinyang_set_bad_fish_hide_flag(
    struct YinyangFishPair* fish, int hide, int count) {
    int index;

    for (index = 0; index < count; index++) {
        MkObj* object = fish[index].bad_fish;

        if (object != 0) {
            object->flags.hidden = hide;
        }
        if (hide == 0) {
            fish[index].active_fish->object.obj = fish[index].bad_fish;
            fish[index].active_fish->object.instance =
                fish[index].bad_fish->hdr.instance;
        }
    }
}

void init_plyr_severed_limb_list(PlyrInfo* player) {
    int limb_index;

    for (limb_index = 0; limb_index < 15; limb_index++) {
        MkObj* limb = MK_LIVE(
            player->pdata->severed_limbs[limb_index].obj,
            player->pdata->severed_limbs[limb_index].instance);

        if (limb == 0) {
            limb = obj_sever_limb(
                player->mirror_a, limb_index,
                player->pdata->runtime_data->half_sever_velocities, 1);
            if (limb != 0) {
                player->pdata->severed_limbs[limb_index].obj =
                    limb;
                player->pdata->severed_limbs[limb_index].instance =
                    limb->hdr.instance;
            }
        }
    }
}

void reset_collision_system(void) {
    init_collision_system();
}

void reflection_vector(Vec* vector, Vec* normal) {
    float reflection;
    Vec bounce;

    reflection = vector->x * normal->x + vector->y * normal->y +
                 vector->z * normal->z;
    reflection = 2.0f * reflection;
    bounce.x = normal->x * reflection;
    bounce.y = normal->y * reflection;
    bounce.z = normal->z * reflection;
    vector->x = vector->x - bounce.x;
    vector->y = vector->y - bounce.y;
    vector->z = vector->z - bounce.z;
}

void player_body_explode(
    PlyrInfo* player, Vec* direction, float scale) {
    struct PlayerBodyExplodePdata* pdata;

    if (_create_mkproc_generic_nostack(
            0x2097, MAB_PROC_PRIORITY, p_player_body_explode,
            sizeof(struct PlayerBodyExplodePdata), &pdata) != 0) {
        pdata->player = player;
        pdata->direction.x = direction->x;
        pdata->direction.y = direction->y;
        pdata->direction.z = direction->z;
        pdata->scale = scale;
    }
}

static float p_player_body_explode(void) {
    MkProc* anim_proc;
    MkObj* object;
    int body_part;
    PlyrInfo* player;
    struct PlayerBodyExplodePdata* pdata;

    pdata = (struct PlayerBodyExplodePdata*)apdata;
    player = pdata->player;

    player->mirror_a->flags.head_tracking = 0;
    bgnd_hide_mirror_guys();

    init_plyr_severed_limb_list(player);

    limb_sever_show_z_meat_chunks_all(player->mirror_a);
    anim_proc = MK_LIVE(player->pdata->anim.proc, player->pdata->anim.instance);

    xfer_proc(anim_proc, p_anim_idle);

    for (body_part = 0; body_part < 15; body_part++) {
        PlyrPdata* fighter;

        fighter = player->pdata;
        object = MK_LIVE(fighter->severed_limbs[body_part].obj,
            fighter->severed_limbs[body_part].instance);
        if (object != 0) {
            object->flags.gravity_enabled = 1;
            object->flags.angular_velocity_enabled = 1;
            object->flags.rotation_enabled = 1;
            object->flags.moving = 1;
            object->gravity = -0.003f;
            object->pos_vel.value.x =
                pdata->direction.x * pdata->scale + sfrand(0.05f);
            object->pos_vel.value.y = 0.0f;
            object->pos_vel.value.x =
                pdata->direction.z * pdata->scale + sfrand(0.05f);
            object->ang_vel.value.x = sfrand(0.15f);
            object->ang_vel.value.y = sfrand(0.15f);
            object->ang_vel.value.z = sfrand(0.15f);
        }
    }
    return -1.0f;
}

void start_fish_attack(
    MkObj* target, struct YinyangFishPair* pairs, int use_bad_fish) {
    struct FishAttackPdata* fish_pdata;
    struct FishScreamPdata* scream_pdata;
    void* blood_proc;
    int fish_index;

    for (fish_index = 0; fish_index < 13; fish_index++) {
        if (_create_mkproc_generic_nostack(
                0x209A, MAB_PROC_PRIORITY, p_fish_attack,
                sizeof(struct FishAttackPdata),
                &fish_pdata) != 0) {
            fish_pdata->use_bad_fish = use_bad_fish;
            fish_pdata->pairs = pairs;
            fish_pdata->target.obj = target;
            fish_pdata->target.instance = target->hdr.instance;
            fish_pdata->fish_index = fish_index;
            fish_pdata->active = 1;
        }
    }

    blood_proc = proc_create(p_fish_attack_bloodsplat, 0x209C);
    snd_req(MAB_SND_FISH_ATTACK);
    if (blood_proc != 0) {
        ((struct MabGenericPositionPdata*)mab_generic_pdata)->position.x =
            target->pos.value.x;
        ((struct MabGenericPositionPdata*)mab_generic_pdata)->position.y = -0.185f;
        ((struct MabGenericPositionPdata*)mab_generic_pdata)->position.z =
            target->pos.value.z;
    }

    if (_create_mkproc_generic_tinystack(
            0x209A, MAB_PROC_PRIORITY, p_fish_attack_sounds, 0x28,
            &scream_pdata) != 0) {
        if (target == g_game_info.plyr0.mirror_a) {
            scream_pdata->player_index = 0;
        } else {
            scream_pdata->player_index = 1;
        }
    }
}

static float p_fish_attack_sounds(void) {
    struct FishScreamPdata* scream_pdata;
    int elapsed_ticks;

    scream_pdata = (struct FishScreamPdata*)apdata;
    if (_create_mkproc_generic_tinystack(
            0x209A, MAB_PROC_PRIORITY, p_fish_attack_scream_sounds, 0x28,
            &scream_pdata) != 0) {
        if (plyr_obj == g_game_info.plyr0.mirror_a) {
            scream_pdata->player_index = 0;
        } else {
            scream_pdata->player_index = 1;
        }
    }

    snd_req(MAB_SND_FISH_SPLASH_2);
    _mkproc_sleep_ticks = 15.0f;
    aproc->vtbl->sleep();

    elapsed_ticks = 0;
    while (elapsed_ticks < 180) {
        int delay;

        delay = randu0(10) + 15;
        elapsed_ticks += delay;
        if (randu0(2) == 0) {
            snd_req(MAB_SND_FISH_SPLASH_1);
        } else {
            snd_req(MAB_SND_FISH_SPLASH_2);
        }
        _mkproc_sleep_ticks = delay;
        aproc->vtbl->sleep();
    }
    return -1.0f;
}

static float p_fish_attack_scream_sounds(void) {
    struct FishScreamPdata* pdata = (struct FishScreamPdata*)apdata;
    PlyrInfo* player;

    if (pdata->player_index == 0) {
        player = &g_game_info.plyr0;
    } else {
        player = &g_game_info.plyr1;
    }

    plyr_snd_req_no_plyr_proc(player->pdata, 0x23);
    _mkproc_sleep_ticks = 25.0f;
    aproc->vtbl->sleep();
    plyr_snd_req_no_plyr_proc(player->pdata, 0x22);
    _mkproc_sleep_ticks = 45.0f;
    aproc->vtbl->sleep();
    plyr_snd_req_no_plyr_proc(player->pdata, 0x47);
    return -1.0f;
}

static float p_fish_attack(void) {
    struct FishAttackPdata* pdata;
    MkObj* fish;
    MkObj* target;
    Vec target_position;
    Vec direction;
    Vec arena_center = {0.0f, 0.0f, 0.0f};
    Vec reverse_direction;
    float distance;
    int fish_index;

    pdata = (struct FishAttackPdata*)apdata;
    fish_index = pdata->fish_index;

    if (pdata->active == 1) {
        if (pdata->use_bad_fish != 0) {
            pdata->pairs[fish_index].bad_fish =
                load_named_model_from_slot(
                0x2001E, "YY_BAD_FISH", 0x2097, 0);
            fish = pdata->pairs[fish_index].bad_fish;
        } else {
            pdata->pairs[fish_index].good_fish =
                load_named_model_from_slot(
                0x2001E, "YY_GOOD_FISH", 0x2096, 0);
            fish = pdata->pairs[fish_index].good_fish;
        }
        if (fish != 0) {
            pdata->fish.obj = fish;
            pdata->fish.instance = fish->hdr.instance;
            obj_change_to_skinned_obj_light_list(
                fish, &skinned_obj_light_def.def);
            if (build_bones_tbl(fish, fish_bones) != 0) {
                insert_fgnd_mkobj(fish);
            } else {
                if (fish->hdr.instance != 0) {
                    fish->hdr.vtbl->destroy(&fish->hdr);
                }
                return -1.0f;
            }
        } else {
            return -1.0f;
        }

        target = MK_LIVE(pdata->target.obj, pdata->target.instance);
        plyr_obj = target;
        if (target == 0) {
            return -1.0f;
        }

        get_bone_world_pos(
            target, fish_data_tbl[fish_index].target_bone, &target_position);
        fish->pos.value.x = target_position.x + 0.5f * sfrand(0.75f);
        fish->pos.value.y = -0.15f;
        fish->pos.value.z = target_position.z + 0.5f * sfrand(0.75f);
        pdata->active = 0;
        pdata->lifetime = fish_data_tbl[fish_index].lifetime;
        pdata->state = 0;
        pdata->state_ticks = 15;
        pdata->turn_step = 0;
        pdata->turn_limit = randu0(10) + 5;
        pdata->turning_left = 1;

        target = MK_LIVE(pdata->target.obj, pdata->target.instance);
        plyr_obj = target;
        fish = MK_LIVE(pdata->fish.obj, pdata->fish.instance);
        if (target == 0 || fish == 0) {
            return -1.0f;
        }
        get_bone_world_pos(
            target, fish_data_tbl[fish_index].target_bone, &target_position);
        distance = uv_v3_to_v3_dist(
            &direction, &fish->pos.value, &target_position);
        scale_v3(
            &direction, &direction, distance / 15.0f);
        gxVectCopy(&fish->pos_vel.value, &direction);
        fish->flags.gravity_enabled = 1;
        fish->flags.angular_velocity_enabled = 1;
    }

    while (pdata->lifetime > 0) {
        PlyrInfo* player;
        PlyrPdata* fighter;
        MkObj* severed_object;

        target = MK_LIVE(pdata->target.obj, pdata->target.instance);
        plyr_obj = target;
        fish = MK_LIVE(pdata->fish.obj, pdata->fish.instance);
        if (target == 0 || fish == 0) {
            return -1.0f;
        }

        pdata->lifetime--;
        if (plyr_obj == g_game_info.plyr0.mirror_a) {
            player = &g_game_info.plyr0;
        } else {
            player = &g_game_info.plyr1;
        }

        if (pdata->state_ticks <= 0) {
            if (pdata->lifetime < 15 && pdata->state < 4) {
                pdata->state = 4;
                target = MK_LIVE(pdata->target.obj, pdata->target.instance);
                plyr_obj = target;
                fish = MK_LIVE(pdata->fish.obj, pdata->fish.instance);
                if (target == 0 || fish == 0) {
                    return -1.0f;
                }
                get_bone_world_pos(
                    target, fish_data_tbl[fish_index].target_bone,
                    &target_position);
                distance = uv_v3_to_v3_dist(
                    &direction, &fish->pos.value, &target_position);
                scale_v3(
                    &direction, &direction, distance / 10.0f);
                gxVectCopy(&fish->pos_vel.value, &direction);
                pdata->state_ticks = 10;
                pdata->lifetime = 12;
                return 1.0f;
            }

            switch (pdata->state) {
            case 0:
                scale_v3(&fish->pos_vel.value, &fish->pos_vel.value, -1.0f);
                pdata->state_ticks = 10;
                pdata->state = 2;
                continue;
            case 2:
                get_bone_world_pos(
                    plyr_obj, fish_data_tbl[fish_index].target_bone,
                    &target_position);
                distance = uv_v3_to_v3_dist(
                    &direction, &fish->pos.value, &target_position);
                pdata->state_ticks = 10;
                scale_v3(&direction, &direction,
                         distance / (float)pdata->state_ticks);
                gxVectCopy(&fish->pos_vel.value, &direction);
                pdata->state = 0;
                continue;
            case 4:
            {
                Vec* forward;

                target = MK_LIVE(pdata->target.obj, pdata->target.instance);
                plyr_obj = target;
                fish = MK_LIVE(pdata->fish.obj, pdata->fish.instance);
                if (target == 0 || fish == 0) {
                    return -1.0f;
                }
                pdata->state_ticks = 8;
                pdata->lifetime = pdata->state_ticks + 2;
                fish->ang.value.x = 0.0f;
                forward = (Vec*)&fish->frame->modelling.at;
                normalize_v3(forward);
                scale_v3(
                    forward, forward,
                    -(1.0f / (float)pdata->state_ticks));
                gxVectCopy(&fish->pos_vel.value, forward);
                fish->pos_vel.value.y = 0.0f;
                pdata->state = 5;
                continue;
            }
            case 5:
                distance = uv_v3_to_v3_dist(
                    &direction, &arena_center, &plyr_obj->pos.value);
                pdata->state_ticks = 110;
                pdata->lifetime = pdata->state_ticks + 2;
                scale_v3(&direction, &direction,
                         distance / (float)pdata->state_ticks);
                gxVectCopy(&fish->pos_vel.value, &direction);
                pdata->state = 6;
                continue;
            case 6:
                hide_obj(fish);
                continue;
            }
        } else {
            target = MK_LIVE(pdata->target.obj, pdata->target.instance);
            plyr_obj = target;
            fish = MK_LIVE(pdata->fish.obj, pdata->fish.instance);
            if (target == 0 || fish == 0) {
                return -1.0f;
            }
            switch (pdata->state) {
            case 0:
            case 2:
            case 4:
                get_bone_world_pos(
                    target, fish_data_tbl[fish_index].target_bone,
                    &target_position);
                uv_v3_to_v3(&direction, &fish->pos.value, &target_position);
                v3_to_xy_ang(&fish->ang.value, &direction);
                pdata->state_ticks--;
                break;
            case 5:
                get_bone_world_pos(
                    target, fish_data_tbl[fish_index].target_bone,
                    &target_position);
                fish->ang.value.x = 0.0f;
                if (fish->pos.value.y > -0.05f) {
                    fish->pos.value.y -= 0.05f;
                }
                reverse_direction.x = -1.0f * fish->pos_vel.value.x;
                reverse_direction.y = -1.0f * fish->pos_vel.value.y;
                reverse_direction.z = -1.0f * fish->pos_vel.value.z;
                v3_to_xy_ang(&fish->ang.value, &reverse_direction);
                pdata->state_ticks--;
                break;
            case 6:
                if (pdata->turning_left != 0) {
                    rotate_xz(&fish->pos_vel.value, &fish->pos_vel.value, 0.07f);
                    pdata->turn_step++;
                    if (pdata->turn_step > pdata->turn_limit) {
                        pdata->turning_left = 0;
                    }
                } else {
                    rotate_xz(&fish->pos_vel.value, &fish->pos_vel.value, -0.07f);
                    pdata->turn_step--;
                    if (pdata->turn_step < -pdata->turn_limit) {
                        pdata->turning_left = 1;
                    }
                }
                v3_to_xy_ang(&fish->ang.value, &fish->pos_vel.value);
                fighter = player->pdata;
                severed_object =
                    MK_LIVE(fighter->severed_limbs[fish_index].obj, fighter->severed_limbs[fish_index].instance);
                if (severed_object != 0 && pdata->state_ticks < 20) {
                    fish->pos.value.y -= 0.1f;
                }
                pdata->state_ticks--;
                break;
            }
            return 1.0f;
        }
    }

    fish = MK_LIVE(pdata->fish.obj, pdata->fish.instance);
    if (fish != 0 && fish->hdr.instance != 0) {
        fish->hdr.vtbl->destroy(&fish->hdr);
    }
    return -1.0f;
}

static float p_fish_attack_bloodsplat(void) {
    Vec effect_origin = {0.0f, 1.6f, 0.0f};
    MkObjRef splat;
    MkObj* object;
    struct MabGenericPositionPdata* pdata;
    Vec direction;
    float scale;

    splat.obj = 0;
    splat.instance = 0;
    scale = 0.5f;
    pdata = (struct MabGenericPositionPdata*)apdata;
    object = load_named_model_from_slot(0x2001E, "BODYSPLAT", 0x2094, 0);
    if (object != 0) {
        insert_fgnd_mkobj(object);
        object->pos.value.x = pdata->position.x;
        object->pos.value.y = pdata->position.y;
        object->pos.value.z = pdata->position.z;
        object->flags.scale_active = 1;
        object->scale.value.x = 0.5f;
        object->scale.value.z = 0.5f;
        uv_v3_to_v3(&direction, &effect_origin, &object->pos.value);
        v3_to_xy_ang(&object->ang.value, &direction);
        splat.obj = object;
        splat.instance = object->hdr.instance;
    }

    while (scale < 0.75f) {
        object = MK_LIVE(splat.obj, splat.instance);
        if (object != 0) {
            object->scale.value.x = scale;
            object->scale.value.z = scale;
            scale += 0.05f;
        }
        _mkproc_sleep_ticks = 1.0f;
        aproc->vtbl->sleep();
    }
    return -1.0f;
}

void debug_create_axis_indicator(PlyrInfo* player, Vec* position) {
    MkObj* object;

    if (player->plyr_num == 0) {
        object = MK_LIVE(debug_p1_axis_item.obj, debug_p1_axis_item.instance);
    } else {
        object = MK_LIVE(debug_p2_axis_item.obj, debug_p2_axis_item.instance);
    }

    if (object == 0) {
        object = load_model_from_slot(0, 0x1000C, 0x5001);
        if (object != 0) {
            if (player->plyr_num == 0) {
                debug_p1_axis_item.obj = object;
                debug_p1_axis_item.instance = object->hdr.instance;
            } else {
                debug_p2_axis_item.obj = object;
                debug_p2_axis_item.instance = object->hdr.instance;
            }
            insert_fgnd_mkobj(object);
        }
    }

    if (object != 0) {
        object->pos.value.x = position->x;
        object->pos.value.z = position->z;
        object->pos.value.y = position->y;
        object->flags.bit08_7 = 1;
    }
}

int get_offset_of_closest_fence_section(
    Vec* point, struct FenceSection* sections, int offset,
    int apply_offset) {
    Vec fence_position;
    Vec direction;
    float distance;
    float closest_distance;
    int closest;
    int section_index;

    section_index = offset;
    closest_distance = 200.0f;
    closest = -1;

    while (sections[section_index].marker != 0) {
        fence_position.x = sections[section_index].x;
        fence_position.y = g_game_info.ground_height;
        fence_position.z = sections[section_index].z;

        if (apply_offset != 0) {
            fence_position.x = sections[section_index].x;
            if (sections[section_index].offset_x != 0.0f) {
                fence_position.x = 1.2f + fence_position.x;
            }
            fence_position.z = sections[section_index].z;
            if (sections[section_index].offset_z != 0.0f) {
                fence_position.z = 1.2f + fence_position.z;
            }
        }

        distance =
            uv_v3_to_v3_dist(&direction, &fence_position, point);
        if (distance < closest_distance) {
            closest_distance = distance;
            closest = section_index;
        }
        section_index++;
    }

    return closest;
}

MkObj* cut_player_in_half(MkObj* player_object) {
    PlyrInfo* player;
    MkObj* severed;

    player = player_object == g_game_info.plyr0.mirror_a
        ? &g_game_info.plyr0 : &g_game_info.plyr1;

    severed = obj_sever_limb(
        player_object, 0xE,
        player->pdata->runtime_data->half_sever_velocities, 1);
    if (severed != 0) {
        limb_sever_show_z_meat_chunks(player_object, 0xE, 1);
        severed->flags.airborne = 1;
        severed->flags.gravity_enabled = 1;
        severed->flags.angular_velocity_enabled = 1;
        severed->flags.rotation_enabled = 1;
        player->pdata->severed_limbs[0xE].obj = severed;
        player->pdata->severed_limbs[0xE].instance = severed->hdr.instance;
        return severed;
    }
    return 0;
}

void set_evil_condition(int active) {
    yy_evil_time_active = active;
}

int yy_is_evil_time_active(void) {
    return yy_evil_time_active;
}

int ok_to_do_evil_swap(void) {
    return yinyang_ok_to_switch;
}

void set_evil_swap_status(int status) {
    yinyang_ok_to_switch = status;
}

void yinyang_reset_music_index(void) {
    yinyang_good_music_index = 0;
    yinyang_evil_music_index = 0;
}

void yinyang_start_music(void) {
    if (yinyang_evil_music_index >= 3) {
        yinyang_evil_music_index = 0;
    }
    if (yinyang_good_music_index >= 4) {
        yinyang_good_music_index = 0;
    }

    if (yy_evil_time_active != 0) {
        yinyang_current_music =
            snd_req(evil_tune_tbl[yinyang_evil_music_index]);
    } else {
        yinyang_current_music =
            snd_req(good_tune_tbl[yinyang_good_music_index]);
    }
}

void yinyang_stop_music(void) {
    if (yinyang_current_music != 0) {
        snd_stop(yinyang_current_music);
        yinyang_current_music = 0;
    }

    if (yy_evil_time_active != 0) {
        snd_req(MAB_SND_YY_EVIL_STOP);
    } else {
        snd_req(MAB_SND_YY_GOOD_STOP);
    }
}

void yinyang_finish_music(void) {
    if (yinyang_current_music != 0) {
        snd_stop(yinyang_current_music);
        yinyang_current_music = 0;
    }

    if (yy_evil_time_active != 0) {
        snd_req(MAB_SND_YY_EVIL_STOP);
    } else {
        snd_req(MAB_SND_YY_GOOD_STOP);
    }
    if (yy_evil_time_active != 0) {
        yinyang_current_music = snd_req(MAB_SND_YY_EVIL_FINISH);
    } else {
        yinyang_current_music = snd_req(MAB_SND_YY_GOOD_FINISH);
    }
}

void yinyang_play_good_tune(void) {
    yinyang_good_music_index++;
    if (yinyang_good_music_index >= 4) {
        yinyang_good_music_index = 1;
    }
    if (yinyang_evil_music_index >= 3) {
        yinyang_evil_music_index = 0;
    }
    if (yinyang_good_music_index >= 4) {
        yinyang_good_music_index = 0;
    }
    if (yy_evil_time_active != 0) {
        yinyang_current_music =
            snd_req(evil_tune_tbl[yinyang_evil_music_index]);
    } else {
        yinyang_current_music =
            snd_req(good_tune_tbl[yinyang_good_music_index]);
    }
}

void yinyang_play_evil_tune(void) {
    yinyang_evil_music_index++;
    if (yinyang_evil_music_index >= 3) {
        yinyang_evil_music_index = 0;
    }
    if (yinyang_evil_music_index >= 3) {
        yinyang_evil_music_index = 0;
    }
    if (yinyang_good_music_index >= 4) {
        yinyang_good_music_index = 0;
    }
    if (yy_evil_time_active != 0) {
        yinyang_current_music =
            snd_req(evil_tune_tbl[yinyang_evil_music_index]);
    } else {
        yinyang_current_music =
            snd_req(good_tune_tbl[yinyang_good_music_index]);
    }
}

void mab_test(void) {
}

int is_point_in_fortress_exclusion_zone(const Vec* point) {
    return is_point_inside_shape(&fortress_exclusion_zone, point) != 0;
}

void fortress_setup_exclusion_zone(
    const Vec* center, float width, float height, float depth, float angle) {
    build_col_shape_vertical_box(
        &fortress_exclusion_zone, center, width, height, depth, angle);
}

void ck_put_weapon_away(PlyrInfo* player) {
    if (player != 0 &&
        is_weapon_style(player->pdata->fighter_definition) != 0) {
        advance_active_moveset(g_game_info.active_player->pdata);
    }
}
