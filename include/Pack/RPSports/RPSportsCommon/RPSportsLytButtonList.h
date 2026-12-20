#ifndef RP_SPORTS_COMMON_LYT_BUTTON_LIST_H
#define RP_SPORTS_COMMON_LYT_BUTTON_LIST_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_sports
//! @{

// NOTE: No official symbols exist for these classes. Every name below is a
// guess based on behavior.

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
 * (RPSports_801CDD90.cpp)
 */
class RPSportsLytButtonList {
public:
    static const int BUTTON_MAX = 100;

public:
    RPSportsLytButtonList();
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

/**
 * @brief Alpha fade with in, out and blink phases
 * (RPSports_801CDD90.cpp)
 */
class RPSportsLytFader {
public:
    enum EState {
        EState_None,
        EState_In,
        EState_Out,
        EState_Blink,
    };

public:
    void Reset();
    int Calc();
    void SetOutFrame(s32 frame);
    void SetState(int state);

private:
    s32 mInFrame;    // at 0x0
    s32 mOutFrame;   // at 0x4
    s32 mBlinkFrame; // at 0x8
    bool mEnableIn;    // at 0xC
    bool mEnableOut;   // at 0xD
    bool mEnableBlink; // at 0xE
    s32 mState;      // at 0x10
    s32 mCounter;    // at 0x14
};

//! @}

#endif
