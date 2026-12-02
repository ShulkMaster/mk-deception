#include "game/ground_fx.h"
#include "game/fx.h"
#include "runtime/asset.h"
#include "game/game_info.h"
#include "game/moveset.h"
#include "game/specular.h"
#include "game/moves.h"
#include "libmkparticle/compile.h"
#include "libmkparticle/texture_anim.h"
#include "libmkparticle/emitter.h"
#include "libmkparticle/behavior.h"
#include "libmkparticle/spawn.h"
#include "runtime/cam.h"
#include "runtime/image.h"
#include "runtime/light.h"
#include "runtime/mk_obj.h"
#include "runtime/mk_pdata.h"
#include "runtime/mk_particle.h"
#include "runtime/mk_proc.h"
#include "runtime/plyr_pdata.h"
#include "runtime/section.h"
#include "runtime/sound.h"
#include "math/mk_math.h"
#include "runtime/cmath.h"
#include "platform/main.h"
#include "platform/io.h"
#include "platform/display_metrics.h"
#include "game/game.h"
#include "game/plyr.h"

#define YINYANG_LENSFLARE_PID 0x3019

#ifdef VERSION_GQNE5D
#define FX_PROC_PRIORITY 0x20
#define FX_FREEZE_PROC_PRIORITY 0x1F
#define FSTYLE_SIGN_Y 0x20
#define FX_SND_FREEZE_FEMALE 0x314
#define FX_SND_FREEZE 0x348
#endif

#ifdef VERSION_SLUS_208_81
#define FX_PROC_PRIORITY 0x1F
#define FX_FREEZE_PROC_PRIORITY 0x1E
#define FSTYLE_SIGN_Y 0xF
#define FX_SND_FREEZE_FEMALE 0x2EB
#define FX_SND_FREEZE 0x31F
#endif
#define FREEZE_TEXTURE_HANDLE 0x10005
#define FREEZE_TEXTURE_OID 0x2003B

static void apply_special_fx_to_player(void* texture);

struct FreezeLightPdata {
    MkHdr hdr;
    PlyrMirrorObjLatch* light;
    MkObj* player_object;
    PlyrPdata* player;
};

struct FxRayPlane;

struct LensflarePdata {
    MkHdr hdr;
    Vec* sun_position;
    const struct LensFlareDefinition* lens_data;
    struct FxRayPlane* obstructions;
    int obstruction_count;
};

struct LensFlareDefinition {
    float line_position;
    const char* texture_name;
};

struct LensFlareEntry {
    ScreenObj* object;
    float line_position;
    float half_height;
    float half_width;
};

struct LensFlareData {
    struct LensFlareEntry entries[10];
    int inserted;
    int count;
};

struct FxScreenLoadFlagBits {
    unsigned char bit7 : 1;
    unsigned char bit6 : 1;
    unsigned char reverse : 1;
    unsigned char bit4 : 1;
    unsigned char alternate : 1;
    unsigned char low_bits : 3;
    unsigned char padding[3];
};

union FxScreenLoadFlags {
    int value;
    struct FxScreenLoadFlagBits bits;
};

struct FxScreenObjLatch {
    ScreenObj* object;
    unsigned int instance;
};

struct FxRayPlane {
    int axis;
    float coordinate;
    Vec minimum;
    Vec maximum;
};

static const char fx_string_base[228];

const struct LensFlareDefinition yinyang_lens_data[] = {
    { -0.65f, &fx_string_base[0] }, { -0.5f, &fx_string_base[11] },
    { -0.35f, &fx_string_base[22] }, { -0.08f, &fx_string_base[33] },
    { 0.19f, &fx_string_base[33] }, { 0.5f, &fx_string_base[45] },
    { 0.75f, &fx_string_base[56] }, { 1.0f, &fx_string_base[67] },
    { 0.0f, 0 },
};
const struct LensFlareDefinition courtyard_lens_data[] = {
    { -0.65f, &fx_string_base[78] }, { -0.5f, &fx_string_base[89] },
    { -0.35f, &fx_string_base[100] }, { -0.08f, &fx_string_base[111] },
    { 0.19f, &fx_string_base[111] }, { 0.5f, &fx_string_base[123] },
    { 0.75f, &fx_string_base[134] }, { 1.0f, &fx_string_base[145] },
    { 0.0f, 0 },
};
float lensflare_proc2(void);
float lensflare_proc(void);
static float fighting_style_sign_proc(void);

struct FightingStyleSignPdata {
    MkHdr hdr;
    GlobalMoveset* moveset;
    int player;
};

ScreenObj* player_fstyle_sign[2] = { 0, 0 };
static struct LensFlareData flare_data;
PlyrMirrorObjLatch p1_freeze_light_item;
PlyrMirrorObjLatch p2_freeze_light_item;
FxHdrLatch p1_freeze_proc_item;
FxHdrLatch p2_freeze_proc_item;
GroundFxCallback small_ground_fx;
GroundFxCallback large_ground_fx;
static struct FxScreenObjLatch p1_skewer_item;
static struct FxScreenObjLatch p1_skewer_tip_item;
static struct FxScreenObjLatch p2_skewer_item;
static struct FxScreenObjLatch p2_skewer_tip_item;
static int f_p1_showing_fatatality;
static int f_p2_showing_fatatality;
static int f_p1_show_fatality_off;
static int f_p2_show_fatality_off;
extern void kill_fstyle_signs_for_plyr(PlyrInfo* player);
static RpMaterial* material_set_specular(RpMaterial* material,
                                         void* data);
int FSTYLE_LFT_START_X;
int FSTYLE_LFT_END_X = 0x14;
int FSTYLE_RGHT_END_X = 0x271;
int FSTYLE_RGHT_START_X = 0x280;
int SKEWER_LEFT_OVERHANG = 0x14;
int SKEWER_RIGHT_OVERHANG = 0xA;

struct FxFreezeLightDefinition {
    int type;
    MkProcEntryFn proc;
    union FxScreenLoadFlags flags;
    float color[4];
    float field_1C;
    float field_20;
    float field_24;
};

