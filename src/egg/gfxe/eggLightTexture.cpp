#include <egg/core.h>
#include <egg/gfxe/eggDrawGX.h>
#include <egg/gfxe/eggLightManager.h>
#include <egg/gfxe/eggLightObject.h>
#include <egg/gfxe/eggLightTexture.h>
#include <egg/gfxe/eggLightTextureManager.h>
#include <egg/gfxe/eggStateGX.h>
#include <egg/prim.h>

#include <nw4r/math.h>
#include <nw4r/ut.h>

#include <revolution/GX.h>
#include <revolution/MTX.h>

#include <cstring>

namespace EGG {

u16 LightTexture::sTextureSize = 32;
template <> const char* IBinary<LightTexture>::spExtension = "bltex";
CpuTexture* LightTexture::spPatternSet[cPttrn_Max];

u16 LightTexture::sDrawWidth;
u16 LightTexture::sDrawHeight;
u16 LightTexture::sDrawPosX;
u16 LightTexture::sDrawPosY;
u16 LightTexture::sTexWidth;
u16 LightTexture::sTexHeight;
u16 LightTexture::sDrawNumX;
u16 LightTexture::sDrawNumY;
CpuTexture* LightTexture::spNormalEnvironment;

namespace {

// NOTE: The names in this namespace are guesses.
const GXTevColorArg TEV_COLOR_ARGS[] = {GX_CC_C0, GX_CC_C1, GX_CC_C2};

const GXTevKColorSel TEV_KCOLOR_SELS[] = {GX_TEV_KCSEL_K0, GX_TEV_KCSEL_K1,
                                          GX_TEV_KCSEL_K2};

const GXIndTexMtxID IND_TEX_MTX_IDS[] = {GX_ITM_0, GX_ITM_1, GX_ITM_2,
                                         GX_ITM_OFF};

/**
 * @brief Draws a square that covers one texture
 */
inline void DrawTextureQuad(f32 s, f32 t) {
    f32 size = 0.99f;

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    {
        GXPosition1x8(0);
        GXTexCoord2f32(s, t);

        GXPosition1x8(1);
        GXTexCoord2f32(s, t - size);

        GXPosition1x8(2);
        GXTexCoord2f32(s + size, t - size);

        GXPosition1x8(3);
        GXTexCoord2f32(s + size, t);
    }
    GXEnd();
}

/**
 * @brief Sets the bright and the dark color of a light's TEV stage
 */
inline void SetStageColor(int stage, const GXColor& rColor,
                          const GXColor& rDarkColor) {
    GXSetTevColor(static_cast<GXTevRegID>(stage + 1), rColor);
    GXSetTevKColor(static_cast<GXTevKColorID>(stage), rDarkColor);
}

} // namespace

inline void LightTexture::drawTexture() const {
    f32 s = mDrawType == cDrawType_IndirectCenter ? 0.5f : 0.0f;
    f32 t = mDrawType == cDrawType_IndirectCenter ? 0.5f : 0.0f;
    DrawTextureQuad(s, t);
}

void LightTexture::setMaterialAmbient(const GXColor& rColor) {
    GXSetNumTexGens(0);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetNumIndStages(0);

    GXSetNumTevStages(1);
    GXSetTevDirect(GX_TEVSTAGE0);
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE,
                          GX_CH_ALPHA);
    GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL,
                  GX_COLOR_NULL);

    GXSetTevKColor(GX_KCOLOR0, rColor);
    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_K0);

    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_KONST, GX_CC_ZERO, GX_CC_ZERO,
                    GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                    GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_KONST, GX_CA_ZERO, GX_CA_ZERO,
                    GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                    GX_TRUE, GX_TEVPREV);

    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
}

