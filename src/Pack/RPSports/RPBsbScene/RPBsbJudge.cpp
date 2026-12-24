#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBatter.h>
#include <Pack/RPSports/RPBsbScene/RPBsbConfig.h>
#include <Pack/RPSports/RPBsbScene/RPBsbField.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielder.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielderManager.h>
#include <Pack/RPSports/RPBsbScene/RPBsbJudge.h>
#include <Pack/RPSports/RPBsbScene/RPBsbPitcher.h>
#include <Pack/RPSports/RPBsbScene/RPBsbRunnerManager.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSequenceBase.h>
#include <Pack/RPUtility/RPUtlMath.h>

#include <math.h>

// The strike zone, a box above the home base
static f32 sZoneBottom = 6.0f;
static f32 sZoneTop = 9.0f;
static f32 sZoneWidth = 6.0f;
static f32 sZoneDepth = 6.0f;
//! How far its center is moved to the pitcher, along X and along Z
static f32 sZoneOffset = 1.0f;

static int sOutMax = 3;
static int sStrikeMax = 3;
static int sInningMax = 3;
//! Lead that ends the game early
static int sCallDiff = 5;

// The next three are times from the hit until a throw reaches a base (frames)

//! Longest time to first base for an out
static f32 sOutTime = 270.0f;
//! Longest time to second base for a one-base hit
static f32 sHit1Time = 400.0f;
//! Longest time to second base for a two-base hit
static f32 sHit2Time = 660.0f;
//! Speed of a throw per frame
static f32 sThrowSpeed = 4.0f;

// A bunt pose counts while the X + Z of the ball is in this range. The home
// base is at 0.
static f32 sBuntDistMax = 6.0f;
static f32 sBuntDistMin = -6.0f;

//! Whether the ball is in the strike zone, never read
static bool sIsStrike;
//! Lets every fielder throw the ball to first base. Never set.
static bool sIsThrowTest;

static RPUtlVec3 sZoneSize(sZoneWidth, sZoneTop - sZoneBottom, sZoneDepth);

inline void RPBsbScore::ClearRuns() {
    for (int i = 0; i < cTeamNum; i++) {
        for (int j = 0; j < 9; j++) {
            mRuns[i][j] = 0;
        }
    }
}

/**
 * @brief Starts a new game
 */
inline void RPBsbScore::Reset() {
    mStrikeNum = 0;
    mBallNum = 0;
    mOutNum = 0;
    ClearRuns();
    mInning = 1;
    mHalf = 0;
}

/**
 * @brief Tests whether the game ends early because of a large lead
 * @details Only possible in the second half of the first two innings. The
 * second team wins at once, the first team after the third out.
 */
inline BOOL RPBsbScore::IsCalled() const {
    int diff0 = GetTotal(0) - GetTotal(1);
    int diff1 = GetTotal(1) - GetTotal(0);

    if (mInning < sInningMax && mHalf == 1) {
        if (diff0 >= sCallDiff) {
            if (sOutMax == mOutNum) {
                return TRUE;
            }
        } else if (diff1 >= sCallDiff) {
            return TRUE;
        }
    }

    return FALSE;
}

/**
 * @brief Tests whether the game is over
 * @details It ends after the last inning, or early (IsCalled). When the second
 * team already leads after the first half of the last inning, it does not bat
 * again. A run that wins the game in the last half inning is not tested here,
 * see RPBsbJudge::AddRun.
 */
inline BOOL RPBsbScore::IsFinished() const {
    int diff = GetTotal(1) - GetTotal(0);

    if (mHalf == 1) {
        if (sOutMax == mOutNum && mInning >= sInningMax) {
            return TRUE;
        }
        if (IsCalled()) {
            return TRUE;
        }
    } else if (sOutMax == mOutNum && mInning >= sInningMax && diff > 0) {
        return TRUE;
    }

    return FALSE;
}

/**
 * @brief Constructor. The sequence has to set mpSequence and the home position.
 */
