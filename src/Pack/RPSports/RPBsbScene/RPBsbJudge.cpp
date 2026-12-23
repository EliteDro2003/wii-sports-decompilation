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

// The strike zone
static f32 sZoneBottom = 6.0f;
static f32 sZoneTop = 9.0f;
static f32 sZoneWidth = 6.0f;
static f32 sZoneDepth = 6.0f;
static f32 sZoneOffset = 1.0f;

static int sOutMax = 3;
static int sStrikeMax = 3;
static int sInningMax = 3;
//! Lead that ends the game early
static int sCallDiff = 5;

//! Longest time of a throw to the first base for an out
static f32 sOutTime = 270.0f;
//! Longest time of a throw to the second base for a one-base hit
static f32 sHit1Time = 400.0f;
//! Longest time of a throw to the second base for a two-base hit
static f32 sHit2Time = 660.0f;
//! Speed of a throw
static f32 sThrowSpeed = 4.0f;

// How far from the home base a bunt pose counts
static f32 sBuntDistMax = 6.0f;
static f32 sBuntDistMin = -6.0f;

//! Whether the ball is in the strike zone, for debugging
static bool sIsStrike;
//! Never set
static bool sIsTest408;

static RPUtlVec3 sZoneSize(sZoneWidth, sZoneTop - sZoneBottom, sZoneDepth);

inline void RPBsbScore::ClearRuns() {
    for (int i = 0; i < cTeamNum; i++) {
        for (int j = 0; j < 9; j++) {
            mRuns[i][j] = 0;
        }
    }
}

inline void RPBsbScore::Reset() {
    unk4 = 0;
    unk8 = 0;
    unkC = 0;
    ClearRuns();
    mInning = 1;
    mHalf = 0;
}

inline BOOL RPBsbScore::IsCalled() const {
    int diff0 = GetTotal(0) - GetTotal(1);
    int diff1 = GetTotal(1) - GetTotal(0);

    if (mInning < sInningMax && mHalf == 1) {
        if (diff0 >= sCallDiff) {
            if (sOutMax == unkC) {
                return TRUE;
            }
        } else if (diff1 >= sCallDiff) {
            return TRUE;
        }
    }

    return FALSE;
}

inline BOOL RPBsbScore::IsFinished() const {
    int diff = GetTotal(1) - GetTotal(0);

    if (mHalf == 1) {
        if (sOutMax == unkC && mInning >= sInningMax) {
            return TRUE;
        }
        if (IsCalled()) {
            return TRUE;
        }
    } else if (sOutMax == unkC && mInning >= sInningMax && diff > 0) {
        return TRUE;
    }

    return FALSE;
}

RPBsbJudge::RPBsbJudge()
    : mpInput(NULL),
      mpSequence(NULL),
      mIsStrike(false),
      mIsBunt(false),
      unk172(false),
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
    mRoofState.Set(this, &RPBsbJudge::EnterRoof, &RPBsbJudge::CalcRoof);
    mEndState.Set(this, &RPBsbJudge::EnterEnd, &RPBsbJudge::CalcEnd);
}

RPBsbJudge::~RPBsbJudge() {}

void RPBsbJudge::Init() {
    unk16C = 0;
    mIsStrike = false;
    mIsBunt = false;
    unk172 = false;
    mCatchKind = 0;
    mLastBallPos.x = mLastBallPos.y = mLastBallPos.z = 0.0f;
    mFlags = 0;

    for (int i = 0; i < 2; i++) {
        mHitNum[i] = 0;
    }

    mpScore->Reset();

    Reset();
}

void RPBsbJudge::SetHomePos(const RPUtlVec3& rPos) {
    mHomePos.x = rPos.x;
    mHomePos.y = rPos.y;
    mHomePos.z = rPos.z;

    RPUtlVec3 offset(sZoneOffset, 0.5f * (sZoneTop + sZoneBottom), sZoneOffset);

    RPUtlMath::Identity(&mZoneMtx);
    RPUtlMath::RotXYZRad(&mZoneMtx, 0.0f, 0.7853982f, 0.0f);

    RPUtlVec3 center = rPos + offset;
    nw4r::math::MTX34& rMtx = mZoneMtx;
    rMtx._03 = center.x;
    rMtx._13 = center.y;
    rMtx._23 = center.z;
    RPUtlMath::Inverse(&mZoneInvMtx, rMtx);
}

