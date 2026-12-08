#ifndef LIBMKPARTICLE_PARTICLE_RENDER_H
#define LIBMKPARTICLE_PARTICLE_RENDER_H

typedef struct PfxVm PfxVm;
struct RwTexture;

void pfx_set_texture(PfxVm* pfx, struct RwTexture* texture);
void pfx_set_renderstate(PfxVm* pfx);
void pfx_render_set_blendmode(PfxVm* pfx, int mode);

#endif
