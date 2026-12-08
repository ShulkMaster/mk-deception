#ifndef MSL_MSLCORE_H
#define MSL_MSLCORE_H

#include "dolphin/types.h"
#include "msl/msl_types.h"

typedef struct mslInitParam {
    u32 size;
    u32 flags;
    u32 track_count;
} mslInitParam;

typedef struct mslSysInitParam {
    u32 size;
    u32 flags;
    unsigned short first_voice;
    unsigned short voice_count;
    u32 aram_base;
    u32 aram_size;
} mslSysInitParam;

#ifdef __cplusplus
extern "C" {
#endif

_mslSystem* mslInit(mslInitParam* init, mslSysInitParam* system_init);
int mslSetWavePath(_mslSystem* system, const char* path);
void* mslBankUnLoad(_mslBank* bank);
u32 mslBankPlayVol(
    _mslBank* bank, int sound_id, u32 track, u32 priority, float volume,
    u32 play_flags);
u32 mslBankPlayVolPanPitch(
    _mslBank* bank, int sound_id, u32 track, u32 priority, float volume,
    float pan, float pitch, u32 play_flags);
int mslTick(void);
void mslStopAll(_mslSystem* system);
float mslGetVol(_mslSystem* system);
void mslSetVol(_mslSystem* system, float volume);
int mslSuspendSpuDma(void);
int mslResumeSpuDma(void);

void mslSetDuckVol(_mslSystem* system, float volume);
void mslUnDuckAll(_mslSystem* system);
void mslUnPauseAll(_mslSystem* system);
void mslPauseAll(_mslSystem* system);

#ifdef __cplusplus
}
#endif

#endif