struct FxFreezeLightDefinition plyr_freeze_light = {
    3, 0, 0x20,
    { 1.0f, 1.0f, 1.0f, 1.0f },
    0.0f, 0.0f, 0.0f,
};
Vec sun = { 0.0f, 0.0f, 0.0f };
Vec yinyang_sun_pos = { -97.4000015f, 58.0f, -29.0f };
struct FxRayPlane yinyang_flare_obstructions[3] = {
    { 0, -15.0f, { -15.0f, 0.0f, -2.8f },
      { -15.0f, 8.0f, 2.8f } },
    { 0, -39.8f, { -39.8f, 0.0f, 0.1f },
      { -39.8f, 12.0f, 9.0f } },
    { 0, -39.8f, { -39.8f, 10.0f, 1.6f },
      { -39.8f, 14.0f, 7.5f } },
};
Vec courtyard_sun_pos = { 105.993f, 79.428f, 259.765f };
struct FxRayPlane courtyard_flare_obstructions[1] = {
    { 2, 22.25f, { -7.75f, 0.0f, 22.25f },
      { 8.16f, 9.55f, 22.25f } },
};

static int rayintersection(
    Vec* origin, Vec* direction, struct FxRayPlane* plane) {
    Vec intersection = { 0.0f, 0.0f, 0.0f };
    float distance;

    switch (plane->axis) {
    case 0:
        if (direction->x < 0.0001 && direction->x > -0.0001) {
            return 0;
        }
        distance = (plane->coordinate - origin->x) / direction->x;
        intersection.y = distance * direction->y + origin->y;
        intersection.z = distance * direction->z + origin->z;
        if (intersection.y > plane->minimum.y &&
            intersection.y < plane->maximum.y &&
            intersection.z > plane->minimum.z &&
            intersection.z < plane->maximum.z) {
            return 1;
        }
        return 0;
    case 1:
        if (direction->y < 0.0001 && direction->y > -0.0001) {
            return 0;
        }
        distance = (plane->coordinate - origin->y) / direction->y;
        intersection.x = distance * direction->x + origin->x;
        intersection.z = distance * direction->z + origin->z;
        if (intersection.x > plane->minimum.x &&
            intersection.x < plane->maximum.x &&
            intersection.z > plane->minimum.z &&
            intersection.z < plane->maximum.z) {
            return 1;
        }
        return 0;
    case 2:
    default:
        if (!(direction->z < 0.0001) ||
            !(direction->z > -0.0001)) {
            distance = (plane->coordinate - origin->z) / direction->z;
            intersection.x = distance * direction->x + origin->x;
            intersection.y = distance * direction->y + origin->y;
            if (intersection.x > plane->minimum.x &&
                intersection.x < plane->maximum.x &&
                intersection.y > plane->minimum.y &&
                intersection.y < plane->maximum.y) {
                return 1;
            }
            return 0;
        }
        return 0;
    }
}

static const char fx_string_base[228] =
    "YY_FLARES3\0YY_FLARES2\0YY_FLARES1\0YY_FLAREDOT\0"
    "YY_FLARES5\0YY_FLARES6\0YY_FLARES7\0"
    "CY_FLARES3\0CY_FLARES2\0CY_FLARES1\0CY_FLAREDOT\0"
    "CY_FLARES5\0CY_FLARES6\0CY_FLARES7\0"
    "Tried to unfreeze a player who is NOT frozen!!\0"
    "TELE_ENERGY\0FX.C-created";

static int cam_to_sun_blocked(
    struct FxRayPlane** planes, int count) {
    MkObj* camera;
    Vec direction;
    int blocked;
    int index;
    struct FxRayPlane* plane;

    blocked = 0;
    if (count == 0 || planes == 0) {
        return 0;
    }
    camera = MK_HDR_LIVE(camera_item.node, camera_item.instance);
    if (camera == 0) {
        return 0;
    }
    uv_v3_to_v3(&direction, &camera->pos.value, &sun);
    for (index = 0, plane = *planes; index < count; index++, plane++) {
        blocked = rayintersection(&camera->pos.value, &direction, plane);
        if (blocked) {
            break;
        }
    }
    return blocked;
}

static void calc_angle_cam_to_sun(Vec* angles) {
    MkObj* camera;
    Vec direction;

    camera = MK_HDR_LIVE(camera_item.node, camera_item.instance);
    uv_v3_to_v3(&direction, &camera->pos.value, &sun);
    v3_to_xy_ang(angles, &direction);
    angles->x -= camera->ang.x;
    angles->y -= camera->ang.y;
    angles->z -= camera->ang.z;
    norm_angles_v3(angles);
    if (angles->x > 3.1415927f) {
        angles->x -= 6.2831855f;
    }
    if (angles->y > 3.1415927f) {
        angles->y -= 6.2831855f;
    }
}

static void move_raster_abs(ScreenObj* object, int x, int y) {
    if (object != 0) {
        object->x = x;
        object->y = y;
    }
}

static ScreenObj* make_one_flare(const char* texture_name) {
    ScreenObj* object;

    if (mode_of_play == 10 || mode_of_play == 9) {
        object = load_named_2d_pfxobj(
            0x8003D, 0x301F, texture_name, 0, 0xC);
    } else {
        object = load_named_2d_pfxobj(
            0x2001E, 0x301F, texture_name, 0, 0xC);
    }
    if (object != 0) {
        object->x = screen_width / 2 - object->pfx2d->tex_w / 2;
        object->y = screen_height / 2 - object->pfx2d->tex_h / 2;
        object->pfx2d->src_blend = 5;
        object->pfx2d->dst_blend = 2;
        pull_screen_obj(object);
    }
    return object;
}

