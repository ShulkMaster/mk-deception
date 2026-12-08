#ifndef MWSCREENENGINE_SCREENCONTROL_H
#define MWSCREENENGINE_SCREENCONTROL_H

#include "mwScreenEngine/ScreenObject.h"

class GameVariables;
class GameVariableDispatcher;
class ScreenMgr;
class ScreenAction;
class Screen;
class ScreenParams;
class ScreenRenderInfo;

enum {
    kScreenArgCtrlRefreshSelf = 0x7db,
    kScreenArgCtrlFwdIncrement = 0x7e0,
    kScreenArgCtrlFwdDecrement = 0x7e1,
    kScreenArgCtrlRefreshAllOptions = 0x7e3,
    kScreenArgCtrlRefreshAllCollections = 0x7e4,
    kScreenArgCtrlSetOption = 0x7ee,
    kScreenArgCtrlSetCollection = 0x7ef,
    kScreenArgIncrement = 0x7d0,
    kScreenArgDecrement = 0x7d1,
    kScreenArgScrollInc = 0x7d2,
    kScreenArgScrollDec = 0x7d3,
    kScreenArgScrollLeft = 0x7d4,
    kScreenArgScrollRight = 0x7d5,
    kScreenArgCtrlSubmitSelf = 0x7e2
};

class ScreenControl : public ScreenObject {
public:
    ScreenControl();
    virtual ~ScreenControl();

    virtual void Init();
    virtual void Dispose();
    virtual void Render(ScreenRenderInfo* info);

    static void RegisterGameVariables(unsigned int unused, GameVariables* vars);

    virtual int HandleAction(ScreenMgr* mgr, const ScreenAction* action);
    static void* operator new(size_t size);
    static void operator delete(void* p);
    virtual void ProcessParams(ScreenParams* params) = 0;
    virtual void Update();
    virtual void RefreshCollection() {}
    virtual void RefreshOption() {}

    static void RefreshAllCollections(Screen* screen);
    static void RefreshAllOptions(Screen* screen);
    void RefreshAllCollections();
    void RefreshAllOptions();

    static GameVariableDispatcher* m_pGameVariables;

    int m_collectionId;
    int m_gvContext;
    int m_optionId;
    int m_pad9C;
    int field_0xA0;
};

#endif
