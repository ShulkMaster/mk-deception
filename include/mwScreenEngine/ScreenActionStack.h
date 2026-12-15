#ifndef MWSCREENENGINE_SCREENACTIONSTACK_H
#define MWSCREENENGINE_SCREENACTIONSTACK_H

class ScreenAction;
class ScreenMgr;
class ScreenSet;

class ScreenActionStack {
public:
    ScreenActionStack();
    void Dispose();

    int IsActionBlockingEvents();
    void StartLocal();
    unsigned int EndLocal();
    void PushAction(ScreenAction* action);
    void Process(ScreenMgr* mgr, int dt);
    void RemoveActions(ScreenSet* set);
    static ScreenAction* CreateAction(unsigned int type);

    ScreenAction* GetHead() const { return m_head; }

private:
    void ClearActions(ScreenSet* set, ScreenAction** pTail, ScreenAction** pHead);

    ScreenMgr* m_mgr;
    unsigned int m_processing;
    ScreenAction* m_head;
    ScreenAction* m_tail;
    ScreenAction* m_localHead;
    ScreenAction* m_localTail;
    unsigned int m_localMode;
};

#endif
