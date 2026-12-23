#include <egg/gfxe.h>

#include <nw4r/math.h>

#include <revolution/GX.h>
#include <revolution/MTX.h>

namespace EGG {

DrawPathDOF::DrawPathDOF()
    : mFlags(cFlag_BlurAlpha | cFlag_LiteFormat | cFlag_ZCompBeforeTex),
      mType(cType_FogZ),
      mFocusDist(30.0f),
      mFocusRange(20.0f),
      mNearRange(20.0f),
      mBlurRadius(1.6f),
      mBlurLevel(0),
      mpBlurSimple(NULL),
      mpBlur(NULL),
      mpDOF(NULL),
      mpMask(NULL) {

    mpDOF = new PostEffectMaskDOF();
#line 66
    EGG_ASSERT(mpDOF);
    mpDOF->configure();

    mpBlur = new PostEffectBlur();
#line 70
    EGG_ASSERT(mpBlur);
    mpBlur->configure();
    mpBlur->setNumBlurData(1);
    mpBlur->getBlurData(0)->mRadius = 2.0f;

    mpBlurSimple = new PostEffectBlurSimple();
#line 76
    EGG_ASSERT(mpBlurSimple);
    mpBlurSimple->configure();
    mpBlurSimple->setBlendMode(PostEffectBase::cBlendMode_None);
    mpBlurSimple->setTevScale(GX_CS_SCALE_1);
    mpBlurSimple->setAlpha(200);
    mpBlurSimple->setUseMask(false);

    mpMask = new PostEffectMask();
#line 84
    EGG_ASSERT(mpMask);
    mpMask->configure();
    mpMask->setBlendMode(PostEffectBase::cBlendMode_None);
    mpMask->setIntensity(0.0f);
    mpMask->setUnk20(0);

    mpTexBuffer = NULL;

    mLayerAlpha[cLayer_Near] = 255;
    mLayerAlpha[cLayer_Far] = 255;
}

DrawPathDOF::~DrawPathDOF() {
#line 111
    EGG_ASSERT(mpDOF);
    delete mpDOF;
    mpDOF = NULL;

#line 115
    EGG_ASSERT(mpBlur);
    delete mpBlur;
    mpBlur = NULL;

#line 119
    EGG_ASSERT(mpBlurSimple);
    delete mpBlurSimple;
    mpBlurSimple = NULL;

#line 123
    EGG_ASSERT(mpMask);
    delete mpMask;
    mpMask = NULL;
}

// NOTE: Name is a guess.
static inline f32 ConvertViewZToDepth(const Screen& rScreen, f32 z) {
    f32 viewZ = z >= -0.000001f ? -0.000001f : z;
    f32 near = rScreen.GetNearZ();
    f32 far = rScreen.GetFarZ();

    f32 depth = 1.0f + (viewZ * -near / (far - near) -
                        far * near / (far - near)) /
                           -viewZ;
    return static_cast<u32>(16777215.0f * depth) / 16777215.0f;
}

void DrawPathDOF::internalCalc() {
    const Screen& rScreen = IDrawGX::getScreen();
#line 135
    EGG_ASSERT(mFocusRange > 0.f);

    f32 center = ConvertViewZToDepth(rScreen, -mFocusDist);
    f32 start =
        ConvertViewZToDepth(rScreen, -(mFocusDist - mFocusRange / 2.0f));
    f32 end = ConvertViewZToDepth(rScreen, -(mFocusDist + mFocusRange / 2.0f));

    if (end - start <= 0.0f) {
        end = 0.000001f + start;
    }

    mpDOF->setStart(start);
    mpDOF->setCenter(center);
    mpDOF->setEnd(end);

    static const u8 BLUR_NUM[] = {4, 2, 0};

    mpBlur->getBlurData(0)->BYTE_0x0 = BLUR_NUM[mBlurLevel];
    mpBlur->getBlurData(0)->mRadius = mBlurRadius;

    u8 scale = 0.5f + 255.0f / static_cast<f32>(BLUR_NUM[mBlurLevel]);
    GXColor color = {scale, scale, scale, 200};
    mpBlur->getBlurData(0)->mColor = color;

    mpBlurSimple->setOffset(mBlurRadius);
}

void DrawPathDOF::internalDraw(u16 step) {
    switch (step) {
    case cStep_Capture: {
        if (!isGlbFlag1()) {
            pushWorkBuffer(cWorkBuffer_0);
        }
        break;
    }

    case cStep_Release:
    case cStep_Draw: {
        break;
    }
    }

    if (mType == cType_Lite) {
        internalDrawLite(step);
    } else {
        internalDrawStandard(step);
    }

    switch (step) {
    case cStep_Capture: {
        break;
    }

    case cStep_Release: {
        popWorkBuffer(false);
        releaseEfb(cBufferType_3);
        break;
    }

    case cStep_Draw: {
        if (mpTexBuffer != NULL) {
            mpTexBuffer->free();
            mpTexBuffer = NULL;
        }
        break;
    }
    }
}

// NOTE: Does not match yet (8 lines, order only). The original loads the far
// and then the near Z of the first GXSetFog call after its color. Getters by
// value load them in that order, but before the color. Getters that return a
// reference load them after the color, but near first (4 lines). The getters do
// return by value: with either one as a reference, linked units break.
// Tried: locals and references for each argument, a color local, reference,
// array or inline helper, and inline helpers around the call. Only GetNearZ as a
// reference leaves 8 lines, only GetFarZ 6, but GetFarZ as a reference breaks
// internalCalc. Overloads that are not const, getters that call another getter,
// and casts on the arguments change nothing. A search of 300 seconds found
// nothing below 4 lines.
void DrawPathDOF::internalDrawStandard(u16 step) {
    const Screen& rScreen = IDrawGX::getScreen();
    const Screen::DataEfb& rEfb = rScreen.GetDataEfb();

    u16 x = rEfb.vp.x;
    u16 y = rEfb.vp.y;
    bool blurAlpha = mFlags & cFlag_BlurAlpha;

    switch (step) {
    case cStep_Capture: {
        StateGX::GXSetColorUpdate_(true);
        StateGX::GXSetAlphaUpdate_(true);
        StateGX::GXSetDither_(true);

        u16 bufferW = rEfb.vp.width / 2.0f;
        u16 bufferH = rEfb.vp.height / 2.0f;
        u16 drawW = rScreen.GetWidth() / 2;
        u16 drawH = rScreen.GetHeight() / 2;

        TextureBuffer* pEfb = captureEfb(cBufferType_3, true);
        pEfb->setLoadMap(GX_TEXMAP0);

        PostEffectBase::setProjection(rScreen);

        TextureBuffer* pDepth = NULL;

        switch (mType) {
        case cType_CopyZ: {
            mpDOF->setMode(PostEffectMaskDOF::cMode_Linear);

            pDepth = TextureBuffer::alloc(rEfb.vp.width, rEfb.vp.height,
                                          GX_TF_IA8);
            pDepth->setMinFilter(GX_NEAR);
            pDepth->setMagFilter(GX_NEAR);
            pDepth->capture(x, y, false, GX_TF_Z16);
            pDepth->setLoadMap(GX_TEXMAP0);
            break;
        }

        case cType_FogZ: {
#line 284
            EGG_ASSERT(StateGX::getDefaultPixelFormat() == GX_PF_RGBA6_Z24);
            mpDOF->setMode(PostEffectMaskDOF::cMode_Fog);

            TextureBuffer* pCopyZ = TextureBuffer::alloc(
                rEfb.vp.width, rEfb.vp.height, GX_TF_RGBA8);
            pCopyZ->setMinFilter(GX_NEAR);
            pCopyZ->setMagFilter(GX_NEAR);
            pCopyZ->capture(x, y, false, GX_TF_Z24X8);
            pCopyZ->load(GX_TEXMAP0);

            nw4r::math::MTX34 mtx;
            PSMTXScale(mtx, drawW, drawH, 1.0f);

            GXColor clear = {0, 0, 0, 0};

            StateGX::setPixelFormatGX(GX_PF_RGB8_Z24, GX_ZC_LINEAR);

            GXSetFog(GX_FOG_PERSP_LIN, (GXColor){0, 0, 63, 255},
                     mFocusDist - mFocusRange / 2.0f,
                     mFocusDist + mFocusRange / 2.0f, rScreen.GetNearZ(),
                     rScreen.GetFarZ());
            GXSetFogRangeAdj(GX_FALSE, 0, NULL);

            DrawGX::SetMat_ColorChannel(DrawGX::COLORCHAN_COLOR);
            DrawGX::SetMat_TexGen(DrawGX::TEXGEN_ENABLE);
            DrawGX::SetMat_Ind();

            GXSetTevColor(GX_TEVREG0, (GXColor){0, 0, 0, 0});
            GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN,
                                  GX_CH_BLUE, GX_CH_ALPHA);
            GXSetNumTevStages(1);
            GXSetTevDirect(GX_TEVSTAGE0);
            GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0,
                          GX_COLOR_NULL);
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO,
                            GX_CC_C0);
            GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                            GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO,
                            GX_CA_A0);
            GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                            GX_TRUE, GX_TEVPREV);
            GXSetZTexture(GX_ZT_REPLACE, GX_TF_Z24X8, 0);

            GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
            GXSetZCompLoc(GX_FALSE);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
            GXSetBlendMode(GX_BM_LOGIC, GX_BL_ONE, GX_BL_ONE, GX_LO_OR);

            DrawGX::SetVtxState(DrawGX::VTX_TYPE_SCREEN_TEXTURE_LU);
            DrawGX::DrawScreenTexture(mtx, clear);

            GXSetFog(GX_FOG_NONE, (GXColor){0, 0, 0, 255}, 0.0f, 1.0f, 0.0f,
                     1.0f);

            StateGX::setPixelFormatGX(StateGX::getDefaultPixelFormat(),
                                      StateGX::getDefaultZFmt16());
            pCopyZ->free();

            pDepth = TextureBuffer::alloc(bufferW, bufferH, GX_TF_I8);
            pDepth->capture(x, y, false, GX_CTF_A8);
            pDepth->setLoadMap(GX_TEXMAP1);
            break;
        }

        case cType_External: {
            break;
        }
        }

        const f32* pViewport = shiftWorkSpaceViewportGX();
        u16 workX = pViewport[0];
        u16 workY = pViewport[1];

        mpDOF->setCapTexture(pDepth);
        mpDOF->draw(drawW, drawH);

        TextureBuffer* pMask =
            TextureBuffer::alloc(bufferW, bufferH, GX_TF_I8);
        pMask->setVFilterBlur();
        pMask->capture(workX, workY, false, GX_CTF_R8);
        pMask->setLoadMap(GX_TEXMAP0);

        {
            StateGX::AutoColorUpdate colorLock(true);
            StateGX::AutoAlphaUpdate alphaLock(false);
            StateGX::AutoDither ditherLock(false);

            PostEffectSimple effect;
            effect.configure();
            effect.setTexBlendMode(PostEffectSimple::cBlendMode_Opa);
            effect.setBlendMode(PostEffectBase::cBlendMode_None);
            effect.setCapTexture(pEfb);
            effect.draw(drawW, drawH);
        }

        TextureBuffer* pHalf =
            TextureBuffer::alloc(bufferW, bufferH, GX_TF_RGBA8);
        pHalf->setVFilterBlur();
        pHalf->capture(workX, workY);
        pHalf->setLoadMap(GX_TEXMAP0);

        mpTexBuffer = TextureBuffer::alloc(bufferW, bufferH, GX_TF_RGBA8);

        {
            StateGX::AutoAlphaUpdate alphaLock(blurAlpha);
            mpBlur->setCapTexture(pHalf);
            mpBlur->draw(drawW, drawH);

            {
                StateGX::AutoColorUpdate colorLock(false);
                StateGX::AutoAlphaUpdate alphaLock(true);

                PostEffectSimple effect;
                effect.configure();
                effect.setTexBlendMode(PostEffectSimple::cBlendMode_Xlu);
                effect.setBlendMode(PostEffectBase::cBlendMode_Add);
                effect.setCapTexture(pMask);
                effect.draw(drawW, drawH);
            }
        }

        mpTexBuffer->capture(workX, workY);
        mpTexBuffer->setLoadMap(GX_TEXMAP0);

        pHalf->free();
        pMask->free();
        pDepth->free();
        break;
    }

    case cStep_Release: {
        break;
    }

    case cStep_Draw: {
        StateGX::AutoColorUpdate colorLock(true);
        StateGX::AutoAlphaUpdate alphaLock(false);
        StateGX::AutoDither ditherLock(false);

        PostEffectBase::setProjection(rScreen);

        PostEffectSimple effect;
        effect.configure();
        effect.setTexBlendMode(PostEffectSimple::cBlendMode_Xlu);
        effect.setBlendMode(PostEffectBase::cBlendMode_Normal);
        effect.setCapTexture(mpTexBuffer);
        effect.draw(rScreen.GetWidth(), rScreen.GetHeight());
        break;
    }
    }
}

