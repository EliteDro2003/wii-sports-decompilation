#ifndef RP_SPORTS_BSB_JUDGE_H
#define RP_SPORTS_BSB_JUDGE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlBaseSequence.h>
#include <Pack/RPUtility/RPUtlVec.h>

#include <nw4r/math.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbBall;
class RPBsbBatter;
class RPBsbBatterManager;
class RPBsbFielderManager;
class RPBsbPitcher;
class RPBsbRunnerManager;
class RPBsbSequenceBase;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Umpire: counts strikes, balls and outs
 */
class RPBsbJudge : public RPUtlBaseSequence {
public:
    /**
     * @brief Everything in play, filled in by the sequence
     */
    struct Input {
        RPBsbPitcher* pPitcher;               // at 0x0
        RPBsbBatter* pBatter;                 // at 0x4
        RPBsbBall* pBall;                     // at 0x8
        RPBsbFielderManager* pFielderManager; // at 0xC
        RPBsbRunnerManager* pRunnerManager;   // at 0x10
        void* unk14;                          // at 0x14
        int unk18;                            // at 0x18
        int unk1C;                            // at 0x1C
        int unk20;                            // at 0x20
    };

    // Results of a play. The names are guesses from their use in the
    // sequences, and most of the flags are not known yet.
    enum {
        cFlag_Foul = 1 << 2,
        cFlag_0x400 = 1 << 10,
        cFlag_Homerun = 1 << 11,
        cFlag_BigHomerun = 1 << 12,
        cFlag_Landed = 1 << 13,
        cFlag_Catcher = 1 << 16, // The pitch arrived
    };

public:
    RPBsbJudge();

    void Init();
    void Start();
    void Update();
    void CalcView();
    void SetHomePos(const nw4r::math::VEC3& rPos);
    /**
     * @brief Gets where a home run ball will land
     */
    RPUtlVec3 GetLandingPos();

    // TODO: The states and members are not known yet.

public:
    char UNK_0x2C[0xEC - 0x2C];
    Input* mpInput;                 // at 0xEC
    RPBsbSequenceBase* mpSequence;  // at 0xF0
    char UNK_0xF4[0x160 - 0xF4];
    nw4r::math::VEC3 mLastBallPos;  // at 0x160
    char UNK_0x16C[0x188 - 0x16C];
    u32 mFlags;                     // at 0x188
};

//! @}

#endif
