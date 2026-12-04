#include "movie/MovieManagerGC_Disp.h"

#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/os/OSCache.h"
#include "dolphin/mtx.h"
#include "dolphin/os.h"
#include "dolphin/vi.h"
#include "math/gxVect.h"
#include "movie/MovieConfig.h"
#include "movie/mwsfx.h"
#include "platform/display_metrics.h"
#include "runtime/cstring.h"

struct UsrCamObj {
    Mtx view;
    char field_0x30[0x40];
};

struct UsrTexObj {
    GXTexObj tex0;
    GXTexObj tex1;
    void* bufY;
    void* bufC;
    int sizeY;
    int sizeC;
    int width;
    int height;
};

struct SceneCtrl {
    UsrCamObj cam;
    UsrTexObj tob0;
    UsrTexObj tob1;
};

struct NativeMovieProcessCtx {
    MwsPlayer* player_handle;
    int field_0x04;
    MwsFrameInfo frame;
};

RETAIL_LAYOUT_CHECK(UsrCamObjSizeCheck, sizeof(UsrCamObj) == 0x70);
RETAIL_LAYOUT_CHECK(UsrTexObjSizeCheck, sizeof(UsrTexObj) == 0x58);
RETAIL_LAYOUT_CHECK(SceneCtrlSizeCheck, sizeof(SceneCtrl) == 0x120);
RETAIL_LAYOUT_CHECK(NativeMovieProcessCtxSizeCheck,
    sizeof(NativeMovieProcessCtx) == 0x0C);

static SceneCtrl scn_ctrl;
static unsigned char is_set_black;
static GXRenderModeObj* rmode = &GXNtsc480IntDf;

static void setCamera(UsrCamObj* cam);
static void allocTexMem(UsrTexObj* tob, int width, int height);
static void clrTexMem(UsrTexObj* tob);
static void drawTex(UsrCamObj* cam, UsrTexObj* tex);
static void drawQuad(UsrCamObj* cam);
static void setTevPrm(GXTexMapID map0, GXTexMapID map1);

void MovieManager_Default_StartVideo(void) {
    GXColor copy_clear_color = {0, 0, 0, 0};

    GXSetCopyClear(copy_clear_color, 0xFFFFFF);
    memset(&scn_ctrl, 0, sizeof(scn_ctrl));
    GXInvalidateTexAll();
    GXSetTexCoordGen2(0, 1, 4, 0x1E, 0, 0x7D);
    GXSetNumTexGens(1);
    setCamera(&scn_ctrl.cam);
    scn_ctrl.tob0.bufY = 0;
    scn_ctrl.tob0.bufC = 0;
    scn_ctrl.tob1.bufY = 0;
    scn_ctrl.tob1.bufC = 0;
    VISetBlack(1);
    is_set_black = 1;
    clrTexMem(&scn_ctrl.tob0);
    clrTexMem(&scn_ctrl.tob1);
}

void MovieManager_Default_StopVideo(void) {
    if (scn_ctrl.tob0.bufY != 0) {
        mwMovFree(scn_ctrl.tob0.bufY);
        mwMovFree(scn_ctrl.tob0.bufC);
        scn_ctrl.tob0.bufY = 0;
        scn_ctrl.tob0.bufC = 0;
    }
    if (scn_ctrl.tob1.bufY != 0) {
        mwMovFree(scn_ctrl.tob1.bufY);
        mwMovFree(scn_ctrl.tob1.bufC);
        scn_ctrl.tob1.bufY = 0;
        scn_ctrl.tob1.bufC = 0;
    }
    GXSetTevSwapModeTable(0, 0, 1, 2, 3);
    GXSetTevSwapModeTable(1, 0, 1, 2, 3);
    GXSetTevSwapModeTable(2, 0, 1, 2, 3);
}

void MovieManager_Default_VSync(void) {}

