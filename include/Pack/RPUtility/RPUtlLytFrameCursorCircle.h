#ifndef RP_UTILITY_LYT_FRAME_CURSOR_CIRCLE_H
#define RP_UTILITY_LYT_FRAME_CURSOR_CIRCLE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLytFrameCursor.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Window cursor that frames a target on the screen
 * (cCursorCircle.arc). A one-pane sibling of RPUtlLytFrameCursor.
 */
class RPUtlLytFrameCursorCircle : public RPUtlLytFrameBase {
public:
    typedef RPUtlLytFrameCursor::Target Target;

    enum EState {
        EState_1 = 1,
        EState_Appear = 2,
        EState_Disappear = 3,
    };

public:
    RPUtlLytFrameCursorCircle();

    virtual void Load(EGG::Archive* pArchive); // at 0x8
    virtual void Reset();                     // at 0xC
    virtual void Calc();                      // at 0x10
    virtual void Draw();                      // at 0x14

    void SetEnable(bool enable);

    void SetTarget(const nw4r::lyt::Pane* pPane);
    void UpdateFrame(int idx);
    u8 CalcAlpha();

    // Stripped from the game. Known only from its constants.
    EGG::Vector2f GetTargetScreenPos();

private:
    bool IsPaneMissing() const {
        for (int i = 0; i < 1; i++) {
            if (mpFramePanes[i] == NULL) {
                return true;
            }
        }
        return false;
    }

    Target GetTarget(int idx) const {
        return mTargets[idx];
    }

    void SetFrame(int idx) {
        if (IsPaneMissing()) {
            return;
        }

        mFrame = idx;
        mpFramePanes[0]->SetVisible(false);
        mpFramePanes[mFrame]->SetVisible(true);
    }

private:
    int mEnable;                      // at 0x8
    int mPrevEnable;                  // at 0xC
    int mFrame;                       // at 0x10
    int unk14;                        // at 0x14
    int mState;                       // at 0x18
    int mTimer;                       // at 0x1C
    Target mTargets[3];               // at 0x20
    nw4r::lyt::Pane* mpFramePanes[1]; // at 0x1B8
    Target mCurrent;                  // at 0x1BC
    int unk244;                       // at 0x244
    int unk248;                       // at 0x248
    RPSysLayout* mpLayout;            // at 0x24C
};

//! @}

#endif