void LightTexture::setMaterialIndirect() {
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);

    GXSetNumIndStages(1);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD0, GX_TEXMAP0);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);

    GXSetNumTevStages(3);
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE,
                          GX_CH_ALPHA);

    for (int i = 0; i < 3; i++) {
        GXTevStageID stage = static_cast<GXTevStageID>(i);
        GXTevColorArg prev = i == 0 ? GX_CC_ZERO : GX_CC_CPREV;

        GXSetTevSwapMode(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
        GXSetTevOrder(stage, GX_TEXCOORD_NULL, static_cast<GXTexMapID>(i + 1),
                      GX_COLOR_NULL);
        GXSetTevKColorSel(stage, TEV_KCOLOR_SELS[i]);

        GXSetTevColorIn(stage, GX_CC_KONST, TEV_COLOR_ARGS[i], GX_CC_TEXC,
                        prev);
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                        GX_TEVPREV);
        GXSetTevAlphaIn(stage, GX_CA_KONST, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
        GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                        GX_TEVPREV);

        GXSetTevIndirect(stage, GX_INDTEXSTAGE0, GX_ITF_8, GX_ITB_STU,
                         IND_TEX_MTX_IDS[i], GX_ITW_0, GX_ITW_0, GX_FALSE,
                         GX_FALSE, GX_ITBA_OFF);
    }

    GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_CLEAR);
}

void LightTexture::setMaterialTexMtx() {
    GXSetNumTexGens(2);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
    GXSetNumIndStages(0);

    GXSetNumTevStages(2);
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE,
                          GX_CH_ALPHA);

    for (int i = 0; i < 2; i++) {
        GXTevStageID stage = static_cast<GXTevStageID>(i);
        GXTevColorArg prev = i == 0 ? GX_CC_ZERO : GX_CC_CPREV;

        GXSetTevOrder(stage, static_cast<GXTexCoordID>(i),
                      static_cast<GXTexMapID>(i), GX_COLOR_NULL);
        GXSetTevKColorSel(stage, TEV_KCOLOR_SELS[i]);

        GXSetTevColorIn(stage, GX_CC_KONST, TEV_COLOR_ARGS[i], GX_CC_TEXC,
                        prev);
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                        GX_TEVPREV);
        GXSetTevAlphaIn(stage, GX_CA_KONST, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
        GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                        GX_TEVPREV);
        GXSetTevDirect(stage);
    }

    GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_CLEAR);
}

void LightTexture::initialize(u16 textureSize, Heap* pHeap) {
    if (pHeap == NULL) {
        pHeap = Heap::getCurrentHeap();
    }

    sTextureSize = textureSize;

    for (int i = 0; i < cPttrn_Max; i++) {
        static const CpuTexture::EGradationKind GRADATION_KINDS[cPttrn_Max] = {
            CpuTexture::GRADATION_LINEAR,
            CpuTexture::GRADATION_LINEAR,
            CpuTexture::GRADATION_LINEAR,
            CpuTexture::GRADATION_QUADRATIC,
            CpuTexture::GRADATION_CUBIC,
            CpuTexture::GRADATION_QUARTIC,
            CpuTexture::GRADATION_QUINTIC,
            CpuTexture::GRADATION_LINEAR,
            CpuTexture::GRADATION_QUADRATIC_EASEOUT,
            CpuTexture::GRADATION_QUADRATIC_EASEOUT,
        };

        spPatternSet[i] = new (pHeap, 4) CpuTexture(64, 4, GX_TF_I8);
        CpuTexture* pTexture = spPatternSet[i];
        pTexture->configure();
        pTexture->setWrapS(GX_REPEAT);
        pTexture->setWrapT(GX_REPEAT);

        int start = 32;
        int goal = 64;

        switch (i) {
        case cPttrn_LinearWide:
            start = 0;
            break;

        case cPttrn_LinearHalf:
            start = 16;
            break;

        case cPttrn_LinearShift0:
            start = 4;
            goal = 36;
            break;

        case cPttrn_QuadraticEaseOut0:
            start = 10;
            goal = 42;
            break;

        case cPttrn_QuadraticEaseOut1:
            start = 13;
            goal = 45;
            break;
        }

        pTexture->alloc();
        pTexture->fillGradationTable(GRADATION_KINDS[i], 's', start + 1,
                                     goal - 1, DrawGX::BLACK, DrawGX::WHITE,
                                     true, true);
    }

    spNormalEnvironment =
        new (pHeap, 4) CpuTexture(sTextureSize, sTextureSize, GX_TF_RGBA8);
    spNormalEnvironment->configure();
    spNormalEnvironment->alloc();
    spNormalEnvironment->fillNormalMapSphere();
    spNormalEnvironment->setWrapS(GX_REPEAT);
    spNormalEnvironment->setWrapT(GX_REPEAT);
}

