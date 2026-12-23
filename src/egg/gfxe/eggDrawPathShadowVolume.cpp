#include <egg/gfxe.h>

#include <nw4r/g3d.h>
#include <nw4r/math.h>

#include <revolution/GX.h>
#include <revolution/MTX.h>

namespace EGG {

DrawPathShadowVolume::DrawPathShadowVolume()
    : mShadowFlags(0),
      mClearAlpha(0),
      mpFull(NULL),
      mpDepth(NULL),
      mColor((GXColor){0, 0, 0, 255}),
      mBlend(cBlend_Normal),
      mDrawFlag(0),
      mFogID(-1) {}

DrawPathShadowVolume::~DrawPathShadowVolume() {}

void DrawPathShadowVolume::internalCalc() {}

void DrawPathShadowVolume::internalDraw(u16 step) {
    const Screen& rScreen = IDrawGX::getScreen();
    const Screen::DataEfb& rEfb = rScreen.GetDataEfb();

    bool hasAlpha = StateGX::getDefaultPixelFormat() == GX_PF_RGBA6_Z24;

    switch (step) {
    case cStep_Begin: {
        mDrawFlag = getDrawFlag();

        if (hasAlpha && !(mShadowFlags & cFlag_KeepAlpha)) {
            disableAlphaUpdate();
        }
        break;
    }

    case cStep_DrawVolume: {
        if (hasAlpha) {
            if (mShadowFlags & cFlag_KeepAlpha) {
                mpFull = TextureBuffer::alloc(rEfb.vp.width, rEfb.vp.height,
                                              GX_TF_I8);
                mpFull->enableAlphaUpdate();
                mpFull->setClearColor(StateGX::getEfbClearColor());
                mpFull->capture(rEfb.vp.x, rEfb.vp.y, false, GX_CTF_A8);
            }
        } else {
            mpFull = TextureBuffer::alloc(rEfb.vp.width, rEfb.vp.height,
                                          GX_TF_RGBA8);
            mpFull->enableColorUpdate();
            mpFull->setClearColor(StateGX::getEfbClearColor());
            mpFull->capture(rEfb.vp.x, rEfb.vp.y);
        }

        if (mpFull != NULL) {
            mpFull->disablePixModeSync();
        }

        if (mFogID >= 0 && mFogID < 32) {
            mpDepth = TextureBuffer::alloc(rEfb.vp.width, rEfb.vp.height,
                                           GX_TF_RGBA8);
            mpDepth->capture(rEfb.vp.x, rEfb.vp.y, false, GX_TF_Z24X8);
            mpDepth->setMinFilter(GX_NEAR);
            mpDepth->setMagFilter(GX_NEAR);
        }

        disableColorUpdate();
        enableAlphaUpdate();
        DrawGX::BeginDrawShadowVolume(0);
        break;
    }

    case cStep_DrawShadow: {
        setDrawFlag(mDrawFlag);

        StateGX::GXSetColorUpdate_(true);
        StateGX::GXSetAlphaUpdate_(false);

        bool half = mShadowFlags & cFlag_HalfSize ? true : false;

        TextureBuffer* pShadow = TextureBuffer::alloc(
            !half ? rEfb.vp.width : rEfb.vp.width / 2.0f,
            !half ? rEfb.vp.height : rEfb.vp.height / 2.0f, GX_TF_I8);
        pShadow->setVFilterBlur();

        if (hasAlpha) {
            if (!(mShadowFlags & cFlag_KeepAlpha)) {
                GXColor clear = {0, 0, 0, 0};
                clear.a = mClearAlpha;
                pShadow->setClearColor(clear);
                pShadow->enableAlphaUpdate();
            }

            pShadow->capture(rEfb.vp.x, rEfb.vp.y, half, GX_CTF_A8);
        } else {
            pShadow->capture(rEfb.vp.x, rEfb.vp.y, half, GX_CTF_R8);
        }

        GXInvalidateTexAll();

        PostEffectBase::setProjection(rScreen);

        PostEffectSimple effect;
        effect.configure();

        if (hasAlpha) {
            if (mShadowFlags & cFlag_KeepAlpha) {
#line 171
                EGG_ASSERT(mpFull);

                StateGX::AutoColorUpdate colorLock(false);
                StateGX::AutoAlphaUpdate alphaLock(true);

                mpFull->setLoadMap(GX_TEXMAP0);
                effect.setCapTexture(mpFull);
                effect.draw(rScreen.GetWidth(), rScreen.GetHeight());
                mpFull->free();
            }
        } else {
            if (!(mShadowFlags & cFlag_NoRestore)) {
                effect.setCapTexture(mpFull);
                effect.draw(GetScreen().GetWidth(), GetScreen().GetHeight());
            }

            mpFull->free();
        }

        if (!(mShadowFlags & cFlag_NoDraw)) {
            pShadow->load(DrawGX::GetTexMapDefault());

            nw4r::math::MTX34 mtx;
            PSMTXScale(mtx, GetScreen().GetWidth(), GetScreen().GetHeight(),
                       1.0f);

            static const DrawGX::Blend BLENDS[cBlend_Max] = {
                DrawGX::BLEND_MUL_INV, DrawGX::BLEND_SUB, DrawGX::BLEND_NORMAL};
            DrawGX::BeginDrawShadowVolumeTexture(true, mColor, BLENDS[mBlend]);

            if (mpDepth != NULL) {
                nw4r::g3d::G3DState::LoadFog(mFogID);
                mpDepth->load(GX_TEXMAP1);

                GXSetNumTevStages(2);
                GXSetTevDirect(GX_TEVSTAGE1);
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

                DrawGX::SetZMode(DrawGX::ZMODE_ALWAYS);
                GXSetZTexture(GX_ZT_REPLACE, GX_TF_Z24X8, 0);
                GXSetZCompLoc(GX_FALSE);

                DrawGX::DrawScreenTexture(mtx);

                GXSetZTexture(GX_ZT_DISABLE, GX_TF_Z24X8, 0);
                GXSetZCompLoc(GX_TRUE);

                mpDepth->free();
                mpDepth = NULL;
            } else {
                DrawGX::DrawScreenTexture(mtx);
            }
        }

        pShadow->free();
        break;
    }
    }
}

u16 DrawPathShadowVolume::getNumStep() const {
    return cStep_Max;
}

} // namespace EGG
