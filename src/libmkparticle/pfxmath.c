#include "libmkparticle/pfxmath.h"
#include "runtime/cstring.h"

void mat_set_identity(PfxMatrix* matrix) {
    int i;

    memset(matrix, 0, sizeof(*matrix));
    for (i = 0; i < 4; i++) {
        matrix->elements[i][i] = 1.0f;
    }
}