static void set_flare_alpha(ScreenObj* object, float opacity) {
    float alpha_value;

    alpha_value = 255.0f * opacity;
    object->pfx2d->verts[0].a = (unsigned char)alpha_value;
    object->pfx2d->verts[1].a = (unsigned char)alpha_value;
    object->pfx2d->verts[2].a = (unsigned char)alpha_value;
    object->pfx2d->verts[3].a = (unsigned char)alpha_value;
    object->pfx2d->mirror = 1;
}

static void update_flare_position(int index, float horizontal,
                                  float vertical) {
    int screen_x;
    int screen_y;
    double horizontal_abs;
    double vertical_abs;
    float alpha_value;

    screen_x = ((float)(screen_width / 2) *
                (horizontal * flare_data.entries[index].line_position)) +
               (float)(screen_width / 2) - flare_data.entries[index].half_width;
    screen_y = ((float)(screen_height / 2) *
                (vertical * flare_data.entries[index].line_position)) +
               (float)(screen_height / 2) - flare_data.entries[index].half_height;
    move_raster_abs(flare_data.entries[index].object, screen_x, screen_y);
    vertical_abs = __fabs(vertical);
    horizontal_abs = __fabs(horizontal);
    if (horizontal_abs >= vertical_abs) {
        alpha_value = 0.75f *
            (1.0f - (horizontal >= 0.0f ? horizontal : -horizontal)) + 0.25f;
    } else {
        alpha_value = 0.75f *
            (1.0f - (vertical >= 0.0f ? vertical : -vertical)) + 0.25f;
    }
    set_flare_alpha(flare_data.entries[index].object, alpha_value);
}

float lensflare_proc2(void) {
    int index;
    struct LensflarePdata* pdata;
    MkObj* camera;
    Vec angles;
    float vertical;
    float horizontal;

    pdata = (struct LensflarePdata*)apdata;
    camera = MK_HDR_LIVE(camera_item.node, camera_item.instance);

    if (camera == 0) {
        mkproc_die();
    }

    calc_angle_cam_to_sun(&angles);

    if (__fabs(angles.y) < 0.69813f &&
        __fabs(angles.x) < 0.69813f &&
        !cam_to_sun_blocked(&pdata->obstructions, pdata->obstruction_count)) {
        horizontal = angles.y / 0.69813f;
        vertical = angles.x / 0.69813f;
        for (index = 0; index < flare_data.count; index++) {
            update_flare_position(index, horizontal, vertical);
            if (flare_data.inserted == 0) {
                insert_screen_obj(flare_data.entries[index].object);
            }
        }
        flare_data.inserted = 1;
    } else {
        if (flare_data.inserted == 1) {
            for (index = 0; index < flare_data.count; index++) {
                pull_screen_obj(flare_data.entries[index].object);
            }
        }
        flare_data.inserted = 0;
    }
    return 1.0f;
}

float lensflare_proc(void) {
    Vec* sun_position;
    struct LensflarePdata* pdata;
    struct LensFlareEntry* flare;
    const struct LensFlareDefinition* definition;
    int count;

    pdata = (struct LensflarePdata*)apdata;
    if (!g_game_info.flag_bits.lens_flare_enabled) {
        return 1.0f;
    }

    definition = pdata->lens_data;
    sun_position = pdata->sun_position;
    sun.x = sun_position->x;
    sun.y = sun_position->y;
    sun.z = sun_position->z;
    count = 0;
    while (definition->texture_name != 0 && count < 10) {
        flare = &flare_data.entries[count];
        flare->line_position = definition->line_position;
        flare->object = make_one_flare(definition->texture_name);
        mk_insert((MkHdr*)flare->object, &aproc->pdata_list_b);
        flare->half_height = flare->object->pfx2d->tex_h / 2.0f;
        flare->half_width = flare->object->pfx2d->tex_w / 2.0f;
        definition++;
        count++;
    }
    if (count == 0) {
        mkproc_die();
    }
    flare_data.inserted = 0;
    flare_data.count = count;
    aproc->vtbl->jump_sleep(lensflare_proc2, 1.0f);
    return 1.0f;
}

#define FSTYLE_SIGN_SLOT 0x2001E
#define FSTYLE_SIGN_OID 0x3002
#define FSTYLE_SIGN_PRIORITY 0x2A

static void start_lensflare(Vec* sun_position,
                            const struct LensFlareDefinition* lens_data,
                            struct FxRayPlane* obstructions,
                            int obstruction_count) {
    struct LensflarePdata* pdata;

    _create_mkproc_generic_tinystack(
        YINYANG_LENSFLARE_PID, FX_PROC_PRIORITY, lensflare_proc, sizeof(*pdata),
        (MkHdr**)&pdata);
    pdata->sun_position = sun_position;
    pdata->lens_data = lens_data;
    pdata->obstructions = obstructions;
    pdata->obstruction_count = obstruction_count;
}

void courtyard_start_lensflare(void) {
    start_lensflare(&courtyard_sun_pos, courtyard_lens_data,
                    courtyard_flare_obstructions, 1);
}

void yinyang_stop_lensflare(void) {
    destroy_mkprocs_pid(YINYANG_LENSFLARE_PID);
}

void yinyang_start_lensflare(void) {
    start_lensflare(&yinyang_sun_pos, yinyang_lens_data,
                    yinyang_flare_obstructions, 0);
}

static inline ScreenObj* global_moveset_live_style_sign(GlobalMoveset* owner) {
    ScreenObj* object = owner->style_sign;
    return MK_LIVE(object, owner->style_sign_instance);
}

static inline int fighting_style_sign_can_restart(int player)
{
    int winner;

    if (get_fatality_available_flag() == 0) {
        return 0;
    }
    if (g_game_info.pause_flag_bits.fatality_window) {
        winner = check_for_winner();
    } else {
        return 0;
    }
    if (player == 0 && winner == 1) {
        return 1;
    }
    if (player == 1 && winner == 2) {
        return 1;
    }
    return 0;
}

static inline unsigned int fighting_style_sign_pid(int player) {
    unsigned int pid;

    pid = 0x3004;
    if (player == 0) {
        pid = 0x3003;
    }
    return pid;
}

