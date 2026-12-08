#include "libmkparticle/geometry.h"
#include "libmkparticle/particle.h"

static const float kHalf[] = {0.5f};
static const float kZero[] = {0.0f};

void pfx_get_billboard_vector(PfxVm* vm, PfxVec3* axis0,
                              PfxVec3* axis1) {
    PfxTransform* transform;
    float factor;
    float scale0;
    float scale1;

    factor = kZero[0];
    if (vm->flag150_02 != 0) {
        axis1->x = vm->billboard_size;
        axis1->y = factor;
        axis1->z = factor;
        axis0->x = factor;
        axis0->y = -vm->billboard_size;
        axis0->z = factor;
        return;
    }

    if (vm->flag150_40 != 0) {
        factor = kHalf[0] * vm->billboard_size;
    }
    if ((vm->flags_0x1D4 & 0x20) != 0) {
        factor = kHalf[0];
    }

    scale0 = factor * vm->geometry_scale0;
    scale1 = factor * vm->geometry_scale1;
    if (vm->flag150_10 != 0) {
        axis1->x = vm->geometry_axis0.x * scale0;
        axis1->y = vm->geometry_axis0.y * scale0;
        axis1->z = vm->geometry_axis0.z * scale0;
        axis0->x = vm->geometry_axis1.x * scale1;
        axis0->y = vm->geometry_axis1.y * scale1;
        axis0->z = vm->geometry_axis1.z * scale1;
        return;
    }

    transform = &vm->transforms[vm->active_transform];
    if (vm->flag151_80 != 0) {
        axis1->x = pfxsystem_globals.camera_facing.elements[0][0];
        axis1->y = pfxsystem_globals.camera_facing.elements[0][1];
        axis1->z = pfxsystem_globals.camera_facing.elements[0][2];
        axis0->x = pfxsystem_globals.camera_facing.elements[1][0];
        axis0->y = pfxsystem_globals.camera_facing.elements[1][1];
        axis0->z = pfxsystem_globals.camera_facing.elements[1][2];
        axis1->x *= -factor;
        axis1->y *= -factor;
        axis1->z *= -factor;
        axis0->x *= factor;
        axis0->y *= factor;
        axis0->z *= factor;
        return;
    }

    axis1->x = vm->matrix.elements[0][0] * transform->matrix.elements[0][0] +
               vm->matrix.elements[0][1] * transform->matrix.elements[0][1] +
               vm->matrix.elements[0][2] * transform->matrix.elements[0][2];
    axis1->y = vm->matrix.elements[0][0] * transform->matrix.elements[1][0] +
               vm->matrix.elements[0][1] * transform->matrix.elements[1][1] +
               vm->matrix.elements[0][2] * transform->matrix.elements[1][2];
    axis1->z = vm->matrix.elements[0][0] * transform->matrix.elements[2][0] +
               vm->matrix.elements[0][1] * transform->matrix.elements[2][1] +
               vm->matrix.elements[0][2] * transform->matrix.elements[2][2];
    axis0->x = vm->matrix.elements[1][0] * transform->matrix.elements[0][0] +
               vm->matrix.elements[1][1] * transform->matrix.elements[0][1] +
               vm->matrix.elements[1][2] * transform->matrix.elements[0][2];
    axis0->y = vm->matrix.elements[1][0] * transform->matrix.elements[1][0] +
               vm->matrix.elements[1][1] * transform->matrix.elements[1][1] +
               vm->matrix.elements[1][2] * transform->matrix.elements[1][2];
    axis0->z = vm->matrix.elements[1][0] * transform->matrix.elements[2][0] +
               vm->matrix.elements[1][1] * transform->matrix.elements[2][1] +
               vm->matrix.elements[1][2] * transform->matrix.elements[2][2];

    axis1->x *= scale0;
    axis1->y *= scale0;
    axis1->z *= scale0;
    axis0->x *= scale1;
    axis0->y *= scale1;
    axis0->z *= scale1;
}
