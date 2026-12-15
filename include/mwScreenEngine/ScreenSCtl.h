#ifndef MWSCREENENGINE_SCREEN_SCTL_H
#define MWSCREENENGINE_SCREEN_SCTL_H

#include "mwScreenEngine/TextureCollection.h"
#include "mwScreenEngine/ScreenControl.h"
#include "math/mk_math_types.h"

typedef struct AniTextureControl AniTextureControl;
class ScreenPoly;
class ScreenText;

class KeyEntry : public ScreenControl {
public:
    KeyEntry();
    virtual ~KeyEntry();
    virtual void Init();
    virtual void Dispose();
    virtual int HandleAction(ScreenMgr* mgr, const ScreenAction* action);
    virtual void ProcessParams(ScreenParams* params);
};

class TextItem : public ScreenControl {
public:
    TextItem();
    virtual ~TextItem();
    virtual void Init();
    virtual void Dispose();
    virtual int HandleAction(ScreenMgr* mgr, const ScreenAction* action);
    virtual void HandleEvent(ScreenMgr* mgr, int event, int arg);
    virtual void ProcessParams(ScreenParams* params);
    virtual void RefreshOption();

    void UpdateString();
    void ScrollText(int dir, int amount);
    unsigned char ShouldAutoScrollDown();
    void RestoreString();

    ScreenText* textNode;
    char* editBuf;
    char* gvString;
    signed char curChar;
    int cursorPos;
    int scrollPos;
    int scrollLimit;
    int* indexTable;
};

class KeyPad : public ScreenControl {
public:
    KeyPad();
    virtual ~KeyPad();
    virtual void Init();
    virtual void Dispose();
    virtual int HandleAction(ScreenMgr* mgr, const ScreenAction* action);
    virtual void HandleEvent(ScreenMgr* mgr, int event, int arg);
    virtual void ProcessParams(ScreenParams* params);
    virtual void RefreshOption();

    void ChangeCase(unsigned int toUpper);
    void SetKey(ScreenMgr* mgr, const ScreenAction* action, char* key);

    char editBuf[0x20];
    int editLen;
    int pageResIds[4];
    int maxLen;
    int pageIndex;
    int pageCount;
    int active;
};

class SpreadSheet : public ScreenControl {
public:
    SpreadSheet();
    virtual ~SpreadSheet();
    virtual void Init();
    virtual void Dispose() = 0;
    virtual int HandleAction(ScreenMgr* mgr, const ScreenAction* action);
    virtual void HandleEvent(ScreenMgr* mgr, int event, int arg);
    virtual void ProcessParams(ScreenParams* params);
    virtual void Update() = 0;
    virtual void RefreshCollection();
    virtual void RefreshOption();
    virtual void AllocateCollection() = 0;
    virtual void FinishSetup(ScreenParams* params, int nodeIndex) = 0;
    virtual void ClearContents() = 0;

    void ScrollDown(int delta);
    void ScrollUp(int delta);
    void ScrollLeft(int delta);
    void ScrollRight(int delta);
    void RefreshOption(int doUpdate);
    void RefreshCollection(int doUpdate);
    void SubmitOption();
    int get_current_row();

    ScreenColor_t color;
    ScreenColor_t* cellColors;
    int padAC;
    ScreenPoly* columnMarker;
    ScreenPoly* rowMarker;
    _MKV3D columnMarkerOffset;
    _MKV3D rowMarkerOffset;
    int firstColumn;
    int firstRow;
    int currentColumn;
    int currentRow;
    int visibleColumns;
    int visibleRows;
    int columnCount;
    int rowCount;
    int wrap;
    int hasColumnMarker;
    int hasRowMarker;
    int useColor;
    int hasGameVariables;
    int hasColumns;
    int hasRows;
    int hasScrollSound;
    int scrollSoundId;
};

class SpreadSheet_text : public SpreadSheet {
public:
    SpreadSheet_text();
    virtual ~SpreadSheet_text();
    virtual void Dispose();
    virtual void Update();
    virtual void AllocateCollection();
    virtual void FinishSetup(ScreenParams* params, int nodeIndex);
    virtual void ClearContents();
    int pad114;
    ScreenText** cells;
    char** strings;
};

class SpreadSheet_image : public SpreadSheet {
public:
    SpreadSheet_image();
    virtual ~SpreadSheet_image();
    virtual void Dispose();
    virtual void Update();
    virtual void AllocateCollection();
    virtual void FinishSetup(ScreenParams* params, int nodeIndex);
    virtual void ClearContents();
    int pad114;
    ScreenPoly** cells;
    GMTextureInfo_t textures;
};

class ImageList : public ScreenControl {
public:
    ImageList();
    virtual ~ImageList();
    virtual void Init();
    virtual void Dispose();
    virtual int HandleAction(ScreenMgr* mgr, const ScreenAction* action);
    virtual void HandleEvent(ScreenMgr* mgr, int event, int arg);
    virtual void ProcessParams(ScreenParams* params);
    virtual void Update();
    virtual void RefreshCollection();
    virtual void RefreshOption();
    virtual void Increment(int delta);
    virtual void Decrement(int delta);
    virtual void ScrollInc(int delta);
    virtual void ScrollDec(int delta);
    void SubmitOption();

