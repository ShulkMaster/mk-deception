#ifndef MSL_MSLSOUND_H
#define MSL_MSLSOUND_H

#include "msl/msl_types.h"

#ifdef __cplusplus
extern "C" {
#endif

int mslSoundIsValid(MslSoundHandle handle);
void mslSoundSetPan(MslSoundHandle handle, float pan);
void mslSoundSetVol(MslSoundHandle handle, float volume);
void mslSoundStop(MslSoundHandle handle);

#ifdef __cplusplus
}
#endif

#endif