void MovieManager_Default_ProcessFrame(void* ctx, int unused, int width, int height) {
    static UsrTexObj* last_tob;
    static char init;
    NativeMovieProcessCtx* proc;
    UsrTexObj* tex;

    proc = (NativeMovieProcessCtx*)ctx;
    if (init == 0) {
        last_tob = 0;
        init = 1;
    }
    if (last_tob == &scn_ctrl.tob0) {
        tex = &scn_ctrl.tob1;
    } else {
        tex = &scn_ctrl.tob0;
    }
    last_tob = tex;
    if (tex->bufY == 0) {
        allocTexMem(tex, width, height);
    }
    mwPlyFxSetOutBufPitchHeight(proc->player_handle, tex->width, tex->height);
    mwPlyFxCnvFrmY84C44(proc->player_handle, &proc->frame, tex->bufY, tex->bufC);
    DCStoreRange(tex->bufY, tex->sizeY);
    DCStoreRange(tex->bufC, tex->sizeC);
    GXPixModeSync();
    drawTex(&scn_ctrl.cam, tex);
    GXPixModeSync();
    if (is_set_black != 0) {
        VISetBlack(0);
        is_set_black = 0;
    }
}

static void setCamera(UsrCamObj* cam) {
    Vec up = {0.0f, 1.0f, 0.0f};
    Vec position = {0.0f, 0.0f, 400.0f};
    Vec target = {0.0f, 0.0f, 0.0f};
    Mtx44 proj;
    float half_height = rmode->xfbHeight / 2;
    float half_width = rmode->fbWidth / 2;

    C_MTXFrustum(proj, half_height, -half_height, -half_width,
                 half_width, 400.0f, 3000.0f);
    GXSetProjection(proj, 0);
    C_MTXLookAt(cam->view, &position, &up, &target);
}

