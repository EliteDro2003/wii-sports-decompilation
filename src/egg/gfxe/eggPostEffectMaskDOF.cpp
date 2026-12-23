#include <egg/gfxe.h>

#include <nw4r/math.h>

#include <revolution/GX.h>
#include <revolution/MTX.h>

namespace EGG {

namespace {

const GXColor sCenterColor = {0, 255, 0, 255};
const GXColor sFarColor = {255, 0, 0, 0};
const GXColor sNearColor = {0, 0, 0, 0};

} // namespace

PostEffectMaskDOF::PostEffectMaskDOF()
    : mFlags(cFlag_RoundScale),
      unk24(0),
      mCenter(0.5f),
      mStart(0.0f),
      mEnd(1.0f),
      mTexCoordX(0.0f),
      mTexCoordY(0.0f),
      mWidth(0.1f),
      mMode(cMode_Fog) {

    mpGradation = new CpuTexture(64, 64, GX_TF_RGBA8);
    mpGradation->configure();
    mpGradation->alloc();

    mpTable = new CpuTexture(256, 4, GX_TF_RGBA8);
    mpTable->configure();
    mpTable->alloc();

    mpGradation->setWrapS(GX_CLAMP);
    mpGradation->setWrapT(GX_CLAMP);
    mpTable->setWrapS(GX_CLAMP);
    mpTable->setWrapT(GX_CLAMP);

    setUpGradation();
}

void PostEffectMaskDOF::setUpGradation() {
    mpGradation->fillGradationTable(
        CpuTexture::GRADATION_QUADRATIC_EASEOUT, 's', 0,
        mpGradation->getWidth() / 2, getCenterColor(), getNearColor(), false,
        false);

    mpGradation->fillGradationTable(
        CpuTexture::GRADATION_QUADRATIC, 's', mpGradation->getWidth() / 2,
        mpGradation->getWidth(), getNearColor(), getFarColor(), false, false);
}

void PostEffectMaskDOF::reset() {
    unk24 = 0;
    mBlendMode = cBlendMode_None;
}

void PostEffectMaskDOF::updateGradation() {
    int width = mpTable->getWidth();

    f32 start = mStart - mStart;
    f32 center = mCenter - mStart;
    f32 end = mEnd - mStart;

    for (int i = 0; i < width; i++) {
        f32 rate = 0.0f;
        f32 pos = static_cast<f32>(i) / (width - 1);
        GXColor c0, c1;

        if (pos >= end) {
            c0 = c1 = getFarColor();
        } else if (pos >= center) {
            rate = (pos - center) / (end - center);
            rate *= rate;
            rate *= rate;
            c0 = getNearColor();
            c1 = getFarColor();
        } else if (pos >= start) {
            rate = 1.0f - (pos - start) / (center - start);
            rate *= rate;
            rate *= rate;
            c0 = getNearColor();
            c1 = getCenterColor();
        } else {
            c0 = c1 = getCenterColor();
        }

        GXColor color;
        color.r = (1.0f - rate) * c0.r + rate * c1.r;
        color.g = (1.0f - rate) * c0.g + rate * c1.g;
        color.b = (1.0f - rate) * c0.b + rate * c1.b;
        color.a = (1.0f - rate) * c0.a + rate * c1.a;

        mpTable->setColor(i, 0, color);
        mpTable->setColor(i, 1, color);
        mpTable->setColor(i, 2, color);
        mpTable->setColor(i, 3, color);
    }

    mpTable->flush();
}

void PostEffectMaskDOF::draw(f32 w, f32 h) {
    if (!isVisible()) {
        return;
    }

    if (mFlags & cFlag_UpdateTable) {
        updateGradation();
    }

    setMaterialInternal();
    setVtxState();

    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);

    nw4r::math::MTX34 mtx;
    PSMTXScale(mtx, w * mScaleX, h * mScaleY, 1.0f);
    PSMTXTransApply(mtx, mtx, mOffsetX, mOffsetY, 0.0f);
    GXLoadPosMtxImm(mtx, GX_PNMTX0);

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition1x8(0);
    GXTexCoord1x8(0);
    GXTexCoord2f32(mTexCoordX, mTexCoordY);