LightTexture::LightTexture(u16 index, const char* name,
                           const LightTextureManager* pManager)
    : CapTexture(sTextureSize, sTextureSize, GX_TF_RGBA8),
      mLightNum(pManager->getLightObjectMax()),
      unk34(0.0f, 0.0f, 0.0f),
      mLightMaskLow(0),
      mLightMaskHigh(0),
      mDrawType(cDrawType_Indirect),
      mpEffectScale(NULL),
      mpPttrn(NULL),
      mpManager(pManager) {
#line 338
    EGG_ASSERT(mLightNum > 0);
#line 339
    EGG_ASSERT(name);

    u32 len = std::strlen(name);
    if (len >= MAX_NAME_LEN - 1) {
        len = MAX_NAME_LEN - 2;
    }

    for (int i = 0; i < len; i++) {
        mName[i] = name[i];
    }
    mName[len] = '\0';

    mIndex = index;

    if (getWidth() == 256) {
        mLod = 1;
    } else if (getWidth() == 128) {
        mLod = 0;
    } else if (getWidth() == 64) {
        mLod = -1;
    } else if (getWidth() == 32) {
        mLod = -2;
    } else if (getWidth() == 16) {
        mLod = -3;
    } else if (getWidth() == 8) {
        mLod = -4;
    } else if (getWidth() == 4) {
        mLod = -5;
    }

    mSetting.mStatus = cDrawStatus_None;

    mpEffectScale = new f32[mLightNum];
#line 388
    EGG_ASSERT(mpEffectScale != NULL);

    mpPttrn = new Pttrn[mLightNum];
#line 390
    EGG_ASSERT(mpPttrn != NULL);

    for (int i = 0; i < mLightNum; i++) {
        mpPttrn[i] = cPttrn_Linear;
        mpEffectScale[i] = 1.0f;
    }
}

LightTexture::~LightTexture() {
    if (mpEffectScale != NULL) {
        delete mpEffectScale;
    }

    if (mpPttrn != NULL) {
        delete mpPttrn;
    }
}

void LightTexture::configure() {
    CapTexture::configure();
    allocWithHeaderDebug();

    setWrapS(GX_CLAMP);
    setWrapT(GX_CLAMP);
    disablePixModeSync();
}

void LightTexture::initDrawSetting(u16 posX, u16 posY, u16 width, u16 height) {
    Mtx44 proj;
    C_MTXOrtho(proj, height, 0.0f, 0.0f, width, 0.0f, 1.0f);
    StateGX::GXSetProjection_(proj, GX_ORTHOGRAPHIC);
    StateGX::GXSetViewport_(posX, posY, width, height, 0.0f, 1.0f);
    StateGX::GXSetScissor_(posX, posY, width, height);
    StateGX::GXSetScissorBoxOffset_(0, 0);

    static const s16 QUAD_POSITIONS[4][3] ALIGN(32) = {
        {0, 0, 0}, {0, 1, 0}, {1, 1, 0}, {1, 0, 0}};

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetArray(GX_VA_POS, QUAD_POSITIONS, sizeof(QUAD_POSITIONS[0]));
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);

    sDrawWidth = width;
    sDrawHeight = height;
    sDrawPosX = posX;
    sDrawPosY = posY;
    sTexWidth = sTextureSize;
    sTexHeight = sTextureSize;
    sDrawNumX = sDrawWidth / sTexWidth;
    sDrawNumY = sDrawHeight / sTexHeight;

    GXSetNumChans(1);
    GXSetCullMode(GX_CULL_BACK);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL,
                  GX_DF_SIGN, GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL,
                  GX_DF_NONE, GX_AF_NONE);

    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
}

