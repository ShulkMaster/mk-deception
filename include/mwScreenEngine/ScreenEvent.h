#ifndef MWSCREENENGINE_SCREENEVENT_H
#define MWSCREENENGINE_SCREENEVENT_H

#define SE_EVT_LOAD 0x3E8
#define SE_EVT_UNLOAD 0x3E9
#define SE_EVT_OPEN 0x3EA
#define SE_EVT_CLOSE 0x3EB
#define SE_EVT_FOCUS_GAIN 0x3EC
#define SE_EVT_FOCUS_LOSE 0x3ED
#define SE_EVT_DPAD_UP 0x3EE
#define SE_EVT_DPAD_DOWN 0x3EF
#define SE_EVT_DPAD_LEFT 0x3F0
#define SE_EVT_DPAD_RIGHT 0x3F1
#define SE_EVT_CONFIRM 0x3F2
#define SE_EVT_FACE_Y 0x3F3
#define SE_EVT_SELECT 0x3F4
#define SE_EVT_START 0x3F5
#define SE_EVT_FACE_X 0x3F6
#define SE_EVT_BACK 0x3F7
#define SE_EVT_L1 0x3F8
#define SE_EVT_L2 0x3F9
#define SE_EVT_R1 0x3FA
#define SE_EVT_R2 0x3FB
#define SE_EVT_CSTICK_DOWN 0x401
#define SE_EVT_CSTICK_RIGHT 0x402
#define SE_EVT_CSTICK_UP 0x403
#define SE_EVT_CSTICK_LEFT 0x404
#define SE_EVT_IDLE 0x405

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
