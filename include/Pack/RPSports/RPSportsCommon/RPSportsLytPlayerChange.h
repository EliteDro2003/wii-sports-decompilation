#ifndef RP_SPORTS_PLAYER_INTRO_LYT_H
#define RP_SPORTS_PLAYER_INTRO_LYT_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutBase.h>

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Announces whose turn it is in Golf and Bowling
 * (playerIntroduction_01.brlyt)
 * @details RPGolLayoutManager and RPBowLayoutManager own one each. The bar has
 * the name and the color of the player, "Pro" when they are one, and the lights
 * of their remote.
 *
 * It opens when the manager asks for it (SetOpen), and closes when the player
 * presses the A button. A player who has not yet pressed the A and B buttons
 * together must do that first (RPSportsLytABPress). For a single player in Golf
 * there is no A button, and the layout closes after a moment.
 */
class RPSportsLytPlayerChange : public RPSportsLayoutBase {
public:
    //! Number of lights on the remote
    static const int LED_MAX = 4;

private:
    /**
     * @brief Layout state
     */
    enum EState {
        EState_Closed, //!< Not in use
        EState_In,     //!< Playing the in animation
        EState_Wait,   //!< Waiting for the player
        EState_Out,    //!< Playing the out animation
    };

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
        return mState == EState_Out || mState == EState_Closed;
    }

private:
    RPSysLayout* mpLayout;                 // at 0xC
    RPSysLytAnmObj* mpAnmIn;               // at 0x10
    RPSysLytAnmObj* mpAnmOut;              // at 0x14
    s32 mState;                            // at 0x18, see EState
    nw4r::lyt::Pane* mpLedPanes[LED_MAX];  // at 0x1C
    nw4r::lyt::Pane* mpStrapPane;          // at 0x2C, for a shared remote
    RPSysLytAnmObj* mpLedAnms[LED_MAX][2]; // at 0x30, by light: off, on
    s32 mLedStates[LED_MAX];               // at 0x50, 1 is on, -1 not set yet
    RPSysLytTextBox* mpNameText;           // at 0x60
    RPSysMessage* mpMessage;               // at 0x64
    RPSysLytPicture* mpBasePicture;        // at 0x68, has the player color
    bool mIsAuto;                          // at 0x6C, closes without a button
    s32 mWaitTimer;                        // at 0x70, frames after A+B prompt
    bool mIsSePlayed;                      // at 0x74
};

//! @}

#endif
