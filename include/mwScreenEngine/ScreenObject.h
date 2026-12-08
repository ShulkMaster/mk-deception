#ifndef MWSCREENENGINE_SCREENOBJECT_H
#define MWSCREENENGINE_SCREENOBJECT_H

#include "mwScreenEngine/ScreenNode.h"
#include "mwScreenEngine/ScreenAnimControl.h"
#include "mwScreenEngine/ScreenMatrixStack.h"
#include "mwScreenEngine/ScreenEvent.h"

class Screen;
class ScreenMgr;
class ScreenAction;
class ScreenMatrixStack;
class ScreenParams;
class ScreenObject;
struct SEBaseElement_t;

struct SEVec4_t {
    float x, y, z, w;
};

struct SETransform {
    Screen3DVector rotation;
    Screen3DVector scale;
    Screen3DVector translation;
    Screen3DVector pivot;
    float colorScale[4];
    float colorTranslation[4];
};

struct ScreenEventList {
    int count;
    ScreenEvent* events[1];
};

struct SEElements_t {
    int count;
    SEBaseElement_t* entries[1];
};

typedef SEElements_t ScreenChildList;

struct SEBaseElement_t {
    unsigned int typeTag;
    int pad04;
    ScreenObject* liveObject;
};

struct SEBaseAttribute_T {
    int type;
    unsigned int value;
};

typedef SEBaseAttribute_T SEBaseAttribute_t;

struct SEAttributes_t {
    unsigned int count;
    SEBaseAttribute_t* attributes[1];
};

struct SEObjectClassInfo {
    int typeId;
    SEAttributes_t* params;
};

typedef unsigned int SeRef;

struct SEObject_t {
    unsigned int typeTag;
    int pad04;
    ScreenObject* liveObject;
    unsigned int flags;
    ScreenEventList* events;
    SETransform* transform;
    ScreenChildList* children;
    SEObjectClassInfo* classInfo;
};

typedef SEObject_t SEObjectExt;

struct ScreenAnimLastEvent {
    ScreenAnimControl* control;
    int lastEvent;
};

struct ScreenRenderInfo {
    unsigned int flags;
    ScreenMatrixStack* matrixStack;
    float colorScale[4];
    float colorTranslation[4];
};

enum {
    kScreenTagOBJ = 'OBJ ',
    kScreenTagGROP = 'GROP',
    kScreenTagBASE = 'BASE',
    kScreenTagTEXT = 'TEXT',
    kScreenTagPOLY = 'POLY',
    kScreenTagPART = 'PART',
    kScreenTagPTCL = 'PTCL',
    kScreenTagCHAR = 'CHAR',
    kScreenTagSCTL = 'SCtl'
};

class ScreenObject : public ScreenNode {
public:
    ScreenObject();
    virtual ~ScreenObject();

    virtual void Dispose();
    virtual void Render(ScreenRenderInfo* info);
    virtual void SetComponent(ScreenAnimControl* ctrl, float* values, int unused);
    virtual void SetVisible(unsigned int visible) {
        if (visible != 0) {
            m_ext->flags |= 1;
        } else {
            m_ext->flags &= ~1U;
        }
    }
    virtual unsigned int IsVisible() { return m_ext->flags & 1; }
    virtual int HandleAction(ScreenMgr* mgr, const ScreenAction* action);
    virtual void SetMatrixStack(ScreenMatrixStack* stack);
    virtual void HandleEvent(ScreenMgr* mgr, int event, int arg);

    void CreateMatrixStack();
    void SetColorScale(SEVec4_t* color);
    void SetColorTranslation(SEVec4_t* color);
    void UpdateTransform();

    int GetNumEvents() const;
    ScreenEvent* GetEvent(unsigned int index);
    ScreenObject* GetFocus(int index);
    void SetFocus(ScreenMgr* mgr, ScreenObject* obj, int index, int fireEvents);
    void ClearActiveObjects();
    void SetParent(ScreenObject* parent);

    void ProcessSubActions(ScreenMgr* mgr, const ScreenAction* action, int match);
    void ProcessSubActions(const ScreenAction* action, int match);
    void ProcessEvent(ScreenMgr* mgr, int event, int arg);
    int HasEvent(int event);
    void FireEvent(ScreenMgr* mgr, int event, int arg, unsigned int flag);
    void BroadcastEvent(ScreenMgr* mgr, int event, int arg);
    ScreenObject* FindNextFocusObject(int event);

    int GetLastEvent(ScreenAnimControl* ctrl);
    void SetLastEvent(ScreenAnimControl* ctrl, int event);

    Screen3DVector m_extraTranslation;
    SEObjectExt* m_ext;
    Screen* m_screen;
    ScreenObject* m_parent;
    ScreenObject* m_focus[4];
    ScreenMatrixStack* m_matrixStack;
    unsigned int m_objTag;
    ScreenAnimLastEvent m_lastEvents[10];
};

RETAIL_LAYOUT_CHECK(ScreenObjectSizeCheck, sizeof(ScreenObject) == 0x90);

#endif
