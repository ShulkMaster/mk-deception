#include "runtime/cstring.h"
#include "cri/sj.h"

int sjuni_init_cnt;
unsigned char sjuni_obj[0xC00];

static void sjuni_Finish(void)
{
    sjuni_init_cnt--;
    if (sjuni_init_cnt == 0) {
        memset(sjuni_obj, 0, sizeof(sjuni_obj));
    }
}

void SJUNI_Finish(void)
{
    SJCRS_Lock();
    sjuni_Finish();
    SJCRS_Unlock();
}

static void sjuni_Init(void)
{
    if (sjuni_init_cnt == 0) {
        memset(sjuni_obj, 0, sizeof(sjuni_obj));
    }
    sjuni_init_cnt++;
}

void SJUNI_Init(void)
{
    SJCRS_Lock();
    sjuni_Init();
    SJCRS_Unlock();
}
