#ifndef EGG_GFXE_DRAW_PATH_DOF_H
#define EGG_GFXE_DRAW_PATH_DOF_H
#include <egg/types_egg.h>

#include <egg/gfxe/eggDrawPathBase.h>

namespace EGG {

class DrawPathDOF : public DrawPathBase {
    friend class ScnRenderer;

public:
    // NOTE: Names are guesses.
    enum Type {
        cType_CopyZ, // Depth comes from a copy of the Z buffer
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
        cStep_0,
        cStep_1,
        cStep_2,
        cStep_3,

        cStep_Max
    };

private:
    char UNK_0x7C[0x80 - 0x7C];
    Type mType;      // at 0x80, name is a guess
    f32 mFocusDist;  // at 0x84
    f32 mFocusRange; // at 0x88
    f32 unk8C;       // at 0x8C
    f32 mBlurRadius; // at 0x90
    char UNK_0x94[0xB4 - 0x94];
};

} // namespace EGG

#endif
