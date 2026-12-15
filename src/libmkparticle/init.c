#include "libmkparticle/init.h"
#include "runtime/cstring.h"

static void init_transform_matrix(PfxVm* vm) {
    int i;

    for (i = 0; i < 3; i++) {
        mat_set_identity(&vm->transforms[i].matrix);
    }
}

void pfxvm_init(PfxVm* vm) {
    int i;

    memset(vm, 0, sizeof(*vm));
    if (vm->emitters != 0) {
        memset(vm->emitters, 0, vm->emitter_count * sizeof(PfxVmEmitter));
        for (i = 0; i < vm->emitter_count; i++) {
            vm->emitters[i].field_40 = 0;
        }
    }

    vm->field_0x1E4.x = 0.0f;
    vm->field_0x1E4.y = -0.003f;
    vm->field_0x1E4.z = 0.0f;
    vm->flag150_40 = 1;
    vm->billboard_size = 0.13f;
    vm->geometry_scale0 = 1.0f;
    vm->geometry_scale1 = 1.0f;
    vm->flag150_80 = 1;
    pfx_native_set_rgba(&vm->color1B4, 255.0f, 255.0f, 255.0f, 255.0f);
    vm->field238 = -1.0f;
    init_transform_matrix(vm);
}