void show_fighting_style(GlobalMoveset* moveset, int player) {
    struct FightingStyleSignPdata* pdata;
    ScreenObj* sign;
    MkProc* proc;
    int pid;

    if (moveset == 0 || mode_of_play == 6 || g_game_info.flag_bits.high_res_path == 1) {
        return;
    }
    if (player < 0 || player > 1) {
        return;
    }

    pid = fighting_style_sign_pid(player);
    sign = global_moveset_live_style_sign(moveset);

    if (sign == 0 ||
        (player_fstyle_sign[player] == sign &&
         fighting_style_sign_can_restart(player) == 0)) {
        return;
    }

    proc = find_mkproc_pid(pid);
    if (proc != 0) {
        pdata = (struct FightingStyleSignPdata*)pdata_of_proc(proc);
        pdata->moveset = moveset;
        pdata->player = player;
        xfer_proc(proc, fighting_style_sign_proc);
        return;
    }

    proc = _create_mkproc_generic_bigstack(
        pid, FX_PROC_PRIORITY, fighting_style_sign_proc, sizeof(*pdata),
        (MkHdr**)&pdata);
    if (proc != 0) {
        pdata->moveset = moveset;
        pdata->player = player;
    }
}

static void update_skewer_positions(int player) {
    ScreenObj* p1_body;
    ScreenObj* p1_tip = 0;
    ScreenObj* p2_body;
    ScreenObj* p2_tip = 0;
    ScreenObj* sign;
    PlyrPdata* player_data;
    union FxScreenLoadFlags flags;

    flags.value = 0;
    if (player == 0) {
        p1_body = MK_LIVE(p1_skewer_item.object, p1_skewer_item.instance);

        if (p1_body == 0) {
            flags.bits.reverse = 0;
            flags.bits.alternate = 1;
            p1_body = load_2d_pfxobj(
                0x10005, 0x2052, 0x2001A, flags.value, 0x2B);
            if (p1_body != 0) {
                p1_skewer_item.object = p1_body;
                p1_skewer_item.instance = p1_body->instance;
                p1_tip = load_2d_pfxobj(
                    0x10005, 0x2052, 0x2001B, 0, 0x2B);
                if (p1_tip != 0) {
                    p1_skewer_tip_item.object = p1_tip;
                    p1_skewer_tip_item.instance = p1_tip->instance;
                }
            }
        } else {
            p1_tip = MK_LIVE(p1_skewer_tip_item.object, p1_skewer_tip_item.instance);
        }

        sign = player_fstyle_sign[0];
        if (sign != 0) {
            p1_body->x = sign->x - SKEWER_LEFT_OVERHANG;
            p1_body->y = sign->y +
                (sign->pfx2d->tex_h / 2 - p1_body->pfx2d->tex_h / 2);
            if (f_p1_showing_fatatality != 0) {
                p1_body->scale_x =
                    (float)(SKEWER_LEFT_OVERHANG + 0x9D +
                            SKEWER_RIGHT_OVERHANG) / 8.0f;
            } else {
                player_data = g_game_info.plyr0.slot.pdata;
                if (player_data->active_move_display != 0) {
                    p1_body->scale_x =
                        (float)(player_data->active_move_display->display_width +
                                SKEWER_LEFT_OVERHANG +
                                SKEWER_RIGHT_OVERHANG) / 8.0f;
                }
            }
            p1_tip->x = 8.0f * p1_body->scale_x + (float)p1_body->x;
            p1_tip->y = p1_body->y - 1;
        }
    }

    if (player == 1) {
        p2_body = MK_LIVE(p2_skewer_item.object, p2_skewer_item.instance);

        if (p2_body == 0) {
            flags.bits.reverse = 0;
            flags.bits.alternate = 1;
            p2_body = load_2d_pfxobj(
                0x10005, 0x2053, 0x2001A, flags.value, 0x2B);
            if (p2_body != 0) {
                p2_skewer_item.object = p2_body;
                p2_skewer_item.instance = p2_body->instance;
                flags.bits.reverse = 1;
                flags.bits.alternate = 0;
                p2_tip = load_2d_pfxobj(
                    0x10005, 0x2053, 0x2001B,
                    flags.value, 0x2B);
                if (p2_tip != 0) {
                    p2_skewer_tip_item.object = p2_tip;
                    p2_skewer_tip_item.instance = p2_tip->instance;
                }
            }
        } else {
            p2_tip = MK_LIVE(p2_skewer_tip_item.object, p2_skewer_tip_item.instance);
        }

        sign = player_fstyle_sign[1];
        if (sign != 0) {
            p2_body->x = sign->x - SKEWER_RIGHT_OVERHANG;
            p2_body->y = sign->y +
                (sign->pfx2d->tex_h / 2 - p2_body->pfx2d->tex_h / 2);
            p2_body->scale_x =
                ((float)screen_width - (float)p2_body->x) / 8.0f;
            p2_tip->x = p2_body->x - p2_tip->pfx2d->tex_w;
            p2_tip->y = p2_body->y - 1;
        }
    }
}

static void clear_p2_fstyle_sign(void) {
    ScreenObj* skewer;

    if (player_fstyle_sign[1] != 0) {
        while (player_fstyle_sign[1]->x < FSTYLE_RGHT_START_X) {
            player_fstyle_sign[1]->x += 0x1E;
            update_skewer_positions(1);
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
            if (player_fstyle_sign[1] == 0) {
                mkproc_die();
            }
        }
        pull_screen_obj(player_fstyle_sign[1]);
        player_fstyle_sign[1] = 0;

        skewer = MK_LIVE(p2_skewer_item.object, p2_skewer_item.instance);

        if (skewer != 0 && skewer->instance != 0U) {
            skewer->typed_vtbl->destroy(skewer);
        }
        skewer = MK_LIVE(p2_skewer_tip_item.object, p2_skewer_tip_item.instance);

        if (skewer != 0 && skewer->instance != 0U) {
            skewer->typed_vtbl->destroy(skewer);
        }
        _mkproc_sleep_ticks = 5.0f;
        aproc->vtbl->sleep();
    }
}

