#include <egg/gfxe.h>

#include <revolution/GX.h>

namespace EGG {

PostEffectBlurGather::PostEffectBlurGather() {}

void PostEffectBlurGather::reset() {
    BlurGatherData* pData = mBlurGatherData;
    for (int i = 0; i < eCnstBlurGather_Max; i++, pData++) {
        pData->reset();
    }

    mNumBlurGatherData = 1;
    mFlags = 0x1;
    FLOAT_0x24 = 0.5f;
}

void PostEffectBlurGather::setMaterialInternal() {
    u8 useCapture = textureReady();
    int stageNum = mNumBlurGatherData + useCapture * 2;

    setMatColorChannel();

    u8 texNum = mNumBlurGatherData + useCapture;
    GXSetNumTexGens(texNum);

    for (int i = 0; i < texNum; i++) {
        GXSetTexCoordGen(static_cast<GXTexCoordID>(i), GX_TG_MTX2x4, GX_TG_TEX0,
                         GX_IDENTITY);

        if (i < mNumBlurGatherData) {
            CapTexture* pTexture = mBlurGatherData[i].mpCapTexture;
            pTexture->load(pTexture->getLoadMap());
        } else {
            loadTextureInternal();
        }
    }

    GXColor threshold = {255.0f * FLOAT_0x24, 255.0f * FLOAT_0x24,
                         255.0f * FLOAT_0x24, 255.0f * FLOAT_0x24};

    setMatInd();
    GXSetNumTevStages(stageNum);

    for (int i = 0; i < stageNum; i++) {
        BlurGatherData* pData = &mBlurGatherData[i];
        GXSetTevDirect(static_cast<GXTevStageID>(i));
        GXSetTevSwapMode(static_cast<GXTevStageID>(i), GX_TEV_SWAP0,
                         GX_TEV_SWAP0);

        if (i < mNumBlurGatherData) {
            GXColor color;
            scaleRGBA(&color, pData->mColor,
                      pData->mColorScale, false);

            GXSetTevKColorSel(static_cast<GXTevStageID>(i),
                              static_cast<GXTevKColorSel>(GX_TEV_KCSEL_K0 + i));
            GXSetTevKAlphaSel(
                static_cast<GXTevStageID>(i),
                static_cast<GXTevKAlphaSel>(GX_TEV_KASEL_K0_A + i));
            GXSetTevKColor(static_cast<GXTevKColorID>(i), color);

            GXSetTevOrder(static_cast<GXTevStageID>(i),
                          static_cast<GXTexCoordID>(i),
                          pData->mpCapTexture->getLoadMap(),
                          GX_COLOR_NULL);

            // Sum of the textures, each scaled by its own color
            GXSetTevColorIn(static_cast<GXTevStageID>(i), GX_CC_ZERO,
                            GX_CC_TEXC, GX_CC_KONST,
                            i == 0 ? GX_CC_ZERO : GX_CC_CPREV);
            GXSetTevColorOp(static_cast<GXTevStageID>(i), GX_TEV_ADD,
                            GX_TB_ZERO, GX_CS_SCALE_1,
                            GX_TRUE,
                            i == mNumBlurGatherData - 1 ? GX_TEVREG0
                                                        : GX_TEVPREV);
            GXSetTevAlphaIn(static_cast<GXTevStageID>(i), GX_CA_ZERO,
                            GX_CA_TEXA, GX_CA_KONST,
                            i == 0 ? GX_CA_ZERO : GX_CA_APREV);
            GXSetTevAlphaOp(static_cast<GXTevStageID>(i), GX_TEV_ADD,
                            GX_TB_ZERO, GX_CS_SCALE_1,
                            GX_TRUE,
                            i == mNumBlurGatherData - 1 ? GX_TEVREG0
                                                        : GX_TEVPREV);

        } else if (i == mNumBlurGatherData) {
            GXSetTevKColorSel(static_cast<GXTevStageID>(i), GX_TEV_KCSEL_K2);
            GXSetTevKAlphaSel(static_cast<GXTevStageID>(i), GX_TEV_KASEL_K2_A);
            GXSetTevKColor(GX_KCOLOR2, threshold);

            GXSetTevOrder(static_cast<GXTevStageID>(i),
                          static_cast<GXTexCoordID>(i),
                          mpCapTexture->getLoadMap(), GX_COLOR_NULL);

            // Color = (Tex.RGB - threshold.RGB) * 4
            GXSetTevColorIn(static_cast<GXTevStageID>(i), GX_CC_KONST,
                            GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
            GXSetTevColorOp(static_cast<GXTevStageID>(i), GX_TEV_SUB,
                            GX_TB_ZERO, GX_CS_SCALE_4, GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaIn(static_cast<GXTevStageID>(i), GX_CA_KONST,
                            GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
            GXSetTevAlphaOp(static_cast<GXTevStageID>(i), GX_TEV_SUB,
                            GX_TB_ZERO, GX_CS_SCALE_4, GX_TRUE, GX_TEVPREV);

        } else {
            GXSetTevOrder(static_cast<GXTevStageID>(i), GX_TEXCOORD_NULL,
                          GX_TEXMAP_NULL, GX_COLOR_NULL);

            GXSetTevColorIn(static_cast<GXTevStageID>(i), GX_CC_C0, GX_CC_ZERO,
                            GX_CC_CPREV, GX_CC_ZERO);
            GXSetTevColorOp(static_cast<GXTevStageID>(i), GX_TEV_ADD,
                            GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaIn(static_cast<GXTevStageID>(i), GX_CA_A0, GX_CA_ZERO,
                            GX_CA_APREV, GX_CA_ZERO);
            GXSetTevAlphaOp(static_cast<GXTevStageID>(i), GX_TEV_ADD,
                            GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        }
    }

    setMatPE();
}

} // namespace EGG