void LightTexture::getDrawSetting(u16* posX, u16* posY, u16* width, u16* height,
                                  u16 texNum) {
#line 498
    EGG_ASSERT(posX);
#line 499
    EGG_ASSERT(posY);
#line 500
    EGG_ASSERT(width);
#line 501
    EGG_ASSERT(height);

    *posX = sDrawPosX;
    *posY = sDrawPosY;

    u16 row = texNum / (sDrawNumX + 1);
    u16 column = texNum - row * sDrawNumX;

    *width = column * sTexWidth;
    *height = (row + 1) * sTexHeight;
}

void LightTexture::draw() {
    beginDraw(mpManager->getLightManager()->GetBaseColor());

    for (int i = 0; i < mpManager->getLightObjectMax(); i++) {
        const LightObject* pLight = mpManager->getLightObject(i);

        if (pLight == NULL) {
            break;
        }

        addLight(*pLight);
    }

    endDraw();
}

void LightTexture::beginDraw(const GXColor& rAmbColor) {
#line 545
    EGG_ASSERT(mSetting.mStatus == cDrawStatus_None);
#line 546
    EGG_ASSERT(getBuffer());
#line 547
    EGG_ASSERT_MSG(sTexWidth == getWidth() && sTexHeight == getHeight(), "This map can't write this setting!!");

    mSetting.mLightNum = 0;
    mSetting.mStatus = cDrawStatus_Drawing;

    mSetting.mPosY = mIndex / sDrawNumX;
    mSetting.mPosX = sTexWidth * (mIndex - mSetting.mPosY * sDrawNumX);
    mSetting.mPosY = mSetting.mPosY * sTexHeight;

    nw4r::math::MTX34 mtx;
    PSMTXIdentity(mtx);
    GXLoadTexMtxImm(mtx, GX_TEXMTX0, GX_MTX_2x4);

    PSMTXScale(mtx, sTexWidth, sTexHeight, 1.0f);
    mtx._03 = mSetting.mPosX;
    mtx._13 = sDrawHeight - (mSetting.mPosY + sTexHeight);
    GXSetCurrentMtx(GX_PNMTX0);
    GXLoadPosMtxImm(mtx, GX_PNMTX0);

    setMaterialAmbient(rAmbColor);

    f32 s = 0.0f;
    f32 t = 0.0f;
    DrawTextureQuad(s, t);

    switch (mDrawType) {
    case cDrawType_Indirect:
    case cDrawType_IndirectCenter: {
#line 579
        EGG_ASSERT(getNormalEnvironment());
        getNormalEnvironment()->load(GX_TEXMAP0);
        setMaterialIndirect();
        break;
    }

    case cDrawType_TexMtx: {
        setMaterialTexMtx();
        break;
    }
    }

    switch (mDrawType) {
    case cDrawType_Indirect:
    case cDrawType_IndirectCenter: {
        mSetting.mStageNum = 3;
        mSetting.mFirstMap = GX_TEXMAP1;
        break;
    }

    case cDrawType_TexMtx: {
        mSetting.mStageNum = 2;
        mSetting.mFirstMap = GX_TEXMAP0;
        break;
    }
    }
}