static void clear_p1_fstyle_sign(void) {
    ScreenObj* skewer;
    int width;

    if (player_fstyle_sign[0] != 0) {
        width = g_game_info.plyr0.slot.pdata
            ->active_move_display->display_width;
        while (player_fstyle_sign[0]->x > width) {
            player_fstyle_sign[0]->x -= 0x1E;
            update_skewer_positions(0);
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
            if (player_fstyle_sign[0] == 0) {
                mkproc_die();
            }
        }
        pull_screen_obj(player_fstyle_sign[0]);
        player_fstyle_sign[0] = 0;

        skewer = MK_LIVE(p1_skewer_item.object, p1_skewer_item.instance);

        if (skewer != 0 && skewer->instance != 0U) {
            skewer->typed_vtbl->destroy(skewer);
        }
        skewer = MK_LIVE(p1_skewer_tip_item.object, p1_skewer_tip_item.instance);

        if (skewer != 0 && skewer->instance != 0U) {
            skewer->typed_vtbl->destroy(skewer);
        }
        _mkproc_sleep_ticks = 5.0f;
        aproc->vtbl->sleep();
    }
}

static inline int fx_fatality_available_for(int winner) {
    int winning_player;

    if (get_fatality_available_flag() == 0) {
        return 0;
    }
    if (g_game_info.pause_flag_bits.fatality_window) {
        winning_player = check_for_winner();
    } else {
        return 0;
    }
    if (winning_player == winner) {
        return 1;
    }
    return 0;
}

static float fighting_style_sign_proc(void) {
    struct FightingStyleSignPdata* pdata;
    GlobalMoveset* moveset;
    ScreenObj* sign;
    int fatality;
    int width;

    pdata = (struct FightingStyleSignPdata*)apdata;
    if (pdata == 0) {
        return -1.0f;
    }
    moveset = pdata->moveset;

    if (pdata->player == 0) {
        if (f_p1_showing_fatatality != 0) {
            f_p1_show_fatality_off = 1;
            f_p1_showing_fatatality = 0;
        }
        clear_p1_fstyle_sign();

        sign = MK_LIVE(moveset->style_sign, moveset->style_sign_instance);

        player_fstyle_sign[0] = sign;
        if (sign == 0) {
            mkproc_die();
        }
        insert_screen_obj(player_fstyle_sign[0]);

        fatality = fx_fatality_available_for(1);
        if (fatality != 0 && f_p1_show_fatality_off == 0) {
            f_p1_showing_fatatality = 1;
            sign = load_2d_pfxobj(
                0x10005, 0x2084, 0x2001C, 0, 0x2A);
            if (sign != 0) {
                pull_screen_obj(player_fstyle_sign[0]);
                player_fstyle_sign[0] = sign;
                sign->x = FSTYLE_LFT_START_X - 0x9D;
                player_fstyle_sign[0]->y = FSTYLE_SIGN_Y;
            }
        } else {
            f_p1_showing_fatatality = 0;
            player_fstyle_sign[0]->x =
                FSTYLE_LFT_START_X - moveset->definition->style_sign_width;
            player_fstyle_sign[0]->y = FSTYLE_SIGN_Y;
        }
        while (player_fstyle_sign[0]->x < FSTYLE_LFT_END_X) {
            player_fstyle_sign[0]->x += 0x1E;
            if (player_fstyle_sign[0]->x > FSTYLE_LFT_END_X) {
                player_fstyle_sign[0]->x = FSTYLE_LFT_END_X;
            }
            update_skewer_positions(0);
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
            if (player_fstyle_sign[0] == 0) {
                mkproc_die();
            }
        }
        player_fstyle_sign[0]->x = FSTYLE_LFT_END_X;
        update_skewer_positions(0);
        if (f_p1_showing_fatatality == 0) {
            f_p1_show_fatality_off = 0;
            f_p1_showing_fatatality = 0;
        }
    }

    if (pdata->player == 1) {
        if (f_p2_showing_fatatality != 0) {
            f_p2_show_fatality_off = 1;
            f_p2_showing_fatatality = 0;
        }
        clear_p2_fstyle_sign();

        sign = MK_LIVE(moveset->style_sign, moveset->style_sign_instance);

        player_fstyle_sign[1] = sign;
        if (sign == 0) {
            mkproc_die();
        }
        insert_screen_obj(player_fstyle_sign[1]);

        fatality = fx_fatality_available_for(2);
        if (fatality != 0 && f_p2_show_fatality_off == 0) {
            f_p2_showing_fatatality = 1;
            sign = load_2d_pfxobj(
                0x10005, 0x2084, 0x2001C, 0, 0x2A);
            if (sign != 0) {
                pull_screen_obj(player_fstyle_sign[1]);
                player_fstyle_sign[1] = sign;
            }
        }
        player_fstyle_sign[1]->x = FSTYLE_RGHT_START_X;
        player_fstyle_sign[1]->y = FSTYLE_SIGN_Y;
        width = f_p2_showing_fatatality != 0
            ? 0x9D : moveset->definition->style_sign_width;
        while (player_fstyle_sign[1]->x + width > FSTYLE_RGHT_END_X) {
            player_fstyle_sign[1]->x -= 0x1E;
            if (player_fstyle_sign[1]->x + width < FSTYLE_RGHT_END_X) {
                player_fstyle_sign[1]->x = FSTYLE_RGHT_END_X - width;
            }
            update_skewer_positions(1);
            _mkproc_sleep_ticks = 1.0f;
            aproc->vtbl->sleep();
            if (player_fstyle_sign[1] == 0) {
                mkproc_die();
            }
        }
        player_fstyle_sign[1]->x = FSTYLE_RGHT_END_X - width;
        update_skewer_positions(1);
        if (f_p2_showing_fatatality == 0) {
            f_p2_show_fatality_off = 0;
            f_p2_showing_fatatality = 0;
        }
    }
    return -1.0f;
}

