#ifndef RP_SPORTS_COMMON_LYT_REPLAY_H
#define RP_SPORTS_COMMON_LYT_REPLAY_H
#include <Pack/types_pack.h>

#include <egg/core.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysMessage;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Blinking "Replay" caption (replay.arc)
 */
class RPSportsLytReplay {
public:
    /**
     * @brief Constructor
     */
    RPSportsLytReplay();

    /**
     * @brief Loads the layout from replay.arc
     *
     * @param pArchive Archive holding replay.arc
     * @param pMessage Message data for the caption
     */
    void Init(EGG::Archive* pArchive, RPSysMessage* pMessage);

    /**
     * @brief Hides the caption and restarts its animation
     */
    void Reset();

    /**
     * @brief Updates the animation if the caption is shown
     */
    void Calc();

    /**
     * @brief Draws the caption if it is shown
     */
    void Draw();

    /**
     * @brief Shows the caption
     */
    void Show();

    /**
     * @brief Hides the caption
     */
    void Hide();

private:
    RPSysLayout* mpLayout;       // at 0x0
    RPSysLytAnmObj* mpBlinkAnm;  // at 0x4
    bool mIsVisible;             // at 0x8
};

//! @}

#endif
