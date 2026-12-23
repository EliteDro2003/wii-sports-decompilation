#include <egg/gfxe.h>

#include <revolution/GX.h>

namespace EGG {

template <> const char* IBinary<DrawPathBloom>::spExtension = "bblm";

DrawPathBloom::DrawPathBloom()
    : mFlags(cFlag_Calc | cFlag_MaskAlpha | cFlag_WorkHide), mpTexBuffer(NULL) {

    mpMask = new PostEffectMask();
    mpMask->configure();

    mpBlurSimple = new PostEffectBlurSimple();
    mpBlurSimple->configure();

    mpBlur = new PostEffectBlur();
    mpBlur->configure();

    mpBlurWide = new PostEffectBlur();
    mpBlurWide->configure();

    mpBlurGather = new PostEffectBlurGather();
    mpBlurGather->configure();
    mpBlurGather->setNumBlurGather(2);

    mpSimple = new PostEffectSimple();
    mpSimple->configure();
    mpSimple->setTexBlendMode(PostEffectSimple::cBlendMode_Opa);

    mData.threshold = 0.5f;
    mData.maskColor = DrawGX::WHITE;
    mData.drawColor = DrawGX::WHITE;
    mData.flags = BinData::cFlag_Gather2 | BinData::cFlag_BlurTwice |
                  BinData::cFlag_CircleBlur;
    mData.stages[0].radius = 1.0f;
    mData.stages[0].intensity = 0.3f;
    mData.stages[1].radius = 2.0f;
    mData.stages[1].intensity = 0.08f;
    mData.stages[2].radius = 4.0f;
    mData.stages[2].intensity = 0.04f;
    mData.circleNum = 2;
    mData.blendMode = 1;
    mData.gatherScale0 = mData.gatherScale1 = 0.0f;
}

DrawPathBloom::~DrawPathBloom() {
    delete mpMask;
    mpMask = NULL;

    delete mpBlurSimple;
    mpBlurSimple = NULL;

    delete mpBlur;
    mpBlur = NULL;

    delete mpBlurWide;
    mpBlurWide = NULL;

    delete mpBlurGather;
    mpBlurGather = NULL;

    delete mpSimple;
    mpSimple = NULL;
}

void DrawPathBloom::internalCalc() {
    if (mFlags & cFlag_Calc) {
        mpMask->setIntensity((219.0f * mData.threshold + 16.0f) / 255.0f);
        mpMask->setColor(mData.maskColor);

        mpBlurSimple->setAlpha(255.0f * mData.stages[0].intensity);
        mpBlurSimple->setOffset(mData.stages[0].radius);

        u8 scale = 255.0f * mData.stages[0].intensity;
        mpBlur->setNumBlurData(1);
        mpBlur->getBlurData(0)->BYTE_0x0 = 8;
        mpBlur->getBlurData(0)->mColor = (GXColor){scale, scale, scale, scale};
        mpBlur->getBlurData(0)->mRadius = mData.stages[0].radius;

        mData.stages[2].radius = 2.0f * mData.stages[1].radius;
        mData.stages[2].intensity = 0.5f * mData.stages[1].intensity;

        mpBlurWide->setNumBlurData(mData.circleNum);
        for (int i = 0; i < mData.circleNum; i++) {
            u8 scale = 255.0f * mData.stages[1 + i].intensity;
            mpBlurWide->getBlurData(i)->mColor =
                (GXColor){scale, scale, scale, scale};
            // @bug Uses the radius of the first circle for all of them
            mpBlurWide->getBlurData(i)->mRadius = mData.stages[1].radius;
            mpBlurWide->getBlurData(i)->BYTE_0x0 = (i + 1) * 8;
        }

        mpBlurGather->setColorScale(0, mData.gatherScale0);
        mpBlurGather->setColorScale(1, mData.gatherScale1);

        static const PostEffectBase::BlendMode BLEND_MODES[] = {
            PostEffectBase::cBlendMode_Add, PostEffectBase::cBlendMode_4,
            PostEffectBase::cBlendMode_AddAlpha,
            PostEffectBase::cBlendMode_Normal};

        mpSimple->setColor(mData.drawColor);
        mpSimple->setBlendMode(BLEND_MODES[mData.blendMode]);
    }

    mpMask->setUnk20(mFlags & cFlag_MaskAlpha ? true : false);
}

void DrawPathBloom::internalDraw(u16 step) {
    const Screen& rScreen = IDrawGX::getScreen();

    switch (step) {
    case cStep_Capture: {
        TextureBuffer* pEfb = captureEfb(
            cBufferType_3, mFlags & cFlag_Alpha ? true : false);

        int div = 4;
        bool half = mData.flags & BinData::cFlag_HalfSize ? true : false;
        if (half) {
            div = 2;
        }

        bool hide = (mFlags & cFlag_WorkHide) && !half;
        bool circle = mData.flags & BinData::cFlag_CircleBlur ? true : false;

        if (!isGlbFlag1()) {
            pushWorkBuffer(hide && !(mFlags & cFlag_Alpha) ? cWorkBuffer_1
                                                           : cWorkBuffer_0);
        }

        const Screen::DataEfb& rEfb = rScreen.GetDataEfb();

        u16 bufferW = rEfb.vp.width / static_cast<f32>(div);
        u16 bufferH = rEfb.vp.height / static_cast<f32>(div);
        u16 bufferHalfW = bufferW / 2;
        u16 bufferHalfH = bufferH / 2;

        u16 drawW = rScreen.GetWidth() / div;
        u16 drawH = rScreen.GetHeight() / div;
        u16 drawHalfW = drawW / 2;
        u16 drawHalfH = drawH / 2;

        PostEffectBase::setProjection(rScreen);

        const f32* pViewport = shiftWorkSpaceViewportGX();
        u16 workX = pViewport[0];
        u16 workY = pViewport[1];

        GXTexFmt format = GX_TF_I8;
        if (mFlags & cFlag_MaskAlpha) {
            format = GX_TF_IA8;
        }

        TextureBuffer* pMask = TextureBuffer::alloc(bufferW, bufferH, format);
        mpTexBuffer = TextureBuffer::alloc(bufferW, bufferH, GX_TF_RGBA8);

        StateGX::AutoAlphaUpdate alphaLock(true);
        StateGX::AutoDither ditherLock(false);

        GXInvalidateTexAll();

        pEfb->setLoadMap(GX_TEXMAP0);

        {
            PostEffectSimple effect;
            effect.configure();
            effect.setTexBlendMode(PostEffectSimple::cBlendMode_Xlu);
            effect.setCapTexture(pEfb);

            f32 scale = 0.5f;
            if (hide) {
                effect.setScale(scale, scale);
            }

            effect.draw(scale * rScreen.GetWidth(),
                        scale * rScreen.GetHeight());
        }

        pMask->capture(workX, workY);
        pMask->setLoadMap(GX_TEXMAP1);

        mpMask->setCapTexture(pMask);
        mpMask->draw(drawW, drawH);

        TextureBuffer* pBlurSrc =
            TextureBuffer::alloc(bufferW, bufferH, GX_TF_RGBA8);
        TextureBuffer* pBlur =
            TextureBuffer::alloc(bufferW, bufferH, GX_TF_RGBA8);

        if (circle) {
            pBlurSrc->setVFilterBlur();
            pBlur->setVFilterBlur();
        }

        {
            StateGX::AutoDither ditherLock(false);

            pBlurSrc->capture(workX, workY);

            StateGX::setPixelFormatGX(GX_PF_RGB8_Z24, GX_ZC_LINEAR);

            mpBlurSimple->setCapTexture(pBlurSrc);
            mpBlur->setCapTexture(pBlurSrc);

            if (circle) {
                mpBlur->draw(drawW, drawH);
            } else {
                mpBlurSimple->setUseMask(false);
                mpBlurSimple->setBlendMode(PostEffectBase::cBlendMode_None);
                mpBlurSimple->draw(drawW, drawH);

                if (mData.flags & BinData::cFlag_BlurTwice) {
                    pBlurSrc->capture(workX, workY);
                    pBlurSrc->setLoadMap(GX_TEXMAP1);

                    mpBlurSimple->setUseMask(true);
                    mpBlurSimple->setBlendMode(
                        PostEffectBase::cBlendMode_Normal);
                    mpBlurSimple->draw(drawW, drawH);
                }
            }

            pBlur->capture(workX, workY);

            TextureBuffer* pWideSrc =
                TextureBuffer::alloc(bufferHalfW, bufferHalfH, GX_TF_RGBA8);
            TextureBuffer* pWide =
                TextureBuffer::alloc(bufferHalfW, bufferHalfH, GX_TF_RGBA8);

            if (circle) {
                pWideSrc->setVFilterBlur();
                pWide->setVFilterBlur();
            }

            if (mData.flags & BinData::cFlag_Gather2) {
                pWideSrc->capture(workX, workY, true);

                mpBlurWide->setCapTexture(pWideSrc);
                mpBlurWide->draw(drawHalfW, drawHalfH);

                pWide->capture(workX, workY);
            }

            pMask->setLoadMap(GX_TEXMAP2);
            mpBlurGather->setCapTexture(pMask);
            mpBlurGather->setTexture(0, pBlur);
            mpBlurGather->setTexture(1, pWide);
            mpBlurGather->setNumBlurGather(
                (mData.flags & BinData::cFlag_Gather2) + 1);

            pBlur->setLoadMap(GX_TEXMAP0);
            pWide->setLoadMap(GX_TEXMAP1);
            mpBlurGather->draw(drawW, drawH);

            mpTexBuffer->enableAlphaUpdate();
            mpTexBuffer->setClearColor((GXColor){0, 0, 0, 0});
            mpTexBuffer->capture(workX, workY);

            StateGX::setPixelFormatGX(StateGX::getDefaultPixelFormat(),
                                      StateGX::getDefaultZFmt16());

            pMask->free();
            pBlurSrc->free();
            pBlur->free();
            pWideSrc->free();
            pWide->free();
        }
        break;
    }

    case cStep_Release: {
        popWorkBuffer(false);
        releaseEfb(cBufferType_3);
        break;
    }

    case cStep_Draw: {
        StateGX::AutoColorUpdate colorLock(true);
        StateGX::AutoAlphaUpdate alphaLock(false);
        StateGX::AutoDither ditherLock(true);

        PostEffectBase::setProjection(rScreen);

        mpSimple->setCapTexture(mpTexBuffer);
        mpSimple->draw(rScreen.GetWidth(), rScreen.GetHeight());

        mpTexBuffer->free();
        mpTexBuffer = NULL;
        break;
    }
    }
}

const char* DrawPathBloom::GetBinaryType() const {
    return "PBLM";
}

void DrawPathBloom::SetBinaryInner(const Bin& rBin) {
    switch (rBin.header.version) {
    case 0: {
        mData = rBin.data;
        mData.gatherScale0 = mData.gatherScale1 = 0.0f;
        break;
    }

    case 1: {
        mData = rBin.data;
        break;
    }
    }
}

void DrawPathBloom::GetBinaryInner(Bin* pData) const {
#line 445
    EGG_ASSERT(pData);
    pData->data = mData;
}

u16 DrawPathBloom::getNumStep() const {
    return cStep_Max;
}

u8 DrawPathBloom::GetVersion() const {
    return 1;
}

} // namespace EGG
