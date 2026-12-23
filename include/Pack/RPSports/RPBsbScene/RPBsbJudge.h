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
class RPBsbFielder;
class RPBsbFielderManager;
class RPBsbPitcher;
class RPBsbRunnerManager;
class RPBsbScore;
class RPBsbSequenceBase;
class RPBsbVsScore2D;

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
        Input()
            : pPitcher(NULL),
              pBatter(NULL),
              pBall(NULL),
              pFielderManager(NULL),
              pRunnerManager(NULL),
              pScore2D(NULL),
              batTeam(-1),
              unk20(0) {}

        RPBsbPitcher* pPitcher;               // at 0x0
        RPBsbBatter* pBatter;                 // at 0x4
        RPBsbBall* pBall;                     // at 0x8
        RPBsbFielderManager* pFielderManager; // at 0xC
        RPBsbRunnerManager* pRunnerManager;   // at 0x10
        RPBsbVsScore2D* pScore2D;             // at 0x14
        int batTeam;                          // at 0x18
        int scoreTeam;                        // at 0x1C
        int unk20;                            // at 0x20, below 0 without catcher
    };

    // Results of a play. The names are guesses from their use in the
    // sequences, and most of the flags are not known yet.
    enum {
        cFlag_Strike = 1 << 0,
        cFlag_Ball = 1 << 1,
        cFlag_Foul = 1 << 2,
        cFlag_StrikeOut = 1 << 3,
        cFlag_Walk = 1 << 4,
        cFlag_Out = 1 << 5,
        cFlag_ThreeOut = 1 << 6,
        cFlag_Hit1 = 1 << 7,
        cFlag_Hit2 = 1 << 8,
        cFlag_Hit3 = 1 << 9,
        cFlag_0x400 = 1 << 10, // The ball touched the ground and left the field
        cFlag_Homerun = 1 << 11,
        cFlag_BigHomerun = 1 << 12,
        cFlag_Landed = 1 << 13,
        cFlag_0x4000 = 1 << 14, // The ball touched something fair
        cFlag_0x8000 = 1 << 15, // The ball touched something foul
        cFlag_Catcher = 1 << 16, // The pitch arrived
        cFlag_NoChangeDemo = 1 << 17,  // The game is over
        cFlag_NoFinishDelay = 1 << 18, // The last out was seen
        cFlag_0x80000 = 1 << 19,       // The last run won the game
        cFlag_0x100000 = 1 << 20,      // The game ended in the first half
        cFlag_0x200000 = 1 << 21,      // The ball touched attribute 11
        cFlag_0x400000 = 1 << 22,      // The ball touched attribute 12
        cFlag_Win0 = 1 << 23,          // The first team won
        cFlag_Win1 = 1 << 24,          // The second team won
        cFlag_Tie = 1 << 25,
    };

    typedef RPUtlSequenceState<RPBsbJudge> JudgeState;

public:
    RPBsbJudge();
    virtual ~RPBsbJudge(); // at 0x8

    virtual void CalcInit(); // at 0x14

    virtual void EnterIdle();  // at 0x18
    virtual void CalcIdle();   // at 0x1C
    virtual void EnterWait();  // at 0x20
    virtual void CalcWait();   // at 0x24
    virtual void EnterPitch(); // at 0x28
    virtual void CalcPitch();  // at 0x2C
    virtual void EnterHit();   // at 0x30
    virtual void CalcHit();    // at 0x34
    virtual void EnterRoof();  // at 0x38
    virtual void CalcRoof();   // at 0x3C
    virtual void EnterEnd();   // at 0x40
    virtual void CalcEnd();    // at 0x44

    void Init();
    void Start();
    void Update();
    void CalcView();
    /**
     * @brief Gets the number of hits of a team
     */
    int GetHitNum(int team) const;
    void AddHitNum(int team, int num);
    /**
     * @brief Sets the flag of the winner
     */
    void FinishGame();
    /**
     * @brief Adds a run in the current inning
     */
    void FinishInning(int team);
    void ChangeSide();
    /**
     * @brief Clears the strikes and balls for the next batter
     */
    void ResetCount();

    void SetHomePos(const RPUtlVec3& rPos);
    /**
     * @brief Tests whether the ball is in the strike zone
     */
    BOOL IsStrike(RPBsbBall* pBall);
    /**
     * @brief Gets where a home run ball will land
     */
    RPUtlVec3 GetLandingPos();

