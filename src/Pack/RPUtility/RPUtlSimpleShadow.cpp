#include <Pack/RPGraphics.h>
#include <Pack/RPUtility.h>

#include <egg/gfxe.h>

#include <revolution/GX.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

RPUtlSimpleShadow::RPUtlSimpleShadow()
    : mpTexture(NULL), mWidth(0.0f), mHeight(0.0f) {}

void RPUtlSimpleShadow::SetTexture(const EGG::ResTIMG* pTexture) {
    mpTexture = pTexture;
    mWidth = mpTexture->width;
    mHeight = mpTexture->height;
}

const nw4r::math::MTX34& RPUtlSimpleShadow::GetViewMtx() {
    return RPGrpRenderer::sViewMtx;
}

void RPUtlSimpleShadow::Draw(const nw4r::math::VEC3& rPos,
                             const RPUtlDir& rDir, f32 alpha, f32 size) {
    GXColor color = {255, 255, 255, static_cast<u8>(alpha)};
    nw4r::math::VEC3 scale(size, size, 1.0f);

    nw4r::math::MTX34 modelMtx;
    nw4r::math::MTX34 viewModelMtx;

    RPUtlDirMath::MakeMtx(&modelMtx, rPos, rDir, scale);
    PSMTXConcat(GetViewMtx(), modelMtx, viewModelMtx);

    EGG::DrawGX::LoadTexture(mpTexture, GX_TEXMAP0);
    EGG::DrawGX::BeginDrawQuad(EGG::DrawGX::COLORCHAN_COLOR,
                               EGG::DrawGX::ZMODE_XLU,
                               EGG::DrawGX::BLEND_NORMAL, true, false);
    GXSetAlphaUpdate(GX_FALSE);
    EGG::DrawGX::DrawDL(EGG::DrawGX::DL_QUAD_TEXTURE, viewModelMtx, color);
}

// Not in the final game (stripped by the linker), but needed to order the
// float constants. The name and body are guesses.
void RPUtlSimpleShadow::ClearSize() {
    mWidth = 0.0f;
    mHeight = 0.0f;
}