void RPBsbJudge::Start() {
    SetNextState(&mWaitState);

    mFlags = 0;
    mIsStrike = false;
    mIsBunt = false;
    unk172 = false;
    mCatchKind = 0;
}

void RPBsbJudge::ResetCount() {
    RPBsbScore* pScore = mpScore;

    pScore->unk4 = 0;
    pScore->unk8 = 0;
}

void RPBsbJudge::ChangeSide() {
    RPBsbScore* pScore = mpScore;

    if (pScore->mHalf == 1) {
        pScore->mInning++;
    }

    pScore->mHalf ^= 1;
    pScore->unk4 = 0;
    pScore->unk8 = 0;
    pScore->unkC = 0;
}

void RPBsbJudge::Update() {
    RPBsbBallPhysics* pPhysics;
    Input* pInput = mpInput;
    pPhysics = pInput->pBall->mpPhysics;

    Calc();

    if (pInput->pRunnerManager != NULL &&
        pInput->pRunnerManager->IsMarkedRunning()) {
        mpSequence->VF_0x54();
    }

    RPUtlVec3 pos = pPhysics->GetPos();
    mLastBallPos.x = pos.x;
    mLastBallPos.y = pos.y;
    mLastBallPos.z = pos.z;
}

void RPBsbJudge::CalcView() {}

void RPBsbJudge::Count(BOOL strike, BOOL foul, BOOL out) {
    RPBsbScore* pScore = mpScore;

    if (out) {
        pScore->unk4 = 0;
        pScore->unk8 = 0;

        if (++pScore->unkC > 3) {
            pScore->unkC = 3;
        }
        if (sOutMax == pScore->unkC) {
            mFlags |= cFlag_ThreeOut;
        }
    } else if (strike) {
        mFlags |= cFlag_Strike;

        if (++pScore->unk4 > 3) {
            pScore->unk4 = 3;
        }
        if (!foul && sStrikeMax == pScore->unk4) {
            mFlags |= cFlag_StrikeOut;
        }
    } else {
        mFlags |= cFlag_Ball;

        if (++pScore->unk8 > 4) {
            pScore->unk8 = 4;
        }
        if (pScore->unk8 == 4) {
            mFlags |= cFlag_Walk;
        }
    }
}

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

RPUtlVec3 RPBsbJudge::GetLandingPos() {
    return mpLandingBall->mpPhysics->GetPos();
}

void RPBsbJudge::FinishInning(int team) {
    RPBsbScore* pScore = mpScore;

    if (pScore->GetTotal(team) < 99) {
        pScore->mRuns[team][pScore->mInning]++;
    }

    if (mpScore->IsCalled()) {
        mFlags |= cFlag_NoChangeDemo | cFlag_NoFinishDelay;
    }

    int diff = mpScore->GetTotal(1) - mpScore->GetTotal(0);
    if (team == 1 && mpScore->mInning >= sInningMax && diff > 0) {
        mFlags |= cFlag_NoChangeDemo | cFlag_0x80000;
    }
}

void RPBsbJudge::FinishGame() {
    if (mpScore->GetTotal(0) > mpScore->GetTotal(1)) {
        mFlags |= cFlag_Win0;
    } else if (mpScore->GetTotal(0) < mpScore->GetTotal(1)) {
        mFlags |= cFlag_Win1;
    } else {
        mFlags |= cFlag_Tie;
    }
}

void RPBsbJudge::AddHitNum(int team, int num) {
    mHitNum[team] += num;
}

int RPBsbJudge::GetHitNum(int team) const {
    return mHitNum[team];
}

void RPBsbJudge::CalcInit() {
    SetNextState(&mIdleState);
}

void RPBsbJudge::EnterIdle() {}

void RPBsbJudge::CalcIdle() {}

void RPBsbJudge::EnterWait() {}

