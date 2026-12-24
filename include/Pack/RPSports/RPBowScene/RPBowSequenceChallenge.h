#ifndef RP_SPORTS_BOW_SEQUENCE_CHALLENGE_H
#define RP_SPORTS_BOW_SEQUENCE_CHALLENGE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/IRPBowSequence.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>

struct RPBowChallengeScoreView;
struct RPBowObstacleMgr;
struct RPBowSequenceAim;
class RPBowSequenceActor;
struct RPBowSequenceControllers;
struct RPBowSequenceUi;
class RPBowCamera;
class RPBowLaneChallenge;
class RPBowObjManager;
class RPBowPlayer;
class RPSportsBaseScene;

//! @addtogroup rp_bow
//! @{

/**
 * @brief The pins and the obstacles of one stage, as they look from the other
 * lanes
 * @details Every pose is relative to the X of the lane. They start as the data
 * file has them. A throw that gets to the pins updates them.
 */
struct RPBowLaneSnapshot {
    nw4r::math::MTX34 pinMtx[10];      // at 0x0
    PhysicsBody pinBodies[10];         // at 0x1E0, only after such a throw
    u8 _BB8[0x30];
    s32 pinCount;                      // at 0xBE8, also the fallen ones
    nw4r::math::MTX34 obstacleMtx[16]; // at 0xBEC
    f32 obstacleScale[16];             // at 0xEEC, half of the width
    s32 obstacleCount;                 // at 0xF2C
};

/**
 * @brief The game flow of Spin Control and of Picking Up Spares
 * @details RPBowScene owns one for each of the two games and calls Update every
 * frame while it runs. Both games have 20 stages, each on its own lane. A throw
 * clears its stage when no pin is left. The game ends when all stages are
 * cleared, or with the fifth throw that does not clear one.
 *
 * mode says which part of the game runs, and timer counts its frames. The
 * camera, the director, the lane, the aim and the player do the work. This
 * class tells them what comes next. It also draws the other lanes from the
 * snapshots.
 */
class RPBowSequenceChallenge : public IRPBowSequence {
public:
    //! Parts of the game. The comments say what follows
    enum EMode {
        EMode_Intro,       //!< Name and record of the player. Then StageView
        EMode_StageView,   //!< Shows the pins of a stage. Then Throw
        EMode_Throw,       //!< Aim and throw. Then ThrowResult or FailedThrow
        EMode_FailedThrow, //!< Shows how to throw. Then Throw
        //! Replay of the throw. Then StageView, Throw, AllCleared or Finish
        EMode_ThrowResult,
        EMode_AllCleared, //!< Says that no stage is left. Then Finish
        EMode_Finish,     //!< Finish caption. Then GameResult
        EMode_GameResult, //!< Gives the score to the result screen, and stays
        EMode_WaitEnd,    //!< Waits for A. Nothing starts it. Then End
        EMode_End         //!< Update says that the game has ended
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
    RPBowChallengeScoreView* pScore;        // at 0x14
    RPBowSequenceAim* pAim;                 // at 0x18
    RPBowLaneChallenge* pLane;              // at 0x1C
    void* pSwing;                           // at 0x20, an RPBowAccAnalyzer
    RPBowObstacleMgr* pObstacleMgr;         // at 0x24
    RPBowSequenceControllers* pControllers; // at 0x28
    RPSportsBaseScene* pScene;              // at 0x2C
    RPBowLaneSnapshot snapshots[30];        // at 0x30, only 20 are used
    RPBowSequenceActor* pActor;             // at 0x1C7D0
    s32 mode;                               // at 0x1C7D4, EMode
    s32 timer;                              // at 0x1C7D8, frames in the mode
    u8 isDebugStop; // at 0x1C7DC, the replay does not end on its own
    u8 _1C7DD[0x3];
    u8* pIsRightHanded; // at 0x1C7E0, one for each player
    u8 isWaitingStart;  // at 0x1C7E4, no input until the start caption is over
    u8 _1C7E5[0x3];
    f32 laneX;          // at 0x1C7E8, X of the lane in use
    bool isSpinControl; // at 0x1C7EC, else Picking Up Spares
    u8 isLaneStopped;   // at 0x1C7ED, stops the lane. Only ever 0
    //! The ball did not get to the pins, so the result has no replay
    u8 isReplayOff; // at 0x1C7EE
    u8 _1C7EF;
    // The aim, kept from throw to throw until the next stage
    f32 aimPosition; // at 0x1C7F0, from the middle of the lane
    f32 aimRotation; // at 0x1C7F4, in radians
    //! Stage whose saved pins go on moving after a throw, or -1
    s32 movingPinStage; // at 0x1C7F8
    u8 isTraining;      // at 0x1C7FC, a training game, else the fitness test
    u8 _1C7FD[0x3];
    s32 idleCount;      // at 0x1C800, frames without an input while aiming
    int skipCount;      // at 0x1C804, presses of A that close the tutorial
    u8 wasNearObstacle; // at 0x1C808, of the ball in the last replay frame
    u8 streamStopped;   // at 0x1C809, the music has faded out in this throw

    void ChangeMode(int next) {
        mode = next;
        timer = -1; // Update adds 1 before the first frame
    }
    // total size: 0x1C80C
};

//! @}

#endif
