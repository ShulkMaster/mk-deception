#ifndef MWSCREENENGINE_SCREENPARAMS_H
#define MWSCREENENGINE_SCREENPARAMS_H

#include "mwScreenEngine/ScreenNode.h"

class ScreenObject;

enum ScreenParamType {
    SCREEN_PARAM_NODE = 5,
    SCREEN_PARAM_OBJECT = 6,
};

struct ScreenParamValue {
    int type;
    union {
        int data;
        unsigned int unsigned_data;
        float float_data;
        struct SEBaseElement_t* ref;
        char* string_data;
    };
};

struct ScreenColor {
    union {
        unsigned int value;
        ScreenColor_t rgba;
    };
};

class ScreenParams {
public:
    unsigned int m_count;
    ScreenParamValue* m_entries[1];

    unsigned int GetCount() const;
    int GetType(unsigned int index) const;
    float GetFloat(unsigned int index);
    int GetInt(unsigned int index);
    int GetResourceID(unsigned int index);
    int GetBoolean(unsigned int index);
    ScreenNode* GetScreenNode(unsigned int index);
    ScreenObject* GetScreenObject(unsigned int index);
    char* GetScreenName(unsigned int index);
    char* GetName(unsigned int index);
    ScreenColor GetColor(unsigned int index);
};

#endif
