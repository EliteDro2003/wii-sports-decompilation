#include <Pack/RPGraphics.h>

#include <egg/gfxe.h>

#include <nw4r/math.h>

#include <revolution/GX.h>

/******************************************************************************
 *
 * RPGrpView
 *
 ******************************************************************************/

/**
 * @brief Clipper of all views
 */
RPGrpView::Clipper RPGrpView::sClipper;

/**
 * @brief Number of model scene IDs. Not read.
 */
u8 RPGrpView::sDrawSceneMax = 0;

/**
 * @brief Constructor
 *
 * @param no View ID
 */
RPGrpView::RPGrpView(u8 no)
    : mViewNo(no),
      mDrawScene(0),
      mFlags(EFlag_DrawEffect | EFlag_SysDraw | EFlag_SysCalc),
      mProjType(EProjType_Max),
      mClearColor((GXColor){0, 0, 0, 255}),
      mpScreen(NULL),
      mpNext(NULL),
      mpScreenEffect(NULL) {}

/**
 * @brief Sets up the view before the first frame. Does nothing here.
 */
void RPGrpView::Configure() {}

/**
 * @brief Gives the view a screen effect, with settings that change nothing
 */
void RPGrpView::CreateScreenEffect() {
    mpScreenEffect = new ScreenEffect();
}

/**
 * @brief Calculates the view after the scene has calculated its objects:
 * updates the clipper
 */
void RPGrpView::Calc() {
    RPGrpView::PrepareDraw();
}

/**
 * @brief Prepares the view before it is drawn: updates the clipper, if this
 * is a perspective view
 */
void RPGrpView::PrepareDraw() {
    if (!IsSysCalc()) {
        return;
    }

    if (mProjType == EProjType_Persp) {
        sClipper.Calc(GetEnableScreen());
    }
}

/**
 * @brief Clears the framebuffer area of the view as its flags say, then draws
 * the screen effect over the area
 */
void RPGrpView::ClearBuffer() {
    GXColor clearColor = EGG::StateGX::getEfbClearColor();
    u8 flags = 0;

    if (mFlags & EFlag_FillBufferColor) {
        clearColor.r = GetClearColor().r;
        clearColor.g = GetClearColor().g;
        clearColor.b = GetClearColor().b;

        flags |= EGG::Screen::FILLBUFFER_COLOR;
        EGG::StateGX::s_flag |= EGG::StateGX::cFlag_0;
    } else {
        EGG::StateGX::s_flag &= ~EGG::StateGX::cFlag_0;
    }

    if (mFlags & EFlag_FillBufferAlpha) {
        clearColor.a = GetClearColor().a;

        flags |= EGG::Screen::FILLBUFFER_ALPHA;
        EGG::StateGX::s_flag |= EGG::StateGX::cFlag_1;
    } else {
        EGG::StateGX::s_flag &= ~EGG::StateGX::cFlag_1;
    }

    if (mFlags & EFlag_FillBufferDepth) {
        // This clears the depth, with a texture of depth values
        flags |= EGG::Screen::FILLBUFFER_TEXTURE;
    }

    if (flags != 0) {
        GetEnableScreen()->FillBufferGX(flags, GetClearColor());
        EGG::StateGX::setEfbClearColor(clearColor);
    }

    if (mpScreenEffect != NULL) {
        mpScreenEffect->Draw(GetEnableScreen());
    }
}

/**
 * @brief Attaches a new screen to this view
 *
 * @param pScreen New screen (NULL for the root screen)
 * @return Previously attached screen
 */
RPGrpScreen* RPGrpView::AttachScreen(RPGrpScreen* pScreen) {
    RPGrpScreen* pOldScreen = mpScreen;
    mpScreen = pScreen;
    return pOldScreen;
}

/**
 * @brief Sets the camera matrix and the GX projection of this view
 */
void RPGrpView::SetProjectionGX() const {
    EGG::DrawGX::SetCameraMtx(GetEnableCamera()->GetSavedCameraMatrix());

    EGG::Screen clone(*GetEnableScreen());

    switch (mProjType) {
    case EProjType_Persp: {
        clone.SetProjectionType(EGG::Screen::PROJ_PERSP);
        break;
    }

    case EProjType_Ortho: {
        // Do not clip layouts by their depth
        if (GetType() == EType_Render2D) {
            clone.SetNearZ(-10000.0f);
            clone.SetFarZ(10000.0f);
        }

        clone.SetProjectionType(EGG::Screen::PROJ_ORTHO);
        break;
    }

    default: {
        break;
    }
    }

    clone.SetProjectionGX();
}

/**
 * @brief Converts a position from world-space to screen-space
 *
 * Without a camera, the position is in view-space instead.
 *
 * @param[out] pScreenPos Position in screen-space
 * @param rWorldPos Position in world-space
 */
void RPGrpView::GetWorldToScreen(nw4r::math::VEC3* pScreenPos,
                                 const nw4r::math::VEC3& rWorldPos) const {
    if (GetCamera() != NULL) {
        GetCamera()->GetWorldToScreen(pScreenPos, rWorldPos, GetEnableScreen());
    } else {
        GetEnableScreen()->GetViewToScreen(pScreenPos, rWorldPos);
    }
}