void load_bgnd_fstyle_sign(int player) {
    GlobalMoveset* moveset;
    ScreenObj* sign;

    if (player < 2) {
        moveset = &global_movesets[player + 6];
        add_art_section_async(
            FSTYLE_SIGN_SLOT,
            find_section_by_name(moveset->definition->style_section_name));
        wait_for_slot_load(FSTYLE_SIGN_SLOT);
        sign = load_named_2d_pfxobj(
            FSTYLE_SIGN_SLOT, FSTYLE_SIGN_OID,
            moveset->definition->style_sign_name, 0,
            FSTYLE_SIGN_PRIORITY);
        if (sign != 0) {
            moveset->style_sign = sign;
            moveset->style_sign_instance = sign->instance;
            pull_screen_obj(sign);
        }
    }
}

void load_player_fstyle_signs(PlyrPdata* player) {
    int style_index;
    int slot;
    GlobalMoveset* moveset;
    ScreenObj* sign;
    int player_index;
    int slot_group;

    if (player == g_game_info.plyr0.slot.pdata) {
        p1_skewer_item.object = 0;
        p1_skewer_item.instance = 0;
        p1_skewer_tip_item.object = 0;
        p1_skewer_tip_item.instance = 0;
        f_p1_showing_fatatality = 0;
        f_p1_show_fatality_off = 0;
        player_index = 0;
        slot_group = 3;
    } else {
        p2_skewer_item.object = 0;
        p2_skewer_item.instance = 0;
        p2_skewer_tip_item.object = 0;
        p2_skewer_tip_item.instance = 0;
        f_p2_showing_fatatality = 0;
        f_p2_show_fatality_off = 0;
        player_index = 1;
        slot_group = 4;
    }

    for (style_index = 0; style_index < 3; style_index++) {
        moveset = player->weapon_styles[style_index];
        slot = (slot_group << 16) |
               (unsigned short)(style_index + 13);
        if (moveset->definition != 0) {
            MkFileInfo* section;

            section = find_section_by_name(
                moveset->definition->style_section_name);
            load_art_section(slot, section);
            sign = load_named_2d_pfxobj(
                slot, FSTYLE_SIGN_OID,
                moveset->definition->style_sign_name, 0,
                FSTYLE_SIGN_PRIORITY);
            moveset->style_sign = sign;
            moveset->style_sign_instance = sign->instance;
            pull_screen_obj(sign);
        }
    }
    player_fstyle_sign[player_index] = 0;
}

void kill_all_fstyle_signs(void) {
    int player;
    GlobalMoveset* moveset;
    ScreenObj* sign;

    kill_fstyle_signs_for_plyr(&g_game_info.plyr0);
    kill_fstyle_signs_for_plyr(&g_game_info.plyr1);
    for (player = 0; player < 2; player++) {
        moveset = &global_movesets[player + 6];
        if (moveset != 0) {
            sign = MK_LIVE(moveset->style_sign, moveset->style_sign_instance);

            if (sign != 0) {
                if (sign->instance != 0) {
                    sign->typed_vtbl->destroy(sign);
                }
                moveset->style_sign = 0;
                moveset->style_sign_instance = 0;
            }
        }
    }
}

void kill_fstyle_signs_for_plyr(PlyrInfo* player) {
    int style_index;
    GlobalMoveset* moveset;
    ScreenObj* sign;

    if (player == 0 || player->slot.pdata == 0) {
        return;
    }

    for (style_index = 0; style_index < 3; style_index++) {
        moveset = player->slot.pdata->weapon_styles[style_index];
        sign = MK_LIVE(moveset->style_sign, moveset->style_sign_instance);

        if (sign != 0) {
            if (sign->instance != 0U) {
                sign->typed_vtbl->destroy(sign);
            }
            player->slot.pdata->weapon_styles[style_index]->style_sign = 0;
            player->slot.pdata->weapon_styles[style_index]->style_sign_instance = 0;
        }
    }

    if (player->controller_slot == 0) {
        sign = MK_LIVE(p1_skewer_item.object, p1_skewer_item.instance);

        if (sign != 0 && sign->instance != 0U) {
            sign->typed_vtbl->destroy(sign);
        }

        sign = MK_LIVE(p1_skewer_tip_item.object, p1_skewer_tip_item.instance);

        if (sign != 0 && sign->instance != 0U) {
            sign->typed_vtbl->destroy(sign);
        }
    } else {
        sign = MK_LIVE(p2_skewer_item.object, p2_skewer_item.instance);

        if (sign != 0 && sign->instance != 0U) {
            sign->typed_vtbl->destroy(sign);
        }

        sign = MK_LIVE(p2_skewer_tip_item.object, p2_skewer_tip_item.instance);

        if (sign != 0 && sign->instance != 0U) {
            sign->typed_vtbl->destroy(sign);
        }
    }
    player_fstyle_sign[player->controller_slot] = 0;
}

RpAtomic* set_atomic_material_specular(RpAtomic* atomic,
                                       unsigned int specular) {
    if (atomic->geometry != 0) {
        RpGeometryForAllMaterials(
            atomic->geometry, material_set_specular, (void*)specular);
    }
    return atomic;
}

static RpMaterial* material_set_specular(RpMaterial* material,
                                         void* data) {
    unsigned int specular = (unsigned int)data;
    RpSurfaceProperties* current = &material->surface;
    RpSurfaceProperties surface;

    surface.ambient = current->ambient;
    surface.specular = ((float)specular / 255.0f) * current->specular;
    surface.diffuse = current->diffuse;
    material->surface = surface;
    return material;
}

static RpMaterial* material_set_alpha(RpMaterial* material,
                                      void* data) {
    unsigned int alpha = (unsigned int)data;
    RwRGBA color;

    color.red = material->color.red;
    color.green = material->color.green;
    color.blue = material->color.blue;
    color.alpha = alpha;
    material->color = color;
    return material;
}

