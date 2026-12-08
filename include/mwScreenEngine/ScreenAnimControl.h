#ifndef MWSCREENENGINE_SCREENANIMCONTROL_H
#define MWSCREENENGINE_SCREENANIMCONTROL_H

#include "mwScreenEngine/ScreenAnimKey.h"

struct SERefTable;

class ScreenAnimControl {
public:
    unsigned int type;
    int flag;
    unsigned int pad08;
    unsigned int pad0C;
    int m_preMode;
    int m_postMode;
    SERefTable* m_keys;

    void GetValue(float* out, int time);
    float Ease(float t, float easeOut, float easeIn);
    void ComputeHermiteBasis(float t, float* out);
    int GetMinTime();
    int GetMaxTime();
    void CopyValue(float* dst, float* src, unsigned int count);
};

#define ScreenAnimKeyAt(table, i) \
    ((ScreenAnimKey*)((table)->refs[(unsigned int)(i)]))

#endif
