#ifndef RP_SPORTS_BOW_GAME_MODE_STATE_H
#define RP_SPORTS_BOW_GAME_MODE_STATE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowScoreManager.h>

class RPSportsLytGameStart;
class RPSportsLytReplay;

//! @addtogroup rp_bow
//! @{

/**
 * @brief Layout, sound and text requests that the game modes set each frame
 */
struct RPBowDirectorFlags {
    // total size: 0x34
    bool field_0x0;    // offset 0x0, size 0x1
    bool showScore;    // offset 0x1, size 0x1
    bool field_0x2;    // offset 0x2, size 0x1
    bool field_0x3;    // offset 0x3, size 0x1
    bool field_0x4;    // offset 0x4, size 0x1
    bool field_0x5;    // offset 0x5, size 0x1
    bool field_0x6;    // offset 0x6, size 0x1
    bool field_0x7;    // offset 0x7, size 0x1
    bool field_0x8;    // offset 0x8, size 0x1
    bool field_0x9;    // offset 0x9, size 0x1
    bool field_0xA;    // offset 0xA, size 0x1
    bool field_0xB;    // offset 0xB, size 0x1
    bool field_0xC;    // offset 0xC, size 0x1
    bool field_0xD;    // offset 0xD, size 0x1
    bool showDebugA;   // offset 0xE, size 0x1
    bool field_0xF;    // offset 0xF, size 0x1
    bool field_0x10;   // offset 0x10, size 0x1
    bool field_0x11;   // offset 0x11, size 0x1
    bool field_0x12;   // offset 0x12, size 0x1
    bool showDebugB;   // offset 0x13, size 0x1
    bool field_0x14;   // offset 0x14, size 0x1
    bool showDebugC;   // offset 0x15, size 0x1
    bool field_0x16;   // offset 0x16, size 0x1
    bool field_0x17;   // offset 0x17, size 0x1
    bool showDebugD;   // offset 0x18, size 0x1
    bool field_0x19;   // offset 0x19, size 0x1
    bool field_0x1A;   // offset 0x1A, size 0x1
    bool field_0x1B;   // offset 0x1B, size 0x1
    bool field_0x1C;   // offset 0x1C, size 0x1
    bool field_0x1D;   // offset 0x1D, size 0x1
    bool field_0x1E;   // offset 0x1E, size 0x1
    bool field_0x1F;   // offset 0x1F, size 0x1
    bool field_0x20;   // offset 0x20, size 0x1
    bool field_0x21;   // offset 0x21, size 0x1
    bool pressed;      // offset 0x22, size 0x1
    bool field_0x23;   // offset 0x23, size 0x1
    bool field_0x24;   // offset 0x24, size 0x1
    bool field_0x25;   // offset 0x25, size 0x1
    bool field_0x26;   // offset 0x26, size 0x1
    bool field_0x27;   // offset 0x27, size 0x1
    int timer;         // offset 0x28, size 0x4
    bool field_0x2C;   // offset 0x2C, size 0x1
    bool field_0x2D;   // offset 0x2D, size 0x1
    bool field_0x2E;   // offset 0x2E, size 0x1
    bool field_0x2F;   // offset 0x2F, size 0x1
    int counter;       // offset 0x30, size 0x4
};

/**
 * @brief The Sports scene parts the Bowling director uses
 */
struct UnkModeVal5 {
    u8 pad_0x0[0x70];                 // offset 0x0, size 0x70
    RPSportsLytGameStart* pGameStart; // offset 0x70, size 0x4
    void* field_0x74;                 // offset 0x74, size 0x4
    u8 pad_0x78[0x10];                // offset 0x78, size 0x10
    RPSportsLytReplay* pReplay;       // offset 0x88, size 0x4
};

/**
 * @brief Interface of the three game mode score classes
 */
class IRPBowModeScore {
public:
    virtual u32 GetPlayerNum() = 0;      // at 0x8
    virtual int GetCurrentPlayer() = 0;  // at 0xC
    virtual bool VF_0x10() = 0;          // at 0x10
    virtual int VF_0x14() = 0;           // at 0x14
    virtual int GetStatus() = 0;         // at 0x18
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
    const u8* pPlayerIds;               // at 0x28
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
 * @brief Score of the 100-pin game
 */
class RPBowNagitaoshiScore : public IRPBowModeScore {
public:
    struct Stage {
        int throwNum;     // at 0x0
        u8 pad_0x4[0xC8]; // at 0x4
        int field_0xCC;   // at 0xCC
        int field_0xD0;   // at 0xD0
        u8 results[0xC];  // at 0xD4
    };

    u8 pad_0x4[0x4];      // at 0x4
    int current;          // at 0x8
    Stage stages[4];      // at 0xC
    PinStatus pins;       // at 0x38C
    u8 pad_0x3A0[0x2C];   // at 0x3A0
    int fixedTotal;         // at 0x3CC
    u8 pad_0x3D0[0xC];    // at 0x3D0
    int field_0x3DC;      // at 0x3DC
    f32 field_0x3E0;      // at 0x3E0

    int GetThrowNum() const {
        return stages[current].throwNum;
    }
    u8 GetResult(int i) const {
        return stages[current].results[i];
    }

    int GetTotal() const {
        if (fixedTotal >= 0) {
            return fixedTotal;
        }
        return stages[current].field_0xD0;
    }
};

/**
 * @brief Score of the challenge game
 */
class RPBowChallengeScore : public IRPBowModeScore {
public:
    struct Stage {
        int throwNum;       // at 0x0
        int resultNum;      // at 0x4
        u8 results[0x1C];   // at 0x8
        int field_0x24;     // at 0x24
    };

    u8 pad_0x4[0x4];      // at 0x4
    int current;          // at 0x8
    Stage stages[4];      // at 0xC
    u8 pad_0xAC[0x8];     // at 0xAC
    int fixedTotal;         // at 0xB4
    u8 pad_0xB8[0x4];     // at 0xB8
    PinStatus pins;       // at 0xBC
    u8 pad_0xD0[0x4];     // at 0xD0
    bool field_0xD4;      // at 0xD4
    u8 pad_0xD5[0x7];     // at 0xD5
    f32 field_0xDC;       // at 0xDC
    int field_0xE0;       // at 0xE0

    int GetTotal() const {
        if (fixedTotal >= 0) {
            return fixedTotal;
        }
        return stages[current].field_0x24;
    }
};

struct RPBowGameModeState {
    // total size: 0x84
    RPBowDirectorFlags current;     // offset 0x0, size 0x34
    RPBowDirectorFlags previous;    // offset 0x34, size 0x34

    // At most one of the first three is set; pScore is the one that is
    RPBowStandardScore* pStandard;     // offset 0x68, size 0x4
    RPBowNagitaoshiScore* pNagitaoshi; // offset 0x6C, size 0x4
    RPBowChallengeScore* pChallenge;   // offset 0x70, size 0x4
    IRPBowModeScore* pScore;           // offset 0x74, size 0x4

    UnkModeVal5* pScene;            // offset 0x78, size 0x4
    int field_0x7C;                 // offset 0x7C, size 0x4
    void* startupModePtr;           // offset 0x80, size 0x4
};

//! @}

#endif
