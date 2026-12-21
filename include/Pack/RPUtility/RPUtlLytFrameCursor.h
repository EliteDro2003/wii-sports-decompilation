#ifndef RP_UTILITY_LYT_FRAME_CURSOR_H
#define RP_UTILITY_LYT_FRAME_CURSOR_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>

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
 * @brief Base for simple layout objects (RPUtlLytBase.cpp)
 */
class RPUtlLytFrameBase {
public:
    RPUtlLytFrameBase();

    virtual void Load(EGG::Archive* pArchive) = 0; // at 0x8
    virtual void Reset();                         // at 0xC
    virtual void Calc();                          // at 0x10
    virtual void Draw();                          // at 0x14
    virtual void VF_0x18();                       // at 0x18
    virtual void VF_0x1C() = 0;                   // at 0x1C

protected:
    RPSysLytResAccessor* mpAccessor; // at 0x4
};

/**
 * @brief Frame cursor that points at a target on the screen
 */
class RPUtlLytFrameCursor : public RPUtlLytFrameBase {
public:
    /**
     * @brief Cursor target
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

        bool mIsValid;              // at 0x0
        char mName[100];            // at 0x1
        Size mSize;                 // at 0x68
        nw4r::math::VEC2 mScale;    // at 0x70
        nw4r::math::VEC3 mTrans;    // at 0x78
        u8 mAlignH;                 // at 0x84
        u8 mAlignV;                 // at 0x85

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

        void Set(nw4r::lyt::Pane* pPane) {
            mIsValid = true;
            std::strcpy(mName, pPane->GetName());
            u8 alignH = pPane->GetBasePositionH();
            u8 alignV = pPane->GetBasePositionV();
            nw4r::math::MTX34 mtx = pPane->GetGlobalMtx();
            f32 width = pPane->GetSize().width;
            f32 height = pPane->GetSize().height;
            f32 transX = mtx._03;
            f32 transY = mtx._13;
            f32 scaleX = mtx._00;
            f32 scaleY = mtx._11;
            mSize.width = width;
            mSize.height = height;
            mTrans.x = transX;
            mTrans.y = transY;
            mScale.x = scaleX;
            mScale.y = scaleY;
            mAlignH = alignH;
            mAlignV = alignV;
        }
    };

    enum EState {
        EState_1 = 1,
        EState_Appear = 2,
        EState_Disappear = 3,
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

    void SetTarget(nw4r::lyt::Pane* pPane);
    void UpdateFrame(int idx);
    u8 CalcAlpha();

    EGG::Vector2f GetTargetScreenPos();

private:
    bool IsPaneMissing() const;

    static const f32 FRAME_AMPLITUDE;

    Target GetTarget(int idx) const {
        return mTargets[idx];
    }

private:
    int mEnable;                       // at 0x8
    int mPrevEnable;                   // at 0xC
    int mFrame;                        // at 0x10
    int unk14;                         // at 0x14
    int mState;                        // at 0x18
    int mTimer;                        // at 0x1C
    Target mTargets[3];                // at 0x20
    nw4r::lyt::Pane* mpFramePanes[3]; // at 0x1B8
    Target mCurrent;                   // at 0x1C4
    int unk24C;                        // at 0x24C
    int unk250;                        // at 0x250
    RPSysLayout* mpLayout;             // at 0x254
};

//! @}

#endif
