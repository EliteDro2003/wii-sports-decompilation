#ifndef EGG_GFXE_DRAW_PATH_SHADOW_VOLUME_H
#define EGG_GFXE_DRAW_PATH_SHADOW_VOLUME_H
#include <egg/types_egg.h>

#include <egg/gfxe/eggDrawPathBase.h>

#include <revolution/GX.h>

namespace EGG {

class DrawPathShadowVolume : public DrawPathBase {
    friend class ScnRenderer;

public:
    DrawPathShadowVolume();
    virtual ~DrawPathShadowVolume(); // at 0x8
    virtual u16 getNumStep() const;  // at 0x1C
    virtual void internalCalc();     // at 0x24
    virtual void internalDraw(u16);  // at 0x28

    // NOTE: Name is a guess (RPGolDrawManager).
    void setColor(const GXColor& rColor) {
        mColor = rColor;
    }
    // NOTE: Name is a guess (RPGrpDrawPathManager).
    void setKeepAlpha() {
        mShadowFlags |= cFlag_KeepAlpha;
    }

private:
    enum Step {
        cStep_Begin,
        cStep_DrawVolume,
        cStep_DrawShadow,

        cStep_Max
    };

private:
    // NOTE: Names are guesses. Only mpFull is known, from an assertion.
    enum {
        cFlag_HalfSize = 1 << 0,  // Shadow texture is half size
        cFlag_KeepAlpha = 1 << 1, // Save the alpha of the framebuffer
        cFlag_NoDraw = 1 << 3,
        cFlag_NoRestore = 1 << 5, // Do not put the saved screen back
    };

    enum Blend {
        cBlend_MulInv,
        cBlend_Sub,
        cBlend_Normal,

        cBlend_Max
    };

private:
    char UNK_0x7A[0x7C - 0x7A];
    u16 mShadowFlags;       // at 0x7C
    u8 mClearAlpha;         // at 0x7E
    TextureBuffer* mpFull;  // at 0x80
    TextureBuffer* mpDepth; // at 0x84
    GXColor mColor;         // at 0x88
    Blend mBlend;           // at 0x8C
    u32 mDrawFlag;          // at 0x90
    s16 mFogID;             // at 0x94
};

} // namespace EGG

#endif
