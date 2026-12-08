#include "libmkparticle/supported.h"

unsigned int supported_render_flags = 0x00000372;

int pfx_native_is_supported_type(int type) {
    if ((type & 2) == 0) {
        return 0;
    }

    return (type & supported_render_flags) == type;
}
