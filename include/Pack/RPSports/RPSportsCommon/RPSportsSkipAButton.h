#ifndef RP_SPORTS_COMMON_SKIP_A_BUTTON_H
#define RP_SPORTS_COMMON_SKIP_A_BUTTON_H
#include <Pack/types_pack.h>

#include <egg/core.h>
#include <nw4r/lyt.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSportsLytAButton;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief "A button" prompt that lets chosen players skip a demo
 */
class RPSportsSkipAButton {
public:
    enum EMode {
        EMode_One, //!< The sound plays on the remotes that pressed the button
        EMode_All, //!< The sound plays on the remotes of all chosen players
    };

    enum EState {
        EState_Closed, //!< Hidden
        EState_In,     //!< Playing the in animation
        EState_Wait,   //!< Waiting for a player to press the button
        EState_Out,    //!< Playing the out animation
    };

    //! Maximum number of players
    static const int PLAYER_MAX = 4;

public:
    /**
     * @brief Creates the prompt
     *
     * @param pArchive Archive holding AButton.arc
     */
    void Init(EGG::Archive* pArchive);

    /**
     * @brief Hides the prompt
     */
    void Reset();

    /**
     * @brief Checks the chosen players' buttons and updates the prompt
     */
    void Calc();

    /**
     * @brief Draws the prompt
     */
    void Draw();

    /**
     * @brief Attaches the prompt to a pane and starts the in animation
     *
     * @param pParent New parent pane
     * @param mode Remote speaker mode (see EMode)
     * @param x Position relative to the parent
     * @param y Position relative to the parent
     */
    void Open(nw4r::lyt::Pane* pParent, int mode, f32 x, f32 y);

    /**
     * @brief Tests whether a player pressed the button (or the prompt is
     * already hidden)
     */
    bool IsPressed() const;

    /**
     * @brief Tests whether the prompt is hidden
     */
    bool IsClosed() const;

    /**
     * @brief Makes the prompt ignore every player
     */
    void ClearPlayers();

    /**
     * @brief Makes the prompt react to the specified player
     *
     * @param player Player index (negative for all players)
     */
    void AddPlayer(s32 player);

    /**
     * @brief Shows or hides the prompt's root pane
     */
    void SetVisible(bool visible);

private:
    int mMode;                    // at 0x0
    RPSportsLytAButton* mpButton; // at 0x4
    int mState;                   // at 0x8
    bool mIsPlayer[PLAYER_MAX];   // at 0xC
};

//! @}

#endif
