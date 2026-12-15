#ifndef LIBMKPARTICLE_CONFIG_H
#define LIBMKPARTICLE_CONFIG_H

#include "dolphin/types.h"

typedef int (*PfxShaderEstimateSizeFn)(unsigned int render_flags);
typedef void (*PfxHaltFn)(const char* message);

typedef struct PfxConfig {
    int normalized_texture_coords;
    int align_add;
    int align_mask;
    PfxShaderEstimateSizeFn estimate_size;
    PfxHaltFn warn;
    PfxHaltFn halt;
    char pad18[8];
} PfxConfig;

RETAIL_LAYOUT_CHECK(PfxConfigSizeCheck, (sizeof(PfxConfig) == 0x20));

extern PfxConfig _pfx_config;

#endif
