#ifndef RP_SPORTS_BOW_SCORE_MANAGER_H
#define RP_SPORTS_BOW_SCORE_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>

struct ControllerWrapperManager;

//! @addtogroup rp_bow
//! @{

/**
 * @brief One frame of a player's score card
 */
struct BowlingRoundData {
    // total size: 0x4C
    PinStatus pins[3];     // offset 0x0, size 0x3C (standing after each throw)
    u8 throws[3];          // offset 0x3C, size 0x3 (whether each was thrown)
    u8 pad_0x3F[0x1];      // offset 0x3F, size 0x1
    int roundScore;        // offset 0x40, size 0x4
    u8 hasScore;           // offset 0x44, size 0x1 (total is known)
    u8 pad_0x45[0x3];      // offset 0x45, size 0x3
    s32 totalScore;        // offset 0x48, size 0x4 (running total)
};

/**
 * @brief The score of the normal game, as RPBowScoreCalc sees it
 * @details The same object as RPBowGameScore in RPBowScene.cpp. The scene owns
 * it, and RPBowSequenceStandard fills it in.
 */
class RPBowScoreManager {
public:
    // total size: 0xDC0

    virtual int GetPlayerNum();      // offset 0x8 vtable call
    virtual int GetCurrentPlayer();  // offset 0xC vtable call

    void* unkPtr_0x4;                      // offset 0x4, size 0x4
    int currentRound;                      // offset 0x8, size 0x4
    int currentRoundThrow;                 // offset 0xC, size 0x4
    int player;                            // offset 0x10, size 0x4
    int field_0x14;                        // offset 0x14, size 0x4 (unknown)
    int lastRound;                         // offset 0x18, size 0x4
    u8 wasStrike;                          // offset 0x1C, size 0x1
    u8 wasSpare;                           // offset 0x1D, size 0x1
    u8 pad_0x1E[0x2];                      // offset 0x1E, size 0x2
    int recentPinsKnocked;                 // offset 0x20, size 0x4
    u8 isAllStrike;                        // offset 0x24, size 0x1 (debug)
    u8 isPerfect;                          // offset 0x25, size 0x1
    u8 pad_0x26[0x2];                      // offset 0x26, size 0x2
    ControllerWrapperManager* cwm;         // offset 0x28, size 0x4
    u8 pad_0x2C[0x4];                      // offset 0x2C, size 0x4
    int consecutiveStrikes;                // offset 0x30, size 0x4
    int playerNum;                         // offset 0x34, size 0x4
    PinStatus prevBonuses1[2];             // offset 0x38, size 0x28
    // Weights of the skill level, see RPBowScoreCalcGetSkill
    float mSkillKeep;                      // offset 0x60, size 0x4
    float mPinScale;                       // offset 0x64, size 0x4
    float mPinWeight;                      // offset 0x68, size 0x4
    float mScoreKeep;                      // offset 0x6C, size 0x4
    float mScoreWeight;                    // offset 0x70, size 0x4
    BowlingRoundData playerFrames[4][11];  // offset 0x74, size 0xD10
    u8 pad_0xD84[0x3C];                    // offset 0xD84, size 0x3C
};

/**
 * @brief The throws of one game of Spin Control or Picking Up Spares
 */
struct RPBowSkillFlags {
    // total size: 0xCC
    u32 missNum;     // offset 0x0, size 0x4
    int throwNum;    // offset 0x4, size 0x4
    u8 flags[0xC4];  // offset 0x8, size 0xC4 (whether each throw cleared its
                     // stage; the real array is shorter)
};

/**
 * @brief The score of a training game, for the fitness test
 * @details Two different classes of RPBowScene.cpp in one: mFlags and
 * mChallengeFitness belong to RPBowChallengeScore, mNagitaoshiTotal and
 * mNagitaoshiFitness to RPBowStageScore.
 */
struct RPBowSkillRecord {
    u8 pad_0x0[0xC];         // offset 0x0, size 0xC
    RPBowSkillFlags mFlags;  // offset 0xC, size 0xCC
    int mNagitaoshiTotal;    // offset 0xD8, size 0x4 (pins, strikes doubled)
    f32 mChallengeFitness;   // offset 0xDC, size 0x4
    u8 pad_0xE0[0x300];      // offset 0xE0, size 0x300
    f32 mNagitaoshiFitness;  // offset 0x3E0, size 0x4
};

extern "C" {
void RPBowScoreCalcSetNagitaoshiFitness(RPBowSkillRecord* pRecord);
// The known caller ignores the return value
f32 RPBowScoreCalcSetChallengeFitness(RPBowSkillRecord* pRecord);
f32 RPBowScoreCalcGetSkill(RPBowScoreManager* pMgr, int playerIdx,
                           f32 currentSkill);
void RPBowScoreCalcInit(RPBowScoreManager* pMgr);
}

//! @}

#endif