/**
 * @brief Converts a position from screen-space to world-space
 *
 * Without a camera, the result is in view-space instead.
 *
 * @param[out] pWorldPos Position in world-space
 * @param rScreenPos Position in screen-space
 */
void RPGrpView::GetScreenToWorld(nw4r::math::VEC3* pWorldPos,
                                 const nw4r::math::VEC2& rScreenPos) const {
    if (GetCamera() != NULL) {
        GetCamera()->GetScreenToWorld(pWorldPos, rScreenPos, GetEnableScreen());
    } else {
        GetEnableScreen()->GetScreenToView(pWorldPos, rScreenPos);
    }
}

/**
 * @brief Gets the attached screen, or the root screen if there is none
 */
RPGrpScreen* RPGrpView::GetEnableScreen() const {
    return GetScreen() != NULL ? GetScreen() : &RPGrpScreen::GetRootScreen();
}

/**
 * @brief Gets the attached camera, or the default camera if there is none
 */
RPGrpCamera* RPGrpView::GetEnableCamera() const {
    if (GetCamera() != NULL) {
        return GetCamera();
    }

    return &RPGrpCamera::GetDefaultCamera();
}

/**
 * @brief Tests whether a sphere is outside of the view
 *
 * Right only for a perspective view, from its PrepareDraw until the next view,
 * because all views share the clipper.
 *
 * @param rPos Center of the sphere, in world-space
 * @param radius Radius of the sphere
 * @return Whether no part of the sphere can be visible
 */
bool RPGrpView::Clip(const nw4r::math::VEC3& rPos, f32 radius) const {
    nw4r::math::VEC3 local;
    nw4r::math::VEC3TransformCoord(
        &local, &GetEnableCamera()->GetSavedCameraMatrix(), &rPos);

    return sClipper.Clip(GetEnableScreen(), local, radius);
}

/******************************************************************************
 *
 * Clipper
 *
 ******************************************************************************/

/**
 * @brief Calculates the side planes from the near rectangle of a screen's
 * projection
 *
 * @param pScreen Screen of the view
 */
void RPGrpView::Clipper::Calc(const RPGrpScreen* pScreen) {
    f32 ny = pScreen->GetNearZ() * pScreen->GetTanFovy();
    f32 nx = ny * pScreen->GetWidth() / pScreen->GetHeight();

    nw4r::math::VEC3 bl(-nx, -ny, -pScreen->GetNearZ());
    nw4r::math::VEC3 tl(-nx, ny, -pScreen->GetNearZ());
    nw4r::math::VEC3 tr(nx, ny, -pScreen->GetNearZ());
    nw4r::math::VEC3 br(nx, -ny, -pScreen->GetNearZ());

    nw4r::math::VEC3Cross(&mLeft, &tl, &bl);
    nw4r::math::VEC3Cross(&mTop, &tr, &tl);
    nw4r::math::VEC3Cross(&mRight, &br, &tr);
    nw4r::math::VEC3Cross(&mBottom, &bl, &br);

    nw4r::math::VEC3Normalize(&mLeft, &mLeft);
    nw4r::math::VEC3Normalize(&mTop, &mTop);
    nw4r::math::VEC3Normalize(&mRight, &mRight);
    nw4r::math::VEC3Normalize(&mBottom, &mBottom);
}

/**
 * @brief Tests whether a sphere is outside of the view
 *
 * @param pScreen Screen of the view
 * @param rPos Center of the sphere, in view-space
 * @param radius Radius of the sphere
 * @return Whether no part of the sphere can be visible
 */
bool RPGrpView::Clipper::Clip(const RPGrpScreen* pScreen,
                              const nw4r::math::VEC3& rPos, f32 radius) {
    // In front of the near plane or behind the far plane
    if (-rPos.z < pScreen->GetNearZ() - radius ||
        -rPos.z > pScreen->GetFarZ() + radius) {

        return true;
    }

    // Outside of a side plane
    if (rPos.x * mLeft.x + rPos.y * mLeft.y + rPos.z * mLeft.z > radius) {
        return true;
    }

    if (rPos.x * mTop.x + rPos.y * mTop.y + rPos.z * mTop.z > radius) {
        return true;
    }

    if (rPos.x * mRight.x + rPos.y * mRight.y + rPos.z * mRight.z > radius) {
        return true;
    }

    if (rPos.x * mBottom.x + rPos.y * mBottom.y + rPos.z * mBottom.z > radius) {
        return true;
    }

    return false;
}

/******************************************************************************
 *
 * ScreenEffect
 *
 ******************************************************************************/

/**
 * @brief Constructor
 */
RPGrpView::ScreenEffect::ScreenEffect() {
    mColorMultiply = EGG::DrawGX::WHITE;
    mColorAdd = EGG::DrawGX::BLACK;
    mColorBlend = (GXColor){0, 0, 0, 0};

    mBlurOffset = 1.2f;
    mBlurAlpha = 0;
}

/**
 * @brief Draws the effect over a screen: first the blur, then the colors
 *
 * @param pScreen Screen of the view
 */
