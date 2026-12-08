#ifndef LIBMKPARTICLE_PARTICLE_H
#define LIBMKPARTICLE_PARTICLE_H

#include "libmkparticle/vm.h"
#include "libmkparticle/particle_system.h"
#include "libmkparticle/particle_render.h"

typedef struct RwTexture RwTexture;
typedef struct RwCamera RwCamera;

typedef struct PfxRenderView {
    char pad00[0x30];
    float source_x;
    float source_y;
    float source_z;
    char pad3C[0x114];
    unsigned char field_0x150_80 : 1;
    unsigned char field_0x150_40 : 1;
    unsigned char has_texture : 1;
    unsigned char field_0x150_10 : 1;
    unsigned char field_0x150_08 : 1;
    unsigned char field_0x150_04 : 1;
    unsigned char field_0x150_02 : 1;
    unsigned char field_0x150_01 : 1;
    char pad151[0x13];
    float render_x;
    float render_y;
    float render_z;
    char pad170[0x04];
    RwTexture* texture;
    char pad178[0x04];
    int blend_mode;
} PfxRenderView;

typedef struct PfxEmitterView {
    char bytes[0x2EC];
} PfxEmitterView;

typedef struct PfxEmitterTableView {
    char pad00[0x1C0];
    int emitter_count;
    PfxEmitterView* emitters;
} PfxEmitterTableView;

typedef struct PfxSystemGlobals {
    char pad00[0x80];
    union {
        float camera_facing[16];
        struct {
            PfxVec3 billboard_axis0;
            float camera_facing_0C;
            PfxVec3 billboard_axis1;
            float camera_facing_1C;
            float camera_facing_tail[8];
        };
    };
    float field_0x500;
    PfxVec3 field_0x501;
    float field_0x502;
    int widescreen_x;
    int widescreen_y;
    RwCamera* camera;
} PfxSystemGlobals;

extern PfxSystemGlobals pfxsystem_globals;

void pfx_halt(const char* message);
void pfx_parametric_spawn(PfxVm* pfx, float frame_time);
void pfx_parametric_update(PfxVm* pfx, float frame_time);
void pfx_run(PfxVm* pfx, float frame_time);
void update_live_particles(PfxVm* pfx);
void pfx_reset_renderstate(PfxVm* pfx);
int pfx_verify(PfxVm* pfx);
int get_field_size(int type);
int pfx_field_get_type(int field);
int pfx_get_struct_size(PfxVm* pfx, int field);

void pfxvm_require_field(PfxVm* pfx, int field);

#endif
