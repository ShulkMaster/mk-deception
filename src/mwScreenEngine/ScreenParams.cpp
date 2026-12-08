#include "mwScreenEngine/ScreenParams.h"
#include "mwScreenEngine/ScreenObject.h"

unsigned int ScreenParams::GetCount() const {
    return m_count;
}

int ScreenParams::GetType(unsigned int index) const {
    return m_entries[index]->type;
}

float ScreenParams::GetFloat(unsigned int index) {
    return m_entries[index]->float_data;
}

int ScreenParams::GetInt(unsigned int index) {
    return m_entries[index]->data;
}

int ScreenParams::GetResourceID(unsigned int index) {
    return m_entries[index]->data;
}

int ScreenParams::GetBoolean(unsigned int index) {
    return m_entries[index]->data == 1;
}

ScreenNode* ScreenParams::GetScreenNode(unsigned int index) {
    int type = GetType(index);
    SEBaseElement_t* ref;

    if (type == SCREEN_PARAM_OBJECT || type == SCREEN_PARAM_NODE) {
        ref = m_entries[index]->ref;
        if (ref != 0) {
            return ref->liveObject;
        }
    }
    return 0;
}

ScreenObject* ScreenParams::GetScreenObject(unsigned int index) {
    int type = GetType(index);
    SEBaseElement_t* ref;

    if (type == SCREEN_PARAM_OBJECT || type == SCREEN_PARAM_NODE) {
        ref = m_entries[index]->ref;
        if (ref != 0) {
            return ref->liveObject;
        }
    }
    return 0;
}

char* ScreenParams::GetScreenName(unsigned int index) {
    return m_entries[index]->string_data;
}

char* ScreenParams::GetName(unsigned int index) {
    return m_entries[index]->string_data;
}

ScreenColor ScreenParams::GetColor(unsigned int index) {
    ScreenColor color;
    color.value = m_entries[index]->unsigned_data;
    return color;
}
