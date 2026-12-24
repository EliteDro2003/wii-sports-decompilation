#ifndef RP_SPORTS_COMMON_LYT_PLAYER_RECORD_H
#define RP_SPORTS_COMMON_LYT_PLAYER_RECORD_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutBase.h>

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Table of the players in Golf and Bowling (pIRecord_00.brlyt)
 * @details RPGolLayoutManager and RPBowLayoutManager own one each. It has two
 * forms. The wide one lists the best score and the skill level in player order.
 * The narrow one ranks the players by their current score. Only Golf uses it,
 * after the first hole.
 */
class RPSportsLytPlayerRecord : public RPSportsLayoutBase {
public:
    static const int PLAYER_MAX = 4;

    /**
     * @brief Panes with the same number in the layout
     * @details Two things share a number. One is a row of the table, counted
     * from the bottom. The other is the background with the column titles for a
     * table of that many rows. In the names, L is the wide form and S the
     * narrow form.
     */
    struct Row {
        nw4r::lyt::Pane* pBg;       // at 0x0, background and column titles
        nw4r::lyt::Pane* pBgL;      // at 0x4
        nw4r::lyt::Pane* pBgS;      // at 0x8
        nw4r::lyt::Pane* pTLineL;   // at 0xC, line at the top
        nw4r::lyt::Pane* pTLineS;   // at 0x10
        nw4r::lyt::Pane* pRoot;     // at 0x14, the row itself
        RPSysLytTextBox* pName;     // at 0x18
        RPSysLytTextBox* pNumBest;  // at 0x1C, best or current score
        RPSysLytTextBox* pNumSkill; // at 0x20
        RPSysLytPicture* pBaseL;    // at 0x24, bar in the player's color
        RPSysLytPicture* pBaseS;    // at 0x28
        RPSysLytTextBox* pSkill;    // at 0x2C, title of the skill column
        RPSysLytTextBox* pBest;     // at 0x30, title of the score column
    };

public:
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

private:
    /**
     * @brief Layout state
     */
    enum EState {
        EState_Closed, //!< Faded out
        EState_In,     //!< Playing the in animation
        EState_Wait,   //!< Fully shown
        EState_Out,    //!< Playing the out animation
    };

private:
    RPSysLayout* mpLayout;     // at 0xC
    RPSysLytAnmObj* mpAnmIn;   // at 0x10
    RPSysLytAnmObj* mpAnmOut;  // at 0x14
    Row mRows[PLAYER_MAX];     // at 0x18
    RPSysMessage* mpMessage;   // at 0xE8
    nw4r::lyt::Pane* mpBLineL; // at 0xEC, bottom line of the wide form
    nw4r::lyt::Pane* mpBLineS; // at 0xF0, bottom line of the narrow form
    s32 mState;                // at 0xF4, see EState
};

//! @}

#endif
