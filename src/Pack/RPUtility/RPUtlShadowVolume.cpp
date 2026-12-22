#include <Pack/RPUtility.h>

#include <nw4r/math.h>

#include <revolution/GX.h>

nw4r::math::MTX34 RPUtlShadowDrawer::sCameraMtx;

/**
 * @brief Sets the view matrix of the shadows to draw
 */
void RPUtlShadowDrawer::SetCameraMtx(const nw4r::math::MTX34& rMtx) {
    sCameraMtx = rMtx;
}

/**
 * @brief Draws basic shadows.
 */
void RPUtlShadowDrawer::drawShadow() {
    nw4r::math::MTX34 ab;

    nw4r::math::MTX34Mult(&ab, &sCameraMtx, &mLocalMtx);
    GXLoadPosMtxImm(ab, GX_PNMTX0);
    GXLoadNrmMtxImm(ab, GX_PNMTX0);
    GXSetChanMatColor(GX_COLOR0A0, mColor);
    GXDrawCylinder(16);
}
