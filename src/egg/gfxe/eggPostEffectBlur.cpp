#include <egg/gfxe.h>
#include <egg/math.h>

#include <nw4r/math.h>

#include <revolution/GX.h>

namespace EGG {
using namespace nw4r;

PostEffectBlur::PostEffectBlur() {}

void PostEffectBlur::reset() {
    BlurData* pData = mBlurData;
    for (int i = 0; i < CIRCLE_MAX; i++, pData++) {
        pData->reset();
    }

    mNumBlurData = 1;
    mColorScale = 1.0f;
    WORD_0x24 = 0;
}

void PostEffectBlur::draw(f32 width, f32 height) {
    if (isVisible()) {
        loadTextureInternal();
        setMatColorChannel();
        setMatInd();
        setMatPE();
        setVtxState();

        for (u8 i = 0; i < mNumBlurData; i++) {
            int end = (mBlurData[i].BYTE_0x0 - 1) / 8;
            for (u8 j = 0; j <= end; j++) {
                drawBlurPass(i, j);
                drawScreenInternal(mOffsetX, mOffsetY, width * mScaleX,
                                   height * mScaleY);
                DrawGX::SetBlendMode(DrawGX::BLEND_ADD);
            }
        }
    }
}

void PostEffectBlur::drawBlurPass(u8 idx, u8 pass) {
    BlurData* pData = &mBlurData[idx];

    int start = pass * 8;
    u8 num = pData->BYTE_0x0 - static_cast<u8>(pass * 8);
    if (num > 8) {
        num = 8;
    }

    f32 texelW = 1.0f / mpCapTexture->getWidth();
    f32 texelH = 1.0f / mpCapTexture->getHeight();

    GXSetNumTexGens(num);

    for (int i = 0; i < num; i++) {
        u32 texMtx = GXUtility::getTexMtxID(i);
        GXSetTexCoordGen(static_cast<GXTexCoordID>(i), GX_TG_MTX2x4, GX_TG_TEX0,
                         texMtx);

        f32 circleSin, circleCos;
        math::SinCosFIdx(
            &circleSin, &circleCos,
            NW4R_MATH_RAD_TO_FIDX(
                2.0f * NW4R_MATH_PI *
                (pData->FLOAT_0x8 +
                 static_cast<f32>(start) / pData->BYTE_0x0)));

        f32 tx = texelW * (circleCos * pData->mRadius);
        f32 ty = texelH * (circleSin * pData->mRadius);

        f32 scale = 1.0f;
        f32 angle = 0.0f;
        nw4r::math::VEC3 center(0.0f, 0.0f, 0.0f);

        f32 sin, cos;
        math::SinCosRad(&sin, &cos, angle);

        f32 c = scale * cos;
        f32 s = scale * sin;

        f32 mtx[2][4] = {0.0f};
        mtx[0][0] = c;
        mtx[0][1] = -s;
        mtx[0][2] = tx + (center.x + (-c * center.x + s * center.y));

        mtx[1][0] = s;
        mtx[1][1] = c;
        mtx[1][2] = ty + (center.y + (-s * center.x - c * center.y));

        GXLoadTexMtxImm(mtx, texMtx, GX_MTX_2x4);
        start++;
    }

    GXColor color;
    scaleRGBA(&color, pData->mColor, mColorScale, true);
    GXSetTevKColor(GX_KCOLOR0, color);

    GXTevColorArg colorD = WORD_0x24 == 0 ? GX_CC_ZERO : GX_CC_ONE;
    GXTevAlphaArg alphaD = WORD_0x24 == 0 ? GX_CA_ZERO : GX_CA_KONST;

    GXSetNumTevStages(num);

    for (int i = 0; i < num; i++) {
        GXTevStageID stage = static_cast<GXTevStageID>(i);

        GXSetTevDirect(stage);
        GXSetTevSwapMode(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);

        GXTevColorArg stageColorD = i > 0 ? GX_CC_CPREV : colorD;
        GXTevAlphaArg stageAlphaD = i > 0 ? GX_CA_APREV : alphaD;

        GXSetTevKColorSel(stage, GX_TEV_KCSEL_K0);
        GXSetTevKAlphaSel(stage, GX_TEV_KASEL_K0_A);
        GXSetTevOrder(stage, static_cast<GXTexCoordID>(i),
                      mpCapTexture->getLoadMap(), GX_COLOR_NULL);

        if (WORD_0x24 == 0) {
            GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST,
                            stageColorD);
            GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST,
                            stageAlphaD);
        } else {
            GXSetTevColorIn(stage, GX_CC_KONST, GX_CC_ZERO, GX_CC_TEXC,
                            stageColorD);
            GXSetTevAlphaIn(stage, GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA,
                            stageAlphaD);
        }

        GXSetTevColorOp(stage, static_cast<GXTevOp>(WORD_0x24), GX_TB_ZERO,
                        static_cast<GXTevScale>(pData->WORD_0x10), GX_TRUE,
                        GX_TEVPREV);
        GXSetTevAlphaOp(stage, static_cast<GXTevOp>(WORD_0x24), GX_TB_ZERO,
                        static_cast<GXTevScale>(pData->WORD_0x10), GX_TRUE,
                        GX_TEVPREV);
    }
}

} // namespace EGG
