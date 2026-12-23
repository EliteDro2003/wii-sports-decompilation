#ifndef EGG_GFXE_DRAW_PATH_XLU_SNAP_H
#define EGG_GFXE_DRAW_PATH_XLU_SNAP_H
#include <egg/types_egg.h>

#include <egg/gfxe/eggDrawPathBase.h>

namespace EGG {

class DrawPathXluSnap : public DrawPathBase {
    friend class ScnRenderer;

public:
    DrawPathXluSnap();
    virtual ~DrawPathXluSnap();     // at 0x8
    virtual u16 getNumStep() const; // at 0x1C
    virtual void internalCalc();    // at 0x24
    virtual void internalDraw(u16); // at 0x28

    // NOTE: Name is a guess.
    void setFlag(u8 flag) {
        mSnapFlags |= flag;
    }

    // NOTE: Name is a guess (RPSportsKokeshiMgr).
    void setAlpha(u8 alpha) {
        mAlpha = alpha;
    }

private:
    enum Step {
        cStep_CaptureBack, // Before the translucent models
        cStep_CaptureXlu,  // After the translucent models
        cStep_Draw,
        cStep_DrawLate,

        cStep_Max
    };

private:
    // NOTE: Names are guesses.
    enum {
        cFlag_KeepBack = 1 << 0, // Put the background back after the capture
        cFlag_CaptureZ = 1 << 1, // Capture the Z buffer too
        cFlag_DrawLate = 1 << 2, // Draw in the last step
    };

    enum Mode {
        cMode_AlphaTest,
        cMode_1,
        cMode_RGB565,
    };

private:
    char UNK_0x7A[0x7C - 0x7A];
    u8 mSnapFlags;          // at 0x7C
    u8 mAlpha;              // at 0x7D
    Mode mMode;             // at 0x80
    TextureBuffer* mpXlu;   // at 0x84
    TextureBuffer* mpDepth; // at 0x88
    TextureBuffer* mpBack;  // at 0x8C
};

} // namespace EGG

#endif
