#ifndef MWSCREENENGINE_SCREENANIMEFFECT_H
#define MWSCREENENGINE_SCREENANIMEFFECT_H

struct SERefTable;
struct SEElements_t;
struct SEBaseElement_t;
class ScreenObject;
class ScreenAnimControl;

class ScreenAnimEffect {
public:
    unsigned int m_elementIndex;
    unsigned int pad04;
    unsigned int pad08;
    SERefTable* m_tracks;

    int GetMaxTime();
    ScreenObject* GetObject(SEElements_t* elements);
    unsigned int Process(int time, int direction, SEElements_t* elements);
};

#define ScreenAnimControlAt(table, i) \
    ((ScreenAnimControl*)((table)->refs[(unsigned int)(i)]))

#define ScreenAnimEffectObjectAt(elements, i) \
    ((elements)->entries[(unsigned int)(i)]->liveObject)

#endif
