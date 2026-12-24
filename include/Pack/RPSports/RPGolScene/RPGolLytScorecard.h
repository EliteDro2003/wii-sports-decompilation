#ifndef RP_SPORTS_GOL_LYT_SCORECARD_H
#define RP_SPORTS_GOL_LYT_SCORECARD_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutBase.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Scorecard with every hole, after stroke play
 * @details RPGolLayoutManager owns it. glfScorecard_00.brlyt holds the header
 * with the holes and their pars. Each player has a row, which is a layout of
 * its own (glfScorecard_01.brlyt). The rows stack up from the bottom, and the
 * header moves up with their number.
 */
class RPGolLytScorecard : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

private:
    static const int HOLE_MAX = 9;
    static const int ROW_MAX = 4;

    enum EState {
        EState_Closed,
        EState_In,
        EState_Wait,
        EState_Out,
    };

    //! Colors of a score, with the names of the files. Calc uses them the other
    //! way around: "bogey" (orange) is under par, "birdie" (turquoise) is over
    //! par
    enum EScoreAnm {
        EScoreAnm_Bogey,
        EScoreAnm_Par,
        EScoreAnm_Birdie,
        EScoreAnm_Max
    };

    enum EHoleAnm {
        EHoleAnm_Play, //!< The game includes this hole
        EHoleAnm_NoPlay,
        EHoleAnm_Max
    };

    //! Scores of one player
    struct Row {
        RPSysLayout* pLayout;                           // at 0x0
        char unk4[0xC - 0x4];                           // at 0x4
        nw4r::lyt::Pane* pRootPane;                     // at 0xC
        RPSysLytTextBox* pScoreTexts[HOLE_MAX];         // at 0x10
        RPSysLytAnmObj* pAnms[HOLE_MAX][EScoreAnm_Max]; // at 0x34
        int anms[HOLE_MAX];                // at 0xA0, EScoreAnm or -1 for none
        RPSysLytTextBox* pTotalText;       // at 0xC4
        RPSysLytPicture* pBasePictures[2]; // at 0xC8, have the player color
        RPSysLytTextBox* pNameTexts[2];    // at 0xD0
    };

    //! Animations of the number and of the par of a hole
    struct HoleAnm {
        RPSysLytAnmObj* pHoleAnm; // at 0x0
        RPSysLytAnmObj* pParAnm;  // at 0x4
    };

    RPSysLayout* mpLayout;                     // at 0xC
    nw4r::lyt::Pane* mpScorecardPane;          // at 0x10, parent of the rows
    nw4r::lyt::Pane* mpHeaderPane;             // at 0x14
    RPSysMessage* mpMessage;                   // at 0x18
    int mState;                                // at 0x1C
    RPSysLytAnmObj* mpInAnm;                   // at 0x20
    RPSysLytAnmObj* mpOutAnm;                  // at 0x24
    Row mRows[ROW_MAX];                        // at 0x28, from the bottom up
    f32 mRowHeight;                            // at 0x388
    f32 mHeaderPos;                            // at 0x38C, Y with one row
    RPSysLytTextBox* mpHoleTexts[HOLE_MAX];    // at 0x390
    RPSysLytTextBox* mpParTexts[HOLE_MAX];     // at 0x3B4
    HoleAnm mHoleAnms[HOLE_MAX][EHoleAnm_Max]; // at 0x3D8
    int mHoleStates[HOLE_MAX];       // at 0x468, EHoleAnm or -1 for none
    RPSysLytTextBox* mpParTotalText; // at 0x48C
};

//! @}

#endif
