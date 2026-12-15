#ifndef MWSCREENENGINE_SCREENMGR_H
#define MWSCREENENGINE_SCREENMGR_H

#include "mwScreenEngine/Screen.h"
#include "mwScreenEngine/ScreenSet.h"
#include "mwScreenEngine/ScreenActionStack.h"

class ScreenClient;
class ScreenAction;

typedef unsigned int (*ScreenRegisterFn)(const ScreenAction* action);

struct ScreenRegisterEntry {
    ScreenRegisterFn fn;
    unsigned int id;
};
#define SCREEN_STACK_CAPACITY 16
#define SCREEN_CONFIRM_CAPACITY 4

class ScreenMgr {
public:
    ScreenMgr();

    virtual void Init(ScreenClient* client);
    virtual void Dispose(unsigned int flags);
    virtual ~ScreenMgr();
    virtual void LoadCompleted(ScreenSet* set);

    void Reset();
    Screen* GetActiveScreen();
    ScreenActionStack* GetActionStack() { return &m_actionStack; }

    int LoadScreen(char* path, unsigned int flags);

    unsigned int InitBranchPath();
    int UpdateBranchPath(char* path);
    int FindScreen(char* path, Screen** outScreen);
    ScreenSet* FindParent(ScreenSet* set, char** parts, int nParts, int& depth);
    int SplitPath(char* path, const char* delim, char** outParts, int maxParts);

    int GetScreenIndex(Screen* screen);
    int RemoveScreen(Screen* screen);
    void RemoveTopScreen();
    void RemoveScreens(ScreenSet* set);
    void AppendScreen(Screen* screen);
    void InsertScreen(Screen* screen, int index);
    void CloseScreen(Screen* screen);
    Screen* CloseTopScreen();
    void OpenScreen(Screen* screen);
    void DisposeSet(ScreenSet* set, unsigned int flags);

    void FireEvent(int event, int arg, unsigned int force);
    void BroadcastEvent(int event, int activeOnly, int arg);
    void Idle(int dt);
    void UpdateAnimations(int dt);
    void Render();

    void SetConfirmUser(int index, unsigned int value, int checkCount);
    void ResetStagesTo(int value);
    int GetStage(int index);
    void SetStage(int index, int value);
    void RegisterActionHandler(unsigned int id, ScreenRegisterFn fn);
    unsigned int ProcessRegisterActions(const ScreenAction* action);

    int m_exitStagePending;
    int m_exitStageValue;
    unsigned int m_pendingOpen;
    unsigned int m_suppressDraw;
    unsigned int m_eventsEnabled;
    int m_branchDepth;
    ScreenSet* m_branch[16];
    char m_pathBuf[0x80];
    ScreenSet* m_rootSet;
    ScreenSet* m_currentSet;
    char m_loadPath[0x80];
    char m_screenName[0x40];
    int m_activeCount;
    Screen* m_stack[SCREEN_STACK_CAPACITY];
    int m_unk1e8;
    unsigned char m_pad1ec[0x40];
    ScreenActionStack m_actionStack;
    int m_confirm[SCREEN_CONFIRM_CAPACITY];
    int m_registerCount;
    ScreenRegisterEntry* m_registerTable;
    unsigned int m_eventLatch;
};

RETAIL_LAYOUT_CHECK(ScreenMgrSizeCheck, sizeof(ScreenMgr) == 0x264);

#endif