void LightTexture::addLight(const LightObject& rLight) {
#line 665
    EGG_ASSERT(mSetting.mStatus == cDrawStatus_Drawing);

    if (!rLight.IsEnable() || !rLight.IsEnableTexture() ||
        !(1 << rLight.GetIndex() & getLightMask()) ||
        (mSetting.mLightNum >= 2 && getDrawType() == cDrawType_TexMtx)) {
        return;
    }

    nw4r::math::VEC3 dir;
    GXColor color;
    rLight.CalcFinalDirColor(*this, &dir, &color);

    int stage = mSetting.mLightNum % mSetting.mStageNum;

    if (mSetting.mLightNum == mSetting.mStageNum) {
        GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_CLEAR);
    }

    getPttrnTexture(mpPttrn[rLight.GetIndex()])
        ->load(static_cast<GXTexMapID>(mSetting.mFirstMap + stage));

    GXColor dark;
    dark.r = rLight.GetDarkColor().r * rLight.GetIntensity();
    dark.g = rLight.GetDarkColor().g * rLight.GetIntensity();
    dark.b = rLight.GetDarkColor().b * rLight.GetIntensity();
    dark.a = rLight.GetDarkColor().a;

    SetStageColor(stage, color, dark);

    switch (mDrawType) {
    case cDrawType_Indirect:
    case cDrawType_IndirectCenter: {
        f32 mtx[2][3];
        mtx[0][0] = 0.484375f * -dir.x;
        mtx[0][1] = 0.484375f * -dir.y;
        mtx[0][2] = 0.484375f * -dir.z;
        mtx[1][0] = 0.0f;
        mtx[1][1] = 0.0f;
        mtx[1][2] = 0.0f;

        GXSetIndTexMtx(IND_TEX_MTX_IDS[stage], mtx, -1);
        break;
    }

    case cDrawType_TexMtx: {
        break;
    }
    }

    if (stage == mSetting.mStageNum - 1) {
        drawTexture();
    }

    mSetting.mLightNum++;
}

void LightTexture::endDraw() {
#line 734
    EGG_ASSERT(mSetting.mStatus == cDrawStatus_Drawing);

    int stage = mSetting.mLightNum % mSetting.mStageNum;

    if (stage > 0) {
        GXColor color;
        color.r = color.g = color.b = 0;
        color.a = 255;

        for (; stage < mSetting.mStageNum; stage++) {
            SetStageColor(stage, color, color);
        }

        drawTexture();
    }

    mSetting.mStatus = cDrawStatus_Done;
}

void LightTexture::capture(bool clear) {
    if (mSetting.mStatus != cDrawStatus_Done) {
        return;
    }

    if (clear) {
        enableColorUpdate();
        enableAlphaUpdate();
        setClearColor(StateGX::getEfbClearColor());
    } else {
        disableColorUpdate();
        disableAlphaUpdate();
    }

    CapTexture::capture(sDrawPosX + mSetting.mPosX, sDrawPosY + mSetting.mPosY,
                        false, -1);
    mSetting.mStatus = cDrawStatus_None;
}

const char* LightTexture::GetBinaryType() const {
    return "LTEX";
}

void LightTexture::SetBinaryInner(const Bin& rBin) {
    switch (rBin.header.version) {
    case 0: {
        mDrawType = static_cast<DrawType>(rBin.data.drawType);
        setLightMask(rBin.data.lightMask);

        int lightNum = rBin.data.lightNum > mLightNum ? mLightNum
                                                      : rBin.data.lightNum;

        const BinData::Light* pLights = rBin.data.lights;
        for (int i = 0; i < lightNum; i++) {
            setEffectScale(i, pLights[i].effectScale);
            setPttrn(i, static_cast<Pttrn>(pLights[i].pttrn));
        }
        break;
    }
    }
}

void LightTexture::GetBinaryInner(Bin* pBin) const {
    pBin->header.version = 0;
    pBin->data.drawType = mDrawType;
    pBin->data.lightNum = mLightNum;
    std::strcpy(pBin->data.name, mName);
    pBin->data.lightMask = getLightMask();

    BinData::Light* pLights = pBin->data.lights;
    for (int i = 0; i < mLightNum; i++) {
        pLights[i].effectScale = getEffectScale(i);
        pLights[i].pttrn = getPttrn(i);
    }
}

} // namespace EGG
