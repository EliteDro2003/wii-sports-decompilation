#ifndef RP_SPORTS_BOX_LAYOUT_ARG_H
#define RP_SPORTS_BOX_LAYOUT_ARG_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

// Forward declarations
class RPSysKokeshiIcon;

/**
 * @brief Command for RPBoxLayoutManager
 *
 * RPBoxMain fills it in and hands it to RPBoxLayoutManager::Send. The command
 * number belongs to the layout: see the enum of that layout. Each layout only
 * reads the members that are marked with its name.
 */
struct RPBoxLayoutArg {
    /**
     * @brief Layout that receives the command
     */
    enum ELayout {
        ELayout_None,    //!< No layout, the command does nothing
        ELayout_Gauge,   //!< Names, rounds and time of a match
        ELayout_Judge,   //!< Points of the rounds at the end of a match
        ELayout_FTest,   //!< Score and time of a training
        ELayout_Explain, //!< Explanation of the controls
    };

    /**
     * @brief Commands for ELayout_Gauge
     */
    enum EGaugeCommand {
        EGaugeCommand_Show,
        EGaugeCommand_SetRound,
        EGaugeCommand_SetNames, //!< Also sets the icons and the frame
        EGaugeCommand_Hide,
    };

    /**
     * @brief Commands for ELayout_Judge
     *
     * RPBoxMain only sends the first three.
     */
    enum EJudgeCommand {
        EJudgeCommand_Start,
        EJudgeCommand_SetResult,
        EJudgeCommand_End,

        // Light the lamps of the boxers 0 and 1, one per round
        EJudgeCommand_Lamp00,
        EJudgeCommand_Lamp01,
        EJudgeCommand_Lamp02,
        EJudgeCommand_Lamp10,
        EJudgeCommand_Lamp11,
        EJudgeCommand_Lamp12,

        // Show fixed points: 2 for boxer 0, and 1 for boxer 1
        EJudgeCommand_Point0,
        EJudgeCommand_Point1,
    };

    /**
     * @brief Commands for ELayout_FTest
     */
    enum EFTestCommand {
        EFTestCommand_OpenMitt,
        EFTestCommand_CloseMitt,
        EFTestCommand_OpenBall,
        EFTestCommand_CloseBall,
        EFTestCommand_OpenSandbag,
        EFTestCommand_CloseSandbag,
        EFTestCommand_SetScale, //!< Not sent by RPBoxMain
        EFTestCommand_SetScore,
    };

    /**
     * @brief Commands for ELayout_Explain
     *
     * The number of the page (0 to 5) is added to one of these. There is a set
     * of pages for each main hand.
     */
    enum EExplainCommand {
        EExplainCommand_OpenRight = 0,
        EExplainCommand_CloseRight = 6,
        EExplainCommand_OpenLeft = 12,
        EExplainCommand_CloseLeft = 18,
    };

    /**
     * @brief Winner of a round, see results
     */
    enum EResult {
        EResult_Win0 = 1, //!< Boxer 0 gets a point
        EResult_Win1,     //!< Boxer 1 gets a point
        EResult_Draw,     //!< Both get a point
    };

    /**
     * @brief Kind of a training score
     */
    enum EScore {
        EScore_Won,  //!< Points won
        EScore_Lost, //!< Points lost
    };

    /**
     * @brief Number of players, for the arrangement of a layout
     */
    enum EPlay {
        EPlay_Versus = 1, //!< Two players
        EPlay_Single,     //!< One player, or the demo
    };

    RPBoxLayoutArg();
    // MATCH: needed for the way that copies are made
    ~RPBoxLayoutArg() {}

    int layout;                 // at 0x0, see ELayout
    u8 command;                 // at 0x4, see the enum of the layout
    int frame;                  // at 0x8, frames to stay open, or -1 (Explain)
    f32 pos[2];                 // at 0xC, set by RPBoxMain::ShowHint, not read
    int results[3];             // at 0x14, see EResult (Judge)
    int round;                  // at 0x20, from 0 (Gauge), last one (Judge)
    f32 scale;                  // at 0x24, remaining time, 0 to 1 (FTest)
    int score;                  // at 0x28 (FTest)
    int scoreKind;              // at 0x2C, see EScore (FTest)
    // MATCH: not an array, that would change the way that copies are made
    RPSysKokeshiIcon* icon0;    // at 0x30, boxer 0 (Gauge), trainer (FTest)
    RPSysKokeshiIcon* icon1;    // at 0x34, of boxer 1 (Gauge)
    const wchar_t* names[2];    // at 0x38, of the boxers (Gauge)
    int unk40;                  // at 0x40, set to 0, not read
    int playMode;               // at 0x44, see EPlay (Gauge, Explain)
};

//! @}

#endif
