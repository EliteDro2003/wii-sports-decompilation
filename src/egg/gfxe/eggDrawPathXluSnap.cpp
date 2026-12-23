#include <egg/gfxe.h>

#include <nw4r/math.h>

#include <revolution/GX.h>
#include <revolution/MTX.h>

namespace EGG {

DrawPathXluSnap::DrawPathXluSnap()
    : mSnapFlags(cFlag_CaptureZ),
      mAlpha(255),
      mMode(cMode_AlphaTest),
      mpXlu(NULL),
      mpDepth(NULL),
      mpBack(NULL) {}

DrawPathXluSnap::~DrawPathXluSnap() {}

void DrawPathXluSnap::internalCalc() {
    mpXlu = NULL;
    mpDepth = NULL;
    mpBack = NULL;
}

void DrawPathXluSnap::internalDraw(u16 step) {
    const Screen::DataEfb& rEfb = IDrawGX::getScreen().GetDataEfb();

    switch (step) {
    case cStep_CaptureBack: {
        if (mSnapFlags & cFlag_KeepBack) {
            mpBack = TextureBuffer::alloc(rEfb.vp.width, rEfb.vp.height,
                                          GX_TF_RGBA8);
            mpBack->enableColorUpdate();
            mpBack->enableAlphaUpdate();
            mpBack->capture(rEfb.vp.x, rEfb.vp.y);
        }
        break;
    }

    case cStep_CaptureXlu: {
        if (mMode == cMode_RGB565) {
            mpXlu = TextureBuffer::alloc(rEfb.vp.width, rEfb.vp.height,
                                         GX_TF_RGB565);
        } else {
            mpXlu = TextureBuffer::alloc(rEfb.vp.width, rEfb.vp.height,
                                         GX_TF_RGBA8);
        }

        mpXlu->enableColorUpdate();
        mpXlu->enableAlphaUpdate();

        if (!(mSnapFlags & cFlag_CaptureZ)) {
            mpXlu->enableZBufferUpdate();
        }

        u16 x = rEfb.vp.x;
        u16 y = rEfb.vp.y;
        mpXlu->capture(x, y);

        if (mpBack != NULL) {
            PostEffectBase::setProjection(GetScreen());

            nw4r::math::MTX34 mtx;
            PSMTXScale(mtx, GetScreen().GetWidth(), GetScreen().GetHeight(),
                       1.0f);

            mpBack->load(GX_TEXMAP0);

            DrawGX::BeginDrawScreen(true, true, false);
            GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA,
                           GX_LO_CLEAR);

            StateGX::AutoColorUpdate colorLock(true);
            StateGX::AutoAlphaUpdate alphaLock(true);

            DrawGX::DrawScreenTexture(mtx, DrawGX::WHITE);

            mpBack->free();
            mpBack = NULL;
        }

        if (mSnapFlags & cFlag_CaptureZ) {
            mpDepth = TextureBuffer::alloc(rEfb.vp.width, rEfb.vp.height,
                                           GX_TF_Z24X8);
            mpDepth->enableZBufferUpdate();

            if (isPixModeSync()) {
                mpDepth->enablePixModeSync();
            } else {
                mpDepth->disablePixModeSync();
            }

            mpDepth->capture(x, y);
        }
        break;
    }

    case cStep_Draw:
    case cStep_DrawLate: {
        if (mpXlu == NULL) {
            break;
        }

        if ((step == cStep_Draw && !(mSnapFlags & cFlag_DrawLate)) ||
            (step == cStep_DrawLate && (mSnapFlags & cFlag_DrawLate))) {

            if (mAlpha != 0) {
                mpXlu->setMinFilter(GX_NEAR);
                mpXlu->setMagFilter(GX_NEAR);
                mpXlu->load(GX_TEXMAP0);

                PostEffectBase::setProjection(GetScreen());

                nw4r::math::MTX34 mtx;
                PSMTXScale(mtx, GetScreen().GetWidth(), GetScreen().GetHeight(),
                           1.0f);

                GXColor color = {255, 255, 255, 0};
                color.a = mAlpha;

                StateGX::AutoColorUpdate colorLock(true);
                StateGX::AutoAlphaUpdate alphaLock(false);
                StateGX::AutoDither ditherLock(true);

                if (mpDepth != NULL) {
                    mpDepth->setMinFilter(GX_NEAR);
                    mpDepth->setMagFilter(GX_NEAR);
                    mpDepth->load(GX_TEXMAP1);

                    DrawGX::SetMat_ColorChannel(DrawGX::COLORCHAN_COLOR);
                    DrawGX::SetMat_TexGen(DrawGX::TEXGEN_ENABLE);
                    DrawGX::SetMat_Ind();

                    GXSetTevKColor(GX_KCOLOR0, (GXColor){0, 0, 0, 0});
                    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN,
                                          GX_CH_BLUE, GX_CH_ALPHA);
                    GXSetNumTevStages(2);
                    GXSetTevDirect(GX_TEVSTAGE0);
                    GXSetTevDirect(GX_TEVSTAGE1);
                    GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
                    GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);

                    if (mMode == cMode_AlphaTest) {
                        GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_K0_A);
                        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0,
                                      GX_COLOR0A0);
                        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC,
                                        GX_CC_RASC, GX_CC_ZERO);
                        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO,
                                        GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_TEXA, GX_CA_KONST,
                                        GX_CA_RASA, GX_CA_ZERO);
                        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_COMP_A8_GT,
                                        GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                                        GX_TEVPREV);
                    } else {
                        GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_K0_A);
                        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0,
                                      GX_COLOR0A0);
                        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO,
                                        GX_CC_ZERO, GX_CC_TEXC);
                        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO,
                                        GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO,
                                        GX_CA_ZERO, GX_CA_RASA);
                        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO,
                                        GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                    }

                    GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);
                    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD0, GX_TEXMAP1,
                                  GX_COLOR_NULL);
                    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_ZERO,
                                    GX_CC_ZERO, GX_CC_CPREV);
                    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO,
                                    GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO,
                                    GX_CA_ZERO, GX_CA_APREV);
                    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO,
                                    GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                    GXSetZTexture(GX_ZT_REPLACE, GX_TF_Z24X8, 0);

                    DrawGX::SetZMode(DrawGX::ZMODE_OPA);
                    GXSetZCompLoc(GX_FALSE);
                    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
                    DrawGX::SetBlendMode(DrawGX::BLEND_NORMAL);
                    DrawGX::SetVtxState(DrawGX::VTX_TYPE_SCREEN_TEXTURE_LU);
                } else {
                    DrawGX::BeginDrawScreen(true, true, false);
                    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_K0_A);
                    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_TEXA, GX_CA_ZERO,
                                    GX_CA_RASA, GX_CA_ZERO);
                    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_COMP_A8_GT, GX_TB_ZERO,
                                    GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                }

                DrawGX::DrawScreenTexture(mtx, color);
                GXSetZTexture(GX_ZT_DISABLE, GX_TF_Z24X8, 0);
            }

            if (mpDepth != NULL) {
                mpDepth->free();
                mpDepth = NULL;
            }

            mpXlu->free();
            mpXlu = NULL;
        }
        break;
    }
    }
}

u16 DrawPathXluSnap::getNumStep() const {
    return cStep_Max;
}

} // namespace EGG
