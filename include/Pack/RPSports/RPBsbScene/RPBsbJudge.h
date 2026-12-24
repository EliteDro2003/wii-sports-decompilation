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
 * @brief Umpire: decides what a pitch or a hit counts for
 * @details Each match or training sequence owns one. In each frame of the play
 * the sequence moves the ball, fills in mpInput and calls Update.
 *
 * Start begins a play. The states then follow the ball:
 * - Wait: until the pitcher lets go
 * - Pitch: until the ball is hit or the pitch is over
 * - Hit: until the play is decided
 * - OverFence: only when the ball goes over the outfield fence
 * - End: counts the outs and tests whether the game is over
 *
 * The result is in mFlags. The sequences read it to show the play. The flags
 * stay set until the next Start.
 *
 * It also has the runs and the counts of the game (mpScore). The training has
 * no fielders, no runners and no catcher. There, only the path of the ball
 * decides what a hit counts for.
 */
class RPBsbJudge : public RPUtlBaseSequence {
public:
    /**
     * @brief Everything in play, filled in by the sequence
     * @details The training leaves out the managers and the members from
     * pScore2D to scoreTeam. Nothing reads these three.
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
              catcher(0) {}

        RPBsbPitcher* pPitcher;               // at 0x0
        RPBsbBatter* pBatter;                 // at 0x4
        RPBsbBall* pBall;                     // at 0x8
        RPBsbFielderManager* pFielderManager; // at 0xC
        RPBsbRunnerManager* pRunnerManager;   // at 0x10
        RPBsbVsScore2D* pScore2D;             // at 0x14
        int batTeam;                          // at 0x18
        int scoreTeam;                        // at 0x1C
        int catcher; // at 0x20, 0 in a match, -1 in the training (no catcher)
    };

    /**
     * @brief Results of a play (mFlags)
     */
    enum {
        cFlag_Strike = 1 << 0, // Also set one frame after a foul
        cFlag_Ball = 1 << 1,
        cFlag_Foul = 1 << 2,
        cFlag_StrikeOut = 1 << 3,
        cFlag_Walk = 1 << 4,
        cFlag_Out = 1 << 5, // The fielders put the batter out
        cFlag_ThreeOut = 1 << 6,
        cFlag_Hit1 = 1 << 7,
        cFlag_Hit2 = 1 << 8,
        cFlag_Hit3 = 1 << 9,
        // The ball left the field after it had touched the ground or the wall
        cFlag_GroundRuleDouble = 1 << 10,
        cFlag_Homerun = 1 << 11,
        cFlag_BigHomerun = 1 << 12, // It hit the wall behind the seats
        cFlag_Landed = 1 << 13,     // The ball touched the ground
        // The ball touched a fair part of the stadium before it landed, or
        // landed in fair territory
        cFlag_TouchedFair = 1 << 14,
        cFlag_TouchedFoul = 1 << 15, // The ball touched something foul
        cFlag_PitchEnd = 1 << 16,    // The pitch is over without a hit
        cFlag_GameOver = 1 << 17,
        cFlag_Called = 1 << 18,     // The game is over early (IsCalled)
        cFlag_WalkOff = 1 << 19,    // The last run won the game
        cFlag_NoLastHalf = 1 << 20, // The second team won without its last turn
        cFlag_OverFence = 1 << 21,  // The ball went over the outfield fence
        cFlag_FoulEdge = 1 << 22,   // RPBsbField::EAttribute_FoulEdge, not read
        cFlag_Win0 = 1 << 23,       // The first team won
        cFlag_Win1 = 1 << 24,       // The second team won
        cFlag_Tie = 1 << 25,
    };

    /**
     * @brief Where a fielder first reached the ball (mCatchKind)
     */
    enum ECatch {
        ECatch_None,
        ECatch_Fair,
        ECatch_Foul,
    };

    typedef RPUtlSequenceState<RPBsbJudge> JudgeState;

public:
    RPBsbJudge();
    virtual ~RPBsbJudge(); // at 0x8

    virtual void CalcInit(); // at 0x14

