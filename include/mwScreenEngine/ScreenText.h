#ifndef MWSCREENENGINE_SCREEN_TEXT_H
#define MWSCREENENGINE_SCREEN_TEXT_H

#include "mwScreenEngine/ScreenNode.h"

typedef struct PfxFontSlot PfxFontSlot;

typedef struct StringObj StringObj;
struct _MKV3D;
class ScreenText;
class ScreenAnimControl;

struct SEText_t {
    unsigned int typeTag;
    int pad04;
    ScreenText* liveObject;
    unsigned int unk0c;
    char* string0;
    char* string1;
    float posX;
    float posY;
    float unk20;
    float wrapW;
    float yOff;
    unsigned char color[4];
    unsigned char halign;
    unsigned char valign;
};

class ScreenText : public ScreenNode {
public:
    ScreenText(SEText_t* se);
    virtual ~ScreenText();
    virtual void Render(ScreenRenderInfo* info);
    virtual void SetVisible(unsigned int visible);
    virtual unsigned int IsVisible();
    virtual void ProcessEngineEvent(ScreenMgr* mgr, int event);
    virtual void Close();

    int GetStringLen();
    void GetPosition(_MKV3D* pos);
    int GetWidth();
    void SetColor(ScreenColor_t* color);
    void GetColor(ScreenColor_t* color);
    void SetString(char* string);
    void ChangeCase(int toUpper);
    int GetLinesAvailable();
    int InstanceText();
    int* GetStartArray(char* str, int& outCount);
    void SetVertsToBoundingBox(_MKV3D* verts);

    SEText_t* seData;
    StringObj* stringObj;
    int stringObjInstance;
    PfxFontSlot* font;
    char* string;
    virtual void SetComponent(ScreenAnimControl* ctrl, float* values, int);
};

RETAIL_LAYOUT_CHECK(ScreenTextSizeCheck, sizeof(ScreenText) == 0x24);

enum {
    kScreenTextStringOid = 0x900C,
    kScreenTextEvtRebuildA = 0x407,
    kScreenTextEvtNoOp = 0x408,
    kScreenTextEvtRebuildB = 0x409
};

#endif
