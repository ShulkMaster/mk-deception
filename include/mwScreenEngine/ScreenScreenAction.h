#ifndef MWSCREENENGINE_SCREENSCREENACTION_H
#define MWSCREENENGINE_SCREENSCREENACTION_H

#include "mwScreenEngine/ScreenAction.h"

class Screen;
class ScreenMgr;
class ScreenActionStack;

class ScreenBaseScreenAction : public ScreenAction {
public:
    ScreenBaseScreenAction() {
        m_phase = 0;
        m_flag = 0;
        m_screen = 0;
        m_loadResult = 0;
        field_0x14 = 1;
    }

    int m_phase;
    unsigned int m_flag;
    char m_screenName[0x80];
    Screen* m_screen;
    unsigned int m_loadResult;
};

RETAIL_LAYOUT_CHECK(ScreenBaseScreenActionSizeCheck, sizeof(ScreenBaseScreenAction) == 0xCC);

class ScreenOpenScreenAction : public ScreenBaseScreenAction {
public:
    ScreenOpenScreenAction() {}
    virtual ~ScreenOpenScreenAction() {}

    virtual int Update(ScreenMgr* mgr, ScreenActionStack& stack, int dt);
};

class ScreenExitScreenAction : public ScreenBaseScreenAction {
public:
    ScreenExitScreenAction() {}
    virtual ~ScreenExitScreenAction() {}

    virtual int Update(ScreenMgr* mgr, ScreenActionStack& stack, int dt);

    int m_stageValue;
};

RETAIL_LAYOUT_CHECK(ScreenExitScreenActionSizeCheck, sizeof(ScreenExitScreenAction) == 0xD0);

class ScreenReplaceScreenAction : public ScreenBaseScreenAction {
public:
    ScreenReplaceScreenAction() {
        m_insertIndex = -1;
    }
    virtual ~ScreenReplaceScreenAction() {}

    virtual int Update(ScreenMgr* mgr, ScreenActionStack& stack, int dt);

    int m_insertIndex;
    char m_screenName2[0x80];
};

RETAIL_LAYOUT_CHECK(ScreenReplaceScreenActionSizeCheck, sizeof(ScreenReplaceScreenAction) == 0x150);

class ScreenTransitionScreenAction : public ScreenBaseScreenAction {
public:
    ScreenTransitionScreenAction();
    virtual ~ScreenTransitionScreenAction() {}

    virtual int Update(ScreenMgr* mgr, ScreenActionStack& stack, int dt);

    int m_preloadId;
    char m_screenName2[0x80];
};

RETAIL_LAYOUT_CHECK(ScreenTransitionScreenActionSizeCheck, sizeof(ScreenTransitionScreenAction) == 0x150);

class ScreenInsertScreenAction : public ScreenBaseScreenAction {
public:
    ScreenInsertScreenAction() {
        m_stackIndex = -1;
    }
    virtual ~ScreenInsertScreenAction() {}

    virtual int Update(ScreenMgr* mgr, ScreenActionStack& stack, int dt);

    char m_anchorName[0x80];
    int m_stackIndex;
    int m_insertMode;
};

RETAIL_LAYOUT_CHECK(ScreenInsertScreenActionSizeCheck, sizeof(ScreenInsertScreenAction) == 0x154);

class ScreenCloseScreenAction : public ScreenBaseScreenAction {
public:
    ScreenCloseScreenAction() {}
    virtual ~ScreenCloseScreenAction() {}

    virtual int Update(ScreenMgr* mgr, ScreenActionStack& stack, int dt);
};

#endif