RPBsbJudge::RPBsbJudge()
    : mpInput(NULL),
      mpSequence(NULL),
      mIsStrike(false),
      mIsBunt(false),
      mIsBuntHit(false),
      mCatchKind(0),
      mpScore(NULL),
      mpLandingBall(NULL),
      mFlags(0) {
    mpScore = new RPBsbScore();
    mpLandingBall = new RPBsbBall();
    mpInput = new Input();

    mIdleState.Set(this, &RPBsbJudge::EnterIdle, &RPBsbJudge::CalcIdle);
    mWaitState.Set(this, &RPBsbJudge::EnterWait, &RPBsbJudge::CalcWait);
    mPitchState.Set(this, &RPBsbJudge::EnterPitch, &RPBsbJudge::CalcPitch);
    mHitState.Set(this, &RPBsbJudge::EnterHit, &RPBsbJudge::CalcHit);
    mOverFenceState.Set(this, &RPBsbJudge::EnterOverFence,
                        &RPBsbJudge::CalcOverFence);
    mEndState.Set(this, &RPBsbJudge::EnterEnd, &RPBsbJudge::CalcEnd);
}

RPBsbJudge::~RPBsbJudge() {}

/**
 * @brief Starts a new game
 */
void RPBsbJudge::Init() {
    unk16C = 0;
    mIsStrike = false;
    mIsBunt = false;
    mIsBuntHit = false;
    mCatchKind = 0;
    mLastBallPos.x = mLastBallPos.y = mLastBallPos.z = 0.0f;
    mFlags = 0;

    for (int i = 0; i < 2; i++) {
        mHitPoints[i] = 0;
    }

    mpScore->Reset();

    Reset();
}

/**
 * @brief Places the strike zone at the home base
 * @details The zone is turned by 45 degrees, so its depth goes from the home
 * base to the pitcher.
 */
void RPBsbJudge::SetHomePos(const RPUtlVec3& rPos) {
    mHomePos.x = rPos.x;
    mHomePos.y = rPos.y;
    mHomePos.z = rPos.z;

    RPUtlVec3 offset(sZoneOffset, 0.5f * (sZoneTop + sZoneBottom), sZoneOffset);

    RPUtlMath::Identity(&mZoneMtx);
    RPUtlMath::RotXYZRad(&mZoneMtx, 0.0f, 0.7853982f, 0.0f); // 45 degrees

    RPUtlVec3 center = rPos + offset;
    nw4r::math::MTX34& rMtx = mZoneMtx;
    rMtx._03 = center.x;
    rMtx._13 = center.y;
    rMtx._23 = center.z;
    RPUtlMath::Inverse(&mZoneInvMtx, rMtx);
}

/**
 * @brief Starts a play. The counts stay as they are.
 */
void RPBsbJudge::Start() {
    SetNextState(&mWaitState);

    mFlags = 0;
    mIsStrike = false;
    mIsBunt = false;
    mIsBuntHit = false;
    mCatchKind = 0;
}

/**
 * @brief Clears the strikes and balls for the next batter
 */
void RPBsbJudge::ResetCount() {
    RPBsbScore* pScore = mpScore;

    pScore->mStrikeNum = 0;
    pScore->mBallNum = 0;
}

void RPBsbJudge::ChangeSide() {
    RPBsbScore* pScore = mpScore;

    if (pScore->mHalf == 1) {
        pScore->mInning++;
    }

    pScore->mHalf ^= 1;
    pScore->mStrikeNum = 0;
    pScore->mBallNum = 0;
    pScore->mOutNum = 0;
}

/**
 * @brief Judges the play, and counts a run when a runner scores
 * @details Call it once per frame, after the ball and the players moved.
 */
void RPBsbJudge::Update() {
    RPBsbBallPhysics* pPhysics;
    Input* pInput = mpInput;
    pPhysics = pInput->pBall->mpPhysics;

    Calc();

    if (pInput->pRunnerManager != NULL &&
        pInput->pRunnerManager->IsRunScored()) {
        mpSequence->OnRunScored();
    }

    RPUtlVec3 pos = pPhysics->GetPos();
    mLastBallPos.x = pos.x;
    mLastBallPos.y = pos.y;
    mLastBallPos.z = pos.z;
}

void RPBsbJudge::CalcView() {}

