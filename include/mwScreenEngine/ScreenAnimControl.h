#ifndef MWSCREENENGINE_SCREENANIMCONTROL_H
#define MWSCREENENGINE_SCREENANIMCONTROL_H

#include "mwScreenEngine/ScreenAnimKey.h"

struct SEAnimKeys_t {
    unsigned int count;
    ScreenAnimKey* keys[1];
};

#define ANIM_EXTRAPOLATE_LOOP 2
#define ANIM_EXTRAPOLATE_PING_PONG 3

class ScreenAnimControl {
public:
    unsigned int type;
    int flag;
    unsigned int pad08;
    unsigned int pad0C;
    int m_preMode;
    int m_postMode;
    SEAnimKeys_t* m_keys;

    void GetValue(float* out, int time);
    float Ease(float t, float easeOut, float easeIn);
    void ComputeHermiteBasis(float t, float* out);
    int GetMinTime();
    int GetMaxTime();
    void CopyValue(float* dst, float* src, unsigned int count);
};

#endif
