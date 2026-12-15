#include "mwScreenEngine/Screen.h"
#include "mwScreenEngine/ScreenAnimControl.h"

#define ANIM_KEY_LINEAR 2
#define ANIM_KEY_HOLD 8

static inline float anim_segment_time(int time, ScreenAnimKey* keyA,
                                       ScreenAnimKey* keyB) {
    float t;
    int tA;
    int tB;

    tB = keyB->GetTime();
    tA = keyA->GetTime();
    t = tB - tA;
    tA = keyA->GetTime();
    t = (float)(time - tA) / t;
    return t;
}

static inline float anim_ease_keys(ScreenAnimControl* control, float t,
                                   ScreenAnimKey* keyA, ScreenAnimKey* keyB) {
    return control->Ease(t, keyA->GetEaseOut(), keyB->GetEaseIn());
}

void ScreenAnimControl::GetValue(float* out, int time) {
    unsigned int count;
    ScreenAnimKey* first;
    ScreenAnimKey* keyA;
    ScreenAnimKey* keyB;
    int minT;
    int maxT;
    unsigned int i;
    float easeT;
    float valB[4];
    float valA[4];
    float inTan[4];
    float outTan[4];
    float basis[4];
    int j;
    int n;

    count = m_keys->count;
    if (count == 0) {
        return;
    }

    first = m_keys->keys[0];
    n = first->GetComponentCount();

    if (count == 1) {
        first->GetValue(valB);
        CopyValue(out, valB, n);
        return;
    }

    minT = GetMinTime();
    maxT = GetMaxTime();

    if (time < minT) {
        if (m_preMode == ANIM_EXTRAPOLATE_LOOP ||
            m_preMode == ANIM_EXTRAPOLATE_PING_PONG) {
            time = maxT + ((time - minT) % (maxT - minT));
        } else {
            m_keys->keys[0]->GetValue(valB);
            CopyValue(out, valB, n);
            return;
        }
    } else if (time >= maxT) {
        if (m_postMode == ANIM_EXTRAPOLATE_LOOP ||
            m_postMode == ANIM_EXTRAPOLATE_PING_PONG) {
            time = minT + ((time - minT) % (maxT - minT));
        } else {
            m_keys->keys[(unsigned int)(m_keys->count - 1)]->GetValue(valB);
            CopyValue(out, valB, n);
            return;
        }
    }

    if (m_keys->keys[0]->GetTime() >= time) {
        m_keys->keys[0]->GetValue(valB);
        CopyValue(out, valB, n);
        return;
    }
    if (m_keys->keys[(unsigned int)(m_keys->count - 1)]->GetTime() <= time) {
        m_keys->keys[(unsigned int)(m_keys->count - 1)]->GetValue(valB);
        CopyValue(out, valB, n);
        return;
    }

    for (i = 1; i < m_keys->count; i++) {
        if (m_keys->keys[i]->GetTime() <= time) {
            continue;
        }
        if ((m_keys->keys[(unsigned int)(i - 1)]->GetFlags() & ANIM_KEY_HOLD) != 0) {
            m_keys->keys[(unsigned int)(i - 1)]->GetValue(valB);
            CopyValue(out, valB, n);
            return;
        }

        keyB = m_keys->keys[i];
        keyA = m_keys->keys[(unsigned int)(i - 1)];
        easeT = anim_segment_time(time, keyA, keyB);
        keyA = m_keys->keys[(unsigned int)(i - 1)];
        keyB = m_keys->keys[i];
        easeT = anim_ease_keys(this, easeT, keyA, keyB);

        m_keys->keys[i]->GetValue(valB);
        m_keys->keys[(unsigned int)(i - 1)]->GetValue(valA);

        if (((m_keys->keys[(unsigned int)(i - 1)]->GetFlags() & ANIM_KEY_LINEAR) != 0 &&
             (m_keys->keys[i]->GetFlags() & ANIM_KEY_LINEAR) != 0) ||
            ((m_keys->keys[(unsigned int)(i - 1)]->GetFlags() & ANIM_KEY_LINEAR) != 0 &&
             (m_keys->keys[i]->GetFlags() & ANIM_KEY_HOLD) != 0)) {
            for (j = 0; j < n; j++) {
                out[j] = easeT * (valB[j] - valA[j]) + valA[j];
            }
            return;
        }

        m_keys->keys[i]->GetInTan(inTan);
        m_keys->keys[(unsigned int)(i - 1)]->GetOutTan(outTan);
        ComputeHermiteBasis(easeT, basis);
        for (j = 0; j < n; j++) {
            out[j] = basis[0] * valA[j] + basis[1] * valB[j] +
                     basis[2] * outTan[j] + basis[3] * inTan[j];
        }
        return;
    }
}

float ScreenAnimControl::Ease(float t, float easeOut, float easeIn) {
    float sum;
    float o;
    float i;
    float k;
    float s;

    sum = easeOut + easeIn;
    if (t == 0.0f || t == 1.0f) {
        return t;
    }
    if (sum == 0.0f) {
        return t;
    }
    o = easeOut;
    i = easeIn;
    if (sum > 1.0f) {
        o = easeOut / sum;
        i = easeIn / sum;
    }
    k = 1.0f / ((2.0f - o) - i);
    if (t < o) {
        return t * (t * (k / o));
    }
    if (t < (1.0f - i)) {
        return k * ((2.0f * t) - o);
    }
    s = 1.0f - t;
    return -((s * (s * (k / i))) - 1.0f);
}

void ScreenAnimControl::ComputeHermiteBasis(float t, float* out) {
    float t2;
    float c3;
    float c2;
    float c1;
    float t3;
    float threeT2;
    float negT2;
    float h;

    t2 = t * t;
    c3 = 3.0f;
    c2 = 2.0f;
    c1 = 1.0f;
    t3 = t2 * t;
    threeT2 = c3 * t2;
    t = t - (c2 * t2);
    negT2 = -t2;
    h = (c2 * t3) - threeT2;
    out[0] = c1 + h;
    out[1] = -h;
    out[2] = t3 + t;
    out[3] = negT2 + t3;
}

int ScreenAnimControl::GetMinTime() {
    SEAnimKeys_t* keys = m_keys;
    int result;

    if (keys->count != 0) {
        result = keys->keys[0]->GetTime();
    } else {
        result = 0;
    }
    return result;
}

int ScreenAnimControl::GetMaxTime() {
    unsigned int count;
    SEAnimKeys_t* keys;
    int result;

    keys = m_keys;
    count = keys->count;
    if (count != 0) {
        result = keys->keys[(unsigned int)(count - 1)]->GetTime();
    } else {
        result = 0;
    }
    return result;
}

void ScreenAnimControl::CopyValue(float* dst, float* src, unsigned int count) {
    unsigned int i;

    for (i = 0; i < count; i++) {
        dst[i] = src[i];
    }
}
