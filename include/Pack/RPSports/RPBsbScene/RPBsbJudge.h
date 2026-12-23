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
class RPBsbVsScore2D;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Runs of both teams
 */
class RPBsbScore {
public:
    enum { cTeamNum = 2, cInningNum = 10 };

public:
    int GetScore(int team, int inning) const;
    int GetTotal(int team) const;

public:
    int unk0;                          // at 0x0
    int unk4;                          // at 0x4
    int unk8;                          // at 0x8
    int unkC;                          // at 0xC
    int mRuns[cTeamNum][cInningNum];   // at 0x10
    int mInning;                       // at 0x60
    int mHalf;                         // at 0x64
};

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
        RPBsbVsScore2D* pScore2D;             // at 0x14
        int batTeam;                          // at 0x18
        int scoreTeam;                        // at 0x1C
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
        cFlag_NoChangeDemo = 1 << 17,
        cFlag_NoFinishDelay = 1 << 18, // The last out was seen
        cFlag_Win0 = 1 << 23,          // The first team won
        cFlag_Tie = 1 << 25,
    };

public:
    RPBsbJudge();

    void Init();
    void Start();
    void Update();
    void CalcView();
    /**
     * @brief Gets the number of hits of a team
     */
    int GetHitNum(int team) const;
    void FinishGame();
    void FinishInning(int team);
    void ChangeSide();

    void SetHomePos(const nw4r::math::VEC3& rPos);
    /**
     * @brief Gets where a home run ball will land
     */
    RPUtlVec3 GetLandingPos();
    /**
     * @brief Tests whether the ball is in the strike zone (guessed name)
     */
    BOOL IsStrike(RPBsbBall* pBall);

    // TODO: The states and members are not known yet.

public:
    char UNK_0x2C[0xEC - 0x2C];
    Input* mpInput;                 // at 0xEC
    RPBsbSequenceBase* mpSequence;  // at 0xF0
    char UNK_0xF4[0x160 - 0xF4];
    nw4r::math::VEC3 mLastBallPos;  // at 0x160
    char UNK_0x16C[0x178 - 0x16C];
    int mHitNum[2];                 // at 0x178
    RPBsbScore* mpScore;            // at 0x180
    char UNK_0x184[0x188 - 0x184];
    u32 mFlags;                     // at 0x188
};

//! @}

#endif