/**
 * @brief Counts a strike, a ball or an out and sets the flags for it
 * @details A foul is a strike but never a strikeout. A foul after two strikes
 * still counts, so mStrikeNum can be 3 while the batter goes on.
 *
 * @param strike Whether it is a strike, otherwise it is a ball
 * @param foul Whether the strike is a foul
 * @param out Whether it is an out. Then the other two do not matter.
 */
void RPBsbJudge::Count(BOOL strike, BOOL foul, BOOL out) {
    RPBsbScore* pScore = mpScore;

    if (out) {
        pScore->mStrikeNum = 0;
        pScore->mBallNum = 0;

        if (++pScore->mOutNum > 3) {
            pScore->mOutNum = 3;
        }
        if (sOutMax == pScore->mOutNum) {
            mFlags |= cFlag_ThreeOut;
        }
    } else if (strike) {
        mFlags |= cFlag_Strike;

        if (++pScore->mStrikeNum > 3) {
            pScore->mStrikeNum = 3;
        }
        if (!foul && sStrikeMax == pScore->mStrikeNum) {
            mFlags |= cFlag_StrikeOut;
        }
    } else {
        mFlags |= cFlag_Ball;

        if (++pScore->mBallNum > 4) {
            pScore->mBallNum = 4;
        }
        if (pScore->mBallNum == 4) {
            mFlags |= cFlag_Walk;
        }
    }
}

/**
 * @brief Tests whether the center of a ball is in the strike zone now
 */
BOOL RPBsbJudge::IsStrike(RPBsbBall* pBall) {
    RPUtlVec3 pos = pBall->mpPhysics->GetPos();
    BOOL result = FALSE;
    RPUtlVec3 local;
    local = RPUtlMath::MultVec(mZoneInvMtx, pos);

    f32 x = nw4r::math::FAbs(local.x) * 2.0f;
    f32 y = nw4r::math::FAbs(local.y) * 2.0f;
    f32 z = nw4r::math::FAbs(local.z) * 2.0f;
    if (x < sZoneSize.x && y < sZoneSize.y && z < sZoneSize.z) {
        result = TRUE;
    }

    return result;
}

/**
 * @brief Gets where the batted ball comes down to the height of the field
 * @details The stands do not stop this ball. It is the last position of
 * mpLandingBall, so it is still in the air when CalcLandingBall had too little
 * time.
 */
RPUtlVec3 RPBsbJudge::GetLandingPos() {
    return mpLandingBall->mpPhysics->GetPos();
}

/**
 * @brief Adds a run in the current inning and tests whether it ends the game
 * @details A team cannot have more than 99 runs.
 *
 * @param team Team at bat
 */
void RPBsbJudge::AddRun(int team) {
    RPBsbScore* pScore = mpScore;

    if (pScore->GetTotal(team) < 99) {
        pScore->mRuns[team][pScore->mInning]++;
    }

    if (mpScore->IsCalled()) {
        mFlags |= cFlag_GameOver | cFlag_Called;
    }

    int diff = mpScore->GetTotal(1) - mpScore->GetTotal(0);
    if (team == 1 && mpScore->mInning >= sInningMax && diff > 0) {
        mFlags |= cFlag_GameOver | cFlag_WalkOff;
    }
}

/**
 * @brief Sets the flag of the winner
 */
void RPBsbJudge::FinishGame() {
    if (mpScore->GetTotal(0) > mpScore->GetTotal(1)) {
        mFlags |= cFlag_Win0;
    } else if (mpScore->GetTotal(0) < mpScore->GetTotal(1)) {
        mFlags |= cFlag_Win1;
    } else {
        mFlags |= cFlag_Tie;
    }
}

/**
 * @brief Adds points for a hit or a walk
 * @details RPBsbJudgeSequence gives one point per base, and 5 for a home run
 * against the wall behind the seats. A walk counts as one base. The difference
 * between the teams changes the skill level after a match against the CPU.
 */
void RPBsbJudge::AddHitPoints(int team, int num) {
    mHitPoints[team] += num;
}

int RPBsbJudge::GetHitPoints(int team) const {
    return mHitPoints[team];
}

void RPBsbJudge::CalcInit() {
    SetNextState(&mIdleState);
}

void RPBsbJudge::EnterIdle() {}

void RPBsbJudge::CalcIdle() {}

void RPBsbJudge::EnterWait() {}

