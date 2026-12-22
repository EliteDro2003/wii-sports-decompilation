#ifndef RP_UTILITY_LYT_BUTTON_H
#define RP_UTILITY_LYT_BUTTON_H
#include <Pack/types_pack.h>

#include <egg/math.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for these classes. Every name below is a
// guess based on behavior.

// Forward declarations
class RPSysLayout;
class RPSysLytAnmObj;
namespace nw4r {
namespace lyt {
class Pane;
}
} // namespace nw4r

/**
 * @brief Optional frame number per button animation
 * (RPUtlVarTable.cpp)
 */
class RPUtlLytButtonFrameTable {
public:
    RPUtlLytButtonFrameTable();

    s32 Get(int idx) const;
    bool IsSet(int idx) const;
    void Set(int idx, s32 frame);

private:
    struct Entry {
        bool mIsSet; // at 0x0
        s32 mFrame;  // at 0x4
    };

    Entry mEntries[8]; // at 0x0
};

/**
 * @brief Layout pane with one animation per state (RPUtlLytButton.cpp)
 * @details Animations 2 and 6 play backwards from the end.
 */
class RPUtlLytButton {
public:
    static const int ANM_MAX = 8;

public:
    RPUtlLytButton();

    virtual void VF_0x8();      // at 0x8
    virtual void VF_0xC();      // at 0xC
    virtual void VF_0x10();     // at 0x10
    virtual void VF_0x14();     // at 0x14
    virtual void VF_0x18();     // at 0x18
    // The last vtable word (0x1C) is alignment padding, not a slot.

    void SetVisible(bool visible);
    void SetStartFrame(int idx, s32 frame);
    void SetLoopFrame(int idx, s32 frame);
    s32 GetAnmFrameNum() const;

    nw4r::lyt::Pane* GetBoundingPane() const;
    nw4r::lyt::Pane* GetPane() const;
    void SetBoundingPane(nw4r::lyt::Pane* pPane);
    void SetPane(nw4r::lyt::Pane* pPane);
    void SetAnmObj(int idx, RPSysLytAnmObj* pAnmObj);

    bool StartAnm(int idx, RPSysLayout* pLayout);
    bool IsInside(const EGG::Vector2f& rPos, RPSysLayout* pLayout);
    void ResetAnm(RPSysLayout* pLayout);

    void SetDefaultAnm(s32 idx) {
        mDefaultAnm = idx;
    }
    void SetBringToFront(bool enable) {
        mBringToFront = enable;
    }
    void SetForceBind(bool enable) {
        mForceBind = enable;
    }

    /**
     * @brief Sets the flag at 0xB6
     */
    void SetKeepFrame(bool enable) {
        mKeepFrame = enable;
    }

    /**
     * @brief Sets the value at 0xB8
     */
    void SetResetFrame(s32 frame) {
        mResetFrame = frame;
    }

protected:
    nw4r::lyt::Pane* mpBoundingPane;     // at 0x4
    nw4r::lyt::Pane* mpPane;             // at 0x8
    s32 mCurrentAnm;                     // at 0xC
    RPSysLytAnmObj* mpAnmObjs[ANM_MAX];  // at 0x10
    s32 mDefaultAnm;                     // at 0x30
    RPUtlLytButtonFrameTable mLoopFrames;  // at 0x34
    RPUtlLytButtonFrameTable mStartFrames; // at 0x74
    u8 mBringToFront;                    // at 0xB4
    u8 mForceBind;                       // at 0xB5
    u8 mKeepFrame;                       // at 0xB6
    s32 mResetFrame;                     // at 0xB8
};

//! @}

#endif
