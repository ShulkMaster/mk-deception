#ifndef LIBMKPARTICLE_PARTICLE_H
#define LIBMKPARTICLE_PARTICLE_H

#include "libmkparticle/vm.h"
#include "libmkparticle/particle_system.h"
#include "libmkparticle/particle_render.h"

typedef struct RwTexture RwTexture;
typedef struct RwCamera RwCamera;

typedef struct PfxSystemGlobals {
    char pad00[0x80];
    PfxMatrix camera_facing;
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
