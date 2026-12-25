#ifndef RP_UTILITY_SHADOW_DRAWER_H
#define RP_UTILITY_SHADOW_DRAWER_H

#include <egg/math.h>
#include <nw4r/math.h>

#include <revolution/GX.h>

/**
 * @brief Cylinder for the shadow volumes of Baseball (RPUtlShadowVolume.cpp)
 * @details The ball and the fielders draw it twice, first the front and then
 * the back, and set the blend mode for each.
 */
class RPUtlShadowDrawer {

public:
    // NOTE: Name is a guess.
    static void SetCameraMtx(const nw4r::math::MTX34& rMtx);
    void drawShadow();

    RPUtlShadowDrawer() : unk30(2) {}

public:
    EGG::Matrix34f mLocalMtx; // at 0x0, place of the cylinder in the world
    u32 unk30;                // at 0x30, set to 2 and never used
    GXColor mColor;           // at 0x34

private:
    static nw4r::math::MTX34 sCameraMtx; // view matrix
};

#endif
