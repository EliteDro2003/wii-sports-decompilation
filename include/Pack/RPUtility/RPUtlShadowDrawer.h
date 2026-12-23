#ifndef RP_UTILITY_SHADOW_DRAWER_H
#define RP_UTILITY_SHADOW_DRAWER_H

#include <egg/math.h>
#include <nw4r/math.h>

#include <revolution/GX.h>

class RPUtlShadowDrawer {

public:
    // NOTE: Name is a guess.
    static void SetCameraMtx(const nw4r::math::MTX34& rMtx);
    void drawShadow();

    RPUtlShadowDrawer() : unk30(2) {}

public:
    EGG::Matrix34f mLocalMtx; // at 0x0
    u32 unk30;
    GXColor mColor; // at 0x34

private:
    static nw4r::math::MTX34 sCameraMtx;
};

#endif
