#ifndef MWSCREENENGINE_SCREENACTION_H
#define MWSCREENENGINE_SCREENACTION_H
#include "dolphin/types.h"

class ScreenObject;
class ScreenEvent;
class ScreenParams;
class ScreenMgr;
class ScreenActionStack;

enum {
    kArgSetFocus = 0x3F6,
    kArgExitSpecial = 0x3EE,
    kArgSetConfirmUser = 0x3FA,
    kArgPlayUntil = 0x3FD,
    kArgBlockUntil = 0x3FF,
    kArgWaitAnim = 0x400,
    kArgEnableObject = 0x403,
    kArgResetStage = 0x404,
    kArgSetStage = 0x405,
    kArgIncStage = 0x406,
    kArgDecStage = 0x407,
    kArgBroadcastEvent = 0x408,
    kArgQuestionVisible = 0x41A,
    kArgQuestionFocus = 0x41B,
    kArgQuestionEnabled = 0x41C,
    kArgQuestionStage = 0x41D,
    kArgQuestionAllStages = 0x41E,
    kArgQuestionAnyStage = 0x41F,
    kArgWaitAnimCond = 0x420,
    kArgMatch = 0x424,
    kArgElse = 0x429,
    kArgClearFocus = 0x42F,
    kArgSetScreenVisible = 0x430,
    kArgQuestionGameVar = 0x2AF9
};

class ScreenAction {
public:
    ScreenAction();
    virtual ~ScreenAction();

    virtual int Update(ScreenMgr* mgr, ScreenActionStack& stack, int dt);
    virtual void Init(ScreenEvent* event, int eventIndex, ScreenObject* object,
                      int arg, ScreenParams* params, unsigned int flags);

    void Clear();

    ScreenAction* GetNext() const { return m_next; }
    ScreenEvent* GetEvent() const { return m_event; }
    unsigned int GetEventIndex() const { return m_eventIndex; }
    unsigned int GetFlags() const { return m_flags; }

    void* operator new(size_t size);
    void operator delete(void* p);

    unsigned int m_alive;
    unsigned int m_yield;
    unsigned int m_blocksEvents;
    unsigned int m_stepDone;
    unsigned int field_0x14;
    ScreenEvent* m_event;
    int m_arg;
    unsigned int m_eventIndex;
    unsigned int m_id;
    unsigned int m_flags;
    ScreenObject* m_object;
    ScreenParams* m_params;
    ScreenAction* m_prev;
    ScreenAction* m_next;
};

#endif
