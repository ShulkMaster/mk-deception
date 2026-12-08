#ifndef GAME_FX_H
#define GAME_FX_H

#include "dolphin/types.h"
#include "game/moveset.h"
#include "runtime/mk_particle.h"

struct FxPfxDefinition {
    unsigned int flags;
    int field_04;
    int field_08;
    Vec origin;
    float particle_size;
    float red;
    float green;
    float blue;
    float alpha;
    int birth_rate;
    int particle_capacity;
    int emitter_field_40;
    unsigned int texture_handle;
    int texture_width;
    int frame_width;
    int frame_height;
    int frame_count;
    float frame_time;
    int texture_mode;
    int kill_plane_x;
    int kill_plane_y;
    int kill_plane_z;
    float plane_x;
    float plane_y;
    float plane_z;
    int lifetime_mode;
    int lifetime_minimum;
    int lifetime_maximum;
    PfxInitCb initialize;
};

RETAIL_LAYOUT_CHECK(FxPfxDefinitionSizeCheck, sizeof(struct FxPfxDefinition) == 0x7C);

typedef struct FxHdrLatch {
    MkHdr* object;
    unsigned int instance;
} FxHdrLatch;

extern PlyrMirrorObjLatch p1_freeze_light_item;
extern PlyrMirrorObjLatch p2_freeze_light_item;
extern FxHdrLatch p1_freeze_proc_item;
extern FxHdrLatch p2_freeze_proc_item;

#ifdef __cplusplus
extern "C" {
#endif

void kill_all_fstyle_signs(void);
void freeze_player(void);
MkPfx* create_pfx(
    int bind_source, int process_id, MkProcEntryFn entry,
    MkPfx** effect_out, const struct FxPfxDefinition* definition,
    const char* name);
void yinyang_start_lensflare(void);
void yinyang_stop_lensflare(void);
void turn_into_energy_player(void);
void courtyard_start_lensflare(void);
extern void show_fighting_style(GlobalMoveset* moveset, int player);
extern void load_bgnd_fstyle_sign(int player);
RpAtomic* set_atomic_material_alpha(RpAtomic* atomic, unsigned int alpha);
extern void kill_fstyle_signs_for_plyr(PlyrInfo* player);
void load_player_fstyle_signs(struct PlyrPdata* player);

RpAtomic* set_atomic_material_specular(RpAtomic* atomic, unsigned int specular);

int can_i_do_fatality_now(int player);

void unfreeze_player(void);

#ifdef __cplusplus
}
#endif

#endif
