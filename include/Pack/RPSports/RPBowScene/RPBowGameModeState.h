#ifndef RP_SPORTS_BOW_GAME_MODE_STATE_H
#define RP_SPORTS_BOW_GAME_MODE_STATE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowScoreManager.h>

// Forward declarations
class RPSportsBaseScene;
class RPSysMessage;

//! @addtogroup rp_bow
//! @{

/**
 * @brief Requests of the game mode for one frame, and the answers to it
 * @details The game modes see the same memory as RPBowSequenceUi. They clear
 * done whenever they set or clear a request.
 */
struct RPBowDirectorFlags {
    // total size: 0x34
    //! Shows the record board
    bool showPlayerRecord;      // at 0x0
    //! Shows the score card with all ten frames
    bool showFullScore;         // at 0x1
    //! Shows the score card with three frames
    bool showShortScore;        // at 0x2
    //! Shows the pin layout
    bool showPins;              // at 0x3
    //! Announces whose turn it is
    bool showPlayerChange;      // at 0x4
    //! Set and cleared with showPlayerChange, not read here
    bool field_0x5;             // at 0x5
    //! Shows the guidance after a time without input
    bool showGuidance;          // at 0x6
    //! Set by the training modes during the result, not read here
    bool field_0x7;             // at 0x7
    //! Shows how to swing and release the ball
    bool showTutorial;          // at 0x8
    //! Shows the scorecard at the end of the game
    bool showScorecard;         // at 0x9
    //! Starts the result of the normal game
    bool startResult;           // at 0xA
    //! Shows the game over text
    bool showGameOver;          // at 0xB
    //! Opens the player introduction (100-pin game)
    bool showNagitaoshiIntro;   // at 0xC
    //! Shows the pins and balls of the 100-pin game
    bool showNagitaoshi;        // at 0xD
    //! Prints the 100-pin score
    bool showDebugNagitaoshi;   // at 0xE
    //! Set in the last mode of the 100-pin game, not read here
    bool field_0xF;             // at 0xF
    //! Unknown, not read here
    bool field_0x10;            // at 0x10
    //! Shows the stage of the 100-pin game
    bool showNagitaoshiStage;   // at 0x11
    //! Opens the player introduction (challenge games)
    bool showChallengeIntro;    // at 0x12
    //! Shows the balls left in the challenge games
    bool showCount;             // at 0x13
    //! Shows the stage of the challenge games
    bool showChallengeStage;    // at 0x14
    //! Prints the challenge score
    bool showDebugChallenge;    // at 0x15
    //! Set in the last mode of the challenge games, not read here
    bool field_0x16;            // at 0x16
    //! Shows the "nice throw" text
    bool showNiceThrow;         // at 0x17
    //! Prints "try again"
    bool showDebugTryAgain;     // at 0x18
    //! Shows the perfect game banner
    bool showPerfect;           // at 0x19
    //! Shows the miss text
    bool showMiss;              // at 0x1A
    //! Shows that all stages are cleared
    bool showChallengeClear;    // at 0x1B
    //! Plays the start caption after a second
    bool showStartCaption;      // at 0x1C
    //! Plays the finish caption
    bool showFinishCaption;     // at 0x1D
    //! Plays the strike voice and fanfare
    bool playStrike;            // at 0x1E
    //! Shows the spare text, or the split text
    bool showSpare;             // at 0x1F
    //! Shows how many pins fell
    bool showDownNum;           // at 0x20
    //! Shows the controls for moving and turning
    bool showMoveExplain;       // at 0x21
    //! The current layout or caption is over
    bool done;                  // at 0x22
    //! Layouts open and close without animation
    bool skipAnm;               // at 0x23
    //! VF_0x2C of the current layout. The use is unknown
    bool field_0x24;            // at 0x24
    //! The D-pad turns the player and does not move them
    bool isTurnMode;            // at 0x25
    //! Shows the text for strikes in a row
    bool showStrike;            // at 0x26
    //! Shows the replay caption
    bool showReplay;            // at 0x27
    //! Frames since showStartCaption was set
    int timer;                  // at 0x28
    //! The player looks at the pins from close up while aiming
    bool isAimZoomed;           // at 0x2C
    //! The spare picked up a split
    bool isSplit;               // at 0x2D
    //! Unknown, not read here
    bool field_0x2E;            // at 0x2E
    //! The player holds the remote still in the pose before the swing
    bool isSwingReady;          // at 0x2F
    //! Counts up every frame. The sound for the next player waits until it is
    //! above 30. A new game sets it to 9999, and A in a replay sets it to 0
    int counter;                // at 0x30
};

/**
 * @brief Interface of the three game mode score classes
 */
