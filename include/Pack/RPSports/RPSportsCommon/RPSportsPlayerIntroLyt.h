#ifndef RP_SPORTS_PLAYER_INTRO_LYT_H
#define RP_SPORTS_PLAYER_INTRO_LYT_H
#include <Pack/types_pack.h>

//! @addtogroup rp_sports
//! @{

// NOTE: No official symbols exist for this class. Every name below is a guess
// based on behavior.

// Forward declarations
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysLytPicture;
class RPSysLytResAccessor;
class RPSysLytTextBox;
class RPSysMessage;
namespace nw4r {
namespace lyt {
class Pane;
}
} // namespace nw4r

/**
 * @brief Player passed to the intro layout's update
 */
struct RPSportsPlayerIntroArg {
    s32 player;    // at 0x0
    u8 _04[0x30 - 0x04];
    s32 timer;     // at 0x30
};

/**
 * @brief "playerIntroduction_01" layout: announces whose turn it is
 * (RPSports_801CCB70.cpp)
 */
class RPSportsPlayerIntroLyt {
public:
    static const int LED_MAX = 4;

public:
    virtual void VF_0x8() {} // at 0x8
    virtual void Create(RPSysLytResAccessor* pAccessor,
                        RPSysMessage* pMessage);    // at 0xC
    virtual void Reset();                           // at 0x10
    virtual void Calc(const RPSportsPlayerIntroArg* pArg); // at 0x14
    virtual void Draw();                            // at 0x18
    virtual void VF_0x1C() {}                       // at 0x1C
    virtual void VF_0x20() {}                       // at 0x20
    virtual void SetStart(bool start) {             // at 0x24
        mStart = start;
    }
    virtual bool IsIdle() const; // at 0x28
    virtual bool VF_0x2C() {     // at 0x2C
        return true;
    }

    void CalcLeds(const RPSportsPlayerIntroArg* pArg);

private:
    bool mStart;                          // at 0x4
    u8 _05[0xC - 0x5];
    RPSysLayout* mpLayout;                // at 0xC
    RPSysLytAnmObj* mpAnmIn;              // at 0x10
    RPSysLytAnmObj* mpAnmOut;             // at 0x14
    s32 mState;                           // at 0x18
    nw4r::lyt::Pane* mpLedPanes[LED_MAX]; // at 0x1C
    nw4r::lyt::Pane* mpStrapPane;         // at 0x2C
    RPSysLytAnmObj* mpLedAnms[LED_MAX][2]; // at 0x30
    s32 mLedStates[LED_MAX];              // at 0x50
    RPSysLytTextBox* mpNameText;          // at 0x60
    RPSysMessage* mpMessage;              // at 0x64
    RPSysLytPicture* mpBasePicture;       // at 0x68
    bool mIsAuto;                         // at 0x6C
    s32 mWaitTimer;                       // at 0x70
    bool mIsSePlayed;                     // at 0x74
};

//! @}

#endif
