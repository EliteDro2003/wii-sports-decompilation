#ifndef RP_SPORTS_COMMON_LYT_BWG_GLF_SCORECARD_H
#define RP_SPORTS_COMMON_LYT_BWG_GLF_SCORECARD_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutBase.h>

//! @addtogroup rp_sports
//! @{

/**
 * @brief Scorecard at the end of a game of Bowling or Golf
 * (BwgGlfScorecard_00.brlyt)
 * @details RPBowLayoutManager and RPGolLayoutManager own one. It lists the
 * players from best to worst with the Mii, the rank and the total. A new record
 * gets a mark and an effect. The scorecard closes when the player of the
 * layout argument presses the A button (RPSportsSkipAButton), not when the
 * manager calls SetOpen.
 */
class RPSportsLytBwgGlfScorecard : public RPSportsLayoutBase,
                                   public IRPSysHostIOSocket {
public:
    /**
     * @brief Layout state
     */
    enum EState {
        EState_Closed, //!< Hidden
        EState_In,     //!< Playing the in animation
        EState_Wait,   //!< Waiting for the A button
        EState_Out,    //!< Playing the out animation
    };

    //! Maximum number of players
    static const int PLAYER_MAX = 4;
    //! Number of root panes that the in and out animations move
    static const int ROOT_MAX = 3;

public:
    virtual ~RPSportsLytBwgGlfScorecard();

    virtual void Configure(); // at 0x8
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);         // at 0xC
    virtual void Reset();                              // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg);  // at 0x14
    virtual void Draw();                               // at 0x18
    virtual void DrawFrontView();                      // at 0x20
    virtual bool IsClosed();                           // at 0x28

    /**
     * @brief Tests whether the layout is closed or about to close
     */
    bool IsClosing() const {
        return mState == EState_Out || mState == EState_Closed;
    }

private:
    /**
     * @brief Row of the scorecard
     * @details The first row shows the best player. Only pEffect is by player
     * instead: the effect in mRows[player] has the player's color.
     */
    struct Row {
        nw4r::lyt::Pane* pScorecard;     // at 0x0, whole row
        RPSysLytWindow* pPlayerColor;    // at 0x4
        nw4r::lyt::Pane* pFace;          // at 0x8, place of the Mii icon
        RPSysLytTextBox* pScore;         // at 0xC
        RPSysLytTextBox* pScoreSD;       // at 0x10, drop shadow of pScore
        nw4r::lyt::Pane* pRecord;        // at 0x14, "Record!" mark
        nw4r::lyt::Pane* pRanking;       // at 0x18, holds the rank number
        RPSysKokeshiIcon* pIcon;         // at 0x1C, one of mpIcons
        RPSysLytAnmObj* pJumpAnm;        // at 0x20, animation of pRecord
        RPSysEffect* pEffect;            // at 0x24, record effect, by player
        RPSysLytTextBox* pRankingText;   // at 0x28
        RPSysLytTextBox* pRankingTextSD; // at 0x2C, drop shadow
        nw4r::lyt::Pane* pRank;          // at 0x30, icon of the first rank
        RPSysLytAnmObj* pBlinkAnm;       // at 0x34, animation of pRank
    };

private:
    RPSysLayout* mpLayout;                 // at 0x10
    nw4r::lyt::Pane* mpPlayerRoot;         // at 0x14, holds all rows
    Row mRows[PLAYER_MAX];                 // at 0x18
    RPSysKokeshiIcon* mpIcons[PLAYER_MAX]; // at 0xF8, by player

    // Visibility of the panes that Draw hides and DrawFrontView draws, by row
    bool mRecordVisible[PLAYER_MAX]; // at 0x108
    bool mRankVisible[PLAYER_MAX];   // at 0x10C

    s32 mPlayerNum; // at 0x110
    s32 mState;     // at 0x114, see EState
    u32 mUnk118;    // at 0x118, unused

    bool mRankingVisible[PLAYER_MAX]; // at 0x11C, like mRankVisible

    RPSysLytAnmObj* mpInAnm[ROOT_MAX];      // at 0x120
    RPSysLytAnmObj* mpOutAnm[ROOT_MAX];     // at 0x12C
    nw4r::lyt::Pane* mpRootPanes[ROOT_MAX]; // at 0x138
};

//! @}

#endif
