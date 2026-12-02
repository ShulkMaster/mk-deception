#ifndef LIBMKPARTICLE_PFXMATH_H
#define LIBMKPARTICLE_PFXMATH_H

#ifdef VERSION_GQNE5D
#define PFX_VECTOR_ALIGN
#endif

#ifdef VERSION_SLUS_208_81
#define PFX_VECTOR_ALIGN __attribute__((aligned(16)))
#endif

typedef struct PfxMatrix {
    float elements[4][4];
} PfxMatrix;

void mat_set_identity(PfxMatrix* matrix);

#endif