    GMTextureInfo_t textureInfo;
    ScreenPoly** itemNodes;
    ScreenPoly* linkNode;

    unsigned char padB4[0x40];
    _MKV3D layout;
    int scrollBase;
    int focusIndex;
    int itemCount;
    int wrap;
    int hasLinkNode;
};
RETAIL_LAYOUT_CHECK(check_ImageList_layout,
    (sizeof(ScreenControl) == 0xA4 && __alignof__(ImageList) == 4 &&
     sizeof(ImageList) == 0x114 &&
     (uptr)&((ImageList*)0)->m_collectionId == 0x90 &&
     (uptr)&((ImageList*)0)->m_gvContext == 0x94 &&
     (uptr)&((ImageList*)0)->m_optionId == 0x98 &&
     (uptr)&((ImageList*)0)->m_pad9C == 0x9C &&
     (uptr)&((ImageList*)0)->field_0xA0 == 0xA0 &&
     (uptr)&((ImageList*)0)->textureInfo == 0xA4 &&
     (uptr)&((ImageList*)0)->itemNodes == 0xAC &&
     (uptr)&((ImageList*)0)->linkNode == 0xB0 &&
     (uptr)&((ImageList*)0)->padB4 == 0xB4 &&
     (uptr)&((ImageList*)0)->layout == 0xF4 &&
     (uptr)&((ImageList*)0)->scrollBase == 0x100 &&
     (uptr)&((ImageList*)0)->focusIndex == 0x104 &&
     (uptr)&((ImageList*)0)->itemCount == 0x108 &&
     (uptr)&((ImageList*)0)->wrap == 0x10C &&
     (uptr)&((ImageList*)0)->hasLinkNode == 0x110));

class WifImage : public ScreenControl {
public:
    WifImage();
    virtual ~WifImage();
    virtual void Init();
    virtual void Dispose();
    virtual void Close();
    virtual void HandleEvent(ScreenMgr* mgr, int event, int arg);
    virtual void ProcessParams(ScreenParams* params);

    AniTextureControl* curTexture;
    int curTextureInstance;
    ScreenPoly* statusNode;
    int started;
    RwTexture* images[16];
    int imageCount;
    float unkF8;
};

class TextList : public ScreenControl {
public:
    TextList();
    virtual ~TextList();
    virtual void Init();
    virtual void Dispose();
    virtual int HandleAction(ScreenMgr* mgr, const ScreenAction* action);
    virtual void HandleEvent(ScreenMgr* mgr, int event, int arg);
    virtual void ProcessParams(ScreenParams* params);
    virtual void Update();
    virtual void RefreshCollection();
    virtual void RefreshOption();
    virtual void Move(int delta);
    virtual void ScrollInc(int delta);
    virtual void ScrollDec(int delta);

    void ClearStrings();
    int IsItemValid(int& index, int delta);
    void RefreshOption(int doUpdate);
    void EnsureVisiblity();
    void RefreshCollection(int doUpdate);
    void SubmitOption();

    ScreenText** itemNodes;
    ScreenPoly* linkedNode;
    char** strings;
    int paramB0;
    ScreenColor_t color;
    int focusIndex;
    int focusMax;
    int stringCount;
    int itemCount;
    int wrap;
    int hasLinkedNode;
    int hasParamB0;
    int unkD4;
};
RETAIL_LAYOUT_CHECK(check_TextList_layout,
    (sizeof(ScreenControl) == 0xA4 && __alignof__(TextList) == 4 &&
     sizeof(TextList) == 0xD8 &&
     (uptr)&((TextList*)0)->m_collectionId == 0x90 &&
     (uptr)&((TextList*)0)->m_gvContext == 0x94 &&
     (uptr)&((TextList*)0)->m_optionId == 0x98 &&
     (uptr)&((TextList*)0)->m_pad9C == 0x9C &&
     (uptr)&((TextList*)0)->field_0xA0 == 0xA0 &&
     (uptr)&((TextList*)0)->itemNodes == 0xA4 &&
     (uptr)&((TextList*)0)->linkedNode == 0xA8 &&
     (uptr)&((TextList*)0)->strings == 0xAC &&
     (uptr)&((TextList*)0)->paramB0 == 0xB0 &&
     (uptr)&((TextList*)0)->color == 0xB4 &&
     (uptr)&((TextList*)0)->focusIndex == 0xB8 &&
     (uptr)&((TextList*)0)->focusMax == 0xBC &&
     (uptr)&((TextList*)0)->stringCount == 0xC0 &&
     (uptr)&((TextList*)0)->itemCount == 0xC4 &&
     (uptr)&((TextList*)0)->wrap == 0xC8 &&
     (uptr)&((TextList*)0)->hasLinkedNode == 0xCC &&
     (uptr)&((TextList*)0)->hasParamB0 == 0xD0 &&
     (uptr)&((TextList*)0)->unkD4 == 0xD4));

#endif
