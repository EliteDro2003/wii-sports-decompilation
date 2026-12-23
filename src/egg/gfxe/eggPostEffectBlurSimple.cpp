#include <egg/gfxe.h>

#include <nw4r/math.h>

#include <revolution/GX.h>

namespace EGG {

PostEffectBlurSimple::PostEffectBlurSimple() {}

void PostEffectBlurSimple::reset() {
    mOffset = 1.0f;
    mAlpha = 128;
    mTevScale = GX_CS_SCALE_4;
    mColor = (GXColor){255, 255, 255, 255};
    mUseMask = true;
    mBlendMode = cBlendMode_AddAlpha;
}

void PostEffectBlurSimple::setMaterialInternal() {
    loadTextureInternal();
    setMatColorChannel();
    setMatInd();

    u8 stageNum = !mUseMask + 2;

    GXSetNumTexGens(stageNum);
    GXSetTexCoordGen(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);

    f32 offset = mOffset / mpCapTexture->getWidth();

    for (int i = 0; i < 2; i++) {
        u32 texMtx = GXUtility::getTexMtxID(i);

        f32 mtx[2][4];
        f32 tx = offset * (2.0f * i - 1.0f);
        f32 ty = 0.0f;
        f32 scale = 1.0f;
        f32 angle = 0.0f;
        nw4r::math::VEC3 center(0.0f, 0.0f, 0.0f);

        f32 sin, cos;
        nw4r::math::SinCosRad(&sin, &cos, angle);

        f32 c = scale * cos;
        f32 s = scale * sin;

        mtx[0][0] = c;
        mtx[0][1] = -s;
        mtx[0][2] = tx + (center.x + (-c * center.x + s * center.y));

        mtx[1][0] = s;
        mtx[1][1] = c;
        mtx[1][2] = ty + (center.y + (-s * center.x - c * center.y));

        mtx[0][3] = mtx[1][3] = 0.0f;

        GXSetTexCoordGen(static_cast<GXTexCoordID>(i), GX_TG_MTX2x4, GX_TG_TEX0,
                         texMtx);
        GXLoadTexMtxImm(mtx, texMtx, GX_MTX_2x4);
    }

    GXColor color = {0, 0, 0, 0};
    color.a = mAlpha;

    GXSetNumTevStages(stageNum);
    GXSetTevKColor(GX_KCOLOR0, color);

    for (int i = 0; i < stageNum; i++) {
        GXSetTevDirect(static_cast<GXTevStageID>(i));
        GXSetTevKColorSel(static_cast<GXTevStageID>(i), GX_TEV_KCSEL_K0);
        GXSetTevKAlphaSel(static_cast<GXTevStageID>(i), GX_TEV_KASEL_K0_A);

        if (i < 2) {
            GXSetTevOrder(static_cast<GXTevStageID>(i),
                          static_cast<GXTexCoordID>(i),
                          mpCapTexture->getLoadMap(), GX_COLOR_NULL);
        } else {
            GXSetTevOrder(static_cast<GXTevStageID>(i), GX_TEXCOORD2,
                          mpCapTexture->getLoadMap(), GX_COLOR_NULL);
        }

        GXSetTevSwapMode(static_cast<GXTevStageID>(i), GX_TEV_SWAP0,
                         GX_TEV_SWAP0);

        switch (i) {
        case 0: {
            // Color = Tex.RGB
            GXSetTevColorIn(static_cast<GXTevStageID>(i), GX_CC_ZERO,
                            GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
            GXSetTevAlphaIn(static_cast<GXTevStageID>(i), GX_CA_ZERO,
                            GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);

            GXSetTevColorOp(static_cast<GXTevStageID>(i), GX_TEV_ADD,
                            GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaOp(static_cast<GXTevStageID>(i), GX_TEV_ADD,
                            GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            break;
        }

        case 1: {
            // Color = Lerp(Color, Tex.RGB, 0.5) * mTevScale
            GXSetTevColorIn(static_cast<GXTevStageID>(i), GX_CC_CPREV,
                            GX_CC_TEXC, GX_CC_HALF, GX_CC_ZERO);
            GXSetTevAlphaIn(static_cast<GXTevStageID>(i), GX_CA_ZERO,
                            GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);

            GXSetTevColorOp(static_cast<GXTevStageID>(i), GX_TEV_ADD,
                            GX_TB_ZERO, mTevScale, GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaOp(static_cast<GXTevStageID>(i), GX_TEV_ADD,
                            GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            break;
        }

        case 2: {
            // Color = Lerp(Tex.RGB, Color, Color.A)
            GXSetTevColorIn(static_cast<GXTevStageID>(i), GX_CC_TEXC,
                            GX_CC_CPREV, GX_CC_APREV, GX_CC_ZERO);
            GXSetTevAlphaIn(static_cast<GXTevStageID>(i), GX_CA_ZERO,
                            GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);

            GXSetTevColorOp(static_cast<GXTevStageID>(i), GX_TEV_ADD,
                            GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaOp(static_cast<GXTevStageID>(i), GX_TEV_ADD,
                            GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            break;
        }
        }
    }

    setMatPE();
}

} // namespace EGG
