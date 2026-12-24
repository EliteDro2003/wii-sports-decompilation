#ifndef RP_SPORTS_BOW_SEQUENCE_STANDARD_H
#define RP_SPORTS_BOW_SEQUENCE_STANDARD_H
#include <Pack/types_pack.h>
#include <Pack/RPSports/RPBowScene/IRPBowSequence.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>

class RPBowCamera;
class RPBowLaneManager;
class RPBowNPCManager;
class RPBowObjManager;
class RPBowPlayer;

class RPBowGameScore;
class RPBowSequenceActor;
class RPBowSoundObject;
class RPSportsBaseScene;
struct RPBowSequenceAim;
struct RPBowSequenceControllers;
struct RPBowSequenceUi;

//! @addtogroup rp_bow
//! @{

/**
 * @brief The normal Bowling game, for one to four players
 * @details RPBowScene owns one and calls Update every frame while the game
 * runs. The players take turns, one frame of the score card each. The first
 * frame of a mode has timer 0.
 *
 * mode says which part of the game runs, and timer counts its frames. The
 * camera, the director, the lanes, the aim and the player do the work. This
 * class tells them what comes next, and works out the score.
 */
class RPBowSequenceStandard : public IRPBowSequence {
public:
    //! Parts of the game. The comments say what follows
    enum EMode {
        EMode_Intro,       //!< Opening demo. Then NextPlayer
        EMode_NextPlayer,  //!< Scores, and whose turn it is. Then Throw
        EMode_Throw,       //!< Aim and throw. Then Replay or FailedThrow
        EMode_FailedThrow, //!< Shows how to throw. Then Throw
        //! Replay and result of the throw. Then Throw at the pins that are
        //! left, NextPlayer, Perfect or GameOver
        EMode_Replay,
        EMode_Result,      //!< Closing demo with scorecard. Then SkillLevel
        EMode_Perfect,     //!< Perfect game banner. Then NextPlayer or GameOver
        EMode_SkillLevel,  //!< Starts the result of the scene, and stays
        EMode_End,         //!< Update says that the game has ended. Not used
        EMode_GameOver     //!< Game over text. Then Result
    };

    virtual void StartGame(int playerNum, u8 debugStop, u8* pIsRightHanded,
                           u8 allStrike, int stage, int limit,
                           bool training);           // at 0x8
    virtual BOOL Update();                           // at 0xC
    virtual void DebugAction(u32 state, int action); // at 0x10
    virtual void EndGame();                          // at 0x14

    RPBowSequenceUi* pUi;                   // at 0x4, an RPBowGameModeState
    RPBowObjManager* pObjMgr;               // at 0x8
    RPBowPlayer* pPlayer;                   // at 0xC
    RPBowCamera* pCamera;                   // at 0x10
    RPBowGameScore* pScore;                 // at 0x14
    RPBowSequenceAim* pAim;                 // at 0x18
    RPBowLaneManager* pLanes;               // at 0x1C
    void* pSwing;                           // at 0x20, an RPBowAccAnalyzer
    RPBowNPCManager* pNpcs;                 // at 0x24
    RPBowSequenceControllers* pControllers; // at 0x28
    RPSportsBaseScene* pScene;              // at 0x2C
    RPBowSequenceActor* pActor;             // at 0x30, noise of the alley
    RPBowSoundObject* pSound;               // at 0x34, voices of the audience
    //! The gutter or laugh sound played in this throw. No other sound for a
    //! miss follows it
    u8 isMissSoundPlayed;                   // at 0x38
    int mode;                               // at 0x3C, EMode
    int timer;                              // at 0x40, frames in the mode
    //! Replays that are over. After the last one it goes on counting frames
    int replayCount;                        // at 0x44
    int replayTimer;                        // at 0x48, frames in the replay
    u8 isDebugStop;           // at 0x4C, only A ends the replay
    const u8* pIsRightHanded; // at 0x50, one for each player
    //! A wipe led to the replay, so another one follows it
    u8 isWipeStarted;         // at 0x54
    // Cheers that played in this throw
    u8 isManyPinsSoundPlayed; // at 0x55, for 7 pins or more
    u8 isStrikeSoundPlayed;   // at 0x56
    u8 isLaughPlayed;         // at 0x57, the ball was beside the lane
    // The aim. It stays after a failed throw, else it goes back to the middle
    f32 aimPosition;          // at 0x58, X
    f32 aimRotation;          // at 0x5C, in radians
    int idleCount;            // at 0x60, frames without an input while aiming
    u8 isResultShown;         // at 0x64, the replay showed the result at once
    int introType;            // at 0x68, view of the opening demo, 0 to 2
    int skipCount;            // at 0x6C, presses of A that close the tutorial
    //! The ball rolled back to the player, or never left
    u8 isBallReturned;        // at 0x70
    bool isSplit;             // at 0x71, the last throw picked up a split
    u8 isFacingPins;          // at 0x72, what SetView shows
    int exitTimer;            // at 0x74, frames since the end of the text, or 0

    void ChangeMode(int next) {
        mode = next;
        timer = -1; // Update adds 1 before the first frame
    }

    inline int CountFallenPins();
    // total size: 0x78
};

//! @}

#endif
