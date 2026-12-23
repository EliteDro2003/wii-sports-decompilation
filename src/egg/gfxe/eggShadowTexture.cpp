#include <egg/gfxe.h>
#include <egg/prim.h>

#include <nw4r/g3d.h>
#include <nw4r/math.h>

#include <revolution/GX.h>
#include <revolution/MTX.h>
#include <revolution/OS.h>

namespace EGG {

u16 ShadowTexture::sFlags;

// NOTE: The name is a guess.
static const GXColor CLEAR_COLOR = {0, 0, 0, 0};

ShadowTexture::ShadowTexture(u16 size, int format, u16 mdlMax)
    : ModelSnapshot(size, size, GX_TF_I8, mdlMax),
      SHORT_0x70(cFlag_Enable | cFlag_BlurSimple),
      mAlpha(255),
      FLOAT_0x74(1.05f),
      VEC_0x78(0.0f, -1.0f, -1.0f),
      m_effectMtxNum(0) {
#line 66
    EGG_ASSERT_MSG(format == GX_TF_I8 || format == GX_TF_I4, "Can't use this format for shadow texture.");

    nw4r::math::MTX34Identity(&mShadowMtx);
    nw4r::math::MTX34Identity(&mTexMtx);

    POST_EFF_0xE4 = new PostEffectBlur();
    POST_EFF_0xE4->configure();
    POST_EFF_0xE4->setNumBlurData(2);

    for (u8 i = 0; i < ARRAY_SIZE(mBlurs); i++) {
        POST_EFF_0xE4->getBlurData(i)->BYTE_0x0 = 8;
    }

    POST_EFF_0xE8 = new PostEffectBlurSimple();
    POST_EFF_0xE8->configure();
    POST_EFF_0xE8->setTevScale(GX_CS_SCALE_1);
    POST_EFF_0xE8->setOffset(1.0f);

    mBlurs[0].radius = 0.5f;
    mBlurs[1].radius = 2.0f;
    mBlurs[0].UNK_0x4 = mBlurs[1].UNK_0x4 = 200;

    ResetEffectMtx();
}

void ShadowTexture::InitList() {
    ModelSnapshot::InitList();
    setVFilterBlur();
}

void ShadowTexture::Replace(ModelEx* pMdl, const char* pName) {
#line 137
    EGG_ASSERT(pMdl);

    GXTexObj tobj;
    getTexObj(&tobj);

    TextureReplaceResult resultSet[255];
    u16 resultNum = pMdl->replaceTexture(pName, tobj, false, resultSet,
                                         ARRAY_SIZE(resultSet), true);

#line 145
    EGG_ASSERT(m_effectMtxNum < EFFECT_MTX_MAX);
#line 146
    EGG_ASSERT_MSG(resultNum < 128, "Too much texture.");
#line 147
    EGG_ASSERT_MSG(resultNum > 0, "no such a texture.");

    for (u16 i = 0; i < resultNum; i++) {
        EffectMtx& rEffectMtx = m_effectMtxSet[m_effectMtxNum++];
        rEffectMtx.id = resultSet[i].texCoordID;
        rEffectMtx.m_texSrt = pMdl->getResTexSrt(resultSet[i].materialID);
        G3DUtility::setManualMapMode(rEffectMtx.m_texSrt, rEffectMtx.id);
    }
}

void ShadowTexture::ResetEffectMtx() {
    m_effectMtxNum = 0;

    for (int i = 0; i < EFFECT_MTX_MAX; i++) {
        m_effectMtxSet[i].id = 0;
    }
}

void ShadowTexture::Calc() {
    if (!(SHORT_0x70 & cFlag_Enable)) {
        return;
    }

    for (u8 i = 0; i < ARRAY_SIZE(mBlurs); i++) {
        PostEffectBlur::BlurData* pData = POST_EFF_0xE4->getBlurData(i);
        pData->mRadius = mBlurs[i].radius;
        pData->mColor.a = pData->mColor.b = pData->mColor.g = pData->mColor.r =
            mBlurs[i].UNK_0x4;
    }

    GatherModel(FLOAT_0x74);
    CalcShadow();
    CalcProjectionMatrix();

    setClearColor(CLEAR_COLOR);
    enableColorUpdate();
    enableAlphaUpdate();
    enableZBufferUpdate();

    SHORT_0x70 &= ~cFlag_Drawn;
}

void ShadowTexture::CalcShadow() {
    nw4r::math::MTX34& rMtx = mShadowMtx;

    if (m_radius > 0.0f) {
        f32 sizeScale = !(SHORT_0x70 & cFlag_HalfSize) ? 1.0f : 2.0f;

        f32 len = nw4r::math::VEC3Len(&VEC_0x78);
#line 210
        EGG_ASSERT(len > 0.f);

        // The camera looks along the light from outside of the sphere
        f32 invLen = -1.0f / len;
        nw4r::math::VEC3 dir(VEC_0x78.x * invLen, VEC_0x78.y * invLen,
                             VEC_0x78.z * invLen);

        f32 dist = 2.0f * m_radius;
        nw4r::math::VEC3 pos(m_center.x + dir.x * dist,
                             m_center.y + dir.y * dist,
                             m_center.z + dir.z * dist);
        nw4r::math::VEC3 up(0.0f, 1.0f, 0.0f);

        if (nw4r::math::FAbs(dir.y) > 0.9999f) {
            up.y = 0.0f;
            up.z = dir.y > 0.0f ? -1.0f : 1.0f;
        }

        nw4r::math::VEC3 right;
        nw4r::math::VEC3Cross(&right, &up, &dir);
        nw4r::math::VEC3Normalize(&right, &right);
        nw4r::math::VEC3Cross(&up, &dir, &right);

        f32 height = 1.0f;
        f32 scale = sizeScale * getWidth() / (2.0f * m_radius * height);

        rMtx._00 = right.x * scale;
        rMtx._01 = right.y * scale;
        rMtx._02 = right.z * scale;
        rMtx._03 = scale * -(pos.x * right.x + pos.y * right.y + pos.z * right.z);

        rMtx._10 = up.x * scale;
        rMtx._11 = up.y * scale;
        rMtx._12 = up.z * scale;
        rMtx._13 = scale * -(pos.x * up.x + pos.y * up.y + pos.z * up.z);

        rMtx._20 = dir.x;
        rMtx._21 = dir.y;
        rMtx._22 = dir.z;
        rMtx._23 = -(pos.x * dir.x + pos.y * dir.y + pos.z * dir.z);
    } else {
        nw4r::math::MTX34Identity(&rMtx);
    }
}

void ShadowTexture::CalcProjectionMatrix() {
    f32 sizeScale = !(SHORT_0x70 & cFlag_HalfSize) ? 0.5f : 1.0f;
    f32 x = sizeScale * getWidth();
    f32 y = sizeScale * getHeight();

    nw4r::math::MTX34 proj;
    C_MTXLightOrtho(proj, x, -x, -y, y, 0.5f, -0.5f, 0.5f, 0.5f);
    nw4r::math::MTX34Mult(&mTexMtx, &proj, &mShadowMtx);

    for (int i = 0; i < m_effectMtxNum; i++) {
#line 274
        EGG_ASSERT(m_effectMtxSet[i].m_texSrt.IsValid());
        m_effectMtxSet[i].m_texSrt.SetEffectMtx(m_effectMtxSet[i].id, &mTexMtx);
    }
}

void ShadowTexture::DrawShape() {
    nw4r::math::MTX34 viewMtx = mShadowMtx;

    DrawGX::ResetMaterial(DrawGX::COLORCHAN_COLOR);
    DrawGX::SetBlendMode(DrawGX::BLEND_NONE);

    GXColor color = {0, 0, 0, 0};
    color.r = mAlpha;
    color.a = mAlpha;
    GXSetChanMatColor(GX_COLOR0A0, color);

    nw4r::math::MTX34* viewMtxSet[256];
    int count_calc = 0;
    int count_draw = 0;

    void* pStart = G3DUtility::getTempMemCurrent();

    for (int i = 0; i < m_mdlNum; i++) {
        ModelEx* pModel = m_mdlList[i].pModel;
        int viewMtxNum = pModel->getNumViewMtx();

        if (viewMtxNum > 0) {
            G3DUtility::alignTempMem(32);
            nw4r::math::MTX34* pViewMtx =
                G3DUtility::allocArray<nw4r::math::MTX34>(viewMtxNum);

            viewMtxSet[i] = pViewMtx;
            pModel->calcView(viewMtx, pViewMtx);
            count_calc += viewMtxNum;
        } else {
            viewMtxSet[i] = NULL;

            if (pModel->getScnObj() != NULL) {
                pModel->getScnObj()->G3dProc(
                    nw4r::g3d::G3dObj::G3DPROC_CALC_VIEW, 0, &viewMtx);
            }
        }
    }

    u32 size = G3DUtility::getTempMemCurrent() - pStart;
    if (size > 0) {
        DCStoreRange(pStart, size);
    }

    for (int i = 0; i < m_mdlNum; i++) {
        if (!m_mdlList[i].useMat) {
            ModelEx* pModel = m_mdlList[i].pModel;
            pModel->drawShapeDirectly(ModelEx::cDrawFlag_IgnoreMaterial |
                                          ModelEx::cDrawFlag_ForceLightOff,
                                      true, true, viewMtxSet[i]);
            count_draw += pModel->getNumViewMtx();
        }
    }

    for (int i = 0; i < m_mdlNum; i++) {
        if (m_mdlList[i].useMat) {
            ModelEx* pModel = m_mdlList[i].pModel;
            pModel->drawShapeDirectly(ModelEx::cDrawFlag_ForceLightOff, true,
                                      true, viewMtxSet[i]);
            count_draw += pModel->getNumViewMtx();
        }
    }

#line 375
    EGG_ASSERT(count_calc == count_draw);
}

void ShadowTexture::Draw(Screen* pScreen, bool alpha, bool clearEfb,
                         bool clearCapture) {
    const bool enable =
        (SHORT_0x70 & cFlag_Enable) && !(SHORT_0x70 & cFlag_Drawn);
    if (!enable) {
        return;
    }

    u16 width = getWidth();
    u16 height = getHeight();
    u16 flags = alpha & sFlags;
    bool drawAlpha = (flags & cStaticFlag_DrawAlpha) ? true : false;

    if (SHORT_0x70 & cFlag_HalfSize) {
        width *= 2;
        height *= 2;
    }

    f32 far = 4.0f * m_radius;

    s16 posY = pScreen->GetPosition().y;
    s16 posX = pScreen->GetPosition().x;

    Screen screen(posX, posY, width, height, pScreen->GetParent(),
                  Screen::CANVAS_CC);
    screen.SetVpSizeAbsolute();
    screen.SetProjectionAbsolute();
    screen.SetProjectionType(Screen::PROJ_ORTHO);
    screen.SetNearZ(0.0f);
    screen.SetFarZ(0.02f + far);
    screen.SetProjectionGX();

    if (clearEfb) {
        const Screen::DataEfb& rEfb = pScreen->GetDataEfb();
#line 417
        EGG_ASSERT_MSG(rEfb.vp.width >= width, "Width range over.");
#line 418
        EGG_ASSERT_MSG(rEfb.vp.height >= height, "Height range over.");

        nw4r::math::MTX34 mtx;
        screen.CalcMatrixForDrawQuad(&mtx, -width / 2.0f, height / 2.0f, width,
                                     height);
        DrawGX::ClearEfb(mtx, true, true, false, CLEAR_COLOR, false);
    }

    if (drawAlpha) {
        StateGX::GXSetColorUpdate_(false);
        StateGX::GXSetAlphaUpdate_(true);
    } else {
        StateGX::GXSetColorUpdate_(true);
        StateGX::GXSetAlphaUpdate_(false);
    }

    DrawShape();

    const Screen::DataEfb& rEfb = pScreen->GetDataEfb();
    int x = rEfb.vp.x;
    int y = rEfb.vp.y;

    if ((SHORT_0x70 & cFlag_Blur) || (SHORT_0x70 & cFlag_HalfSize)) {
        StateGX::GXSetColorUpdate_(true);
        StateGX::GXSetAlphaUpdate_(false);

        CapTexture* pCapture = POST_EFF_0xE4->getCapTexture();
        pCapture->setVFilterBlur();

        bool simple = (SHORT_0x70 & cFlag_BlurSimple) != 0;

        if (!simple) {
            pCapture->enableColorUpdate();
            pCapture->enableAlphaUpdate();
        } else {
            pCapture->enableZBufferUpdate();
        }

        if (simple) {
            pCapture->disableColorUpdate();
            pCapture->disableAlphaUpdate();
        } else {
            pCapture->setClearColor(CLEAR_COLOR);
        }

        int format = GX_CTF_R8;
        if (drawAlpha) {
            format = GX_CTF_A8;
        }
        pCapture->capture(x, y, (SHORT_0x70 & cFlag_HalfSize) != 0, format);
        pCapture->setLoadMap(GX_TEXMAP0);

        Screen blurScreen(screen);
        blurScreen.SetNearZ(0.0f);
        blurScreen.SetFarZ(1.0f);
        blurScreen.SetCanvasMode(Screen::CANVAS_LU);
        blurScreen.SetProjectionGX();

        if (simple) {
            POST_EFF_0xE8->setAlpha(mBlurs[0].UNK_0x4);
            POST_EFF_0xE8->setOffset(mBlurs[0].radius);
            POST_EFF_0xE8->setUseMask(!drawAlpha);
            POST_EFF_0xE8->setBlendMode(!drawAlpha
                                            ? PostEffectBase::cBlendMode_Normal
                                            : PostEffectBase::cBlendMode_None);
            POST_EFF_0xE8->drawTexture();

            if (mBlurs[1].UNK_0x4 != 0) {
                pCapture->capture(x, y, false, GX_CTF_R8);
                pCapture->setLoadMap(GX_TEXMAP1);

                POST_EFF_0xE8->setAlpha(mBlurs[1].UNK_0x4);
                POST_EFF_0xE8->setOffset(mBlurs[1].radius);
                POST_EFF_0xE8->setUseMask(true);
                POST_EFF_0xE8->setBlendMode(PostEffectBase::cBlendMode_Normal);
                POST_EFF_0xE8->drawTexture();
            }
        } else {
            POST_EFF_0xE4->drawTexture();
        }
    }

    if (clearCapture) {
        setClearColor(StateGX::getEfbClearColor());
    }

    static const int CAPTURE_FORMATS[2][2] = {{GX_CTF_R8, GX_CTF_R4},
                                              {GX_CTF_R8, GX_CTF_R4}};

    disablePixModeSync();
    capture(x, y, false, CAPTURE_FORMATS[drawAlpha ? 0 : 1][getFormat() == GX_TF_I8 ? 0 : 1]);

    SHORT_0x70 |= cFlag_Drawn;
}

void ShadowTexture::BeginDrawQuad(Blend blend) {
    SetMaterial(blend);
    DrawGX::SetVtxState(DrawGX::VTXTYPE_QUAD_SHADOW);
}

void ShadowTexture::DrawQuad(const nw4r::math::MTX34& rMtx,
                             const GXColor& rColor) const {
    SetUpTextureAndColor(rMtx, rColor);
    DrawGX::DrawDLWorld(DrawGX::DL_QUAD_TEXTURE, rMtx);
}

void ShadowTexture::SetUpTextureAndColor(const nw4r::math::MTX34& rMtx,
                                         const GXColor& rColor) const {
    const_cast<ShadowTexture*>(this)->load(GX_TEXMAP0);
    GXSetTevKColor(GX_KCOLOR0, rColor);

    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34Mult(&mtx, &mTexMtx, &rMtx);
    GXLoadTexMtxImm(mtx, GX_TEXMTX0, GX_MTX_3x4);
}

void ShadowTexture::SetMaterial(Blend blend) {
    DrawGX::SetMat_ColorChannel(DrawGX::COLORCHAN_COLOR);

    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0);
    DrawGX::SetMat_Ind();

