#ifndef EGG_GFXE_DRAW_PATH_BLOOM_H
#define EGG_GFXE_DRAW_PATH_BLOOM_H
#include <egg/types_egg.h>

#include <egg/core.h>
#include <egg/gfxe/eggDrawPathBase.h>

namespace EGG {

// Forward declarations
class PostEffectBlur;
class PostEffectBlurGather;
class PostEffectBlurSimple;
class PostEffectMask;
class PostEffectSimple;
class TextureBuffer;

class DrawPathBloom : public DrawPathBase, public IBinary<DrawPathBloom> {
    friend class ScnRenderer;

public:
    // NOTE: Names are guesses.
    struct BlurStage {
        f32 radius;    // at 0x0
        f32 intensity; // at 0x4
        f32 unk8[6];   // at 0x8
    };

    struct BinData {
        enum {
            cFlag_Gather2 = 1 << 0,    // Add a second, wider blur
            cFlag_BlurTwice = 1 << 1,  // Run the simple blur two times
            cFlag_HalfSize = 1 << 2,   // Half size instead of a quarter
            cFlag_CircleBlur = 1 << 3, // Circle blur instead of the simple one
        };

        f32 threshold;       // at 0x0
        GXColor maskColor;   // at 0x4
        GXColor drawColor;   // at 0x8
        u16 flags;           // at 0xC
        u16 unkE;            // at 0xE
        BlurStage blur;      // at 0x10
        BlurStage circle[2]; // at 0x30
        u8 blendMode;        // at 0x70
        u8 circleNum;        // at 0x71
        u8 unk72[26];        // at 0x72
        f32 gatherScale0;    // at 0x8C
        f32 gatherScale1;    // at 0x90
    };

public:
    DrawPathBloom();
    virtual ~DrawPathBloom();       // at 0x8
    virtual u16 getNumStep() const {
        return cStep_Max;
    }                               // at 0x1C
    virtual void internalCalc();    // at 0x24
    virtual void internalDraw(u16); // at 0x28

    virtual void SetBinaryInner(const Bin&);   // at 0x8
    virtual void GetBinaryInner(Bin*) const;   // at 0xC
    virtual const char* GetBinaryType() const; // at 0x10
    virtual u8 GetVersion() const {
        return 1;
    } // at 0x18

    void setFlag8() {
        mFlags |= cFlag_Alpha;
    }
    void clearFlag8() {
        mFlags &= ~cFlag_Alpha;
    }
    // NOTE: Name is a guess.
    bool isFlag8() const {
        return mFlags & cFlag_Alpha;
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
        cFlag_Calc = 1 << 0,      // Give the settings to the effects each frame
        cFlag_MaskAlpha = 1 << 1, // Mask uses the texture alpha
        cFlag_WorkHide = 1 << 2,  // Can use the small work buffer
        cFlag_Alpha = 1 << 3,     // Capture the alpha of the framebuffer
    };

private:
    u8 mFlags;                          // at 0x80
    PostEffectMask* mpMask;             // at 0x84
    PostEffectBlur* mpBlur;             // at 0x88
    PostEffectBlur* mpBlurWide;         // at 0x8C
    PostEffectBlurSimple* mpBlurSimple; // at 0x90
    PostEffectBlurGather* mpBlurGather; // at 0x94
    PostEffectSimple* mpSimple;         // at 0x98
    TextureBuffer* mpTexBuffer;         // at 0x9C
    BinData mData;                      // at 0xA0
};

} // namespace EGG

#endif