RpAtomic* set_atomic_material_alpha(RpAtomic* atomic, unsigned int alpha) {
    RpGeometry* geometry = atomic->geometry;

    if (geometry != 0) {
        geometry->flags |= 0x40;
        RpGeometryForAllMaterials(
            geometry, material_set_alpha, (void*)alpha);
    }
    return atomic;
}

static float p_freeze_light(void) {
    PlyrMirrorObjLatch* item;
    struct FreezeLightPdata* pdata;
    MkObj* light;

    pdata = (struct FreezeLightPdata*)apdata;
    item = pdata->light;
    light = MK_HDR_LIVE(item->obj, item->instance);

    if (pdata->player->state_flags.bits.frozen == 0) {
        if (light != 0 && light->hdr.instance != 0) {
            light->hdr.typed_vtbl->destroy(&light->hdr);
        }
        return -1.0f;
    }

    if (camera_obj != 0) {
        light->ang.x = camera_obj->ang.x;
        light->ang.y = camera_obj->ang.y;
    }
    return 1.0f;
}

void unfreeze_player(void) {
    MkObj* player_object;
    PlyrPdata* player;
    PlyrMirrorObjLatch* light_latch;
    FxHdrLatch* proc_latch;
    MkObj* object;
    MkHdr* hdr;

    if (plyr_pdata == g_game_info.plyr0.slot.pdata) {
        player_object = g_game_info.plyr0.slot.mirror_a;
        player = g_game_info.plyr0.slot.pdata;
        light_latch = &p1_freeze_light_item;
        proc_latch = &p1_freeze_proc_item;
    } else {
        player_object = g_game_info.plyr1.slot.mirror_a;
        player = g_game_info.plyr1.slot.pdata;
        light_latch = &p2_freeze_light_item;
        proc_latch = &p2_freeze_proc_item;
    }

    if (player_object == 0) {
        return;
    }
    if (player == 0) {
        return;
    }
    if (!player->state_flags.bits.frozen) {
        debug_print_message(
            &fx_string_base[156]);
        return;
    }

    player_object->flags.special_texture = 0;
    RpClumpForAllAtomics(
        player_object->clump,
        restore_specular_texture_atomic_callback, 0);
    player->state_flags.bits.frozen = 0;

    object = MK_HDR_LIVE(player->mirror_slots->weapon[0].primary.obj,
                         player->mirror_slots->weapon[0].primary.instance);

    if (object != 0) {
        object->flags.special_texture = 0;
        RpClumpForAllAtomics(
            object->clump, restore_specular_texture_atomic_callback, 0);
    }

    object = MK_HDR_LIVE(player->mirror_slots->weapon[1].primary.obj,
                         player->mirror_slots->weapon[1].primary.instance);

    if (object != 0) {
        object->flags.special_texture = 0;
        RpClumpForAllAtomics(
            object->clump, restore_specular_texture_atomic_callback, 0);
    }

    object = MK_HDR_LIVE(player->aux_weapon_latch.obj,
                         player->aux_weapon_latch.instance);

    if (object != 0) {
        object->flags.special_texture = 0;
        RpClumpForAllAtomics(
            object->clump, restore_specular_texture_atomic_callback, 0);
    }

    player_object->light_flags = 0x1004;
    object = MK_HDR_LIVE(light_latch->obj, light_latch->instance);

    if (object != 0 && object->hdr.instance != 0U) {
        object->hdr.typed_vtbl->destroy(&object->hdr);
    }

    hdr = MK_LIVE(proc_latch->object, proc_latch->instance);

    if (hdr != 0 && hdr->instance != 0U) {
        hdr->typed_vtbl->destroy(hdr);
    }
}

void turn_into_energy_player(void) {
    void* texture;

    if (plyr_pdata->plyr_num == 0) {
        texture = load_named_tga_from_slot(
            0x3000B, &fx_string_base[203]);
        apply_special_fx_to_player(texture);
        return;
    }
    texture = load_named_tga_from_slot(
        0x4000B, &fx_string_base[203]);
    apply_special_fx_to_player(texture);
}

void freeze_player(void) {
    void* texture;

    texture = load_tga(FREEZE_TEXTURE_HANDLE, FREEZE_TEXTURE_OID);
    apply_special_fx_to_player(texture);
}

static void apply_special_fx_to_player(void* texture) {
    MkObj* player_object;
    PlyrPdata* player;
    PlyrMirrorObjLatch* light_latch;
    int proc_id;
    FxHdrLatch* proc_latch;
    struct FreezeLightPdata* proc_data;
    MkObj* object;
    MkObj* light;
    MkProc* proc;

    if (plyr_pdata == g_game_info.plyr0.slot.pdata) {
        player_object = g_game_info.plyr0.slot.mirror_a;
        player = g_game_info.plyr0.slot.pdata;
        light_latch = &p1_freeze_light_item;
        proc_id = 0x2039;
        proc_latch = &p1_freeze_proc_item;
    } else {
        player_object = g_game_info.plyr1.slot.mirror_a;
        player = g_game_info.plyr1.slot.pdata;
        light_latch = &p2_freeze_light_item;
        proc_id = 0x203A;
        proc_latch = &p2_freeze_proc_item;
    }

    if (player_object == 0 || plyr_pdata == 0) {
        return;
    }
    if (plyr_pdata->state_flags.bits.frozen) {
        return;
    }

    player_object->flags.special_texture = 1;
    RpClumpForAllAtomics(
        player_object->clump,
        swap_specular_texture_atomic_callback, texture);
    plyr_pdata->state_flags.bits.frozen = 1;

    object = MK_HDR_LIVE(plyr_pdata->mirror_slots->weapon[0].primary.obj,
                         plyr_pdata->mirror_slots->weapon[0].primary.instance);

    if (object != 0) {
        object->flags.special_texture = 1;
        RpClumpForAllAtomics(
            object->clump, swap_specular_texture_atomic_callback, texture);
    }

    object = MK_HDR_LIVE(plyr_pdata->mirror_slots->weapon[1].primary.obj,
                         plyr_pdata->mirror_slots->weapon[1].primary.instance);

    if (object != 0) {
        object->flags.special_texture = 1;
        RpClumpForAllAtomics(
            object->clump, swap_specular_texture_atomic_callback, texture);
    }

    object = MK_HDR_LIVE(plyr_pdata->aux_weapon_latch.obj,
                         plyr_pdata->aux_weapon_latch.instance);

    if (object != 0) {
        object->flags.special_texture = 1;
        RpClumpForAllAtomics(
            object->clump, swap_specular_texture_atomic_callback, texture);
    }

    light = load_light(
        (LightDef*)&plyr_freeze_light, &freeze_light_list, 0);
    if (light != 0) {
        light_latch->obj = light;
        light_latch->instance = light->hdr.instance;
        proc = _create_mkproc_generic_tinystack(
            proc_id, FX_FREEZE_PROC_PRIORITY, p_freeze_light, sizeof(*proc_data),
            (MkHdr**)&proc_data);
        if (proc != 0) {
            proc_latch->object = &proc->hdr;
            proc_latch->instance = proc->instance;
            proc_data->light = light_latch;
            proc_data->player_object = player_object;
            proc_data->player = player;
            player_object->light_flags = 0x20;
            if (his_pdata->character_id == 0x19 ||
                his_pdata->character_id == 0x1A) {
                snd_req(FX_SND_FREEZE_FEMALE);
            } else {
                snd_req(FX_SND_FREEZE);
            }
        }
    }
}

