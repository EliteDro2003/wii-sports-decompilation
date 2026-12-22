#ifndef RP_SPORTS_TNS_LYT_VS_SCORE_H
#define RP_SPORTS_TNS_LYT_VS_SCORE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The other names
// are guesses.

/**
 * @brief Score display of a Tennis match
 */
class RPTnsLytVsScore : public RPTnsLytBase {
public:
    /**
     * @brief Side of the court
     */
    enum ESide {
        ESide_Left,
        ESide_Right,

        ESide_Max
    };

    /**
     * @brief Points of one side in the current game
     */
    enum EScore {
        EScore_None = -1,
        EScore_0,
        EScore_15,
        EScore_30,
        EScore_40,
        EScore_Game,
        EScore_Advantage,
    };

    //! Number of players on the court
    static const int PLAYER_MAX = 4;

public:
    RPTnsLytVsScore();
    virtual ~RPTnsLytVsScore(); // at 0x8

    virtual void OnLoadResource() override; // at 0xC
    virtual void OnReset() override;        // at 0x10
    virtual void OnUpdate() override;       // at 0x18
    virtual void OnDraw() override;         // at 0x1C

    /**
     * @brief Writes the current score, and starts the animation of each side
     * whose score changed
     */
    void UpdateScore();
    /**
     * @brief Starts showing the layout
     */
    void Show();
    /**
     * @brief Starts hiding the layout
     */
    void Hide();
    /**
     * @brief Sets the score of one side
     * @details The text changes at the next UpdateScore.
     */
    void SetScore(int side, s32 score);
    /**
     * @brief Starts the animation that hides the old score
     */
    void StartChange();
    /**
     * @brief Clears the score of both sides
     */
    void ClearScore();
    /**
     * @brief Sets the Mii icon of one player
     */
    void SetIcon(int player, RPSysKokeshiIcon* pIcon);
    /**
     * @brief Tests whether the animation of the new score has ended
     */
    BOOL IsScoreEnd() const {
        return mFlags & EFlag_ScoreEnd;
    }

private:
    enum EAnm {
        EAnm_ScoreOut,
        EAnm_ScoreIn,

        EAnm_Max
    };

    enum EPane {
        EPane_Window,
        EPane_Icon0,
        EPane_Icon1,
        EPane_Icon2,
        EPane_Icon3,
        EPane_ScoreL,
        EPane_ScoreR,
        EPane_ScoreBar,
        EPane_ScoreBoth,

        EPane_Max
    };

    enum EText {
        EText_ScoreL,
        EText_ScoreR,
        EText_ScoreBar,
        EText_ScoreBoth,

        EText_Max
    };

    enum {
        EFlag_Show = 1 << 0,     //!< The layout should be visible
        EFlag_Open = 1 << 1,     //!< The in animation has started
        EFlag_Finished = 1 << 2, //!< The in/out animation has finished
        EFlag_ScoreOut = 1 << 3, //!< The old score is disappearing
        EFlag_ScoreIn = 1 << 4,  //!< The new score is appearing
        EFlag_ScoreEnd = 1 << 5, //!< The new score has appeared
    };

private:
    // Not const: MWCC would then load the flags again in OnUpdate
    bool IsClosed() {
        return !(mFlags & EFlag_Open) && (mFlags & EFlag_Finished);
    }

    void BindAnm(EAnm anm, EPane pane) {
        mpLayout->bindAnmObjToPane(mpAnms[anm], mpPanes[pane]);
    }

private:
    RPSysLayout* mpLayout;                 // at 0x8
    RPSysLytAnmObj* mpAnms[EAnm_Max];      // at 0xC
    nw4r::lyt::Pane* mpPanes[EPane_Max];   // at 0x14
    RPSysLytTextBox* mpTexts[EText_Max];   // at 0x38
    u32 mFlags;                            // at 0x48
    s32 mScores[ESide_Max];                // at 0x4C
    s32 mLastScores[ESide_Max];            // at 0x54
    RPSysKokeshiIcon* mpIcons[PLAYER_MAX]; // at 0x5C
};

//! @}

#endif