    GXPosition1x8(1);
    GXTexCoord1x8(1);
    GXTexCoord2f32(mTexCoordX, mTexCoordY);

    GXPosition1x8(2);
    GXTexCoord1x8(2);
    GXTexCoord2f32(mTexCoordX, mTexCoordY);

    GXPosition1x8(3);
    GXTexCoord1x8(3);
    GXTexCoord2f32(mTexCoordX, mTexCoordY);
    GXEnd();

    GXSetTexCoordScaleManually(GX_TEXCOORD1, GX_FALSE, 64, 0);
    GXSetTexCoordCylWrap(GX_TEXCOORD1, GX_FALSE, GX_FALSE);
}

// NOTE: The linker stripped this function. Only the text of its assertions is
// left in the game, so the name and the rest of the body are guesses.
void PostEffectMaskDOF::loadDstScreen() {
    EGG_ASSERT(getCapTexture());
    EGG_ASSERT(m_pDstScreen);
    m_pDstScreen->load(m_pDstScreen->getLoadMap());
}

void PostEffectMaskDOF::setMaterialInternal() {
#line 398
    EGG_ASSERT(getCapTexture());
    loadTextureInternal();

    setMatColorChannel();

    GXSetNumTexGens(3);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY);
    GXSetTexCoordGen(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);

    GXSetNumIndStages(1);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD0,
                     getCapTexture()->getLoadMap());
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);

    CpuTexture* pTexture = mpGradation;

    switch (mMode) {
    case cMode_Linear: {
        GXSetNumTevStages(2);
        GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE,
                              GX_CH_ALPHA);

        GXSetTevDirect(GX_TEVSTAGE0);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD1, GX_TEXMAP2, GX_COLOR_NULL);

        GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);
        GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD_NULL, GX_TEXMAP2,
                      GX_COLOR_NULL);
        GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO,
                        GX_CC_TEXC);
        GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                        GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO,
                        GX_CA_TEXA);
        GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                        GX_TRUE, GX_TEVPREV);
        GXSetTevIndirect(GX_TEVSTAGE1, GX_INDTEXSTAGE0, GX_ITF_8, GX_ITB_NONE,
                         GX_ITM_0, GX_ITW_0, GX_ITW_0, GX_TRUE, GX_FALSE,
                         GX_ITBA_OFF);

        f32 range = mEnd - mStart;

        s32 scale_exp = -2;
        f32 scale = 1.0f / range;
        f32 width = 64.0f;

        while (scale > 1023.0f / 1024.0f) {
            scale *= 0.5f;
            scale_exp++;
            width *= 2.0f;
        }

        while (0.0f < scale && scale < 0.5f) {
            scale *= 2.0f;
            scale_exp--;
            width *= 0.5f;
        }

        if (mFlags & cFlag_RoundScale) {
            scale = static_cast<int>(128.0f * scale) / 128.0f;
        }

