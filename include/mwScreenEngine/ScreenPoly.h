#ifndef MWSCREENENGINE_SCREEN_POLY_H
#define MWSCREENENGINE_SCREEN_POLY_H

#include "mwScreenEngine/ScreenNode.h"

typedef struct RwTexture RwTexture;
typedef struct ScreenObj ScreenObj;
struct _MKV3D;
class ScreenPoly;

typedef struct SEPolyPosition {
    float x;
    float y;
    float z;
} SEPolyPosition;

typedef struct SEPoly_t {
    unsigned int typeTag;
    int reserved04;
    ScreenPoly* liveObject;
    unsigned int flags;
    SEPolyPosition positions[4];
    unsigned char colors[4][4];
    float uvs[4][2];
    char* textureString;
} SEPoly_t;

RETAIL_LAYOUT_CHECK(SEPoly_tSizeCheck, sizeof(SEPoly_t) == 0x74);

typedef struct ScreenPolyVert {
    float x;
    float y;
    float u;
    float v;
    unsigned char rgba[4];
} ScreenPolyVert;

RETAIL_LAYOUT_CHECK(ScreenPolyVertSizeCheck, sizeof(ScreenPolyVert) == 0x14);

typedef struct ScreenPolyFilterBits {
    unsigned char hidden : 1;
    unsigned char linear : 1;
    unsigned char pad : 6;
} ScreenPolyFilterBits;

class ScreenPoly : public ScreenNode {
public:
    ScreenPoly();
    virtual ~ScreenPoly();
    virtual void Render(ScreenRenderInfo* info);
    virtual void SetComponent(ScreenAnimControl* ctrl, float* values, int unused);
    virtual void SetVisible(unsigned int visible);
    virtual unsigned int IsVisible();
    virtual void Close();

    void SetPosition(int index, _MKV3D* pos);
    void SetPositionOffset(_MKV3D* offset);
    void SetColor(int index, ScreenColor_t* color);
    void SetTexture(RwTexture* tex);
    void SetAlphaTexture(RwTexture* tex);
    RwTexture* GetTexture();
    void GetPosition(int index, _MKV3D* pos);

    static const int vert_map[4];

    ScreenObj* screenObj;
    int screenObjInstance;
    ScreenPolyVert verts[4];
    float offsetX;
    float offsetY;
    RwTexture* colorTex;
    RwTexture* alphaTex;
    union {
        unsigned int filterWord;
        ScreenPolyFilterBits filterBits;
    };
};

RETAIL_LAYOUT_CHECK(ScreenPolySizeCheck, sizeof(ScreenPoly) == 0x7C);

#endif
