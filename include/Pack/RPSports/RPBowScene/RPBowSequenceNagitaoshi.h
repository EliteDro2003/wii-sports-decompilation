#ifndef RP_SPORTS_BOW_SEQUENCE_NAGITAOSHI_H
#define RP_SPORTS_BOW_SEQUENCE_NAGITAOSHI_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/IRPBowSequence.h>

struct RPBowSequenceAim;
class RPBowSequenceActor;
struct RPBowSequenceControllers;
struct RPBowSequenceUi;
class RPBowCamera;
class RPBowLaneNagitaoshi;
class RPBowObjManager;
class RPBowPlayer;
class RPBowStageScore;
class RPSportsBaseScene;

//! @addtogroup rp_bow
//! @{

/**
 * @brief The game flow of Power Throws
 * @details RPBowScene owns one and calls Update every frame while the game
 * runs. The game has ten throws. The pins grow by one row after each throw,
 * from 4 rows (10 pins) to 13 rows (91 pins). Every fallen pin gives a point,
 * or two if none is left.
 *
 * mode says which part of the game runs, and timer counts its frames. The
 * camera, the director, the lane, the aim and the player do the work. This
 * class tells them what comes next.
 */
class RPBowSequenceNagitaoshi : public IRPBowSequence {
public:
    //! Parts of the game. The comments say what follows
    enum EMode {
        EMode_Intro,       //!< Name and record of the player. Then StageView
        EMode_StageView,   //!< Shows the pins of a throw. Then Throw
        EMode_Throw,       //!< Aim and throw. Then ThrowResult or FailedThrow
        EMode_FailedThrow, //!< Shows how to throw. Then Throw
        EMode_ThrowResult, //!< Replay of the throw. Then StageView or Finish
        EMode_Finish,      //!< Finish caption. Then GameResult
        EMode_GameResult,  //!< Gives the score to the result screen, and stays
        EMode_WaitEnd,     //!< Waits for A. Nothing starts it. Then End
        EMode_End          //!< Update says that the game has ended
    };

    virtual void StartGame(int playerNum, u8 debugStop, u8* pIsRightHanded,
                           u8 allStrike, int stage, int limit,
                           bool training);           // at 0x8
    virtual BOOL Update();                           // at 0xC
    virtual void DebugAction(u32 state, int action); // at 0x10
    virtual void EndGame();                          // at 0x14

    RPBowSequenceUi* pUi;                   // at 0x4
    RPBowObjManager* pObjMgr;               // at 0x8
    RPBowPlayer* pPlayer;                   // at 0xC
    RPBowCamera* pCamera;                   // at 0x10
    RPBowStageScore* pScore;                // at 0x14
    RPBowSequenceAim* pAim;                 // at 0x18
    RPBowLaneNagitaoshi* pLane;             // at 0x1C
    void* pSwing;                           // at 0x20, an RPBowAccAnalyzer
    RPBowSequenceControllers* pControllers; // at 0x24
    RPSportsBaseScene* pScene;              // at 0x28
    RPBowSequenceActor* pActor;             // at 0x2C
    u8 streamStopped;     // at 0x30, the music has faded out in this throw
    int mode;             // at 0x34, EMode
    int timer;            // at 0x38, frames in the mode
    u8 isDebugStop;       // at 0x3C, the replay does not end on its own
    u8* pIsRightHanded;   // at 0x40, one for each player
    int field_0x44;       // at 0x44, 3 and not used here. Purpose unknown
    int throwCount;       // at 0x48, results shown. Not read here
    int field_0x4C;       // at 0x4C, 0 and not used here. Purpose unknown
    u8 isWaitingStart;    // at 0x50, no input until the start caption is over
    bool isStrike;        // at 0x51, the last throw left no pin
    u8 isTraining;        // at 0x52, a training game, else the fitness test
    // The aim. It goes back to the middle after each throw
    f32 aimPosition;      // at 0x54, X
    f32 aimRotation;      // at 0x58, in radians
    int idleCount;        // at 0x5C, frames without an input while aiming
    bool isDownNumShown;  // at 0x60, the number shows at once: no pin fell
    //! The result has no replay: the ball left the lane without hitting a pin
    //! down, or did not get far
    bool isReplayOff;     // at 0x61
    int skipCount;        // at 0x64, presses of A that close the tutorial
    int endCount;         // at 0x68, frames since the end of the replay, or 0

    void ChangeMode(int next) {
        mode = next;
        timer = -1; // Update adds 1 before the first frame
    }
    // total size: 0x6C
};

//! @}

#endif