#line 484
        EGG_ASSERT(-17 <= scale_exp && scale_exp <= 46);

        f32 mtx[2][3];
        mtx[0][0] = scale / 256.0f;
        mtx[0][1] = scale;
        mtx[0][2] = 0.0f;
        mtx[1][0] = mtx[1][1] = mtx[1][2] = 0.0f;
        GXSetIndTexMtx(GX_ITM_0, mtx, scale_exp);

        mTexCoordX = 32.0f / width + -(mCenter * scale);
        mTexCoordY = 0.0f;

        GXSetTexCoordScaleManually(GX_TEXCOORD1, GX_TRUE, width, 0);
        GXSetTexCoordCylWrap(GX_TEXCOORD1, GX_FALSE, GX_FALSE);
        break;
    }

    case cMode_Table: {
        pTexture = mpTable;

        GXSetNumTevStages(2);
        GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE,
                              GX_CH_ALPHA);

        GXSetTevDirect(GX_TEVSTAGE0);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD1, GX_TEXMAP2, GX_COLOR_NULL);

        GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);
        GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD_NULL, GX_TEXMAP2,
                      GX_COLOR_NULL);
        GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO,
                        GX_CC_TEXC);
        GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                        GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO,
                        GX_CA_TEXA);
        GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                        GX_TRUE, GX_TEVPREV);
        GXSetTevIndirect(GX_TEVSTAGE1, GX_INDTEXSTAGE0, GX_ITF_8, GX_ITB_NONE,
                         GX_ITM_0, GX_ITW_0, GX_ITW_0, GX_TRUE, GX_FALSE,
                         GX_ITBA_OFF);

        f32 mtx[2][3] = {{1.0f / 512.0f, 1.0f / 2.0f, 0.0f},
                         {0.0f, 0.0f, 0.0f}};
        GXSetIndTexMtx(GX_ITM_0, mtx, 1);

        mTexCoordX = -mStart;
        mTexCoordY = 0.0f;
        break;
    }

    case cMode_Fog: {
        GXSetNumTevStages(1);
        GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE,
                              GX_CH_ALPHA);

        GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP2,
                      GX_COLOR_NULL);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO,
                        GX_CC_TEXC);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                        GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO,
                        GX_CA_TEXA);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                        GX_TRUE, GX_TEVPREV);
        GXSetTevIndirect(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_ITF_8, GX_ITB_NONE,
                         GX_ITM_0, GX_ITW_0, GX_ITW_0, GX_FALSE, GX_FALSE,
                         GX_ITBA_OFF);

        f32 mtx[2][3] = {{0.0f, 1.0f / 2.0f, 0.0f}, {0.0f, 0.0f, 0.0f}};
        GXSetIndTexMtx(GX_ITM_0, mtx, -1);

        mTexCoordX = 0.0f;
        mTexCoordY = 0.0f;
        break;
    }

    case cMode_Center: {
        GXSetNumTevStages(2);
        GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE,
                              GX_CH_ALPHA);

        GXSetTevDirect(GX_TEVSTAGE0);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD1, GX_TEXMAP2, GX_COLOR_NULL);

        GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);
        GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD_NULL, GX_TEXMAP2,
                      GX_COLOR_NULL);
        GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO,
                        GX_CC_TEXC);
        GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                        GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO,
                        GX_CA_TEXA);
        GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                        GX_TRUE, GX_TEVPREV);
        GXSetTevIndirect(GX_TEVSTAGE1, GX_INDTEXSTAGE0, GX_ITF_8, GX_ITB_NONE,
                         GX_ITM_0, GX_ITW_0, GX_ITW_0, GX_TRUE, GX_FALSE,
                         GX_ITBA_OFF);

        f32 range = mWidth;

        s32 scale_exp = -2;
        f32 scale = 1.0f / range;
        f32 width = 64.0f;

        while (scale > 1023.0f / 1024.0f) {
            scale *= 0.5f;
            scale_exp++;
            width *= 2.0f;
        }

        while (0.0f < scale && scale < 0.5f) {
            scale *= 2.0f;
            scale_exp--;
            width *= 0.5f;
        }

        if (mFlags & cFlag_RoundScale) {
            scale = static_cast<int>(128.0f * scale) / 128.0f;
        }

#line 661
        EGG_ASSERT(-17 <= scale_exp && scale_exp <= 46);

        f32 mtx[2][3];
        mtx[0][0] = scale / 256.0f;
        mtx[0][1] = scale;
        mtx[0][2] = 0.0f;
        mtx[1][0] = scale / 256.0f;
        mtx[1][1] = scale;
        mtx[1][2] = 0.0f;
        GXSetIndTexMtx(GX_ITM_0, mtx, scale_exp);

        mTexCoordX = -mCenter;
        mTexCoordY = -mCenter - mWidth;
        break;
    }
    }

    pTexture->load(GX_TEXMAP2);
    setMatPE();
}

const GXColor& PostEffectMaskDOF::getCenterColor() {
    return sCenterColor;
}

const GXColor& PostEffectMaskDOF::getFarColor() {
    return sFarColor;
}

const GXColor& PostEffectMaskDOF::getNearColor() {
    return sNearColor;
}

} // namespace EGG
