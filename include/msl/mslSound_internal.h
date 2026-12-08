#ifndef MSL_MSLSOUND_INTERNAL_H
#define MSL_MSLSOUND_INTERNAL_H

#include "msl/mslBank.h"

extern _mslSound* currentUpdateSound;

void _mslSoundUnPause(_mslSound* sound);
void _mslSoundPause(_mslSound* sound);
void _mslSoundStop(_mslSound* sound);

#endif