static void allocTexMem(UsrTexObj* tob, int width, int height) {
    int padded_half_width = width / 2 + 0x1F;
    int chroma_width = padded_half_width & 0xFFE0;
    int chroma_height = (unsigned short)(height / 2);

    tob->width = ((((padded_half_width * 2) & 0x1FFC0) + 0x1F) & 0xFFE0);
    tob->height = (unsigned short)height;
    tob->sizeY = GXGetTexBufferSize(tob->width, tob->height, GX_TF_I8, 0, 0);
    tob->sizeC = GXGetTexBufferSize(chroma_width, chroma_height, GX_TF_IA8, 0, 0);
    tob->bufY = mwMovMalloc(tob->sizeY);
    tob->bufC = mwMovMalloc(tob->sizeC);
    if (tob->bufY == 0 || tob->bufC == 0) {
        OSReport("can't allocate tex buf.\n");
    } else {
        clrTexMem(tob);
        GXInitTexObj(&tob->tex0, tob->bufY, tob->width, tob->height,
                     GX_TF_I8, 0, 0, 0);
        GXInitTexObj(&tob->tex1, tob->bufC, chroma_width, chroma_height,
                     GX_TF_IA8, 0, 0, 0);
        GXInitTexObjLOD(&tob->tex0, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
        GXInitTexObjLOD(&tob->tex1, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    }
}

static void clrTexMem(UsrTexObj* tob) {
    if (tob->bufY != 0) {
        memset(tob->bufY, 0, tob->sizeY);
        memset(tob->bufC, 0x80, tob->sizeC);
    }
}

static void drawTex(UsrCamObj* cam, UsrTexObj* tex) {
    Mtx tex_mtx;

    if (tex->bufY != 0) {
        setCamera(cam);
        GXLoadTexObj(&tex->tex0, GX_TEXMAP0);
        GXLoadTexObj(&tex->tex1, GX_TEXMAP1);
        setTevPrm(GX_TEXMAP0, GX_TEXMAP1);
        GXSetBlendMode(1, 1, 0, 0);
        GXSetCullMode(0);
        GXSetZMode(0, 7, 0);
        GXSetAlphaCompare(7, 0, 1, 7, 0);
        PSMTXIdentity(tex_mtx);
        GXLoadTexMtxImm(tex_mtx, 0x1E, 1);
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxDesc(0xD, 1);
        GXSetVtxAttrFmt(0, 9, 1, 3, 0);
        GXSetVtxAttrFmt(0, 0xD, 1, 4, 0);
        drawQuad(cam);
        GXSetCullMode(2);
    }
}

static void drawQuad(UsrCamObj* cam) {
    Mtx model;
    Mtx tmp;
    float tex_zero = 0.0f;
    float tex_one = 1.0f;
    const short halfW = screen_width / 2;
    const short halfH = screen_height / 2;
    const short negW = -halfW;
    const short negH = -halfH;

    PSMTXTrans(model, 0.0f, 0.0f, 0.0f);
    PSMTXConcat(cam->view, model, tmp);
    GXLoadPosMtxImm(tmp, 0);
    GXBegin(0x80, 0, 4);
    GXPosition3s16(halfW, halfH, 0);
    GXTexCoord2f32(tex_one, tex_zero);
    GXPosition3s16(halfW, negH, 0);
    GXTexCoord2f32(tex_one, tex_one);
    GXPosition3s16(negW, negH, 0);
    GXTexCoord2f32(tex_zero, tex_one);
    GXPosition3s16(negW, halfH, 0);
    GXTexCoord2f32(tex_zero, tex_zero);
}

static void setTevPrm(GXTexMapID map0, GXTexMapID map1) {
    GXSetNumTexGens(2);
    GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
    GXSetTexCoordGen2(1, 1, 4, 0x3C, 0, 0x7D);
    GXSetNumTevStages(4);
    GXSetTevOrder(0, 0, map1, 0xFF);
    GXSetTevColorIn(0, 0xF, 8, 0xE, 2);
    GXSetTevColorOp(0, 0, 0, 0, 0, 0);
    GXSetTevAlphaIn(0, 7, 4, 6, 1);
    GXSetTevAlphaOp(0, 1, 0, 0, 0, 0);
    GXSetTevKColorSel(0, 0xC);
    GXSetTevKAlphaSel(0, 0x1C);
    GXSetTevSwapMode(0, 0, 1);
    GXSetTevOrder(1, 1, map0, 0xFF);
    GXSetTevColorIn(1, 0xF, 8, 0xE, 0);
    GXSetTevColorOp(1, 0, 0, 1, 0, 0);
    GXSetTevAlphaIn(1, 7, 4, 6, 0);
    GXSetTevAlphaOp(1, 0, 0, 1, 0, 0);
    GXSetTevKColorSel(1, 0xD);
    GXSetTevKAlphaSel(1, 0x1D);
    GXSetTevSwapMode(1, 0, 0);
    GXSetTevOrder(2, 0, map1, 0xFF);
    GXSetTevColorIn(2, 0xF, 8, 0xE, 0);
    GXSetTevColorOp(2, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(2, 7, 4, 6, 0);
    GXSetTevAlphaOp(2, 1, 0, 0, 1, 0);
    GXSetTevKColorSel(2, 0xE);
    GXSetTevKAlphaSel(2, 0x1E);
    GXSetTevSwapMode(2, 0, 2);
    GXSetTevOrder(3, 0xFF, 0xFF, 0xFF);
    GXSetTevColorIn(3, 0, 1, 0xE, 0xF);
    GXSetTevColorOp(3, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(3, 7, 7, 7, 7);
    GXSetTevAlphaOp(3, 0, 0, 0, 1, 0);
    GXSetTevSwapMode(3, 0, 0);
    GXSetTevKColorSel(3, 0xF);
    GXColorS10 color_s10 = {-111, 0, -138, 68};
    GXSetTevColorS10(1, color_s10);
    GXColor color0 = {0x66, 0x00, 0xFF, 0x32};
    GXSetTevKColor(0, color0);
    GXColor color1 = {0x94, 0x00, 0x94, 0x94};
    GXSetTevKColor(1, color1);
    GXColor color2 = {0xCB, 0x00, 0x05, 0xCF};
    GXSetTevKColor(2, color2);
    GXColor color3 = {0x00, 0xFF, 0x00, 0x00};
    GXSetTevKColor(3, color3);
    GXSetTevSwapModeTable(0, 0, 1, 2, 3);
    GXSetTevSwapModeTable(1, 0, 3, 3, 3);
    GXSetTevSwapModeTable(2, 0, 0, 3, 0);
    GXSetNumChans(0);
    GXSetNumIndStages(0);
}

int gap_08_805108BC_sbss;
