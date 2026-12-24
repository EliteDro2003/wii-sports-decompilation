#ifndef RP_SPORTS_BOX_LYT_F_TEST_H
#define RP_SPORTS_BOX_LYT_F_TEST_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsLytBase.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPSysKokeshiIcon;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Score and watch of a training game (boxFTest_00.brlyt)
 *
 * The three games are the mitts, the thrown balls and the sandbags. They also
 * serve as fitness tests. RPBoxLayoutManager owns it, and passes the time and
 * the score on from RPBoxMain in every frame of the game.
 *
 * Each game has its own panel at the top right. The mitts and the balls have a
 * second panel for the lost points. The watch at the top left is shared.
 */
class RPBoxLytFTest : public RPSportsLytBase {
public:
    /**
     * @brief Training game
     */
    enum EKind {
        cKind_None, //!< Closed
        cKind_Mitt,
        cKind_Ball,
        cKind_Sandbag,
    };

public:
    virtual void Create();                        // at 0xC
    virtual void LoadResource(const char* pName); // at 0x14
    virtual void Reset();                         // at 0x18
    virtual void Draw();                          // at 0x1C
    virtual void Calc();                          // at 0x20
    virtual void Exit();                          // at 0x24

    void Open(int kind);
    void Close(int kind);
    void SetScore(int score, BOOL isLost);
    void SetTimeRatio(f32 ratio);

private:
    enum {
        cAnm_InTraining, //!< Panels of the game move in
        cAnm_In,         //!< Same animation, for the rest of the layout
        cAnm_Warning,    //!< The watch and its panel flash
        cAnm_Count,      //!< Same animation, not used
        cAnm_Won,        //!< The points jump and change their color
        cAnm_Lost,       //!< Same for the lost points
        cAnm_Out,
        cAnmNum
    };

    enum {
        cPane_Box, //!< Whole layout
        cPane_Mitt,
        cPane_MittWonPanel,
        cPane_MittWon,
        cPane_MittLostPanel,
        cPane_MittLost,
        cPane_Trainer, //!< Face of the trainer, on the panel for lost points
        cPane_TrainerShadow,
        cPane_Ball,
        cPane_BallWon,
        cPane_BallLost,
        cPane_Sandbag,
        cPane_SandbagWon,
        cPane_TimeWBase, //!< White panel with the watch
        cPane_TimeBase,  //!< Black panel behind it
        cPane_Hand,
        cPaneNum
    };

    enum {
        cText_MittWon,
        cText_MittLost,
        cText_MittWonUnit,
        cText_MittLostUnit,
        cText_BallWon,
        cText_BallLost,
        cText_BallWonUnit,
        cText_BallLostUnit,
        cText_SandbagWon,
        cText_SandbagWonUnit,
        cTextBoxNum
    };

    /**
     * @brief Hides the panels of all games and the watch
     */
    void HidePanes() {
        mppPanes[cPane_Mitt]->SetVisible(false);
        mppPanes[cPane_Ball]->SetVisible(false);
        mppPanes[cPane_Sandbag]->SetVisible(false);
        mppPanes[cPane_TimeWBase]->SetVisible(false);
        mppPanes[cPane_TimeBase]->SetVisible(false);
    }

    /**
     * @brief Tests whether the points have a plus or minus sign
     */
    bool HasSign() const {
        return mKind == cKind_Mitt || mKind == cKind_Ball;
    }

private:
    f32 mLastTime;            // at 0x1C, steps left at the last sound
    bool mIsWarningOff;       // at 0x20, the watch does not flash
    RPSysKokeshiIcon* mpIcon; // at 0x24, trainer, only for the mitts
    int mKind;                // at 0x28, see EKind
    wchar_t mText[64];        // at 0x2C, work buffer for a number
    int mOutTimer;            // at 0xAC, frames until the layout is gone, or -1
    int mScore;               // at 0xB0, points won that are shown
    int mLostScore;           // at 0xB4, points lost that are shown, 0 or less
};

//! @}

#endif
