#ifndef EGG_GFXE_POST_EFFECT_BLUR_SIMPLE_H
#define EGG_GFXE_POST_EFFECT_BLUR_SIMPLE_H
#include <egg/types_egg.h>

#include <egg/gfxe/eggPostEffectBase.h>

namespace EGG {

class PostEffectBlurSimple : public PostEffectBase {
public:
    PostEffectBlurSimple();
    virtual ~PostEffectBlurSimple() {}  // at 0x8
    virtual void reset();               // at 0x14
    virtual void setMaterialInternal(); // at 0x18

    // NOTE: The names below are guesses, from reset and setMaterialInternal.
    void setOffset(f32 offset) {
        mOffset = offset;
    }
    void setAlpha(u8 alpha) {
        mAlpha = alpha;
    }
    void setTevScale(GXTevScale scale) {
        mTevScale = scale;
    }
    void setUseMask(bool use) {
        mUseMask = use;
    }

private:
    f32 mOffset;          // at 0x20
    GXColor mColor;       // at 0x24
    u8 mAlpha;            // at 0x28
    GXTevScale mTevScale; // at 0x2C
    bool mUseMask;        // at 0x30
};

} // namespace EGG

#endif