/**
 * @brief Waits until the pitcher lets go and tells the catcher
 */
void RPBsbJudge::CalcWait() {
    RPBsbPitcher* pPitcher = mpInput->pPitcher;
    RPBsbFielderManager* pManager = mpInput->pFielderManager;

    if (pPitcher->mIsReleased) {
        if (pManager != NULL) {
            RPBsbFielder* pCatcher =
                pManager->FindFielder(RPBsbFielder::EPosition_Catcher);
            pCatcher->mIsPitched = true;
        }

        SetNextState(&mPitchState);
    }
}

void RPBsbJudge::EnterPitch() {}

/**
 * @brief Waits for a hit or the end of the pitch, which is a strike or a ball
 * @details It is a strike when the batter has swung, when the ball was in the
 * zone in any frame, or when the batter held a bunt pose as the ball came by.
 */
void RPBsbJudge::CalcPitch() {
    Input* pInput = mpInput;
    RPBsbBall* pBall = pInput->pBall;
    RPBsbBatter* pBatter = pInput->pBatter;

    if (IsStrike(pBall)) {
        mIsStrike = true;
        sIsStrike = true;
    } else {
        sIsStrike = false;
    }

    RPUtlVec3 pos = pBall->mpPhysics->GetPos();
    f32 dist = pos.x + pos.z;
    BOOL isNear = FALSE;
    if (dist < sBuntDistMax && dist > sBuntDistMin) {
        isNear = TRUE;
    }
    if (isNear && pBatter->IsBuntPose()) {
        mIsBunt = true;
    }

    if (pBall->mpPhysics->mIsFlying) {
        mpLandingBall->Copy(*pBall);
        SetNextState(&mHitState);
    } else if (IsPitchEnd(pInput, TRUE)) {
        mFlags |= cFlag_PitchEnd;

        if (pBatter->mIsSwing) {
            Count(TRUE, FALSE, FALSE);
        } else if (mIsStrike) {
            Count(TRUE, FALSE, FALSE);
        } else if (mIsBunt) {
            Count(TRUE, FALSE, FALSE);
        } else {
            Count(FALSE, FALSE, FALSE);
        }

        SetNextState(&mEndState);
    }
}

void RPBsbJudge::EnterHit() {}

/**
 * @brief Tests whether a foul is an out because it was a bunt after two strikes
 * @details Always FALSE, because nothing sets mIsBuntHit.
 */
inline BOOL RPBsbJudge::IsBuntOut() const {
    if (mpScore->mStrikeNum == 2 && mIsBuntHit) {
        return TRUE;
    }

    return FALSE;
}

/**
 * @brief Follows a batted ball until the play is decided
 */
void RPBsbJudge::CalcHit() {
    RPBsbBall* pBall = mpInput->pBall;

    CalcLandingBall();

    RPBsbFielderManager* pManager = mpInput->pFielderManager;
    if (mCatchKind == ECatch_None) {
        if (pBall->mIsDropped ||
            (pManager != NULL && pManager->HasAnyCaught(NULL))) {
            if (mpSequence->IsFoul(pBall, TRUE)) {
                mCatchKind = ECatch_Foul;
            } else {
                mCatchKind = ECatch_Fair;
            }
        }
    }

    CheckHit();

    if (mFlags & cFlag_OverFence) {
        SetNextState(&mOverFenceState);
    } else if (mFlags & cFlag_Homerun) {
        SetNextState(&mEndState);
    } else if (IsFoulEnd(mCatchKind)) {
        mFlags |= cFlag_Foul;
        if (IsBuntOut()) {
            mFlags |= cFlag_Out;
        }
        SetNextState(&mEndState);
    } else if (CheckCatch()) {
        SetNextState(&mEndState);
    }
}

void RPBsbJudge::EnterOverFence() {}

/**
 * @brief Decides what a ball behind the outfield fence counts for
 * @details It waits until the ball touches something there or a fielder has it.
 * The high wall behind the seats makes a big home run. Everything else makes a
 * home run, or a ground rule double when the ball had touched the field before.
 */
