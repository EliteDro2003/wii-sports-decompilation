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
        bool mIsValid;   // at 0x0
        char mName[100]; // at 0x1
        /**
         * @brief Unknown 0x14-byte block
         */
        struct Rect {
            f32 unk0;  // at 0x0
            f32 unk4;  // at 0x4
            f32 x;     // at 0x8
            f32 y;     // at 0xC
            f32 unk10; // at 0x10
        };

        f32 unk68;              // at 0x68
        f32 unk6C;              // at 0x6C
        Rect unk70;             // at 0x70
        u8 unk84;               // at 0x84
        u8 unk85;               // at 0x85

        Target() {}

        Target& operator=(const Target& rOther) {
            mIsValid = rOther.mIsValid;
            std::strcpy(mName, rOther.mName);
            unk68 = rOther.unk68;
            unk6C = rOther.unk6C;
            unk70.unk0 = rOther.unk70.unk0;
            unk70.unk4 = rOther.unk70.unk4;
            unk70.x = rOther.unk70.x;
            unk70.y = rOther.unk70.y;
            unk70.unk10 = rOther.unk70.unk10;
            unk84 = rOther.unk84;
            unk85 = rOther.unk85;
            return *this;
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

    void UpdateFrame(int idx);
    u8 CalcAlpha();

    EGG::Vector2f GetTargetScreenPos();

private:
    bool IsPaneMissing() const;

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
    u8 unk1C4[0x22C - 0x1C4];          // at 0x1C4
    nw4r::math::VEC2 unk22C;           // at 0x22C
    nw4r::math::VEC2 unk234;           // at 0x234
    nw4r::math::VEC3 unk23C;           // at 0x23C
    u8 mAlignH;                        // at 0x248
    u8 mAlignV;                        // at 0x249
    int unk24C;                        // at 0x24C
    int unk250;                        // at 0x250
    RPSysLayout* mpLayout;             // at 0x254
};

//! @}

#endif
