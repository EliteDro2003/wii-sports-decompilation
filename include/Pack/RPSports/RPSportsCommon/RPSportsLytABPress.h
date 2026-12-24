#ifndef RP_SPORTS_COMMON_LYT_AB_PRESS_H
#define RP_SPORTS_COMMON_LYT_AB_PRESS_H
#include <Pack/types_pack.h>

#include <egg/core.h>

#include <nw4r/lyt.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSysAvatar;
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysLytPicture;
class RPSysLytTextBox;
class RPSysMessage;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Prompt that asks players to press the A and B buttons together, so
 * that they hold the remote well (ABPress_00.brlyt)
 * @details RPSportsBaseScene owns one. RPSportsLytPlayerIntro and
 * RPSportsLytPlayerChange open it for one player. RPSportsPlayerNumSelectMgr
 * owns another one and opens it for all players. RPSysPlayerMgr remembers who
 * has done it, and Open finishes at once for them.
 */
class RPSportsLytABPress {
public:
    //! Player index that opens the prompt for all players
    static const int PLAYER_ALL = -1;
    //! Maximum number of players
    static const int PLAYER_MAX = 4;
    //! Number of lights on the remote
    static const int LED_MAX = 4;

public:
    void Configure(bool kokeshi);
    void Init(EGG::Archive* pArchive, RPSysMessage* pMessage, int kokeshi);
    void Reset();
    void Calc();
    void Draw();

    void Open(s32 player);
    bool IsNeeded(s32 player) const;
    bool IsFinished() const;

    /**
     * @brief Sets the Mii whose name is shown for a player
     *
     * @param player Player index
     * @param pAvatar Player's Mii
     */
    void SetAvatar(int player, RPSysAvatar* pAvatar) {
        mPlayers[player].pAvatar = pAvatar;
    }

private:
    /**
     * @brief Layout state
     */
    enum EState {
        EState_None,  //!< Hidden
        EState_Open,  //!< Opened, the in animation starts in the next Calc
        EState_In,    //!< Playing the in animation
        EState_Wait,  //!< Waiting for the players
        EState_Close, //!< Everybody has pressed. Ends with the out animation
    };

    /**
     * @brief Player state
     */
    enum EPlayerState {
        EPlayerState_None,  //!< Not shown yet
        EPlayerState_Wait,  //!< Waiting for the A and B buttons
        EPlayerState_Press, //!< The buttons have been pressed
    };

    /**
     * @brief Animated root pane
     */
    enum ERoot {
        ERoot_Bg,   //!< N_bg_00
        ERoot_Main, //!< N_main_00
        ERoot_Max
    };

    /**
     * @brief Root pane and its animations
     */
    struct Root {
        RPSysLytAnmObj* pAnmIn;  // at 0x0
        RPSysLytAnmObj* pAnmOut; // at 0x4
        nw4r::lyt::Pane* pPane;  // at 0x8
    };

    /**
     * @brief Player row
     * @details The prompt for a single player uses the first row. pAvatar is by
     * player in that case too.
     */
    struct Player {
        nw4r::lyt::Pane* pPane;              // at 0x0
        RPSysLytPicture* pColor1;            // at 0x4
        RPSysLytPicture* pColor2;            // at 0x8
        RPSysLytAnmObj* pAnmLed[LED_MAX];    // at 0xC, frame is the channel
        nw4r::lyt::Pane* pLedRootPane;       // at 0x1C
        nw4r::lyt::Pane* pOkPane;            // at 0x20
        RPSysLytAnmObj* pAnmOkLed;           // at 0x24, OK anim. of the lights
        RPSysLytAnmObj* pAnmOk;              // at 0x28, OK animation of pOkPane
        nw4r::lyt::Pane* pLedPanes[LED_MAX]; // at 0x2C
        int state;                           // at 0x3C, see EPlayerState
        bool unk40;                          // at 0x40, false, nothing reads it
        RPSysLytTextBox* pNameText;          // at 0x44
        RPSysAvatar* pAvatar;                // at 0x48
    };

private:
    int mState;                  // at 0x0, see EState
    int mTimer;                  // at 0x4, frames in the state
    RPSysLayout* mpLayout;       // at 0x8
    RPSysMessage* mpMessage;     // at 0xC, common_message.bmg
    s32 mPlayer;                 // at 0x10, player index or PLAYER_ALL
    bool mIsFinished;            // at 0x14
    Root mRoots[ERoot_Max];      // at 0x18
    Player mPlayers[PLAYER_MAX]; // at 0x30
};

//! @}

#endif