class IRPBowModeScore {
public:
    virtual u32 GetPlayerNum() = 0;      // at 0x8
    virtual int GetCurrentPlayer() = 0;  // at 0xC
    virtual bool IsStrike() = 0;         // at 0x10
    virtual int IsSpare() = 0;           // at 0x14
    virtual int GetDownNum() = 0;        // at 0x18, pins the last throw hit
};

/**
 * @brief Score of the standard game
 */
class RPBowStandardScore : public IRPBowModeScore {
public:
    u8 pad_0x4[0x4];                    // at 0x4
    int currentRound;                   // at 0x8
    u8 pad_0xC[0xC];                    // at 0xC
    int lastRound;                      // at 0x18
    u8 pad_0x1C[0xC];                   // at 0x1C
    const u8* pIsRightHand;             // at 0x28, one per player
    bool isNewBest[4];                  // at 0x2C
    int consecutiveStrikes;             // at 0x30
    u8 pad_0x34[0x4];                   // at 0x34
    PinStatus pins;                     // at 0x38
    u8 pad_0x4C[0x28];                  // at 0x4C
    BowlingRoundData frames[4][11];     // at 0x74

    int GetTotal(int player) const {
        return frames[player][lastRound].totalScore;
    }
    bool IsNewBest(int player) const {
        return isNewBest[player];
    }
    const BowlingRoundData* GetFrame(int player, int round) const {
        return &frames[player][round];
    }
};

/**
 * @brief Score of the 100-pin game (Power Throws)
 */
class RPBowNagitaoshiScore : public IRPBowModeScore {
public:
    struct Stage {
        int throwNum;     // at 0x0
        u8 pad_0x4[0xC8]; // at 0x4
        int score;        // at 0xCC, pins hit, doubled for a strike
        int stage;        // at 0xD0
        u8 strikes[0xC];  // at 0xD4, one per throw
    };

    u8 pad_0x4[0x4];      // at 0x4
    int current;          // at 0x8
    Stage stages[4];      // at 0xC
    PinStatus pins;       // at 0x38C
    u8 pad_0x3A0[0x2C];   // at 0x3A0
    int fixedStage;       // at 0x3CC, debug stage or -1
    u8 pad_0x3D0[0xC];    // at 0x3D0
    int ballType;         // at 0x3DC, ball of the current player
    f32 fitnessScore;     // at 0x3E0, points for the fitness test

    int GetThrowNum() const {
        return stages[current].throwNum;
    }
    u8 IsStrikeAt(int i) const {
        return stages[current].strikes[i];
    }

    int GetStage() const {
        if (fixedStage >= 0) {
            return fixedStage;
        }
        return stages[current].stage;
    }
};

/**
 * @brief Score of the two challenge games (Picking Up Spares, Spin Control)
 */
class RPBowChallengeScore : public IRPBowModeScore {
public:
    struct Stage {
        int missNum;        // at 0x0
        int throwNum;       // at 0x4
        u8 results[0x1C];   // at 0x8, whether each throw cleared its stage
        int clearNum;       // at 0x24
    };

    u8 pad_0x4[0x4];      // at 0x4
    int current;          // at 0x8
    Stage stages[4];      // at 0xC
    u8 pad_0xAC[0x8];     // at 0xAC
    int fixedStage;       // at 0xB4, debug stage or -1
    u8 pad_0xB8[0x4];     // at 0xB8
    PinStatus pins;       // at 0xBC
    u8 pad_0xD0[0x4];     // at 0xD0
    bool isSpinControl;   // at 0xD4
    u8 pad_0xD5[0x7];     // at 0xD5
    f32 fitnessScore;     // at 0xDC, points for the fitness test
    int ballType;         // at 0xE0, ball of the current player

    int GetStage() const {
        if (fixedStage >= 0) {
            return fixedStage;
        }
        return stages[current].clearNum;
    }
};

/**
 * @brief State of the director, which turns the requests of the game mode into
 * layouts, sounds and texts
 * @details RPBowScene owns it. The game modes see it as RPBowSequenceUi.
 */
struct RPBowGameModeState {
    // total size: 0x84
    RPBowDirectorFlags current;     // offset 0x0, size 0x34
    RPBowDirectorFlags previous;    // offset 0x34, size 0x34

    // At most one of the first three is set; pScore is the one that is
    RPBowStandardScore* pStandard;     // offset 0x68, size 0x4
    RPBowNagitaoshiScore* pNagitaoshi; // offset 0x6C, size 0x4
    RPBowChallengeScore* pChallenge;   // offset 0x70, size 0x4
    IRPBowModeScore* pScore;           // offset 0x74, size 0x4

    RPSportsBaseScene* pScene;      // offset 0x78, size 0x4
    // From RPBowRemoteGetChannelFlag, not read here
    int channelFlag;                // offset 0x7C, size 0x4
    // Messages of the scene, not read here
    RPSysMessage* pMessage;         // offset 0x80, size 0x4
};

//! @}

#endif
