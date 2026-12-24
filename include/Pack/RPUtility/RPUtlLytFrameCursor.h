#ifndef RP_UTILITY_LYT_FRAME_CURSOR_H
#define RP_UTILITY_LYT_FRAME_CURSOR_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPUtility/RPUtlLytFrameBase.h>

#include <egg/core.h>
#include <egg/gfxe.h>

#include <cstring>
#include <nw4r/lyt.h>
#include <nw4r/math.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for these classes. Every name below is a
// guess based on behavior.

/**
 * @brief Frame around the button that the player selects with the +Control Pad
 * @details The frame has a picture for each corner. They move in and out around
 * the target pane, and the whole frame fades in and out. The layout has three
 * kinds of frame, see SetFrame. The owner gives the target with SetTarget in
 * every frame, because the pane can move.
 */
class RPUtlLytFrameCursor : public RPUtlLytFrameBase {
public:
    /**
     * @brief Copy of what the cursor needs from a target pane
     */
    struct Target {
        /**
         * @brief Pane size. Like nw4r::lyt::Size, but the default constructor
         * leaves it uninitialized.
         */
        struct Size {
            f32 width;  // at 0x0
            f32 height; // at 0x4

            Size() {}
            Size(const Size& rOther)
                : width(rOther.width), height(rOther.height) {}
        };

        bool mIsValid;           // at 0x0
        char mName[100];         // at 0x1
        Size mSize;              // at 0x68
        nw4r::math::VEC2 mScale; // at 0x70
        nw4r::math::VEC3 mTrans; // at 0x78
        u8 mAlignH;              // at 0x84, origin: 0 left, 1 center, 2 right
        u8 mAlignV;              // at 0x85, origin: 0 top, 1 center, 2 bottom

        Target() {}

        // The implicit operator= copies the floats as words. This one copies
        // the name with strcpy and the floats one by one.
        void Copy(const Target& rOther) {
            mIsValid = rOther.mIsValid;
            std::strcpy(mName, rOther.mName);
            mSize.width = rOther.mSize.width;
            mSize.height = rOther.mSize.height;
            mScale.x = rOther.mScale.x;
            mScale.y = rOther.mScale.y;
            mTrans.x = rOther.mTrans.x;
            mTrans.y = rOther.mTrans.y;
            mTrans.z = rOther.mTrans.z;
            mAlignH = rOther.mAlignH;
            mAlignV = rOther.mAlignV;
        }

        /**
         * @brief Copies name, size, place and scale of a pane
         */
        void Set(const nw4r::lyt::Pane* pPane) {
            mIsValid = true;
            std::strcpy(mName, pPane->GetName());
            mSize.width = pPane->GetSize().width;
            mSize.height = pPane->GetSize().height;
            nw4r::math::MTX34 mtx = pPane->GetGlobalMtx();
            mTrans.x = mtx._03;
            mTrans.y = mtx._13;
            mScale.x = mtx._00;
            mScale.y = mtx._11;
            mAlignH = pPane->GetBasePositionH();
            mAlignV = pPane->GetBasePositionV();
        }
    };

    enum EState {
        EState_Steady = 1,  //!< Fully shown, or off
        EState_FadeOut = 2, //!< After the cursor was turned off
        EState_FadeIn = 3,  //!< After the cursor was turned on
    };

public:
    RPUtlLytFrameCursor();

    virtual void Load(EGG::Archive* pArchive); // at 0x8
    virtual void Reset();                     // at 0xC
    virtual void Calc();                      // at 0x10
    virtual void Draw();                      // at 0x14

    void Load(EGG::Archive* pArchive, EGG::Heap* pHeap);

    void SetEnable(bool enable);
    bool IsEnable() const;
    void SetFrame(int idx);

    void SetTarget(const nw4r::lyt::Pane* pPane);
    void UpdateFrame(int idx);
    u8 CalcAlpha();

    EGG::Vector2f GetTargetScreenPos();

private:
    bool IsPaneMissing() const;

    //! How far the corners move in and out
    static const f32 FRAME_AMPLITUDE;

    Target GetTarget(int idx) const {
        return mTargets[idx];
    }

private:
    int mEnable;     // at 0x8
    int mPrevEnable; // at 0xC, mEnable in the last frame
    int mFrame;      // at 0x10, kind of frame, see SetFrame
    int mFadeEnable; // at 0x14, always 1
    int mState;      // at 0x18, see EState
    int mTimer;      // at 0x1C, time of the fade
    //! 0: last target, 1: target, 2: target given during a fade
    Target mTargets[3];               // at 0x20
    nw4r::lyt::Pane* mpFramePanes[3]; // at 0x1B8
    Target mCurrent;                  // at 0x1C4, what the frame surrounds
    int mPulseFrame;                  // at 0x24C
    int mPulseEnd;                    // at 0x250, last frame of the pulse
    RPSysLayout* mpLayout;            // at 0x254
};

//! @}

#endif
