#include "mwScreenEngine/Screen.h"
#include "mwScreenEngine/ScreenAnimEffect.h"
#include "mwScreenEngine/ScreenAnimControl.h"
#include "mwScreenEngine/ScreenObject.h"

int ScreenAnimEffect::GetMaxTime() {
    int count;
    int maxTime;
    int i;
    int t;

    maxTime = 0;
    i = 0;
    count = m_tracks->count;
    while (i < count) {
        t = m_tracks->controls[i]->GetMaxTime();
        if (t > maxTime) {
            maxTime = t;
        }
        i += 1;
    }
    return maxTime;
}

ScreenObject* ScreenAnimEffect::GetObject(SEElements_t* elements) {
    unsigned int index = m_elementIndex;

    if (index < elements->count) {
        return ScreenAnimEffectObjectAt(elements, index);
    }
    return 0;
}

unsigned int ScreenAnimEffect::Process(int time, int direction,
                                       SEElements_t* elements) {
    ScreenAnimControl* ctrl;
    int done;
    int count;
    ScreenObject* obj;
    int i;
    int n;
    int maxT;
    ScreenAnimKey* firstKey;
    float values[4];

    done = 0;
    count = 0;
    obj = GetObject(elements);
    if (obj != 0) {
        count = m_tracks->count;
        for (i = 0; i < count; i++) {
            ctrl = m_tracks->controls[i];
            firstKey = ctrl->m_keys->keys[0];
            n = firstKey->m_count / 3;
            ctrl->GetValue(values, time);
            obj->SetComponent(ctrl, values, n * 4);

            if (direction == kAnimDirectionForward) {
                maxT = ctrl->GetMaxTime();
                if (time >= maxT && ctrl->m_postMode != ANIM_EXTRAPOLATE_LOOP &&
                    ctrl->m_postMode != ANIM_EXTRAPOLATE_PING_PONG) {
                    done += 1;
                }
            } else if (direction == kAnimDirectionReverse) {
                if (time < 0 && ctrl->m_postMode != ANIM_EXTRAPOLATE_LOOP &&
                    ctrl->m_postMode != ANIM_EXTRAPOLATE_PING_PONG) {
                    done += 1;
                }
            }
        }
    }

    return done >= count;
}