    virtual void EnterIdle();      // at 0x18
    virtual void CalcIdle();       // at 0x1C
    virtual void EnterWait();      // at 0x20
    virtual void CalcWait();       // at 0x24
    virtual void EnterPitch();     // at 0x28
    virtual void CalcPitch();      // at 0x2C
    virtual void EnterHit();       // at 0x30
    virtual void CalcHit();        // at 0x34
    virtual void EnterOverFence(); // at 0x38
    virtual void CalcOverFence();  // at 0x3C
    virtual void EnterEnd();       // at 0x40
    virtual void CalcEnd();        // at 0x44

    void Init();
    void Start();
    void Update();
    void CalcView();
    int GetHitPoints(int team) const;
    void AddHitPoints(int team, int num);
    void FinishGame();
    void AddRun(int team);
    void ChangeSide();
    void ResetCount();

    void SetHomePos(const RPUtlVec3& rPos);
    BOOL IsStrike(RPBsbBall* pBall);
    RPUtlVec3 GetLandingPos();

private:
    void Count(BOOL strike, BOOL foul, BOOL out);
    BOOL IsBuntOut() const;
    void CheckHit();
    BOOL IsFoulEnd(int kind);
    BOOL CheckCatch();
    BOOL IsPitchEnd(Input* pInput, BOOL checkFar);
    f32 CalcThrowTime(RPBsbFielder* pFielder, f32* pTime1, f32* pTime2,
                      f32* pTime3);
    void CalcLandingBall();

public:
    // MATCH: Some callers need these functions, others need the members. The
    // choice changes their registers.
    RPBsbScore* GetScore() {
        return mpScore;
    }
    u32 GetFlags() const {
        return mFlags;
    }

public:
    JudgeState mIdleState;      // at 0x2C
    JudgeState mWaitState;      // at 0x4C
    JudgeState mPitchState;     // at 0x6C
    JudgeState mHitState;       // at 0x8C
    JudgeState mOverFenceState; // at 0xAC
    JudgeState mEndState;       // at 0xCC

    Input* mpInput;                 // at 0xEC
    RPBsbSequenceBase* mpSequence;  // at 0xF0
    nw4r::math::MTX34 mZoneMtx;     // at 0xF4, center of the strike zone
    nw4r::math::MTX34 mZoneInvMtx;  // at 0x124
    nw4r::math::VEC3 mHomePos;      // at 0x154, never read
    nw4r::math::VEC3 mLastBallPos;  // at 0x160, from the frame before
    int unk16C;                     // at 0x16C, set to 0, never read
    bool mIsStrike;                 // at 0x170, the ball was in the zone
    bool mIsBunt;                   // at 0x171, bunt pose at the home base
    bool mIsBuntHit;                // at 0x172, a guess, never TRUE
    int mCatchKind;                 // at 0x174, ECatch
    int mHitPoints[2];              // at 0x178, see AddHitPoints
    RPBsbScore* mpScore;            // at 0x180
    RPBsbBall* mpLandingBall;       // at 0x184, predicts the landing of a hit
    u32 mFlags;                     // at 0x188
};

/**
 * @brief Runs of both teams, and the counts of the current half inning
 */
class RPBsbScore {
public:
    // The game has only 3 innings (GetInningNum)
    enum { cTeamNum = 2, cInningNum = 10 };

public:
    RPBsbScore() {
        ClearRuns();
    }
    virtual ~RPBsbScore(); // at 0x8

    int GetScore(int team, int inning) const;
    int GetTotal(int team) const;
    int GetInningNum() const;
    int GetInning() const {
        return mInning;
    }

    void Reset();
    void ClearRuns();
    BOOL IsCalled() const;
    BOOL IsFinished() const;

public:
    int mStrikeNum;                  // at 0x4, can be 3 after a foul
    int mBallNum;                    // at 0x8
    int mOutNum;                     // at 0xC
    int mRuns[cTeamNum][cInningNum]; // at 0x10, the first inning has index 1
    int mInning;                     // at 0x60, from 1
    int mHalf;                       // at 0x64, 0 = the first team bats
};

//! @}

#endif