    GXSetNumTevStages(1);
    GXSetTevDirect(GX_TEVSTAGE0);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE,
                          GX_CH_ALPHA);
    GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_K0);

    switch (blend) {
    case Blend_0: {
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ONE, GX_CC_KONST, GX_CC_TEXC,
                        GX_CC_ZERO);
        break;
    }

    case Blend_2: {
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO,
                        GX_CC_KONST);
        break;
    }

    case Blend_1: {
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_KONST, GX_CC_TEXC,
                        GX_CC_ZERO);
        break;
    }
    }

    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                    GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO,
                    GX_CA_TEXA);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                    GX_TRUE, GX_TEVPREV);

    if (sFlags & cStaticFlag_AlphaCompare) {
        GXSetAlphaCompare(GX_GEQUAL, 0, GX_AOP_AND, GX_ALWAYS, 0);
    } else {
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    }

    static const DrawGX::Blend BLEND_MODES[] = {
        DrawGX::BLEND_MUL, DrawGX::BLEND_SUB, DrawGX::BLEND_NORMAL};

    DrawGX::SetZMode(DrawGX::ZMODE_XLU);
    DrawGX::SetBlendMode(BLEND_MODES[blend]);
}

ShadowTexture::~ShadowTexture() {}

} // namespace EGG
