#include <egg/gfxe.h>
#include <egg/gfxe/eggLightManager.h>
#include <egg/gfxe/eggLightObject.h>
#include <egg/gfxe/eggLightTexture.h>
#include <egg/gfxe/eggLightTextureManager.h>
#include <egg/prim.h>

#include <nw4r/g3d.h>
#include <nw4r/math.h>

#include <revolution/GX.h>

#include <cstring>

namespace EGG {

template <> const char* IBinary<LightTextureManager>::spExtension = "blmap";

LightTextureManager::LightTextureManager(const LightManager* pManager)
    : mFlags(cFlag_ClearWorkSpace | cFlag_Enable | cFlag_5 | cFlag_6),
      mTexNum(0),
      mppLightTextures(NULL),
      mpLightManager(pManager),
      mDrawFlags(0),
      mLightObjectMax(LIGHT_OBJ_MAX),
      mppLightObjs(NULL) {

    EGG_ASSERT_LINE(36, pManager);

    mppLightTextures = new LightTexture*[LIGHT_TEX_MAX];
    for (int i = 0; i < LIGHT_TEX_MAX; i++) {
        mppLightTextures[i] = NULL;
    }

    mppLightObjs = new const LightObject*[mLightObjectMax];
    for (int i = 0; i < mLightObjectMax; i++) {
        mppLightObjs[i] = NULL;
    }
}

u16 LightTextureManager::createTexture(const char* pName) {
    EGG_ASSERT_LINE(78, mTexNum < getMax());

    for (int i = 0; i < mTexNum; i++) {
        if (std::strcmp(pName, mppLightTextures[i]->getName()) == 0) {
            return i;
        }
    }

    mppLightTextures[mTexNum] = new LightTexture(mTexNum, pName, this);
    mppLightTextures[mTexNum]->configure();

    return mTexNum++;
}

u16 LightTextureManager::replaceModelTexture(int index, ModelEx* pMdl) const {
    EGG_ASSERT_LINE(121, pMdl);
    EGG_ASSERT_LINE(122, 0 <= index && index < mTexNum);

    GXTexObj tobj;
    mppLightTextures[index]->getTexObj(&tobj);

    TextureReplaceResult resultSet[255];
    u16 resultNum =
        pMdl->replaceTexture(mppLightTextures[index]->getName(), tobj, false,
                             resultSet, ARRAY_SIZE(resultSet), false);

    pMdl->replaceTexture(mppLightTextures[index]->getName(), tobj, false, NULL,
                         0, true);

    for (int i = 0; i < resultNum; i++) {
        u16 matIdx = resultSet[i].materialID;
        GXTexCoordID coord = static_cast<GXTexCoordID>(resultSet[i].texCoordID);

        nw4r::g3d::ResTexSrt srt = pMdl->getResMat(matIdx).GetResTexSrt();
        EGG_ASSERT_LINE(138, srt.IsValid());

        srt.SetMapMode(
            coord,                                                     //
            nw4r::g3d::G3DState::SCNDEPENDENT_TEXMTX_FUNCTYPE_SRC_NRM, //
            -1, -1);

        nw4r::g3d::ResMatTexCoordGen gen =
            pMdl->getResMat(matIdx).GetResMatTexCoordGen();
        EGG_ASSERT_LINE(144, gen.IsValid());

        GXTexGenType func;
        GXTexGenSrc param;
        GXBool normalize;
        u32 postMtx;
        gen.GXGetTexCoordGen2(coord, &func, &param, &normalize, &postMtx);

        gen.GXSetTexCoordGen2(coord, GX_TG_MTX3x4, GX_TG_NRM, GX_TRUE, postMtx);
        gen.EndEdit();
    }

    return resultNum;
}

int LightTextureManager::getTextureIndex(const char* pName) const {
    for (int i = 0; i < mTexNum; i++) {
        if (std::strcmp(pName, mppLightTextures[i]->getName()) == 0) {
            return i;
        }
    }

    return -1;
}

// The linker strips this function because nothing calls it. Only the text of the
// assert is known (it is in the string pool), so the rest is a guess.
LightTexture* LightTextureManager::getTexture(const char* pName) const {
    int tex_index = getTextureIndex(pName);
    EGG_ASSERT(tex_index != -1);

    return mppLightTextures[tex_index];
}

void LightTextureManager::correctLightObject() {
    int i;
    int num = 0;

    for (i = 0; i < mpLightManager->GetNum(); i++) {
        const LightObject* p_obj = mpLightManager->GetLightObj(i);
#line 234
        EGG_ASSERT(p_obj);

        if (p_obj->IsEnable() && p_obj->IsEnableTexture()) {
            mppLightObjs[num] = p_obj;

            if (++num >= mLightObjectMax) {
                break;
            }
        }
    }

    for (; num < mLightObjectMax; num++) {
        mppLightObjs[num] = NULL;
    }
}

void LightTextureManager::frameReset() {
    correctLightObject();
    mFlags &= ~cFlag_1;
    mDrawFlags = 0;
}

void LightTextureManager::drawAndCaptureTexture(LightManager* /* pManager */,
                                                const Screen::DataEfb& /* rEfb */,
                                                f32 x, f32 y, f32 width,
                                                f32 height) {
    bool setPixelFormat = isFlag5();
    u32 viewFlag = 1 << mpLightManager->GetCurrentView();

    if (!(mFlags & cFlag_Enable) || (mDrawFlags & viewFlag) || mTexNum == 0) {
        return;
    }

    // Use the lines of the frame buffer below the visible picture
    if (mFlags & cFlag_6) {
        x = 0.0f;
        y = StateGX::getEfbHeight();
        width = StateGX::getEfbWidth();
        height = 528 - StateGX::getEfbHeight();
    }

    mDrawFlags |= viewFlag;

    StateGX::AutoColorUpdate color(true);
    StateGX::AutoAlphaUpdate alpha(false);

    LightTexture::initDrawSetting(x + (static_cast<u16>(x) & 1),
                                  y + (static_cast<u16>(y) & 1), width, height);

    TextureBuffer* pBuffer = NULL;

    u16 posX, posY, texWidth, texHeight;
    LightTexture::getDrawSetting(&posX, &posY, &texWidth, &texHeight, mTexNum);
    texWidth += texWidth % 4;
    texHeight += texHeight % 4;

    if (!(mFlags & cFlag_6) && (mFlags & cFlag_2)) {
        pBuffer = TextureBuffer::alloc(texWidth, texHeight, GX_TF_RGBA8);
        pBuffer->capture(posX, posY, false, -1);
    }

    if (setPixelFormat) {
        StateGX::setPixelFormatGX(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
    }

    for (int i = 0; i < mTexNum; i++) {
        mppLightTextures[i]->draw();
    }

    for (int i = 0; i < mTexNum; i++) {
        mppLightTextures[i]->capture(setPixelFormat && isEnableClearWorkSpace());
    }

    if (setPixelFormat) {
        StateGX::setPixelFormatGX(StateGX::getDefaultPixelFormat(),
                                  StateGX::getDefaultZFmt16());
    }

    if (!(mFlags & cFlag_6)) {
        StateGX::AutoColorUpdate color(true);
        StateGX::AutoAlphaUpdate alpha(true);

        if (isEnableClearWorkSpace() || pBuffer != NULL) {
            nw4r::math::MTX44 proj;
            C_MTXOrtho(proj, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f);
            StateGX::GXSetProjection_(proj, GX_ORTHOGRAPHIC);
            StateGX::GXSetViewport_(posX, posY, texWidth, texHeight, 0.0f,
                                    1.0f);
            StateGX::GXSetScissor_(posX, posY, texWidth, texHeight);
            StateGX::GXSetScissorBoxOffset_(0, 0);

            nw4r::math::MTX34 mtx;
            nw4r::math::MTX34Identity(&mtx);

            if (pBuffer != NULL) {
                DrawGX::BeginDrawScreen(true, true, false);
                DrawGX::SetBlendMode(DrawGX::BLEND_NONE);
                GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA,
                               GX_LO_CLEAR);
                pBuffer->load(GX_TEXMAP0);
                DrawGX::DrawDL(DrawGX::DL_SCREEN_TEXTURE, mtx, DrawGX::WHITE);
                pBuffer->free();
            } else {
#line 382
                EGG_ASSERT(isEnableClearWorkSpace());

                if (setPixelFormat) {
                    DrawGX::BeginDrawScreen(true, false, true);
                    DrawGX::SetBlendMode(DrawGX::BLEND_NONE);
                    DrawGX::DrawDL(DrawGX::DL_SCREEN, mtx,
                                   StateGX::getEfbClearColor());
                }
            }
        }
    }

    GXInvalidateTexAll();
}

const char* LightTextureManager::GetBinaryType() const {
    return "LMAP";
}

// NOTE: The name is a guess.
inline void
LightTextureManager::setTextureBinary(const LightTexture::Bin& rBin) {
    for (int i = 0; i < mTexNum; i++) {
        if (std::strcmp(rBin.data.name, mppLightTextures[i]->getName()) == 0) {
            mppLightTextures[i]->SetBinary(&rBin);
            break;
        }
    }
}

void LightTextureManager::SetBinaryInner(const Bin& rBin) {
    switch (rBin.header.version) {
    case 0: {
        const LightTexture::Bin* pTexture =
            reinterpret_cast<const LightTexture::Bin*>(&rBin + 1);

        for (int i = 0; i < rBin.data.texNum; i++) {
            setTextureBinary(*pTexture);

            pTexture = reinterpret_cast<const LightTexture::Bin*>(
                reinterpret_cast<const u8*>(pTexture) + pTexture->header.size);
        }
        break;
    }
    }
}

void LightTextureManager::GetBinaryInner(Bin* pBin) const {
    LightTexture::Bin* pTexture = reinterpret_cast<LightTexture::Bin*>(pBin + 1);

    pBin->data.texNum = mTexNum;

    for (int i = 0; i < mTexNum; i++) {
        mppLightTextures[i]->GetBinary(pTexture);

        pBin->header.size += pTexture->header.size;
        pTexture = reinterpret_cast<LightTexture::Bin*>(
            reinterpret_cast<u8*>(pTexture) + pTexture->header.size);
    }
}

u8 LightTextureManager::GetVersion() const {
    return VERSION;
}

} // namespace EGG