// NOTE: Does not match yet (10 lines, registers only). The cotangent and the
// absolute distance swap f4 and f5.
// Tried: the order of the locals, inline helpers for the cotangent and the
// scale, nw4r::ut::Abs, __fabs and integer sizes in locals. References for the
// near, far and field of view getters change nothing. GetTanFovy has to return
// a reference (26 lines by value). A search of 300 seconds found nothing better.
void DrawPathDOF::internalDrawLite(u16 step) {
    const Screen& rScreen = IDrawGX::getScreen();
    const Screen::DataEfb& rEfb = rScreen.GetDataEfb();

    u16 drawW = rScreen.GetWidth() / 2;
    u16 drawH = rScreen.GetHeight() / 2;

    switch (step) {
    case cStep_Capture: {
        TextureBuffer* pEfb = captureEfb(cBufferType_3, false);
        pEfb->setLoadMap(GX_TEXMAP0);

        u16 bufferW = rEfb.vp.width / 2.0f;
        u16 bufferH = rEfb.vp.height / 2.0f;
        mpTexBuffer = TextureBuffer::alloc(bufferW, bufferH, GX_TF_RGBA8);

        mpBlur->setCapTexture(pEfb);

        if (mFlags & cFlag_LiteFormat) {
            StateGX::setPixelFormatGX(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
        }

        StateGX::AutoColorUpdate colorLock(true);
        StateGX::AutoAlphaUpdate alphaLock(false);
        StateGX::AutoDither ditherLock(false);

        PostEffectBase::setProjection(rScreen);
        const f32* pViewport = shiftWorkSpaceViewportGX();

        mpBlur->draw(drawW, drawH);
        mpTexBuffer->capture(pViewport[0], pViewport[1]);

        StateGX::setPixelFormatGX(StateGX::getDefaultPixelFormat(),
                                  StateGX::getDefaultZFmt16());
        break;
    }

    case cStep_Release: {
        break;
    }

    case cStep_Draw: {
        StateGX::AutoColorUpdate colorLock(true);
        StateGX::AutoAlphaUpdate alphaLock(false);
        StateGX::AutoDither ditherLock(true);

        Screen screen(IDrawGX::getScreen());
        screen.SetProjectionAbsolute();
        screen.SetProjectionGX();

        DrawGX::BeginDrawQuad(DrawGX::COLORCHAN_COLOR, DrawGX::ZMODE_XLU,
                              DrawGX::BLEND_NORMAL, true, true);
        mpTexBuffer->load(GX_TEXMAP0);

        for (int i = 0; i < cLayer_Max; i++) {
            f32 range[cLayer_Max] = {-mNearRange, mFocusRange};
            int num = 1;

            u8 alpha = static_cast<f32>(num) * mLayerAlpha[i] /
                       static_cast<f32>(num);
            f32 rate = 0.0f;
            f32 dist =
                mFocusDist + range[i] / 2.0f + rate * range[i] / 2.0f;

            if (alpha == 0) {
                continue;
            }

            if ((i == cLayer_Near && dist >= screen.GetNearZ()) ||
                (i == cLayer_Far && dist <= screen.GetFarZ())) {

                if (i == cLayer_Near) {
                    GXSetZMode(GX_TRUE, GX_GEQUAL, GX_FALSE);
                } else {
                    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
                }

                GXColor color = {255, 255, 255, 0};
                color.a = alpha;

                f32 absDist = nw4r::math::FAbs(dist);
                f32 scaleX = screen.GetWidth() * absDist;
                f32 scaleY = screen.GetHeight() * absDist;

                f32 cot = 1.0f / screen.GetTanFovy();
                f32 halfHeight = 0.5f * screen.GetSize().y;
                f32 scale = halfHeight * cot;

                nw4r::math::MTX34 mtx;
                PSMTXScale(mtx, scaleX / scale, scaleY / scale, 1.0f);
                PSMTXTransApply(mtx, mtx, 0.0f, 0.0f, -dist);

                GXSetZCompLoc(mFlags & cFlag_ZCompBeforeTex ? GX_TRUE
                                                            : GX_FALSE);
                DrawGX::DrawDL(DrawGX::DL_QUAD_TEXTURE, mtx, color);
            }
        }
        break;
    }
    }
}

u16 DrawPathDOF::getNumStep() const {
    return cStep_Max;
}

} // namespace EGG
