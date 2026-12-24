#ifndef RP_SPORTS_COMMON_LAYOUT_BUTTON_MGR_H
#define RP_SPORTS_COMMON_LAYOUT_BUTTON_MGR_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

// Forward declarations
class RPSysLayout;
class RPUtlLytButton;
namespace nw4r {
namespace lyt {
class Pane;
}
} // namespace nw4r

/**
 * @brief Table of the buttons of a menu layout
 * @details The menu layouts (top menu, training menu, fitness test...) own one
 * or more, and add their buttons with IDs of their choice. Then they can play
 * an animation of a button by its ID, or find the button under the pointer.
 */
class RPSportsLayoutButtonMgr {
public:
    static const int BUTTON_MAX = 100;

public:
    RPSportsLayoutButtonMgr();
    // Empty, and no call is known
    virtual void VF_0x8(); // at 0x8

    void Add(s32 id, RPUtlLytButton* pButton);
    bool StartAnm(s32 id, int anm, RPSysLayout* pLayout);
    s32 GetButtonAt(const nw4r::math::VEC2& rPos, RPSysLayout* pLayout);
    void ResetAnm(RPSysLayout* pLayout);
    nw4r::lyt::Pane* GetBoundingPane(s32 id);
    s32 GetAnmFrameNum(s32 id);

public:
    //! One place in the table. It is free while the button is NULL
    struct Entry {
        s32 id;                  // at 0x0
        RPUtlLytButton* pButton; // at 0x4
    };

private:
    Entry mEntries[BUTTON_MAX]; // at 0x4
};

//! @}

#endif
