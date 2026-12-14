#ifndef LIMB_H
#define LIMB_H

#include "runtime/mk_struct.h"

typedef struct LimbRuntime {
    char pad00[0x138];
    MkHdrLatch controller_proc;
    MkPtr* proc_list;
    MkHdrLatch bone_procs[15];
} LimbRuntime;

#endif