void RPBsbJudge::CalcWait() {
    RPBsbPitcher* pPitcher = mpInput->pPitcher;
    RPBsbFielderManager* pManager = mpInput->pFielderManager;

    if (pPitcher->mIsReleased) {
        if (pManager != NULL) {
            RPBsbFielder* pCatcher = pManager->FindFielder(2);
            pCatcher->unk3FE = true;
        }

        SetNextState(&mPitchState);
    }
}

void RPBsbJudge::EnterPitch() {}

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
        mFlags |= cFlag_Catcher;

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

inline BOOL RPBsbJudge::IsBuntOut() const {
    if (mpScore->unk4 == 2 && unk172) {
        return TRUE;
    }

    return FALSE;
}

void RPBsbJudge::CalcHit() {
    RPBsbBall* pBall = mpInput->pBall;

    CalcLandingBall();

    RPBsbFielderManager* pManager = mpInput->pFielderManager;
    if (mCatchKind == 0) {
        if (pBall->unkE || (pManager != NULL && pManager->IsAnyVF_0x50(NULL))) {
            if (mpSequence->IsFoul(pBall, TRUE)) {
                mCatchKind = 2;
            } else {
                mCatchKind = 1;
            }
        }
    }

    CheckHit();

    if (mFlags & cFlag_0x200000) {
        SetNextState(&mRoofState);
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

void RPBsbJudge::EnterRoof() {}

void RPBsbJudge::CalcRoof() {
    RPBsbBall* pBall = mpInput->pBall;
    RPBsbFielderManager* pManager = mpInput->pFielderManager;

    if (pBall->mpPhysics->unkAA) {
        switch (pBall->mpHit->attribute) {
        case 10:
            mFlags |= cFlag_BigHomerun;
            SetNextState(&mEndState);
            break;
        case 11:
            break;
        default:
            if ((mFlags & cFlag_Landed) || (mFlags & cFlag_0x4000)) {
                mFlags |= cFlag_0x400;
            } else {
                mFlags |= cFlag_Homerun;
            }
            SetNextState(&mEndState);
            break;
        }
    } else if (pManager != NULL && pManager->IsAnyVF_0x50(NULL)) {
        if ((mFlags & cFlag_Landed) || (mFlags & cFlag_0x4000)) {
            mFlags |= cFlag_0x400;
        } else {
            mFlags |= cFlag_Homerun;
        }
        SetNextState(&mEndState);
    }
}

void RPBsbJudge::EnterEnd() {}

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
        mFlags |= cFlag_NoChangeDemo;
        if (mpScore->IsCalled()) {
            mFlags |= cFlag_NoFinishDelay;
        }
        if (mpScore->mHalf == 0) {
            mFlags |= cFlag_0x100000;
        }
    }

    SetNextState(&mIdleState);
}

void RPBsbJudge::CheckHit() {
    RPBsbBallPhysics* pPhysics;
    RPBsbBall* pBall = mpInput->pBall;
    pPhysics = pBall->mpPhysics;
    RPUtlVec3 pos = pPhysics->GetPos();
    BOOL isFoul = mpSequence->IsFoul(pBall, TRUE);

    if (!pPhysics->unkAA) {
        return;
    }

    if (isFoul) {
        mFlags |= cFlag_0x8000;
    }

    switch (pBall->mpHit->attribute) {
    case 9:
    case 10:
        break;
    case 11:
        mFlags |= cFlag_0x200000;
        break;
    case 8:
        if (pos.y > 36.0f) {
            mFlags |= cFlag_Homerun;
        } else if (!(mFlags & cFlag_Landed)) {
            mFlags |= cFlag_0x4000;
        }
        break;
    case 5:
        if (!(mFlags & cFlag_Landed) && !isFoul) {
            mFlags |= cFlag_0x4000;
        }
        break;
    case 12:
        mFlags |= cFlag_0x400000;
        break;
    default:
        if (!(mFlags & cFlag_Landed) && !isFoul) {
            mFlags |= cFlag_0x4000;
        }
        mFlags |= cFlag_Landed;
        break;
    }
}

