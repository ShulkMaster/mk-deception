#ifndef LIBMKPARTICLE_GC_2D_H
#define LIBMKPARTICLE_GC_2D_H

#include "libmkparticle/pfx2d.h"

int native2d_init(int pool_size);
void native2d_begin_render(void);
void native2d_end_render(void);
void native2d_set_renderstate(void);
void native2d_reset_renderstate(void);
void native2d_draw(Pfx2dObj* obj);
void native2d_instance_geometry(Pfx2dObj* obj);
void native2d_init_object(Pfx2dObj* obj);

#endif
