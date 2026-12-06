#include "cri/lsc_internal.h"
#include "runtime/cstring.h"
#include "cri/lsc.h"
#include "cri/cri_build.h"

extern void LSC_EntryErrFunc(void* callback, void* callback_object);

int lsc_init_cnt;
LSCObject lsc_obj[32];

const char* const volatile lsc_build =
    "\nLSC/GC Ver.2.17 Build:" LSC_BUILD_DATE " " LSC_BUILD_TIME "\n";

void LSC_Finish(void)
{
    s32 critical_state;
    LSCObject* object;
    int i;

    LSC_LockCrs(&critical_state);
    lsc_init_cnt--;
    if (lsc_init_cnt == 0) {
        for (i = 0; i < 32; i++) {
            object = &lsc_obj[i];
            if (object->used == 1) {
                LSC_Destroy(object);
            }
        }
        memset(lsc_obj, 0, sizeof(lsc_obj));
        LSC_EntryErrFunc(0, 0);
    }
    LSC_UnlockCrs(&critical_state);
}

void LSC_Init(void)
{
    s32 critical_state;

    lsc_build;
    LSC_LockCrs(&critical_state);
    if (lsc_init_cnt == 0) {
        memset(lsc_obj, 0, sizeof(lsc_obj));
        LSC_EntryErrFunc(0, 0);
    }
    lsc_init_cnt++;
    LSC_UnlockCrs(&critical_state);
}
