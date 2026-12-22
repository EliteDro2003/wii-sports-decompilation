#ifndef RP_SPORTS_BOW_SCORE_MANAGER_H
#define RP_SPORTS_BOW_SCORE_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>

struct ControllerWrapperManager;

//! @addtogroup rp_bow
//! @{

struct BowlingRoundData {
    // total size: 0x4C
    PinStatus pins[3];     // offset 0x0, size 0x3C (pins standing after each throw)
    u8 throws[3];          // offset 0x3C, size 0x3
    u8 pad_0x3F[0x1];      // offset 0x3F, size 0x1
    int roundScore;        // offset 0x40, size 0x4
    u8 field_0x44;         // offset 0x44, size 0x1 (total is known)
    u8 pad_0x45[0x3];      // offset 0x45, size 0x3
    s32 totalScore;        // offset 0x48, size 0x4 (running total)
};

class RPBowScoreManager {
public:
    // total size: 0xDC0

    virtual int getMaxIter();      // offset 0x8 vtable call
    virtual int getPlayerIndex();  // offset 0xC vtable call

    void* unkPtr_0x4;                      // offset 0x4, size 0x4
    int currentRound;                      // offset 0x8, size 0x4
    int currentRoundThrow;                 // offset 0xC, size 0x4
    int field_0x10;                        // offset 0x10, size 0x4
    int field_0x14;                        // offset 0x14, size 0x4
    int field_0x18;                        // offset 0x18, size 0x4
    u8 wasStrike;                          // offset 0x1C, size 0x1
    u8 wasSpare;                           // offset 0x1D, size 0x1
    u8 pad_0x1E[0x2];                      // offset 0x1E, size 0x2
    int recentPinsKnocked;                 // offset 0x20, size 0x4
    u8 field_0x24;                         // offset 0x24, size 0x1
    u8 pad_0x25[0x3];                      // offset 0x25, size 0x3
    ControllerWrapperManager* cwm;         // offset 0x28, size 0x4
    u8 pad_0x2C[0x4];                      // offset 0x2C, size 0x4
    int consecutiveStrikes;                // offset 0x30, size 0x4
    int field_0x34;                        // offset 0x34, size 0x4
    PinStatus prevBonuses1[2];             // offset 0x38, size 0x28
    float mSkillKeep;                      // offset 0x60, size 0x4
    float mPinScale;                       // offset 0x64, size 0x4
    float mPinWeight;                      // offset 0x68, size 0x4
    float mScoreKeep;                      // offset 0x6C, size 0x4
    float mScoreWeight;                    // offset 0x70, size 0x4
    BowlingRoundData playerFrames[4][11];  // offset 0x74, size 0xD10
    u8 pad_0xD84[0x3C];                    // offset 0xD84, size 0x3C
};

/**
 * @brief Per-player record read by the skill bonus functions
 * @note Layout is a guess from the accesses alone.
 */
struct RPBowSkillFlags {
    // total size: 0xCC
    u32 field_0x0;   // offset 0x0, size 0x4
    int numFlags;    // offset 0x4, size 0x4
    u8 flags[0xC4];  // offset 0x8, size 0xC4
};

struct RPBowSkillRecord {
    u8 pad_0x0[0xC];         // offset 0x0, size 0xC
    RPBowSkillFlags mFlags;  // offset 0xC, size 0xCC
    int field_0xD8;          // offset 0xD8, size 0x4
    f32 field_0xDC;          // offset 0xDC, size 0x4
    u8 pad_0xE0[0x300];      // offset 0xE0, size 0x300
    f32 field_0x3E0;         // offset 0x3E0, size 0x4
};

extern "C" {
void fn_8032AE54(RPBowSkillRecord* pRecord);
// NOTE: The return value is inferred from f1. The known caller ignores it.
f32 fn_8032AE9C(RPBowSkillRecord* pRecord);
f32 fn_8032AFE4(RPBowScoreManager* pMgr, int playerIdx, f32 currentSkill);
void fn_8032B3AC(RPBowScoreManager* pMgr);
}

//! @}

#endif