void RPBsbJudge::CalcOverFence() {
    RPBsbBall* pBall = mpInput->pBall;
    RPBsbFielderManager* pManager = mpInput->pFielderManager;

    if (pBall->mpPhysics->mIsTouching) {
        switch (pBall->mpHit->attribute) {
        case RPBsbField::EAttribute_OuterWall:
            mFlags |= cFlag_BigHomerun;
            SetNextState(&mEndState);
            break;
        case RPBsbField::EAttribute_FairEdge:
            break;
        default:
            if ((mFlags & cFlag_Landed) || (mFlags & cFlag_TouchedFair)) {
                mFlags |= cFlag_GroundRuleDouble;
            } else {
                mFlags |= cFlag_Homerun;
            }
            SetNextState(&mEndState);
            break;
        }
    } else if (pManager != NULL && pManager->HasAnyCaught(NULL)) {
        if ((mFlags & cFlag_Landed) || (mFlags & cFlag_TouchedFair)) {
            mFlags |= cFlag_GroundRuleDouble;
        } else {
            mFlags |= cFlag_Homerun;
        }
        SetNextState(&mEndState);
    }
}

void RPBsbJudge::EnterEnd() {}

/**
 * @brief Counts a foul or an out and tests whether the game is over
 */
void RPBsbJudge::CalcEnd() {
    if (mFlags & cFlag_Foul) {
        Count(TRUE, TRUE, FALSE);
    }
    if (mFlags & cFlag_Out) {
        Count(FALSE, FALSE, TRUE);
    }
    if (mFlags & cFlag_StrikeOut) {
        Count(FALSE, FALSE, TRUE);
    }

    if (mpScore->IsFinished()) {
        mFlags |= cFlag_GameOver;
        if (mpScore->IsCalled()) {
            mFlags |= cFlag_Called;
        }
        if (mpScore->mHalf == 0) {
            mFlags |= cFlag_NoLastHalf;
        }
    }

    SetNextState(&mIdleState);
}

/**
 * @brief Sets the flags for the part of the stadium that the ball touches
 * @details Does nothing while the ball is in the air.
 */
void RPBsbJudge::CheckHit() {
    RPBsbBallPhysics* pPhysics;
    RPBsbBall* pBall = mpInput->pBall;
    pPhysics = pBall->mpPhysics;
    RPUtlVec3 pos = pPhysics->GetPos();
    BOOL isFoul = mpSequence->IsFoul(pBall, TRUE);

    if (!pPhysics->mIsTouching) {
        return;
    }

    if (isFoul) {
        mFlags |= cFlag_TouchedFoul;
    }

    switch (pBall->mpHit->attribute) {
    case RPBsbField::EAttribute_Stand:
    case RPBsbField::EAttribute_OuterWall:
        break;
    case RPBsbField::EAttribute_FairEdge:
        mFlags |= cFlag_OverFence;
        break;
    case RPBsbField::EAttribute_FoulPole:
        // The pole is 288 high. Only its lowest part does not make a home run.
        if (pos.y > 36.0f) {
            mFlags |= cFlag_Homerun;
        } else if (!(mFlags & cFlag_Landed)) {
            mFlags |= cFlag_TouchedFair;
        }
        break;
    case RPBsbField::EAttribute_Wall:
        if (!(mFlags & cFlag_Landed) && !isFoul) {
            mFlags |= cFlag_TouchedFair;
        }
        break;
    case RPBsbField::EAttribute_FoulEdge:
        mFlags |= cFlag_FoulEdge;
        break;
    default:
        // The ground
        if (!(mFlags & cFlag_Landed) && !isFoul) {
            mFlags |= cFlag_TouchedFair;
        }
        mFlags |= cFlag_Landed;
        break;
    }
}

/**
 * @brief Tests whether the play ends with a foul
 * @details It does in one of these cases:
 * - The ball touches something foul other than the ground before it lands or
 *   touches a fair part.
 * - It is on the ground in foul territory and cannot come back. When it had
 *   first touched a fair part, it must have crossed the foul line before the
 *   bases.
 * - A fielder has it in foul territory after it landed there. A foul ball that
 *   is caught in the air is an out, see CheckCatch.
 * - It went back to the catcher, or in the training behind the home base.
 *
 * @param kind Where a fielder first reached the ball (ECatch). A ball that was
 * reached in fair territory does not become foul by rolling out of it.
 */