int can_i_do_fatality_now(int player) {
    int winner;

    if (get_fatality_available_flag() == 0) {
        return 0;
    }
    if (g_game_info.pause_flag_bits.fatality_window != 0) {
        winner = check_for_winner();
    } else {
        return 0;
    }
    if (player == 0 && winner == 1) {
        return 1;
    }
    if (player == 1 && winner == 2) {
        return 1;
    }
    return 0;
}

MkPfx* create_pfx(
    int bind_source, int process_id, MkProcEntryFn entry,
    MkPfx** effect_out, const struct FxPfxDefinition* definition,
    const char* name) {
    PfxBuildInfo build;
    MkPfx* effect;
    PfxVm* vm;
    PfxVmEmitter* emitter;
    PfxBehavior* behavior;
    Vec* origin;
    float lifetime;

    if (definition == 0) {
        return 0;
    }

    memset(&build, 0, sizeof(build));
    if (name != 0) {
        build.name = (char*)name;
    } else {
        build.name = (char*)&fx_string_base[215];
    }
    if (definition->kill_plane_x != 0 ||
        definition->kill_plane_y != 0 ||
        definition->kill_plane_z != 0 ||
        definition->lifetime_mode != 0) {
        build.behavior_count = 1;
    }
    build.emitter_count = 1;
    effect = new_pfx_create_raw_userdata(
        &build, 0, definition->particle_capacity,
        definition->field_04, definition->field_08,
        definition->initialize, process_id, entry,
        (void**)effect_out);
    if (effect == 0) {
        return effect;
    }

    if ((definition->flags & 1) != 0 &&
        pfx_bind_to_new_obj(*effect_out, bind_source) == 0) {
        if (effect->hdr.instance != 0U) {
            effect->hdr.typed_vtbl->destroy(&effect->hdr);
        }
        *effect_out = 0;
        return 0;
    }

    vm = (PfxVm*)(*effect_out)->matrix;
    origin = pfx_get_field(vm, 0, 0x200);
    origin->x = definition->origin.x;
    origin->y = definition->origin.y;
    origin->z = definition->origin.z;
    if ((definition->field_04 & 0x20) == 0) {
        vm->flag150_40 = 1;
        vm->billboard_size = definition->particle_size;
    } else {
        vm->flag150_40 = 0;
    }
    vm->flag150_80 = 1;
    pfx_native_set_rgba(
        &vm->color1B4, definition->red, definition->green,
        definition->blue, definition->alpha);

    pfx_get_emitter(vm, 0)->birth_rate = definition->birth_rate;
    vm->particle_capacity = definition->particle_capacity;
    pfx_get_emitter(vm, 0)->field_40 = definition->emitter_field_40;

    if ((definition->flags & 4) == 0) {
        if (definition->texture_handle != 0) {
            set_pfx_texture(vm, 0x10005,
                            definition->texture_handle);
        }
        if (definition->texture_width != 0) {
            pfx_texture_animate(
                vm, definition->texture_width,
                definition->frame_width,
                definition->frame_height,
                definition->frame_count,
                definition->frame_time);
            vm->texture_mode = definition->texture_mode;
        }
    }

    if (definition->kill_plane_x != 0) {
        behavior = pfx_behavior(vm, 0);
        pfxvm_kill_on_intersect_plane_x(behavior, definition->plane_x);
    }
    if (definition->kill_plane_y != 0) {
        behavior = pfx_behavior(vm, 0);
        pfxvm_kill_on_intersect_plane_y(behavior, definition->plane_y);
    }
    if (definition->kill_plane_z != 0) {
        behavior = pfx_behavior(vm, 0);
        pfxvm_kill_on_intersect_plane_z(behavior, definition->plane_z);
    }

    if (definition->lifetime_mode != 0) {
        if (definition->lifetime_mode == -1) {
            lifetime = (definition->frame_count *
                        definition->frame_time) - 1.0f;
        } else {
            lifetime = definition->lifetime_mode;
        }
        emitter = pfx_get_emitter(vm, 0);
        pfxvm_spawn_line_1f(
            emitter, 0x301, definition->lifetime_minimum,
            definition->lifetime_maximum);
        behavior = pfx_behavior(vm, 0);
        pfxvm_kill_on_greater(behavior, 0x301, lifetime);
    }
    if ((definition->flags & 2) != 0) {
        pfxvm_compile(vm);
    }
    (*effect_out)->flag_bits.visible = 1;
    return effect;
}
