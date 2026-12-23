#ifndef RP_SPORTS_PLAYER_INTRO_LYT_H
#define RP_SPORTS_PLAYER_INTRO_LYT_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutBase.h>

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief "playerIntroduction_01" layout: announces whose turn it is
 * (RPSportsLytPlayerChange.cpp)
 */
class RPSportsLytPlayerChange : public RPSportsLayoutBase {
public:
    static const int LED_MAX = 4;

public:
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

    /**
     * @brief Tests whether the layout is closed or about to close
     */
    bool IsClosing() const {
        return mState == 3 || mState == 0;
    }

private:
    RPSysLayout* mpLayout;                 // at 0xC
    RPSysLytAnmObj* mpAnmIn;               // at 0x10
    RPSysLytAnmObj* mpAnmOut;              // at 0x14
    s32 mState;                            // at 0x18
    nw4r::lyt::Pane* mpLedPanes[LED_MAX];  // at 0x1C
    nw4r::lyt::Pane* mpStrapPane;          // at 0x2C
    RPSysLytAnmObj* mpLedAnms[LED_MAX][2]; // at 0x30
    s32 mLedStates[LED_MAX];               // at 0x50
    RPSysLytTextBox* mpNameText;           // at 0x60
    RPSysMessage* mpMessage;               // at 0x64
    RPSysLytPicture* mpBasePicture;        // at 0x68
    bool mIsAuto;                          // at 0x6C
    s32 mWaitTimer;                        // at 0x70
    bool mIsSePlayed;                      // at 0x74
};

//! @}

#endif
