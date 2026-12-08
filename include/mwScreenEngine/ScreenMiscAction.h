#ifndef MWSCREENENGINE_SCREENMISCACTION_H
#define MWSCREENENGINE_SCREENMISCACTION_H

#include "mwScreenEngine/ScreenAction.h"

class ScreenMgr;
class ScreenActionStack;

enum ScreenCompareOp {
    kCompareEqual = 0,
    kCompareNotEqual = 1,
    kCompareGreater = 2,
    kCompareGreaterEqual = 3,
    kCompareLess = 4,
    kCompareLessEqual = 5,
};

unsigned int ScreenIntegerCompare(int lhs, int op, int rhs);

class ScreenVisibleAction : public ScreenAction {
public:
    virtual ~ScreenVisibleAction() {}
    virtual int Update(ScreenMgr* mgr, ScreenActionStack& stack, int dt);
};

class SetScreenVisibleAction : public ScreenAction {
public:
    virtual ~SetScreenVisibleAction() {}
    virtual int Update(ScreenMgr* mgr, ScreenActionStack& stack, int dt);
};

class ScreenElseAction : public ScreenAction {
public:
    ScreenElseAction() { m_takeElse = 1; }
    virtual ~ScreenElseAction() {}
    virtual int Update(ScreenMgr* mgr, ScreenActionStack& stack, int dt);

    unsigned int m_takeElse;
};

class ScreenQuestionAction : public ScreenAction {
public:
    virtual ~ScreenQuestionAction() {}
    virtual int Update(ScreenMgr* mgr, ScreenActionStack& stack, int dt);
};

class ScreenEnableAction : public ScreenAction {
public:
    virtual ~ScreenEnableAction() {}
    virtual int Update(ScreenMgr* mgr, ScreenActionStack& stack, int dt);
};

class ScreenUserConfirmAction : public ScreenAction {
public:
    virtual ~ScreenUserConfirmAction() {}
    virtual int Update(ScreenMgr* mgr, ScreenActionStack& stack, int dt);
};

class ScreenSendObjectEventAction : public ScreenAction {
public:
    virtual ~ScreenSendObjectEventAction() {}
    virtual int Update(ScreenMgr* mgr, ScreenActionStack& stack, int dt);
};

class ScreenSetForwardAction : public ScreenAction {
public:
    virtual ~ScreenSetForwardAction() {}
    virtual int Update(ScreenMgr* mgr, ScreenActionStack& stack, int dt);
};

class ScreenBlockEventsUntilAction : public ScreenAction {
public:
    ScreenBlockEventsUntilAction() { m_elapsed = 0; }
    virtual ~ScreenBlockEventsUntilAction() {}
    virtual int Update(ScreenMgr* mgr, ScreenActionStack& stack, int dt);

    int m_elapsed;
};

class ScreenSetFocusAction : public ScreenAction {
public:
    virtual ~ScreenSetFocusAction() {}
    virtual int Update(ScreenMgr* mgr, ScreenActionStack& stack, int dt);
};

#endif
