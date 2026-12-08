#include "mwScreenEngine/ScreenEvent.h"

unsigned int ScreenEvent::HasSubActions(unsigned int index) const {
    unsigned char hasSubActions = m_actions[index].numOfSubActions != 0;
    return hasSubActions;
}

unsigned int ScreenEvent::GetStartOfSubAction(unsigned int index) const {
    return m_actions[index].startOfSubAction;
}

unsigned int ScreenEvent::GetNumOfSubActions(unsigned int index) const {
    return m_actions[index].numOfSubActions;
}

unsigned int ScreenEvent::GetAction(unsigned int index) const {
    return m_actions[index].actionType;
}

ScreenParams* ScreenEvent::GetParams(unsigned int index) const {
    return (ScreenParams*)m_actions[index].attrs;
}
