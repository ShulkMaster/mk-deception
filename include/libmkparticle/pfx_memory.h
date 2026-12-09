#ifndef LIBMKPARTICLE_PFX_MEMORY_H
#define LIBMKPARTICLE_PFX_MEMORY_H

#include "dolphin/types.h"

typedef struct PfxVm PfxVm;
typedef struct PfxBehavior PfxBehavior;

typedef struct PfxBuildInfo {
    int behavior_count;
    int metrics_frame_count;
    int emitter_count;
    union {
        unsigned int flags;
        struct {
            signed char emitter_user_data : 1;
            unsigned char reserved : 7;
        } flag_bits;
    };
    int emitter_user_data_size;
    int particle_user_data_size;
    const char* name;
} PfxBuildInfo;

typedef struct PfxEstimate {
    int particle_memory_size;
    int render_memory_size;
    int shader_memory_size;
    int parametric_memory_size;
    int emitter_user_data_size;
    int name_size;
    int runtime_buffers_size;
    int metrics_frame_count;
    int metrics_memory_size;
    int field_count;
    int field_descriptions_size;
    int behavior_count;
    int behavior_memory_size;
    int emitter_count;
    int emitter_memory_size;
    int emitter_user_data_block_size;
    int size;
    int particle_property_count;
    int particle_stride;
    int particle_user_data_size;
} PfxEstimate;

typedef struct PfxParticleMemory {
    int capacity;
    int cursor;
    int active_transform;
    int field_0x0C;
    unsigned int flags;
    int user_data_size;
    void* data;
    int stride;
} PfxParticleMemory;

RETAIL_LAYOUT_CHECK(PfxBuildInfoSizeCheck, (sizeof(PfxBuildInfo) == 0x1C));
RETAIL_LAYOUT_CHECK(PfxEstimateSizeCheck, (sizeof(PfxEstimate) == 0x50));
RETAIL_LAYOUT_CHECK(PfxParticleMemorySizeCheck,
    (sizeof(PfxParticleMemory) == 0x20));

void pfx_estimate_size(PfxVm* pfx, PfxEstimate* estimate,
                       PfxBuildInfo* build);
void pfx_set_memory(PfxVm* pfx, void* memory, PfxEstimate* estimate);
int pfx_estimate_render_size(PfxVm* vm);
int pfx_particle_estimate_size(int flags, PfxEstimate* estimate);
void pfx_particle_set_memory(PfxParticleMemory* particle,
                             PfxEstimate* estimate, void* memory);
void pfx_copy_behavior_list(PfxVm* vm, int count, const PfxBehavior* behaviors);
void* pfx_effect_memory_alloc(PfxVm* vm, int size, int align);

#endif
