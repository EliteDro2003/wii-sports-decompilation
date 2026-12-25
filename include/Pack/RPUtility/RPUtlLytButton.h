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
 * @brief Holds an optional frame number for each button animation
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
 * @details The menus use animation 1 when the button is selected, 2 when it is
 * no longer selected and 3 when it is pushed. 5, 6 and 7 are a second set of
 * the same. Animations 2 and 6 play backwards from the end. The menus give them
 * the same resource as 1 and 5.
 */
class RPUtlLytButton {
public:
    static const int ANM_MAX = 8;

public:
    RPUtlLytButton();

    // Empty functions of unknown purpose
    virtual void VF_0x8();  // at 0x8
    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual void VF_0x18(); // at 0x18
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

    /**
     * @brief Sets the animation that ResetAnm shows (2 without this call)
     */
    void SetDefaultAnm(s32 idx) {
        mDefaultAnm = idx;
    }
    /**
     * @brief Sets whether a started animation also draws the pane in front of
     * its siblings. Animations 2 and 6 never do.
     */
    void SetBringToFront(bool enable) {
        mBringToFront = enable;
    }
    /**
     * @brief Sets whether to bind the animations to panes whose names differ in
     * the ID (see RPSysLayout::forceBindAnmObjToPane)
     */
    void SetForceBind(bool enable) {
        mForceBind = enable;
    }

    /**
     * @brief Sets whether a change between selected and not selected goes on
     * from the frame of the old animation (see the bug in StartAnm)
     */
    void SetKeepFrame(bool enable) {
        mKeepFrame = enable;
    }

    /**
     * @brief Sets the frame of the default animation that ResetAnm shows
     */
    void SetResetFrame(s32 frame) {
        mResetFrame = frame;
    }

protected:
    nw4r::lyt::Pane* mpBoundingPane;       // at 0x4
    nw4r::lyt::Pane* mpPane;               // at 0x8
    s32 mCurrentAnm;                       // at 0xC, or -1 before the first one
    RPSysLytAnmObj* mpAnmObjs[ANM_MAX];    // at 0x10
    s32 mDefaultAnm;                       // at 0x30
    RPUtlLytButtonFrameTable mLoopFrames;  // at 0x34
    RPUtlLytButtonFrameTable mStartFrames; // at 0x74
    u8 mBringToFront;                      // at 0xB4
    u8 mForceBind;                         // at 0xB5
    u8 mKeepFrame;                         // at 0xB6
    s32 mResetFrame;                       // at 0xB8
};

//! @}

#endif
