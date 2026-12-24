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
 * @brief Points of the current game in a Tennis match ("15 - 30"), with the Mii
 * icons of both teams
 *
 * @details RPTnsLayoutManager owns it. RPTnsRuleMatch gives it the points, and
 * RPTnsSequenceVs shows it between the points. SetScore only stores a score.
 * The change runs in two steps after StartChange: the old text blinks, then
 * UpdateScore writes the new one, which fades in.
 */
class RPTnsLytVsScore : public RPTnsLytBase {
public:
    /**
     * @brief Side of the display, the same number as the team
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
        EScore_Advantage,
        EScore_Game, //!< The game is over. Both sides get this one
    };

    //! Number of players. The icons of players 0 and 2 are on the left
    static const int PLAYER_MAX = 4;

public:
    RPTnsLytVsScore();
    virtual ~RPTnsLytVsScore(); // at 0x8

    virtual void OnLoadResource() override; // at 0xC
    virtual void OnReset() override;        // at 0x10
    virtual void OnUpdate() override;       // at 0x18
    virtual void OnDraw() override;         // at 0x1C

    void UpdateScore();
    void Show();
    void Hide();
    void SetScore(int side, s32 score);
    void StartChange();
    void ClearScore();
    void SetIcon(int player, RPSysKokeshiIcon* pIcon);
    /**
     * @brief Tests whether the animation of the new score has ended
     */
    BOOL IsScoreEnd() const {
        return mFlags & EFlag_ScoreEnd;
    }

private:
    enum EAnm {
        EAnm_ScoreBlink, //!< The old score blinks three times
        EAnm_ScoreIn,

        EAnm_Max
    };

    enum EPane {
        EPane_Window, //!< Not used
        EPane_Icon0,  //!< One per player
        EPane_Icon1,
        EPane_Icon2,
        EPane_Icon3,
        EPane_ScoreL,
        EPane_ScoreR,
        EPane_ScoreBar,  //!< Bar between the scores
        EPane_ScoreBoth, //!< One text for both sides ("Deuce" or "Game")

        EPane_Max
    };

    //! Text boxes, the same objects as the EPane_Score panes
    enum EText {
        EText_ScoreL,
        EText_ScoreR,
        EText_ScoreBar,
        EText_ScoreBoth,

        EText_Max
    };

    enum {
        EFlag_Show = 1 << 0,       //!< The layout should be visible
        EFlag_Open = 1 << 1,       //!< The in animation has started
        EFlag_Finished = 1 << 2,   //!< The in/out animation has finished
        EFlag_ScoreBlink = 1 << 3, //!< The old score is blinking
        EFlag_ScoreIn = 1 << 4,    //!< The new score is appearing
        EFlag_ScoreEnd = 1 << 5,   //!< The new score has appeared
    };

private:
    // MATCH: Not const. Otherwise OnUpdate loads the flags again.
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
    s32 mLastScores[ESide_Max];            // at 0x54, scores in the text
    RPSysKokeshiIcon* mpIcons[PLAYER_MAX]; // at 0x5C
};

//! @}

#endif
