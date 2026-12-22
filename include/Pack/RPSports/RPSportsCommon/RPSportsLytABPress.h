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
 * @brief Prompt that asks each player to hold the A and B buttons (ABPress)
 * @details It is shown once for every player. RPSysPlayerMgr remembers who has
 * already done it.
 */
class RPSportsLytABPress {
public:
    //! Player index that shows the prompt to all players
    static const int PLAYER_ALL = -1;
    //! Maximum number of players
    static const int PLAYER_MAX = 4;
    //! Number of lights on the remote
    static const int LED_MAX = 4;

public:
    /**
     * @brief Creates the player Miis
     *
     * @param kokeshi Whether to create the Miis (they provide the names)
     */
    void Configure(bool kokeshi);
    /**
     * @brief Loads the layout and its text
     *
     * @param pArchive Archive that holds ABPress.arc
     * @param pMessage Message resource
     * @param kokeshi Whether Configure created the player Miis
     */
    void Init(EGG::Archive* pArchive, RPSysMessage* pMessage, int kokeshi);
    /**
     * @brief Resets the layout state
     */
    void Reset();
    /**
     * @brief Updates the prompt
     */
    void Calc();
    /**
     * @brief Draws the prompt
     */
    void Draw();

    /**
     * @brief Opens the prompt, unless the player has already done it
     *
     * @param player Player index (or PLAYER_ALL)
     */
    void Open(s32 player);
    /**
     * @brief Tests whether the player still has to hold the A and B buttons
     *
     * @param player Player index (or PLAYER_ALL)
     */
    bool IsNeeded(s32 player) const;
    /**
     * @brief Tests whether the prompt is done
     */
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
        EState_Open,  //!< Starting the in animation
        EState_In,    //!< Playing the in animation
        EState_Wait,  //!< Waiting for the players
        EState_Close, //!< Holding the result, and then the out animation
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
     */
    struct Player {
        nw4r::lyt::Pane* pPane;             // at 0x0
        RPSysLytPicture* pColor1;           // at 0x4
        RPSysLytPicture* pColor2;           // at 0x8
        RPSysLytAnmObj* pAnmLed[LED_MAX];   // at 0xC
        nw4r::lyt::Pane* pLedRootPane;      // at 0x1C
        nw4r::lyt::Pane* pOkPane;           // at 0x20
        RPSysLytAnmObj* pAnmOkLed;          // at 0x24
        RPSysLytAnmObj* pAnmOk;             // at 0x28
        nw4r::lyt::Pane* pLedPanes[LED_MAX]; // at 0x2C
        int state;                          // at 0x3C
        bool unk40;                         // at 0x40
        RPSysLytTextBox* pNameText;         // at 0x44
        RPSysAvatar* pAvatar;               // at 0x48
    };

private:
    int mState;                 // at 0x0
    int mTimer;                 // at 0x4
    RPSysLayout* mpLayout;      // at 0x8
    RPSysMessage* mpMessage;    // at 0xC
    s32 mPlayer;                // at 0x10
    bool mIsFinished;           // at 0x14
    Root mRoots[ERoot_Max];     // at 0x18
    Player mPlayers[PLAYER_MAX]; // at 0x30
};

//! @}

#endif
