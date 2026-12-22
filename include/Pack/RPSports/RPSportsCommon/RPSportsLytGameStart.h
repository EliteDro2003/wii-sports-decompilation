#ifndef RP_SPORTS_COMMON_LYT_GAME_START_H
#define RP_SPORTS_COMMON_LYT_GAME_START_H
#include <Pack/types_pack.h>

#include <egg/core.h>
#include <nw4r/lyt.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysLytTextBox;
class RPSysMessage;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief "Start" and "Finish" captions (spGameStart.arc)
 */
class RPSportsLytGameStart {
public:
    //! Number of overlapping text boxes that make up the caption
    static const int TEXT_MAX = 4;

public:
    /**
     * @brief Constructor
     */
    RPSportsLytGameStart();

    /**
     * @brief Loads the layout from spGameStart.arc
     *
     * @param pArchive Archive holding spGameStart.arc
     * @param pMessage Message data for the caption
     */
    void Init(EGG::Archive* pArchive, RPSysMessage* pMessage);

    /**
     * @brief Hides the caption
     */
    void Reset();

    /**
     * @brief Updates the animation and starts the delayed music
     */
    void Calc();

    /**
     * @brief Draws the caption if it is shown
     */
    void Draw();

    /**
     * @brief Plays the start caption
     */
    void Start();

    /**
     * @brief Plays the start caption and starts music after a delay
     *
     * @param bgmID Sound ID of the music
     */
    void Start(u32 bgmID);

    /**
     * @brief Plays the finish caption
     */
    void End();

    /**
     * @brief Tests whether a caption is shown
     */
    int IsPlaying() const;

private:
    enum {
        EMessage_Start, //!< Start caption
        EMessage_End,   //!< Finish caption
    };

    /**
     * @brief Sets the caption's text and starts its animation
     *
     * @param idx Message index
     */
    void Play(u32 idx);

private:
    RPSysMessage* mpMessage;              // at 0x0
    RPSysLayout* mpLayout;                // at 0x4
    RPSysLytAnmObj* mpAnm;                // at 0x8
    nw4r::lyt::Pane* mpTextPane;          // at 0xC
    RPSysLytTextBox* mpTextBoxes[TEXT_MAX]; // at 0x10
    int mIsPlaying;                       // at 0x20
    int mBgmTimer;                        // at 0x24
    u32 mBgmID;                           // at 0x28
};

//! @}

#endif