// MATCH: The early declaration of isNotFair and GetPhysics decide registers.
BOOL RPBsbJudge::IsFoulEnd(int kind) {
    bool isNotFair;
    Input* pInput = mpInput;
    RPBsbBall* pBall = pInput->pBall;
    RPBsbBallPhysics* pPhysics = pBall->GetPhysics();
    RPUtlVec3 vel = pPhysics->GetVel();
    RPBsbField* pField = mpSequence->GetConfig()->mpField;
    RPBsbFielderManager* pManager = pInput->pFielderManager;
    f32 speed = nw4r::math::VEC3Len(&vel);

    // Whether the ball rolls away from the home base and can still become fair
    BOOL isMoving = FALSE;
    if (vel.x > 0.0f && vel.z > 0.0f && speed > 0.1f) {
        isMoving = TRUE;
    }

    BOOL isFoul = mpSequence->IsFoul(pBall, TRUE);
    isNotFair = kind != ECatch_Fair;
    BOOL result = FALSE;

    RPUtlVec3 pos = pPhysics->GetPos();
    // Halfway since the last frame
    RPUtlVec3 middle = static_cast<const nw4r::math::VEC3&>(pos);
    middle += mLastBallPos;
    middle *= 0.5f;

    if (mFlags & cFlag_Landed) {
        if (pField->IsFarFoul(pos)) {
            isMoving = FALSE;
        }
        if (isFoul && !pField->IsInfield(pos)) {
            isMoving = FALSE;
        }

        if (!isMoving && isFoul && isNotFair) {
            if (mFlags & cFlag_TouchedFair) {
                if (pField->IsInfield(middle)) {
                    result = TRUE;
                }
            } else {
                result = TRUE;
            }
        }

        if (pManager != NULL && pManager->HasAnyCaught(NULL) && isNotFair &&
            !(mFlags & cFlag_TouchedFair)) {
            result = TRUE;
        }
    } else if (pPhysics->mIsTouching && (mFlags & cFlag_TouchedFoul) &&
               !(mFlags & cFlag_TouchedFair)) {
        result = TRUE;
    }

    if (IsPitchEnd(pInput, FALSE)) {
        result = TRUE;
    }

    return result;
}

/**
 * @brief Decides the play when a fielder has the ball
 * @details A ball that is caught in the air is an out. After it touched the
 * field, the time of a throw decides:
 * - An infielder gets the batter out when the throw reaches first base in time.
 *   Otherwise, and after an error, it is a one-base hit.
 * - For an outfielder, the throw to second base decides between a hit for one,
 *   two and three bases.
 *
 * @return Whether a fielder has the ball
 */
BOOL RPBsbJudge::CheckCatch() {
    RPBsbFielderManager* pManager = mpInput->pFielderManager;
    RPBsbBall* pBall = mpInput->pBall;
    int position;

    if (pManager != NULL && pManager->HasAnyCaught(&position)) {
        RPBsbFielder* pFielder = pManager->FindFielder(position);
        f32 time1 = 0.0f;
        f32 time2 = 0.0f;
        f32 time3 = 0.0f;
        f32 time = CalcThrowTime(pFielder, &time1, &time2, &time3);

        if ((mFlags & cFlag_Landed) || (mFlags & cFlag_TouchedFair)) {
            pFielder->mNextLookMode = RPBsbFielder::ELookMode_AheadStart;

            if (pManager->IsInfield(position)) {
                if (pBall->mIsDropped) {
                    mFlags |= cFlag_Hit1;
                } else if (time + time1 > sOutTime) {
                    mFlags |= cFlag_Hit1;
                } else {
                    mFlags |= cFlag_Out;
                    pFielder->mNextLookMode =
                        RPBsbFielder::ELookMode_CameraSlow;
                    pFielder->mIsThrowToFirst = true;
                }
            } else {
                f32 total = time + time2;
                if (total > sHit2Time) {
                    mFlags |= cFlag_Hit3;
                } else if (total > sHit1Time) {
                    mFlags |= cFlag_Hit2;
                } else {
                    mFlags |= cFlag_Hit1;
                }
            }

            if (sIsThrowTest) {
                pFielder->mIsThrowToFirst = true;
            }
        } else {
            pFielder->mNextLookMode = RPBsbFielder::ELookMode_CameraSlow;
            mFlags |= cFlag_Out;
        }

        return TRUE;
    }

    return FALSE;
}

