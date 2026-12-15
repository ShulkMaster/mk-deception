#ifndef MWSCREENENGINE_SCREENANIMEFFECT_H
#define MWSCREENENGINE_SCREENANIMEFFECT_H

struct SEElements_t;
struct SEBaseElement_t;
class ScreenObject;
class ScreenAnimControl;

struct SEAnimControls_t {
    unsigned int count;
    ScreenAnimControl* controls[1];
};

class ScreenAnimEffect {
public:
    unsigned int m_elementIndex;
    unsigned int pad04;
    unsigned int pad08;
    SEAnimControls_t* m_tracks;

    int GetMaxTime();
    ScreenObject* GetObject(SEElements_t* elements);
    unsigned int Process(int time, int direction, SEElements_t* elements);
};

#define ScreenAnimEffectObjectAt(elements, i) \
    ((elements)->entries[(unsigned int)(i)]->liveObject)

#endif
