#ifndef EGG_GFXE_DRAW_PATH_DOF_H
#define EGG_GFXE_DRAW_PATH_DOF_H
#include <egg/types_egg.h>

#include <egg/gfxe/eggDrawPathBase.h>

namespace EGG {

// Forward declarations
class PostEffectBlur;
class PostEffectBlurSimple;
class PostEffectMask;
class PostEffectMaskDOF;
class TextureBuffer;

class DrawPathDOF : public DrawPathBase {
    friend class ScnRenderer;

public:
    // NOTE: Names are guesses.
    enum Type {
        cType_CopyZ,    // Depth comes from a copy of the Z buffer
        cType_FogZ,     // Depth comes from fog drawn over the screen
        cType_External, // Mask is made elsewhere
        cType_Lite,     // Blurred image is drawn as quads in the scene
    };

public:
    DrawPathDOF();
    virtual ~DrawPathDOF();         // at 0x8
    virtual u16 getNumStep() const; // at 0x1C
    virtual void internalCalc();    // at 0x24
    virtual void internalDraw(u16); // at 0x28

    // NOTE: Function names are guesses. The assertion strings are in
    // RPTnsCameraReplay, but their line numbers are not known.
    void setFocusDist(f32 dist) {
        mFocusDist = dist;
    }
    void setFocusRange(f32 range) {
#line 119
        EGG_ASSERT(range > 0.f);
        mFocusRange = range;
    }
    void setBlurRadius(f32 radius) {
#line 143
        EGG_ASSERT(radius > 0.f);
        mBlurRadius = radius;
    }
    void setType(Type type) {
        mType = type;
    }

private:
    enum Step {
        cStep_Capture,
        cStep_Release,
        cStep_Draw,

        cStep_Max
    };

    // NOTE: Names are guesses.
    enum {
        cFlag_BlurAlpha = 1 << 0,
        cFlag_LiteFormat = 1 << 4,
        cFlag_ZCompBeforeTex = 1 << 8,
    };

    enum Layer {
        cLayer_Near,
        cLayer_Far,

        cLayer_Max
    };

private:
    void internalDrawStandard(u16 step);
    void internalDrawLite(u16 step);

private:
    char UNK_0x7A[0x7C - 0x7A];
    u16 mFlags;                 // at 0x7C
    u8 mLayerAlpha[cLayer_Max]; // at 0x7E
    Type mType;                 // at 0x80
    f32 mFocusDist;  // at 0x84
    f32 mFocusRange; // at 0x88
    f32 mNearRange;  // at 0x8C
    f32 mBlurRadius; // at 0x90
    char UNK_0x94[0x9C - 0x94];
    u32 mBlurLevel;                     // at 0x9C
    PostEffectBlurSimple* mpBlurSimple; // at 0xA0
    PostEffectBlur* mpBlur;             // at 0xA4
    PostEffectMaskDOF* mpDOF;           // at 0xA8
    TextureBuffer* mpTexBuffer;         // at 0xAC
    PostEffectMask* mpMask;             // at 0xB0
};

} // namespace EGG

#endif