// Not matching: only registers differ (r25 to r27). The original has the ball in
// r25 and its physics in r26. Tried: the order of the declarations, where the
// ball and the input are read, other forms of isNotFair, no local for the ball,
// by-value getters on each member read. Also without effect: every declaration
// order, references, the second half or the tests in an inline helper, and const
// locals. A const member function, or the whole body in an inline member, is worse.
BOOL RPBsbJudge::IsFoulEnd(int kind) {
    Input* pInput = mpInput;
    RPBsbBall* pBall = pInput->pBall;
    RPBsbBallPhysics* pPhysics = pBall->mpPhysics;
    RPUtlVec3 vel = pPhysics->GetVel();
    RPBsbField* pField = mpSequence->GetConfig()->mpField;
    RPBsbFielderManager* pManager = pInput->pFielderManager;
    f32 speed = nw4r::math::VEC3Len(&vel);

    // Whether the ball can still become fair
    BOOL isMoving = FALSE;
    if (vel.x > 0.0f && vel.z > 0.0f && speed > 0.1f) {
        isMoving = TRUE;
    }

    BOOL isFoul = mpSequence->IsFoul(pBall, TRUE);
    BOOL isNotFair = kind != 1;
    BOOL result = FALSE;

    RPUtlVec3 pos = pPhysics->GetPos();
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
            if (mFlags & cFlag_0x4000) {
                if (pField->IsInfield(middle)) {
                    result = TRUE;
                }
            } else {
                result = TRUE;
            }
        }

        if (pManager != NULL && pManager->IsAnyVF_0x50(NULL) && isNotFair &&
            !(mFlags & cFlag_0x4000)) {
            result = TRUE;
        }
    } else if (pPhysics->unkAA && (mFlags & cFlag_0x8000) &&
               !(mFlags & cFlag_0x4000)) {
        result = TRUE;
    }

    if (IsPitchEnd(pInput, FALSE)) {
        result = TRUE;
    }

    return result;
}

BOOL RPBsbJudge::CheckCatch() {
    RPBsbFielderManager* pManager = mpInput->pFielderManager;
    RPBsbBall* pBall = mpInput->pBall;
    int position;

    if (pManager != NULL && pManager->IsAnyVF_0x50(&position)) {
        RPBsbFielder* pFielder = pManager->FindFielder(position);
        f32 time1 = 0.0f;
        f32 time2 = 0.0f;
        f32 time3 = 0.0f;
        f32 time = CalcThrowTime(pFielder, &time1, &time2, &time3);

        if ((mFlags & cFlag_Landed) || (mFlags & cFlag_0x4000)) {
            pFielder->mNextLookMode = 30;

            if (pManager->IsInfield(position)) {
                if (pBall->unkE) {
                    mFlags |= cFlag_Hit1;
                } else if (time + time1 > sOutTime) {
                    mFlags |= cFlag_Hit1;
                } else {
                    mFlags |= cFlag_Out;
                    pFielder->mNextLookMode = 10;
                    pFielder->unk408 = true;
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

            if (sIsTest408) {
                pFielder->unk408 = true;
            }
        } else {
            pFielder->mNextLookMode = 10;
            mFlags |= cFlag_Out;
        }

        return TRUE;
    }

    return FALSE;
}

BOOL RPBsbJudge::IsPitchEnd(Input* pInput, BOOL checkFar) {
    RPBsbField* pField = mpSequence->GetConfig()->mpField;
    RPUtlVec3 pos = pInput->pBall->mpPhysics->GetPos();
    RPBsbFielderManager* pManager = pInput->pFielderManager;

    if (pInput->unk20 < 0) {
        if (pField->IsBehindHome(pos)) {
            return TRUE;
        }
    } else {
        if (pManager->FindFielder(2)->IsCatcherCatch()) {
            return TRUE;
        }
        if (checkFar && pField->IsFarBehindHome(pos)) {
            return TRUE;
        }
    }

    return FALSE;
}

f32 RPBsbJudge::CalcThrowTime(RPBsbFielder* pFielder, f32* pTime1, f32* pTime2,
                              f32* pTime3) {
    RPBsbBallPhysics* pPhysics = mpInput->pBall->mpPhysics;
    RPUtlVec3 basePos[3];
    RPUtlVec3 ballPos = pPhysics->GetPos();
    RPBsbField* pField = mpSequence->GetConfig()->mpField;
    // The original reads this base before it is set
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

int RPBsbScore::GetScore(int team, int inning) const {
    return mRuns[team][inning];
}
