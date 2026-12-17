#include "libmkparticle/texture_bridge.h"

#include "rw/rwengine.h"
#include "rw/gamecube.h"

static int pfxaux_set_render_state(int state, void* value) {
    return rwEngineRecord()->unk10.unk10(state, value);
}

void pfxaux_upload_texture(RwTexture* texture) {
    int address;

    address = (((texture->filter_flags & 0xF00) >> 8) ==
               ((texture->filter_flags & 0xF000) >> 12))
                  ? (texture->filter_flags & 0xF000) >> 12
                  : 0;
    pfxaux_set_render_state(2, (void*)(uptr)address);
    pfxaux_set_render_state(1, texture->raster);
    _rwDlTextureRasterFlush();
}