/**
 * @brief Tests whether the ball arrived at the catcher
 * @details In the training it only has to pass the home base.
 *
 * @param pInput Objects in play
 * @param checkFar Whether a ball that flew far past the catcher counts, too
 */
BOOL RPBsbJudge::IsPitchEnd(Input* pInput, BOOL checkFar) {
    RPBsbField* pField = mpSequence->GetConfig()->mpField;
    RPUtlVec3 pos = pInput->pBall->mpPhysics->GetPos();
    RPBsbFielderManager* pManager = pInput->pFielderManager;

    if (pInput->catcher < 0) {
        if (pField->IsBehindHome(pos)) {
            return TRUE;
        }
    } else {
        if (pManager->FindFielder(RPBsbFielder::EPosition_Catcher)
                ->IsCatcherCatch()) {
            return TRUE;
        }
        if (checkFar && pField->IsFarBehindHome(pos)) {
            return TRUE;
        }
    }

    return FALSE;
}

/**
 * @brief Calculates how long throws from the ball to the bases take
 *
 * @param pFielder Fielder with the ball. For an infielder only pTime1 is set.
 * @param pTime1[out] Frames to first base
 * @param pTime2[out] Frames to second base
 * @param pTime3[out] Frames to third base, not used by the caller
 * @return Frames since the ball was hit
 */
f32 RPBsbJudge::CalcThrowTime(RPBsbFielder* pFielder, f32* pTime1, f32* pTime2,
                              f32* pTime3) {
    RPBsbBallPhysics* pPhysics = mpInput->pBall->mpPhysics;
    RPUtlVec3 basePos[3];
    RPUtlVec3 ballPos = pPhysics->GetPos();
    RPBsbField* pField = mpSequence->GetConfig()->mpField;
    // MATCH: The original reads this base before it is set. It does not use the
    // value.
    RPUtlVec3 dist = basePos[1] - ballPos;

    if (pFielder->IsInfielder()) {
        basePos[0] = pField->GetBasePos(1);
        dist = basePos[0] - ballPos;
        *pTime1 = nw4r::math::VEC3Len(&dist) / sThrowSpeed;
    } else {
        basePos[0] = pField->GetBasePos(1);
        basePos[1] = pField->GetBasePos(2);
        basePos[2] = pField->GetBasePos(3);
        dist = basePos[0] - ballPos;
        *pTime1 = nw4r::math::VEC3Len(&dist) / sThrowSpeed;
        dist = basePos[1] - ballPos;
        *pTime2 = nw4r::math::VEC3Len(&dist) / sThrowSpeed;
        dist = basePos[2] - ballPos;
        *pTime3 = nw4r::math::VEC3Len(&dist) / sThrowSpeed;
    }

    return pPhysics->mTime;
}

/**
 * @brief Moves mpLandingBall ahead until it is below the ground
 * @details Each call moves it by up to 5 frames. It flies through the stands,
 * because nothing tests it against the stadium.
 */
void RPBsbJudge::CalcLandingBall() {
    RPBsbBall* pBall = mpLandingBall;
    RPBsbBallPhysics* pPhysics = pBall->mpPhysics;

    f32 step = 0.1f;

    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 10; j++) {
            RPUtlVec3 pos = pPhysics->GetPos();
            if (pos.y < 0.0f) {
                return;
            }

            pBall->Calc(step);
        }
    }
}

RPBsbScore::~RPBsbScore() {}

/**
 * @brief Gets the number of innings of a game (3)
 */
int RPBsbScore::GetInningNum() const {
    return sInningMax;
}

int RPBsbScore::GetTotal(int team) const {
    int total = 0;
    for (int i = 1; i <= sInningMax; i++) {
        total += mRuns[team][i];
    }

    return total;
}

/**
 * @brief Gets the runs of one inning
 *
 * @param team Team
 * @param inning Inning from 1
 */
int RPBsbScore::GetScore(int team, int inning) const {
    return mRuns[team][inning];
}