void RPGrpView::ScreenEffect::Draw(const RPGrpScreen* pScreen) {
    bool needBlur = mBlurAlpha > 0;

    bool needMul = mColorMultiply.r != 255 || mColorMultiply.g != 255 ||
                   mColorMultiply.b != 255;

    bool needAdd = (mColorAdd.r != 0 || mColorAdd.g != 0 || mColorAdd.b != 0) &&
                   mColorAdd.a > 0;

    bool needNormal = mColorBlend.a > 0;

    if (needBlur || needMul || needAdd || needNormal) {
        // Draw in 2D, from the top left corner of the screen
        EGG::StateGX::GXSetColorUpdate_(true);
        EGG::StateGX::GXSetAlphaUpdate_(false);

        GXInvalidateTexAll();

        EGG::Screen clone(*pScreen);
        clone.SetNearZ(0.0f);
        clone.SetFarZ(1.0f);
        clone.SetCanvasMode(EGG::Screen::CANVAS_LU);
        clone.SetProjectionType(EGG::Screen::PROJ_ORTHO);
        clone.SetProjectionGX();

        const EGG::Screen::DataEfb& rEfb = pScreen->GetDataEfb();
        u16 x = static_cast<u16>(rEfb.vp.x);
        u16 y = static_cast<u16>(rEfb.vp.y);
        // Size of the capture that is blurred
        u16 halfWidth = static_cast<u16>(rEfb.vp.width / 2);
        u16 halfHeight = static_cast<u16>(rEfb.vp.height / 2);

        if (needBlur) {
            // Half-size copy of the screen, which is blurred
            EGG::TextureBuffer* pScreenCapture = EGG::TextureBuffer::alloc( //
                halfWidth,                                                  //
                halfHeight,                                                 //
                GX_TF_RGBA8);

            // Backup of the corner where the blur is drawn
            EGG::TextureBuffer* pScreenBackup = EGG::TextureBuffer::alloc( //
                halfWidth / 2,                                             //
                halfHeight / 2,                                            //
                GX_TF_RGBA8);

            // Quarter-size result of the blur
            EGG::TextureBuffer* pEffectCapture = EGG::TextureBuffer::alloc( //
                halfWidth / 2,                                              //
                halfHeight / 2,                                             //
                GX_TF_RGBA8);

            // Save the corner that the blur overwrites
            pScreenBackup->capture(x, y);

            // Copy the screen
            pScreenCapture->setVFilterBlur();
            pScreenCapture->capture(x, y, true);

            EGG::PostEffectBlurSimple eff;
            eff.configure();
            eff.setOffset(mBlurOffset);
            eff.setBlendMode(EGG::PostEffectBase::cBlendMode_None);
            eff.setTevScale(GX_CS_SCALE_1);
            eff.setAlpha(200);
            eff.setUseMask(false);
            eff.setCapTexture(pScreenCapture);

            // Draw the blur in the top left corner, at a quarter of the size
            pScreenCapture->setLoadMap(GX_TEXMAP0);
            eff.draw(pScreen->GetWidth() / 4.0f, pScreen->GetHeight() / 4.0f);

            // Copy the result
            pEffectCapture->setVFilterBlur();
            pEffectCapture->capture(x, y);

            nw4r::math::MTX34 proj;
            EGG::DrawGX::BeginDrawScreen(true, true, true);

            // Restore the corner
            PSMTXScale(                      //
                proj,                        //
                pScreen->GetWidth() / 4.0f,  //
                pScreen->GetHeight() / 4.0f, //
                1.0f);
            pScreenBackup->load(GX_TEXMAP0);
            EGG::DrawGX::DrawScreenTexture(proj, EGG::DrawGX::WHITE);

            // Draw the result over the whole screen
            PSMTXScale(proj, pScreen->GetWidth(), pScreen->GetHeight(), 1.0f);
            pEffectCapture->load(GX_TEXMAP0);
            GXColor color = (GXColor){255, 255, 255, mBlurAlpha};
            EGG::DrawGX::DrawScreenTexture(proj, color);

            pScreenBackup->free();
            pScreenCapture->free();
            pEffectCapture->free();
        }

        // Draw the colors over the whole screen
        if (needMul || needAdd || needNormal) {
            EGG::DrawGX::BeginDrawScreen(true, false, false);

            nw4r::math::MTX34 proj;
            PSMTXScale(proj, pScreen->GetWidth(), pScreen->GetHeight(), 1.0f);

            if (needMul) {
                EGG::DrawGX::SetBlendMode(EGG::DrawGX::BLEND_MUL);
                EGG::DrawGX::DrawScreen(proj, mColorMultiply);
            }

            if (needAdd) {
                EGG::DrawGX::SetBlendMode(EGG::DrawGX::BLEND_ADD_ALPHA);
                EGG::DrawGX::DrawScreen(proj, mColorAdd);
            }

            if (needNormal) {
                EGG::DrawGX::SetBlendMode(EGG::DrawGX::BLEND_NORMAL);
                EGG::DrawGX::DrawScreen(proj, mColorBlend);
            }
        }
    }
}
