#ifndef EGG_GFXE_POST_EFFECT_MASK_DOF_H
#define EGG_GFXE_POST_EFFECT_MASK_DOF_H
#include <egg/types_egg.h>

#include <egg/gfxe/eggPostEffectBase.h>
#include <egg/prim.h>

#include <revolution/GX.h>

namespace EGG {

// Forward declarations
class CpuTexture;
class TextureBuffer;

/**
 * Turns the Z buffer into a mask for the depth of field effect.
 *
 * The texture that is drawn holds the depth. An indirect lookup turns it into
 * one of three colors: near, center or far.
 */
class PostEffectMaskDOF : public PostEffectBase {
public:
    // NOTE: Names are guesses.
    enum Mode {
        cMode_Linear, // Depth range is scaled into the texture
        cMode_Center, // Focus around the center, with a fixed width
        cMode_Table,  // Lookup in the 16-bit table
        cMode_Fog     // Depth was drawn as fog, so there is nothing to scale
    };

public:
    PostEffectMaskDOF();
    virtual ~PostEffectMaskDOF() {}     // at 0x8
    virtual void draw(f32 w, f32 h);    // at 0x10
    virtual void reset();               // at 0x14
    virtual void setMaterialInternal(); // at 0x18

    // NOTE: Function names are guesses, from the assertions.
    void setStart(f32 start) {
#line 69
        EGG_ASSERT(start >= 0.f && start <= 1.f);
        mStart = start;
    }
    void setEnd(f32 end) {
#line 71
        EGG_ASSERT(end >= 0.f && end <= 1.f);
        mEnd = end;
    }
    void setCenter(f32 center) {
#line 73
        EGG_ASSERT(center >= 0.f && center <= 1.f);
        mCenter = center;
    }
    void setMode(Mode mode) {
        mMode = mode;
    }

private:
    enum {
        cFlag_UpdateTable = 1 << 2,
        cFlag_RoundScale = 1 << 3,
    };

private:
    void setUpGradation();
    void updateGradation(); // NOTE: Name is a guess
    void loadDstScreen();   // NOTE: Name is a guess

    static const GXColor& getCenterColor();
    static const GXColor& getFarColor();
    static const GXColor& getNearColor();

private:
    u8 mFlags;                   // at 0x20
    u32 unk24;                   // at 0x24
    CpuTexture* mpGradation;     // at 0x28
    TextureBuffer* m_pDstScreen; // at 0x2C
    CpuTexture* mpTable;         // at 0x30
    f32 mCenter;                 // at 0x34
    f32 mStart;                  // at 0x38
    f32 mEnd;                    // at 0x3C
    f32 mTexCoordX;              // at 0x40
    f32 mTexCoordY;              // at 0x44
    f32 mWidth;                  // at 0x48
    Mode mMode;                  // at 0x4C
};

} // namespace EGG

#endif
