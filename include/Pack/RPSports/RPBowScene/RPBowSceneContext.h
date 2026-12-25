#ifndef RP_SPORTS_BOW_SCENE_CONTEXT_H
#define RP_SPORTS_BOW_SCENE_CONTEXT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>
#include <Pack/RPSports/RPBowScene/RPBowScoreManager.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief What the Bowling layouts need to know about the game
 * @details RPBowDirectorUpdate fills it every frame. The layouts get it as the
 * argument of Calc.
 */
struct SceneContext {
    // total size: 0xC68
    s32 currentPlayer;    // offset 0x0, size 0x4
    u32 playerNum;        // offset 0x4, size 0x4
    s32 mTotals[4];       // offset 0x8, size 0x10
    bool mIsNewBest[4];   // offset 0x18, size 0x4
    u8 pad_0x1C[0x14];    // offset 0x1C, size 0x14
    s32 mCounter;         // offset 0x30, size 0x4 (the sound of
                          // RPSportsLytPlayerChange waits until it is above 30)
    u8 showAllFrames;     // offset 0x34, size 0x1 (else the card has three)
    u8 pad_0x35[0x3];     // offset 0x35, size 0x3
    s32 mCurrentRound;    // offset 0x38, size 0x4
    BowlingRoundData mRounds[4][10]; // offset 0x3C, size 0xBE0
    u8 isRightHand;       // offset 0xC1C, size 0x1 (current player)
    u8 pad_0xC1D[0x3];    // offset 0xC1D, size 0x3
    PinStatus pinStatus;  // offset 0xC20, size 0x14
    bool skipAnm;         // offset 0xC34, size 0x1 (no opening or closing)
    u8 pad_0xC35[0x3];    // offset 0xC35, size 0x3
    s32 stage;            // offset 0xC38, size 0x4 (from 0)
    s32 downNum;          // offset 0xC3C, size 0x4 (pins hit, -1 for a miss)
    s32 usedBallNum;      // offset 0xC40, size 0x4 (throws or misses)
    u8 isChallenge;       // offset 0xC44, size 0x1
    u8 strikes[10];       // offset 0xC45, size 0xA (100-pin game, per throw)
    u8 pad_0xC4F[0x1];    // offset 0xC4F, size 0x1
    s32 score;            // offset 0xC50, size 0x4 (100-pin game)
    bool isMoveMode;      // offset 0xC54, size 0x1 (D-pad moves, else turns)
    u8 isDoubleScore;     // offset 0xC55, size 0x1 (strike in the 100-pin game)
    u8 pad_0xC56[0x2];    // offset 0xC56, size 0x2
    s32 consecutiveStrikes; // offset 0xC58, size 0x4
    u8 showScorecard;     // offset 0xC5C, size 0x1
    u8 isAimZoomed;       // offset 0xC5D, size 0x1 (looks close at the pins)
    u8 pad_0xC5E[0x2];    // offset 0xC5E, size 0x2
    s32 ballType;         // offset 0xC60, size 0x4 (the color is ballType % 4)
    bool isSwingReady;    // offset 0xC64, size 0x1 (the player may swing now)
};

//! @}

#endif
