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
 * @brief Fixed table of layout buttons looked up by ID
 * (RPSportsLayoutButtonMgr.cpp)
 */
class RPSportsLayoutButtonMgr {
public:
    static const int BUTTON_MAX = 100;

public:
    RPSportsLayoutButtonMgr();
    virtual void VF_0x8(); // at 0x8

    void Add(s32 id, RPUtlLytButton* pButton);
    bool StartAnm(s32 id, int anm, RPSysLayout* pLayout);
    s32 GetButtonAt(const nw4r::math::VEC2& rPos, RPSysLayout* pLayout);
    void ResetAnm(RPSysLayout* pLayout);
    nw4r::lyt::Pane* GetBoundingPane(s32 id);
    s32 GetAnmFrameNum(s32 id);

public:
    struct Entry {
        s32 id;                  // at 0x0
        RPUtlLytButton* pButton; // at 0x4
    };

private:
    Entry mEntries[BUTTON_MAX]; // at 0x4
};

//! @}

#endif
