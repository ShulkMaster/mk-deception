#ifndef MWSCREENENGINE_SCREEN_H
#define MWSCREENENGINE_SCREEN_H

#include "mwScreenEngine/ScreenNode.h"
#include "mwScreenEngine/ScreenObject.h"
#include "mwScreenEngine/ScreenAnimScene.h"
#include "mwScreenEngine/ScreenAnimEffect.h"
#include "mwScreenEngine/ScreenAnimControl.h"

class ScreenMgr;
class ScreenMatrixStack;
class ScreenSet;
struct SEStringTable_t;

struct SERefTable {
    unsigned int count;
    unsigned int refs[1];
};

typedef ScreenAnimControl SEAnimEffectItem_t;
typedef ScreenAnimEffect SEAnimEffect_t;

struct SEAnimEffects_t {
    int count;
    SEAnimEffect_t* effects[1];
};

#define SEAnimEffectPtrSlot(list, i) \
    (&((SEAnimEffect_t**)((char*)(list) + 4))[(i)])

#define SEAnimEffectAtOffset(list, byteOffset) \
    (*(SEAnimEffect_t**)((char*)(list) + 4 + (byteOffset)))

struct SEAnimTrack_t {
    unsigned int unk00;
    int timeOffset;
    SEAnimEffects_t* effects;
};

struct SEAnimSceneData_t {
    unsigned int flags;
    int maxTime;
    int trackCount;
    SEAnimTrack_t tracks[1];
};

#define SEAnimTrackAt(data, i) \
    (&(data)->tracks[(i)])

#define SEAnimTrackAtOffset(data, byteOffset) \
    ((SEAnimTrack_t*)((char*)(data) + 0x0C + (byteOffset)))

struct SEAnimBlock_t {
    int count;
    ScreenAnimScene scenes[1];
};

typedef SEAnimBlock_t ScreenAnimSceneList;

#define ScreenAnimSceneAt(list, i) \
    (&(list)->scenes[(i)])

#define ScreenAnimSceneAtOffset(list, byteOffset) \
    ((ScreenAnimScene*)((char*)(list) + 4 + (byteOffset)))

struct ScreenObjectRoot {
    unsigned int typeTag;
    int pad04;
    ScreenObject* root;
};

struct SEScreen_t {
    unsigned int magic;
    unsigned int unk04;
    unsigned int unk08;
    ScreenObjectRoot* objects;
    ScreenAnimSceneList* animScenes;
    SEStringTable_t* strings;
};

typedef SEScreen_t ScreenData;

#define SeObjectsOf(screenData) ((screenData)->objects)
#define SeAnimScenesOf(screenData) ((screenData)->animScenes)
#define SeStringsOf(screenData) ((screenData)->strings)

struct SEScreenSet_t {
    unsigned int magic;
    unsigned int unk04;
    unsigned int* screenOffs;
    unsigned int unk0c;
    int numScreens;
    union {
        SeRef nameOffs[1];
        char* names[1];
    };
};

struct SEStringTable_t {
    unsigned int count;
    union {
        SeRef stringRefs[1];
        char* strings[1];
    };
};

inline char** SEScreenNameSlots(SEScreenSet_t* blob) {
    return blob->names;
}

#define SEScreenNameRefSlots(blob) ((blob)->nameOffs)

inline SeRef* SEStringSlot(SEStringTable_t* table, unsigned int i) {
    return &table->stringRefs[i];
}

inline char* ScreenStringAt(SEStringTable_t* table, unsigned int index) {
    if (table == 0) {
        return 0;
    }
    if (index < table->count) {
        return table->strings[index];
    }
    return 0;
}

class Screen {
public:
    Screen();
    ~Screen();

    void Dispose();
    ScreenAnimScene* GetAnimScene(int index);
    void ShutoffAnimScenes();
    void BroadcastEvent(ScreenMgr* mgr, int event, int arg);
    void UpdateSceneAnimation(int dt);
    ScreenObject* GetRoot();
    void FireEvent(ScreenMgr* mgr, int event, int arg, unsigned int flag);
    void InitMatrixStack();
    void RenderAll();
    char* GetName();
    void SetName(char* name);
    void SetHeadIdle(ScreenNode* node);
    void ProcessIdleEvent(ScreenMgr* mgr);
    void SetHeadControl(ScreenNode* node);

    int m_state;
    int m_opened;
    char m_name[0x44];
    int field_0x4C;
    int m_loaded;
    ScreenSet* m_set;
    ScreenData* m_data;
    int m_visible;
    ScreenNode* m_headIdle;
    ScreenNode* m_headControl;
    ScreenMatrixStack* m_matrixStack;
};

RETAIL_LAYOUT_CHECK(ScreenSizeCheck, sizeof(Screen) == 0x6C);

class ScreenInstancer {
public:
    static int CreateScreen(Screen* screen, SEScreen_t* seScreen);
    static void DestroyObject(ScreenObject* object);
    static void DestroyScreen(Screen* screen);

    static void CloseObject(ScreenObject* object);
    static void CloseScreen(Screen* screen);
    static ScreenObject* CreateObject(ScreenMgr* mgr, Screen* screen,
                                      ScreenObject* parent, SEObject_t* seObj);
    static int CreateElements(ScreenMgr* mgr, Screen* screen, ScreenObject* parent,
                              SEElements_t* elements);

    static int LoadSetData(ScreenSet* set, void* data, unsigned int size, void* unused);
};

#endif
