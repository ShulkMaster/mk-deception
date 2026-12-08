#ifndef LIMB_H
#define LIMB_H

#include "runtime/mk_struct.h"

typedef struct LimbProcLatch {
    MkHdr* hdr;
    unsigned int instance;
} LimbProcLatch;

typedef struct LimbRuntime {
    char pad00[0x138];
    LimbProcLatch controller_proc;
    MkPtr* proc_list;
    LimbProcLatch bone_procs[15];
} LimbRuntime;

#endif
