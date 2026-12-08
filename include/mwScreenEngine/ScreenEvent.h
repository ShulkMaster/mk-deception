#ifndef MWSCREENENGINE_SCREENEVENT_H
#define MWSCREENENGINE_SCREENEVENT_H

class ScreenParams;
struct SEAttributes_t;

struct SEAction_t {
    unsigned int lead;
    unsigned int actionType;
    unsigned short startOfSubAction;
    unsigned short numOfSubActions;
    SEAttributes_t* attrs;
};

struct SEEvent_t {
    unsigned int id;
    unsigned int actionCount;
    unsigned int numActions;
    SEAction_t actions[1];
};

class ScreenEvent {
public:
    int m_id;
    int m_actionCount;
    int m_numActions;
    SEAction_t m_actions[1];

    unsigned int HasSubActions(unsigned int index) const;
    unsigned int GetStartOfSubAction(unsigned int index) const;
    unsigned int GetNumOfSubActions(unsigned int index) const;
    unsigned int GetAction(unsigned int index) const;
    ScreenParams* GetParams(unsigned int index) const;
};

#endif