private:
    /**
     * @brief Counts a pitch
     *
     * @param strike Whether it was a strike
     * @param foul Whether the strike was a foul, which is never the last one
     * @param out Whether the batter is out, which replaces the other two
     */
    void Count(BOOL strike, BOOL foul, BOOL out);
    /**
     * @brief Tests whether a foul with two strikes is an out after a bunt
     */
    BOOL IsBuntOut() const;
    /**
     * @brief Sets the flags of what the ball touches
     */
    void CheckHit();
    /**
     * @brief Tests whether the ball ends the play with a foul
     *
     * @param kind Where the ball was caught
     */
    BOOL IsFoulEnd(int kind);
    /**
     * @brief Tests whether a fielder has the ball and chooses the hit
     */
    BOOL CheckCatch();
    /**
     * @brief Tests whether the ball arrived at or flew past the catcher
     */
    BOOL IsPitchEnd(Input* pInput, BOOL checkFar);
    /**
     * @brief Calculates how long a throw to the bases takes
     *
     * @return Time since the ball was hit
     */
    f32 CalcThrowTime(RPBsbFielder* pFielder, f32* pTime1, f32* pTime2,
                      f32* pTime3);
    /**
     * @brief Moves mpLandingBall until it is below the ground
     */
    void CalcLandingBall();

public:
    // Reading the members through these decides registers in the callers
    RPBsbScore* GetScore() {
        return mpScore;
    }
    u32 GetFlags() const {
        return mFlags;
    }

public:
    JudgeState mIdleState;  // at 0x2C
    JudgeState mWaitState;  // at 0x4C, until the pitcher lets go
    JudgeState mPitchState; // at 0x6C, until the ball is hit or caught
    JudgeState mHitState;   // at 0x8C
    JudgeState mRoofState;  // at 0xAC, after the ball touched attribute 11
    JudgeState mEndState;   // at 0xCC

    Input* mpInput;                 // at 0xEC
    RPBsbSequenceBase* mpSequence;  // at 0xF0
    nw4r::math::MTX34 mZoneMtx;     // at 0xF4, center of the strike zone
    nw4r::math::MTX34 mZoneInvMtx;  // at 0x124
    nw4r::math::VEC3 mHomePos;      // at 0x154
    nw4r::math::VEC3 mLastBallPos;  // at 0x160
    int unk16C;                     // at 0x16C
    bool mIsStrike;                 // at 0x170, the ball was in the zone
    bool mIsBunt;                   // at 0x171, bunt pose at the home base
    bool unk172;                    // at 0x172, never set
    int mCatchKind;                 // at 0x174, 1 = caught fair, 2 = foul
    int mHitNum[2];                 // at 0x178
    RPBsbScore* mpScore;            // at 0x180
    RPBsbBall* mpLandingBall;       // at 0x184
    u32 mFlags;                     // at 0x188
};

/**
 * @brief Runs of both teams
 */
class RPBsbScore {
public:
    enum { cTeamNum = 2, cInningNum = 10 };

public:
    RPBsbScore() {
        ClearRuns();
    }
    virtual ~RPBsbScore(); // at 0x8

    int GetScore(int team, int inning) const;
    int GetTotal(int team) const;
    // NOTE: Guessed name. Gets the number of innings (3).
    int GetInningNum() const;
    int GetInning() const {
        return mInning;
    }

    void Reset();
    void ClearRuns();
    /**
     * @brief Tests whether a team won early because it leads by five runs
     */
    BOOL IsCalled() const;
    /**
     * @brief Tests whether the game is over
     */
    BOOL IsFinished() const;

public:
    int unk4;                          // at 0x4, strikes
    int unk8;                          // at 0x8, balls
    int unkC;                          // at 0xC, outs
    int mRuns[cTeamNum][cInningNum];   // at 0x10
    int mInning;                       // at 0x60
    int mHalf;                         // at 0x64, 0 = the first team bats
};

//! @}

#endif
