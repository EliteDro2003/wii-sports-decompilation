#include <Pack/RPSports/RPBsbScene/RPBsbFielderSequence.h>

#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBatter.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCtrl.h>
#include <Pack/RPSports/RPBsbScene/RPBsbField.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielder.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielderManager.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSound3DActor.h>
#include <Pack/RPUtility/RPUtlMath.h>
#include <float.h>

// NOTE: The names of the static variables are guesses.

enum {
    POSITION_PITCHER = 1,
    POSITION_CATCHER = 2,
    POSITION_FIRST = 3
};

// Values of RPBsbFielder::mLookMode
enum {
    LOOK_BALL = 0,
    LOOK_POS = 20,
    LOOK_BASE = 40
};

// Factors for the speed in a chase. The first one is for the best fielder.
static f32 sPitcherSpeeds[2] = {0.6f, 0.5f};
static f32 sInfielderSpeeds[2] = {0.6f, 0.4f};
static f32 sOutfielderSpeeds[2] = {1.0f, 0.8f};

// Distance from the shoulder to the glove
static f32 sGloveDistFar = 5.0f;
static f32 sGloveDistNear = 3.0f;
static f32 sGloveDistCatch = 8.0f;
static f32 sGloveDistSpeed = 0.1f;

static f32 sChaseNearDist = 4.0f;
static f32 sUpRatio = 0.1f;
static f32 sMissTime = 60.0f;
static f32 sDiveFriction = 0.98f;
// The glove reaches a fast ball faster
static f32 sReachRate = 0.15f;
static f32 sDiveReachSpeed = 0.5f;
static f32 sReachSpeedMin = 0.25f;
static f32 sReachSpeedMax = 0.5f;
static f32 sFriction = 0.95f;

static f32 sThrowAngle = -2.5f;
static f32 sThrowAngleLeft = 1.5f;
static f32 sThrowTurn = 0.1f;
static f32 sThrowTurnLeft = 0.2f;
static f32 sThrowTurnBack = 0.15f;
static f32 sThrowTime0 = 8.0f;
static f32 sThrowTime0Left = 20.0f;
static f32 sThrowTime1 = 2.0f;
static f32 sThrowTime2 = 12.0f;
static f32 sThrowTime3Infield = 20.0f;
static f32 sThrowTime3Outfield = 30.0f;
static f32 sThrowTime4 = 20.0f;
static f32 sThrowBallRatio = 0.2f;
static f32 sThrowSpeedInfield = 8.0f;
static f32 sThrowSpeedOutfield = 10.0f;
static f32 sThrowDirY = 0.2f;

static f32 sBaseRunSpeed = 2.5f;
static f32 sHappySpeed = 1.5f;
static f32 sBaseRunAnmRate = 1.5f;
static f32 sBaseTurn = 0.3f;
static f32 sBaseStopTime = 30.0f;
static f32 sHappyTime = 52.0f;
static f32 sBaseRunTime = 80.0f;

static f32 sCatcherHomeRatio = 0.1f;
static f32 sCatcherSideRatio = 0.5f;
static f32 sCatcherSideMin = 3.0f;
static f32 sCatcherBallDist = 40.0f;
static f32 sCatcherSideScale = 0.7f;

static RPUtlVec3 sUp(0.0f, 1.0f, 0.0f);
static RPUtlVec3 sZero(0.0f, 0.0f, 0.0f);
// Where the glove meets the ball, from the feet
static RPUtlVec3 sGlovePosGround(3.0f, 0.0f, 2.0f);
static RPUtlVec3 sGlovePosFly(3.0f, 0.0f, 0.0f);
// Directions of the glove
static RPUtlVec3 sGloveDirCatcher(-1.0f, 0.2f, 1.0f);
static RPUtlVec3 sGloveDirWait(0.8f, -1.0f, 0.7f);
static RPUtlVec3 sGloveDirHigh(0.5f, 1.0f, 0.1f);
static RPUtlVec3 sGloveDirDive0(0.3f, 1.0f, 0.1f);
static RPUtlVec3 sGloveDirDive1(-0.6f, 1.0f, 0.1f);
static RPUtlVec3 sGloveDirThrow(0.1f, -0.1f, 1.0f);
static RPUtlVec3 sUnused(0.0f, -3.0f, 0.0f);

static inline f32 Clamp(f32 x, f32 min, f32 max) {
    if (x > max) {
        x = max;
    } else if (x < min) {
        x = min;
    }

    return x;
}

static inline bool IsZero(const nw4r::math::VEC3& rVec) {
    return rVec.LenSq() <= FLT_EPSILON;
}

static inline void Normalize(nw4r::math::VEC3* pVec) {
    if (0.0f != pVec->x || 0.0f != pVec->y || 0.0f != pVec->z) {
        nw4r::math::VEC3Normalize(pVec, pVec);
    }
}

static inline void MoveGloveDist(RPBsbFielder* pFielder, const f32& target,
                                 f32 step) {
    pFielder->mGloveDist +=
        sGloveDistSpeed * step * (target - pFielder->mGloveDist);
}

static inline void ApplyFriction(RPBsbFielder* pFielder) {
    pFielder->mVel.x *= sFriction;
    pFielder->mVel.z *= sFriction;
}

static inline void ApplyDiveFriction(RPBsbFielder* pFielder) {
    pFielder->mVel.x *= sDiveFriction;
    pFielder->mVel.z *= sDiveFriction;
}

static inline void StartSmoke(RPBsbFielder* pFielder) {
    RPUtlVec3 pos = pFielder->GetPos();
    RPSysEffect effect("Bsb_base_smoke01", 0, 0);
    effect.create();
    effect.setPos(pos);
    effect.update();
}

RPBsbFielderSequence::RPBsbFielderSequence() : mStep(0), mTimer(0.0f) {
    mWaitState.Set(this, &RPBsbFielderSequence::EnterWait,
        &RPBsbFielderSequence::CalcWait);
    mReadyState.Set(this, &RPBsbFielderSequence::EnterReady,
        &RPBsbFielderSequence::CalcReady);
    mChaseState.Set(this, &RPBsbFielderSequence::EnterChase,
        &RPBsbFielderSequence::CalcChase);
    mJumpState.Set(this, &RPBsbFielderSequence::EnterJump,
        &RPBsbFielderSequence::CalcJump);
    mDiveState.Set(this, &RPBsbFielderSequence::EnterDive,
        &RPBsbFielderSequence::CalcDive);
    mReturnState.Set(this, &RPBsbFielderSequence::EnterReturn,
        &RPBsbFielderSequence::CalcReturn);
    mGiveUpState.Set(this, &RPBsbFielderSequence::EnterGiveUp,
        &RPBsbFielderSequence::CalcGiveUp);
    mArriveState.Set(this, &RPBsbFielderSequence::EnterArrive,
        &RPBsbFielderSequence::CalcArrive);
    mCatchState.Set(this, &RPBsbFielderSequence::EnterCatch,
        &RPBsbFielderSequence::CalcCatch);
    mDiveCatchState.Set(this, &RPBsbFielderSequence::EnterDiveCatch,
        &RPBsbFielderSequence::CalcDiveCatch);
    mHoldState.Set(this, &RPBsbFielderSequence::EnterHold,
        &RPBsbFielderSequence::CalcHold);
    mThrowState.Set(this, &RPBsbFielderSequence::EnterThrow,
        &RPBsbFielderSequence::CalcThrow);
    mBaseRunState.Set(this, &RPBsbFielderSequence::EnterBaseRun,
        &RPBsbFielderSequence::CalcBaseRun);
    mBaseStopState.Set(this, &RPBsbFielderSequence::EnterBaseStop,
        &RPBsbFielderSequence::CalcBaseStop);
    mBaseWaitState.Set(this, &RPBsbFielderSequence::EnterBaseWait,
        &RPBsbFielderSequence::CalcBaseWait);
    mCatcherWaitState.Set(this, &RPBsbFielderSequence::EnterCatcherWait,
        &RPBsbFielderSequence::CalcCatcherWait);
    mCatcherCatchState.Set(this, &RPBsbFielderSequence::EnterCatcherCatch,
        &RPBsbFielderSequence::CalcCatcherCatch);
}

RPBsbFielderSequence::~RPBsbFielderSequence() {}

void RPBsbFielderSequence::Configure(RPBsbFielder* pFielder) {
    mpFielder = pFielder;
}

void RPBsbFielderSequence::Reset() {
    RPUtlBaseSequence::Reset();
}

bool RPBsbFielderSequence::IsWaiting() const {
    if (IsCurrentState(&mWaitState) || IsCurrentState(&mReadyState) ||
        IsCurrentState(&mCatcherWaitState)) {
        return true;
    }

    return false;
}

void RPBsbFielderSequence::StartReady() {
    RPBsbFielder* pFielder = mpFielder;

    if (pFielder->mPosition == POSITION_CATCHER) {
        SetNextState(&mCatcherWaitState);
    } else {
        SetNextState(&mReadyState);
    }

    pFielder->SetFaceNormal();
}

void RPBsbFielderSequence::ResetToHome() {
    RPBsbFielder* pFielder = mpFielder;

    pFielder->SetPos(pFielder->mHomePos);
    pFielder->ResetLastPos();
    pFielder->SetSpeed(1.0f, 1.0f);
    pFielder->ResetWaitAnm();
    SetNextState(&mWaitState);
}

void RPBsbFielderSequence::ReturnHome() {
    RPBsbFielder* pFielder = mpFielder;

    if (IsCurrentState(&mWaitState) || IsCurrentState(&mReadyState)) {
        SetNextState(&mWaitState);
    } else if (!IsCurrentState(&mCatcherWaitState) &&
               !IsCurrentState(&mCatcherCatchState)) {
        if (pFielder->IsInfielder()) {
            pFielder->SetSpeed(1.0f, 1.0f);
        } else {
            pFielder->SetSpeed(1.5f, 1.0f);
        }

        StartReturn(pFielder->mHomePos, true);
    }

    pFielder->mIsLooking = false;
    pFielder->SetTargetUp(sUp, sUpRatio);
}

void RPBsbFielderSequence::StartBaseRun() {
    SetNextState(&mBaseRunState);
}

bool RPBsbFielderSequence::IsThrowing() const {
    if (IsCurrentState(&mHoldState) || IsCurrentState(&mThrowState)) {
        return true;
    }

    return false;
}

bool RPBsbFielderSequence::IsJumping() const {
    return IsCurrentState(&mJumpState);
}

bool RPBsbFielderSequence::IsDiving() const {
    return IsCurrentState(&mDiveState);
}

bool RPBsbFielderSequence::IsMissed() const {
    if ((IsCurrentState(&mCatchState) && mStep == 3) ||
        (IsCurrentState(&mDiveCatchState) && mStep == 2)) {
        return true;
    }

    return false;
}

bool RPBsbFielderSequence::IsMissed2() const {
    if ((IsCurrentState(&mCatchState) && mStep == 3) ||
        (IsCurrentState(&mDiveCatchState) && mStep == 2)) {
        return true;
    }

    return false;
}

bool RPBsbFielderSequence::IsCatcherCatch() const {
    return IsCurrentState(&mCatcherCatchState);
}

bool RPBsbFielderSequence::IsBaseRun() const {
    return IsCurrentState(&mBaseRunState);
}

bool RPBsbFielderSequence::IsBaseStop() const {
    return IsCurrentState(&mBaseStopState);
}

bool RPBsbFielderSequence::IsBaseWait() const {
    return IsCurrentState(&mBaseWaitState);
}

void RPBsbFielderSequence::CalcInit() {
    SetNextState(&mWaitState);
}

void RPBsbFielderSequence::EnterWait() {
    RPBsbFielder* pFielder = mpFielder;

    pFielder->SetSpeed(1.0f, 1.0f);
    pFielder->StartWaitAnm();
    pFielder->StopRunEffect();

    if (pFielder->mPosition == POSITION_CATCHER) {
        pFielder->SetGloveTarget(sGloveDistNear, sGloveDirCatcher, true);
    } else {
        pFielder->SetGloveTarget(sGloveDistNear, sGloveDirWait, false);
    }

    pFielder->SetTargetUp(sUp, 1.0f);

    RPUtlVec3 pos = pFielder->GetPos();
    RPUtlVec3 dir = pFielder->mHomePlatePos - pos;
    if (!IsZero(dir)) {
        nw4r::math::VEC3Normalize(&dir, &dir);
        pFielder->SetTargetFront(dir, 1.0f);
    }

    pFielder->mVel.x = pFielder->mVel.y = pFielder->mVel.z = 0.0f;
    pFielder->mIsBallCaught = false;
    pFielder->mGloveDistMax = sGloveDistFar;
}

void RPBsbFielderSequence::CalcWait() {}

void RPBsbFielderSequence::EnterReturn() {
    RPBsbFielder* pFielder = mpFielder;

    pFielder->StartRunEffect(false);
    pFielder->StartRunAnmAuto();

    if (pFielder->mPosition == POSITION_CATCHER) {
        pFielder->SetGloveTarget(sGloveDistNear, sGloveDirCatcher, true);
    } else {
        pFielder->SetGloveTarget(sGloveDistNear, sGloveDirWait, false);
    }
}

void RPBsbFielderSequence::CalcReturn() {
    RPBsbFielder* pFielder = mpFielder;
    f32 step = pFielder->mTimeStep;

    RPUtlVec3 pos = pFielder->GetPos();
    RPUtlVec3 diff = pFielder->mTargetPos - pos;
    diff.y = 0.0f;

    RPUtlVec3 vel;
    if (IsZero(diff)) {
        vel.x = vel.y = vel.z = 0.0f;
        pFielder->StopRunEffect();
        SetNextState(&mArriveState);
    } else {
        f32 len = nw4r::math::VEC3Len(&diff);
        nw4r::math::VEC3Normalize(&diff, &diff);

        f32 max = pFielder->mSpeed * step;
        if (len > max) {
            vel = diff * max;
        } else {
            vel = diff * len;
            pFielder->StopRunEffect();
            SetNextState(&mArriveState);
        }
    }

    pFielder->mVel = vel;
}

void RPBsbFielderSequence::EnterArrive() {
    RPBsbFielder* pFielder = mpFielder;

    mTimer = 0.0f;
    RPUtlVec3 pos = pFielder->GetPos();
    pFielder->mVel = pFielder->mTargetPos - pos;
}

void RPBsbFielderSequence::CalcArrive() {
    static f32 sTurn = 0.2f;

    RPBsbFielder* pFielder = mpFielder;
    f32 step = pFielder->mTimeStep;

    RPUtlVec3 pos = pFielder->GetPos();
    RPUtlVec3 dir = pFielder->mHomePlatePos - pos;
    if (!IsZero(dir)) {
        nw4r::math::VEC3Normalize(&dir, &dir);
        pFielder->SetTargetFront(dir, sTurn);
    }

    mTimer += step;
    if (mTimer > 30.0f) {
        pFielder->StopRunEffect();
        SetNextState(&mWaitState);
    }
}

void RPBsbFielderSequence::EnterReady() {
    RPBsbFielder* pFielder = mpFielder;

    pFielder->SetSpeed(1.0f, 1.0f);
    pFielder->ResetWaitAnm();
    pFielder->mIsLooking = false;
    mTimer = 0.0f;
}

void RPBsbFielderSequence::CalcReady() {
    // Frames until the fielder notices the ball
    static f32 sTimeInfielder = 24.0f;
    static f32 sTimeOutfielder = 40.0f;
    static f32 sTimePitcher = 10.0f;
    static f32 sTimeCatcher = 30.0f;

    RPBsbBallPhysics* pPhysics;
    RPBsbFielder* pFielder = mpFielder;
    pPhysics = pFielder->mpBall->mpPhysics;
    f32 step = pFielder->mTimeStep;

    // The original does not use the distance
    RPUtlVec3 ballPos = pPhysics->GetPos();
    ballPos.y = 0.0f;
    nw4r::math::VEC3Len(&ballPos);

    bool isInfielder = pFielder->IsInfielder();
    bool isChase = false;

    if (pPhysics->mIsFlying) {
        pFielder->mIsLooking = true;
        pFielder->mLookMode = LOOK_BALL;
        mTimer += step;

        f32 time;
        switch (pFielder->mPosition) {
        case POSITION_PITCHER:
            time = sTimePitcher;
            break;
        case POSITION_CATCHER:
            time = sTimeCatcher;
            break;
        default:
            if (isInfielder) {
                time = sTimeInfielder;
            } else {
                time = sTimeOutfielder;
            }
            break;
        }

        if (mTimer > time) {
            int rank = pFielder->mRank;
            int groupRank = pFielder->mGroupRank;

            if (isInfielder) {
                switch (pFielder->mPosition) {
                case POSITION_PITCHER:
                    if (rank >= 0 && rank < 2) {
                        isChase = true;
                    }
                    break;
                case POSITION_CATCHER:
                    if (rank == 0) {
                        isChase = true;
                    }
                    break;
                default:
                    if (groupRank >= 0 && groupRank < 2) {
                        isChase = true;
                    }
                    break;
                }
            } else if (groupRank >= 0 && groupRank <= 1) {
                isChase = true;
            }
        }
    }

    if (isChase && !pPhysics->mIsCaught) {
        SetNextState(&mChaseState);
    }
}

void RPBsbFielderSequence::EnterChase() {
    RPBsbFielder* pFielder = mpFielder;

    mTimer = 0.0f;
    pFielder->mIsBallPassed = false;
    pFielder->mGloveRatio = 0.0f;
    pFielder->StartRunAnm();
    pFielder->StartRunEffect(false);
    pFielder->mIsThrowToFirst = false;
    pFielder->mIsBallTaken = false;
    pFielder->mGloveDist = sGloveDistFar;
    pFielder->mGloveDistMax = sGloveDistFar;
    pFielder->StartGloveFollow(false);
}

void RPBsbFielderSequence::CalcChase() {
    RPBsbBallPhysics* pPhysics;
    RPBsbFielder* pFielder = mpFielder;
    f32 step = pFielder->mTimeStep;
    pFielder->CheckBallPassed();
    bool isInfielder = pFielder->IsInfielder();

    bool isLanded;
    RPBsbBall* pBall = pFielder->mpBall;
    RPBsbFielderManager* pManager = pFielder->mpManager;
    pPhysics = pBall->mpPhysics;
    bool isPredictedLanded = pManager->IsPredictedLanded();
    isLanded = pPhysics->mIsLanded;

    RPUtlVec3 landingPos = pManager->GetLandingPos();
    RPUtlVec3 rollPos = pManager->GetRollPos();
    RPUtlVec3 glovePos;
    glovePos = GetGlovePos();
    glovePos.y = 0.0f;
    RPUtlVec3 ballPos = pPhysics->GetPos();
    ballPos.y = 0.0f;
    f32 ballDist = nw4r::math::VEC3Len(&ballPos);

    // The original does not use this one
    static RPUtlVec3 up(0.0f, 1.0f, 0.0f);

    RPUtlVec3 target;

    // Where the glove meets the way of the ball
    RPUtlVec3 predictedPos = pManager->GetPredictedPos();
    predictedPos.y = 0.0f;
    RPUtlVec3 way = predictedPos - pFielder->mHomePlatePos;
    RPUtlVec3 toPredicted = predictedPos - glovePos;
    RPUtlVec3 toBall = ballPos - glovePos;
    RPUtlVec3 along = RPUtlMath::Project(toBall, way);
    RPUtlVec3 crossPos = glovePos + toBall - along;
    f32 predictedDot = nw4r::math::VEC3Dot(&toPredicted, &way);
    f32 ballDot = nw4r::math::VEC3Dot(&toBall, &way);
    RPUtlVec3 across = toBall - along;
    f32 acrossDist = nw4r::math::VEC3Len(&across);

    bool isGiveUp = false;

    if (pFielder->mPosition == POSITION_CATCHER) {
        target = ballPos;
    } else if (isInfielder) {
        if (pFielder->mIsBallPassed) {
            mTimer += step;

            if (pFielder->mPosition == POSITION_PITCHER) {
                if (ballDist > 180.0f) {
                    isGiveUp = true;
                }
            } else if (ballDist > 380.0f) {
                isGiveUp = true;
            }

            target = ballPos;
        } else if (predictedDot < 0.0f) {
            if (isLanded) {
                if (acrossDist < sChaseNearDist) {
                    target = ballPos;
                } else {
                    target = (predictedPos + ballPos) * 0.5f;
                }
            } else {
                target = landingPos;
            }
        } else if (ballDot < 0.0f) {
            target = crossPos;
        } else {
            target = ballPos;
        }
    } else {
        if (pFielder->mIsBallPassed || pBall->mIsDropped) {
            target = ballPos;
        } else if (!isLanded && !isPredictedLanded) {
            target = landingPos;
        } else if (isLanded) {
            if (acrossDist < sChaseNearDist) {
                target = ballPos;
            } else {
                target = crossPos;
            }
        } else {
            target = landingPos;
        }
    }

    pFielder->mTargetPos = target;

    int rank = pFielder->mGroupRank;
    if (rank < 0 || rank >= 2) {
        rank = 1;
    }

    f32 speed = pFielder->mpCtrl->GetFielderSpeed();
    if (isInfielder) {
        if (pFielder->mPosition == POSITION_PITCHER) {
            pFielder->SetSpeed(speed * sPitcherSpeeds[rank], 1.0f);
        } else {
            pFielder->SetSpeed(speed * sInfielderSpeeds[rank], 1.8f);
        }
    } else {
        pFielder->SetSpeed(speed * sOutfielderSpeeds[rank], 1.0f);
    }

    int position;
    bool isThrowing = pManager->HasAnyCaught(&position);
    pFielder->mDiveSide = pFielder->GetDiveSide();

    if (isGiveUp) {
        SetNextState(&mGiveUpState);
    } else if (pFielder->CanJump()) {
        SetNextState(&mJumpState);
    } else if (pFielder->mDiveSide > 0 && !pPhysics->mIsCaught &&
               !pFielder->mIsBallPassed) {
        SetNextState(&mDiveState);
    } else if (pFielder->CanCatch(true)) {
        SetNextState(&mCatchState);
    } else if (isThrowing && pFielder->mPosition != position) {
        // Another fielder has the ball
        pFielder->SetSpeed(1.5f, 1.0f);
        pFielder->SetGloveTarget(sGloveDistNear, sGloveDirWait, false);
        StartReturn(pFielder->mHomePos, true);
    }

    CalcVel(pFielder->mTimeStep);
}

void RPBsbFielderSequence::EnterJump() {
    RPBsbFielder* pFielder = mpFielder;

    mTimer = 0.0f;
    mStep = 0;

    f32 speed = pFielder->GetJumpSpeed();
    pFielder->mVel.x = 0.0f;
    pFielder->mVel.y = speed;
    pFielder->mVel.z = 0.0f;
    pFielder->StartWaitAnm();
    pFielder->mpSound3D->startSound(22U, 0);
}

void RPBsbFielderSequence::CalcJump() {
    RPBsbFielder* pFielder = mpFielder;
    pFielder->CheckBallPassed();

    switch (mStep) {
    case 0:
        if (pFielder->mIsBallPassed) {
            pFielder->SetGloveTarget(sGloveDistNear, sGloveDirHigh, false);
            mStep++;
        }
        break;
    case 1:
        break;
    }

    if (pFielder->CanCatch(true)) {
        SetNextState(&mCatchState);
    } else if (0.0f == pFielder->mVel.y) {
        SetNextState(&mChaseState);
    }
}

void RPBsbFielderSequence::EnterDive() {
    static f32 sTilt = 0.35f;
    static f32 sSpeed = 1.0f;
    static f32 sOffsetSide = 12.0f;
    static f32 sOffsetFront = 4.0f;
    static f32 sOffsetY = -1.0f;

    RPBsbFielder* pFielder = mpFielder;

    mTimer = 0.0f;
    mStep = 0;
    pFielder->StartWaitAnm();

    RPUtlVec3 side = RPUtlMath::GetColumn(pFielder->mMtx, 0);
    Normalize(&side);
    side *= pFielder->mDiveSide == 1 ? 1.0f : -1.0f;

    RPUtlVec3 up;
    up.x = side.x;
    up.z = side.z;
    up.y = sTilt;
    Normalize(&up);
    pFielder->SetTargetUp(up, sUpRatio);

    pFielder->mVel = side * sSpeed;
    RPUtlVec3 front = RPUtlMath::GetColumn(pFielder->mMtx, 2);
    pFielder->mEffectOffset = side * sOffsetSide + front * sOffsetFront;
    pFielder->mEffectOffset.y = sOffsetY;
    pFielder->mpSound3D->startSound(23U, 0);
}

void RPBsbFielderSequence::CalcDive() {
    RPBsbFielder* pFielder = mpFielder;

    f32 time = 180.0f - 100.0f * pFielder->mpCtrl->GetFielderSpeed();
    f32 step = pFielder->mTimeStep;
    pFielder->CheckBallPassed();

    switch (mStep) {
    case 0:
        if (pFielder->mIsBallPassed) {
            pFielder->SetGloveTarget(sGloveDistFar, GetDiveGloveDir(), false);
            mStep++;
        }
        break;
    case 1:
        break;
    }

    mTimer += step;
    ApplyDiveFriction(pFielder);

    int position;
    bool isThrowing = pFielder->mpManager->HasAnyCaught(&position);

    if (pFielder->CanCatch(true)) {
        SetNextState(&mDiveCatchState);
    } else if (isThrowing && pFielder->mPosition != position) {
        // Another fielder has the ball
        pFielder->SetTargetUp(sUp, sUpRatio);
        pFielder->mVel.x = pFielder->mVel.y = pFielder->mVel.z = 0.0f;
        pFielder->mEffectOffset.x = pFielder->mEffectOffset.y =
            pFielder->mEffectOffset.z = 0.0f;
        pFielder->SetSpeed(1.5f, 1.0f);
        pFielder->SetGloveTarget(sGloveDistNear, sGloveDirWait, false);
        StartReturn(pFielder->mHomePos, true);
    } else if (mTimer > time) {
        pFielder->SetTargetUp(sUp, sUpRatio);
        SetNextState(&mChaseState);
    }
}

void RPBsbFielderSequence::EnterGiveUp() {
    RPBsbFielder* pFielder = mpFielder;

    mTimer = 0.0f;
    pFielder->StopRunEffect();
}

void RPBsbFielderSequence::CalcGiveUp() {
    static f32 sSlowTime = 30.0f;
    static f32 sEndTime = 60.0f;
    static f32 sBrake = 0.1f;

    RPBsbFielder* pFielder = mpFielder;
    f32 step = pFielder->mTimeStep;

    mTimer += step;
    if (mTimer > sEndTime) {
        pFielder->SetSpeed(1.5f, 1.0f);
        pFielder->SetGloveTarget(sGloveDistNear, sGloveDirWait, false);
        StartReturn(pFielder->mHomePos, true);
    } else if (mTimer > sSlowTime) {
        pFielder->mSpeed -= sBrake * step;
        if (pFielder->mSpeed < 0.0f) {
            pFielder->mSpeed = 0.0f;
        }
    }

    CalcVel(step);
}

void RPBsbFielderSequence::EnterCatch() {
    RPBsbFielder* pFielder = mpFielder;

    mStep = 0;
    mTimer = 0.0f;
    pFielder->mGloveBallRatio = 0.0f;
    pFielder->StartWaitAnm();
    pFielder->mGloveDistMax = sGloveDistCatch;
}

void RPBsbFielderSequence::CalcCatch() {
    static f32 sPushTime = 3.0f;
    static f32 sHoldTime = 10.0f;
    static f32 sPushScale = 0.5f;
    static f32 sDropTime = 2.0f;

    RPBsbBallPhysics* pPhysics;
    RPBsbFielder* pFielder = mpFielder;
    RPBsbBall* pBall = pFielder->mpBall;
    f32 step = pFielder->mTimeStep;
    pPhysics = pBall->mpPhysics;

    RPUtlVec3 vel = pPhysics->GetVel();
    f32 len = nw4r::math::VEC3Len(&vel);
    f32 speed = len * sReachRate;
    speed = Clamp(speed, sReachSpeedMin, sReachSpeedMax);

    switch (mStep) {
    case 0:
        pFielder->mGloveBallRatio += speed * step;
        pFielder->mGloveBallRatio =
            Clamp(pFielder->mGloveBallRatio, 0.0f, 1.0f);

        if (pFielder->mGloveBallRatio >= 1.0f && !pPhysics->mIsHeld) {
            pFielder->mIsGloveFollow = false;
            pBall->PlayGloveSound();
            pBall->SetHitEffect(false);

            if (pFielder->IsError(1.0f)) {
                pFielder->mIsBallCaught = true;
                pFielder->mVel.x = pFielder->mVel.y = pFielder->mVel.z = 0.0f;
                pFielder->StopRunEffect();
                pFielder->StartShock();
                pBall->mIsDropped = true;
                mStep = 3;
                mTimer = 0.0f;
            } else {
                pPhysics->SetOwner(pFielder->mPlayerNo);

                pFielder->mGlovePushVel = pPhysics->GetVel();
                pFielder->mGlovePushVel *= sPushScale;
                if (pFielder->mGlovePushVel.y < 0.0f) {
                    pFielder->mGlovePushVel.y = 0.0f;
                }

                pFielder->mGlovePush = pFielder->mGlovePushVel * step;
                mTimer = 0.0f;
                mStep++;
            }
        }
        break;

    case 1:
        MoveGloveDist(pFielder, sGloveDistFar, step);
        pFielder->mGlovePushVel *= sPushScale;
        pFielder->mGlovePush += pFielder->mGlovePushVel * step;

        if (mTimer >= sPushTime) {
            mTimer = 0.0f;
            mStep++;
        }
        break;

    case 2:
        pFielder->mOffset =
            RPBsbLerp(static_cast<const RPUtlVec3&>(pFielder->mOffset), sZero,
                      0.2f);

        if (pFielder->IsGloveLow()) {
            MoveGloveDist(pFielder, sGloveDistNear, step);
        } else {
            MoveGloveDist(pFielder, sGloveDistFar, step);
        }

        if (mTimer >= sHoldTime) {
            pFielder->StopRunEffect();
            SetNextState(&mHoldState);
        }
        break;

    case 3:
        pFielder->mIsBallCaught = true;

        if (pFielder->IsGloveLow()) {
            MoveGloveDist(pFielder, sGloveDistNear, step);
        }

        if (mTimer >= sDropTime) {
            pBall->SetHitEffect(true);
            pPhysics->mIsCaught = false;
            pFielder->BounceBall();
            mTimer = 0.0f;
            mStep++;
        }
        break;

    case 4:
        if (pFielder->IsGloveLow()) {
            MoveGloveDist(pFielder, sGloveDistNear, step);
        }

        if (mTimer >= sMissTime) {
            SetNextState(&mChaseState);
        }
        break;
    }

    mTimer += step;
    ApplyFriction(pFielder);
}

void RPBsbFielderSequence::EnterDiveCatch() {
    RPBsbFielder* pFielder = mpFielder;

    mStep = 0;
    mTimer = 0.0f;
    pFielder->mGloveBallRatio = 0.0f;
    pFielder->StartWaitAnm();
    pFielder->mGloveDistMax = sGloveDistCatch;
}

void RPBsbFielderSequence::CalcDiveCatch() {
    static f32 sEffectTime = 50.0f;
    static f32 sHoldTime = 60.0f;
    static f32 sDropTime = 8.0f;

    RPBsbFielder* pFielder = mpFielder;
    RPBsbBall* pBall = pFielder->mpBall;
    f32 step = pFielder->mTimeStep;
    RPBsbBallPhysics* pPhysics = pBall->mpPhysics;

    switch (mStep) {
    case 0:
        pFielder->mGloveBallRatio += sDiveReachSpeed * step;
        pFielder->mGloveBallRatio =
            Clamp(pFielder->mGloveBallRatio, 0.0f, 1.0f);

        if (mTimer >= 1.0f && !pPhysics->mIsHeld) {
            pFielder->mIsGloveFollow = false;
            pFielder->SetGloveTarget(sGloveDistFar, GetDiveGloveDir(), false);
            pBall->PlayGloveSound();
            pBall->SetHitEffect(false);

            if (pFielder->IsError(3.0f)) {
                pFielder->mIsBallCaught = true;
                pFielder->StopRunEffect();
                pFielder->StartShock();
                pBall->mIsDropped = true;
                mStep = 2;
                mTimer = 0.0f;
            } else {
                pPhysics->SetOwner(pFielder->mPlayerNo);
                mTimer = 0.0f;
                mStep++;
            }
        }
        break;

    case 1:
        if (mTimer >= sEffectTime) {
            pFielder->StopRunEffect();
        }

        if (mTimer >= sHoldTime) {
            pFielder->SetTargetUp(sUp, sUpRatio);
            pFielder->mEffectOffset.x = pFielder->mEffectOffset.y =
                pFielder->mEffectOffset.z = 0.0f;
            SetNextState(&mHoldState);
        }
        break;

    case 2:
        pFielder->mIsBallCaught = true;

        if (mTimer >= sDropTime) {
            pBall->SetHitEffect(true);
            pPhysics->mIsCaught = false;
            pFielder->BounceBall();
            mTimer = 0.0f;
            mStep++;
        }
        break;

    case 3:
        if (mTimer >= sMissTime) {
            pFielder->SetTargetUp(sUp, sUpRatio);
            SetNextState(&mChaseState);
        }
        break;
    }

    mTimer += step;
    ApplyDiveFriction(pFielder);
}

void RPBsbFielderSequence::EnterHold() {
    mStep = 0;
    mTimer = 0.0f;
}

void RPBsbFielderSequence::CalcHold() {
    static f32 sTime = 30.0f;
    static f32 sPushScale = 0.8f;
    static f32 sTurn = 0.2f;

    RPBsbFielder* pFielder = mpFielder;
    f32 step = pFielder->mTimeStep;

    switch (mStep) {
    case 0:
        if (pFielder->mIsThrowToFirst &&
            pFielder->mPosition != POSITION_FIRST) {
            pFielder->mLookMode = LOOK_BASE;
            pFielder->SetGloveTarget(sGloveDistNear, sGloveDirThrow, false);
            SetNextState(&mThrowState);
        } else {
            if (pFielder->IsGloveLow()) {
                MoveGloveDist(pFielder, sGloveDistNear, step);
            } else {
                MoveGloveDist(pFielder, sGloveDistFar, step);
            }

            if (mTimer > sTime) {
                pFielder->mLookMode = pFielder->mNextLookMode;
                pFielder->SetGloveTarget(sGloveDistNear, sGloveDirHigh, false);
                mStep++;
            }
        }
        break;

    case 1: {
        MoveGloveDist(pFielder, sGloveDistNear, step);
        pFielder->mGlovePush *= sPushScale * step;

        RPUtlVec3 pos = pFielder->GetPos();
            RPUtlVec3 dir = pFielder->mHomePlatePos - pos;
            if (!IsZero(dir)) {
                nw4r::math::VEC3Normalize(&dir, &dir);
                pFielder->SetTargetFront(dir, sTurn);
            }
        break;
    }
    }

    mTimer += step;
    ApplyFriction(pFielder);
}

void RPBsbFielderSequence::EnterThrow() {
    mStep = 0;
    mTimer = 0.0f;
}

void RPBsbFielderSequence::CalcThrow() {
    static f32 sPushScale = 0.8f;

    RPBsbFielder* pFielder = mpFielder;
    RPBsbBallPhysics* pPhysics;
    RPBsbFielderManager* pManager;
    RPBsbBall* pBall;
    pBall = pFielder->mpBall;
    pManager = pFielder->mpManager;
    pPhysics = pBall->mpPhysics;

    RPUtlVec3 pos = pFielder->GetPos();
    RPUtlVec3 up(0.0f, 1.0f, 0.0f);
    RPUtlVec3 dir;
    RPUtlVec3 vel;
    RPUtlVec3 basePos = pManager->mpField->GetBasePos(1);
    RPUtlVec3 ballPos = pPhysics->GetPos();
    f32 step = pFielder->mTimeStep;

    dir = basePos - pos;
    dir.y = 0.0f;
    if (IsZero(dir)) {
        dir.x = -1.0f;
        dir.y = 0.0f;
        dir.z = 1.0f;
    } else {
        nw4r::math::VEC3Normalize(&dir, &dir);
    }

    pFielder->mGlovePush *= sPushScale * step;
    MoveGloveDist(pFielder, sGloveDistNear, step);

    switch (mStep) {
    case 0: {
        nw4r::math::MTX34 mtx;
        RPUtlMath::Identity(&mtx);
        RPUtlMath::RotAxisRad(
            &mtx, &up, pFielder->mIsLeftHanded ? sThrowAngleLeft : sThrowAngle);
        dir = RPUtlMath::MultVec(mtx, dir);
        pFielder->SetTargetFront(
            dir, pFielder->mIsLeftHanded ? sThrowTurnLeft : sThrowTurn);
        mTimer = 0.0f;
        mStep++;
        break;
    }

    case 1: {
        f32 time = pFielder->mIsLeftHanded ? sThrowTime0Left : sThrowTime0;
        if (mTimer > time) {
            pFielder->mIsBallTaken = true;
            pFielder->CalcShoulderPos();
            pFielder->PlayThrowSound();
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 2:
        ballPos = RPBsbLerp(ballPos, pFielder->mShoulderPos, sThrowBallRatio);
        pPhysics->SetPos(ballPos);

        if (mTimer > sThrowTime1) {
            mTimer = 0.0f;
            mStep++;
        }
        break;

    case 3:
        pFielder->CalcShoulderPos();
        ballPos = RPBsbLerp(ballPos, pFielder->mShoulderPos, sThrowBallRatio);
        pPhysics->SetPos(ballPos);
        pFielder->SetTargetFront(dir, sThrowTurnBack);

        if (mTimer > sThrowTime2) {
            vel = dir;
            vel.y = sThrowDirY;
            pPhysics->mVel =
                vel * (pFielder->IsInfielder() ? sThrowSpeedInfield
                                               : sThrowSpeedOutfield);
            pPhysics->mIsHeld = false;
            pPhysics->mOwner = -1;
            mTimer = 0.0f;
            mStep++;
        }
        break;

    case 4: {
        pFielder->SetTargetFront(dir, sThrowTurnBack);

        f32 time = pFielder->IsInfielder() ? sThrowTime3Infield
                                           : sThrowTime3Outfield;
        if (mTimer > time) {
            pBall->Hide(false);
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 5:
        pFielder->SetTargetFront(dir, sThrowTurnBack);

        if (mTimer > sThrowTime4) {
            if (!(pFielder->mCameraPos.x > pFielder->mCameraPos.z) ||
                (pFielder->mPosition != POSITION_PITCHER &&
                 pFielder->mPosition != POSITION_CATCHER)) {
                pFielder->mLookMode = LOOK_POS;
            }
        }
        break;
    }

    mTimer += step;
    ApplyFriction(pFielder);
}

void RPBsbFielderSequence::EnterBaseRun() {
    RPBsbFielder* pFielder = mpFielder;

    pFielder->StartRunEffect(true);
    pFielder->SetSpeed(sBaseRunSpeed, sBaseRunAnmRate);
    pFielder->StartBaseRunAnm();
    mStep = 0;
    mTimer = 0.0f;

    RPUtlVec3 pos = pFielder->GetPos();
    pFielder->mTargetPos = pFielder->GetBasePos(pFielder->mBase + 1);
    RPUtlVec3 dir = pFielder->mTargetPos - pos;
    if (!IsZero(dir)) {
        nw4r::math::VEC3Normalize(&dir, &dir);
    }

    pFielder->SetTargetFront(dir, sBaseTurn);
    pFielder->SetFaceNormal();
}

void RPBsbFielderSequence::CalcBaseRun() {
    RPBsbFielder* pFielder = mpFielder;

    RPUtlVec3 pos = pFielder->GetPos();
    f32 homeDist = nw4r::math::VEC3Len(&pos);
    f32 step = pFielder->mTimeStep;
    pFielder->mIsRunScored = false;

    switch (mStep) {
    case 0:
        if (pFielder->mBase == 3 && mTimer > sHappyTime) {
            pFielder->SetSpeed(sHappySpeed, sBaseRunAnmRate);
            pFielder->StartHappyAnm();
            mStep++;
        }
        break;
    case 1:
        if (mTimer > sBaseRunTime) {
            pFielder->mIsRunScored = true;
            mStep++;
        }
        break;
    case 2:
        if (homeDist < 2.0f) {
            StartSmoke(mpFielder);
            mStep++;
        }
        break;
    case 3:
        break;
    }

    RPUtlVec3 vel;
    RPUtlVec3 diff = pFielder->mTargetPos - pos;
    diff.y = 0.0f;

    bool isArrived = false;
    if (IsZero(diff)) {
        vel.x = vel.y = vel.z = 0.0f;
        isArrived = true;
    } else {
        f32 len = nw4r::math::VEC3Len(&diff);
        nw4r::math::VEC3Normalize(&diff, &diff);

        f32 max = pFielder->mSpeed * step;
        if (len > max) {
            vel = diff * max;
        } else {
            vel = diff * len;
            isArrived = true;
        }
    }

    pFielder->mVel = vel;
    mTimer += step;

    if (isArrived) {
        pFielder->mRunNum--;
        pFielder->mBase++;

        if (pFielder->mBase >= 4) {
            pFielder->mBase = 0;
            SetNextState(&mWaitState);
        } else if (pFielder->mRunNum <= 0) {
            StartSmoke(mpFielder);
            SetNextState(&mBaseStopState);
        } else {
            StartSmoke(mpFielder);
            SetNextState(&mBaseRunState);
        }
    }
}

void RPBsbFielderSequence::EnterBaseStop() {
    RPBsbFielder* pFielder = mpFielder;

    pFielder->mVel.x = pFielder->mVel.y = pFielder->mVel.z = 0.0f;
    pFielder->StopRunEffect();
    mStep = 0;
    mTimer = 0.0f;
}

void RPBsbFielderSequence::CalcBaseStop() {
    RPBsbFielder* pFielder = mpFielder;

    RPUtlVec3 dir;
    RPUtlVec3 pos = pFielder->GetPos();
    f32 step = pFielder->mTimeStep;

    // Looks at the next base first, then at the home base
    switch (mStep) {
    case 0:
        dir = pFielder->GetBasePos(pFielder->mBase + 1) - pos;
        if (mTimer > 0.5f * sBaseStopTime) {
            mStep++;
        }
        break;
    case 1:
        dir = pFielder->mHomePlatePos - pos;
        break;
    }

    if (!IsZero(dir)) {
        nw4r::math::VEC3Normalize(&dir, &dir);
        pFielder->SetTargetFront(dir, sBaseTurn);
    }

    mTimer += step;
    if (mTimer > sBaseStopTime) {
        SetNextState(&mBaseWaitState);
    }
}

void RPBsbFielderSequence::EnterBaseWait() {
    RPBsbFielder* pFielder = mpFielder;

    pFielder->SetSpeed(0.1f, sBaseRunAnmRate);
    pFielder->mVel.x = pFielder->mVel.y = pFielder->mVel.z = 0.0f;
    mTimer = 0.0f;
    mStep = 0;
}

void RPBsbFielderSequence::CalcBaseWait() {}

void RPBsbFielderSequence::EnterCatcherWait() {
    RPBsbFielder* pFielder = mpFielder;

    pFielder->SetSpeed(1.0f, 1.0f);
    pFielder->StartCatcherWaitAnm();
    pFielder->mIsLooking = false;
    pFielder->mLookMode = LOOK_BALL;
    mTimer = 0.0f;
    mStep = 0;
    mIsGloveSet = false;
    pFielder->mIsPitched = false;
    pFielder->SetGloveTarget(sGloveDistNear, sGloveDirCatcher, true);
}

void RPBsbFielderSequence::CalcCatcherWait() {
    RPBsbBallPhysics* pPhysics;
    RPBsbFielder* pFielder = mpFielder;
    pPhysics = pFielder->mpBall->mpPhysics;

    RPUtlVec3 pos = pFielder->GetPos();
    RPUtlVec3 ballPos = pPhysics->GetPos();
    RPUtlVec3 ballDir = static_cast<const nw4r::math::VEC3&>(ballPos);
    ballDir.y = 0.0f;
    RPUtlVec3 axis(1.0f, 0.0f, -1.0f);
    f32 step = pFielder->mTimeStep;

    RPUtlVec3 target;
    RPUtlVec3 side(0.0f, 0.0f, 0.0f);
    if (!IsZero(ballDir)) {
        side = RPUtlMath::Project(ballDir, axis);
    }

    f32 sideDist = nw4r::math::VEC3Len(&side);
    f32 ballDist = nw4r::math::VEC3Len(&ballPos);

    switch (mStep) {
    case 0:
        pos = RPBsbLerp(pos, pFielder->mHomePos, sCatcherHomeRatio);
        if (pFielder->mIsPitched) {
            pFielder->mIsLooking = true;
            mStep++;
        }
        break;

    case 1:
        if (pPhysics->mIsFlying) {
            mTimer += step;
            if (mTimer > 30.0f && pFielder->mRank == 0 &&
                !pPhysics->mIsCaught) {
                SetNextState(&mChaseState);
            }
        } else if (ballDist < sCatcherBallDist) {
            if (sideDist > sCatcherSideMin) {
                side *= sCatcherSideScale;
                target = pFielder->mHomePos + side;
                pos = RPBsbLerp(pos, target, sCatcherSideRatio);
            } else {
                pos = RPBsbLerp(pos, pFielder->mHomePos, sCatcherHomeRatio);
            }

            if (!mIsGloveSet) {
                pFielder->mGloveDist = sGloveDistFar;
                pFielder->mGloveDistMax = sGloveDistFar;
                pFielder->StartGloveFollow(true);
                mIsGloveSet = true;
            }
        }

        if (pFielder->CanCatch(false)) {
            SetNextState(&mCatcherCatchState);
        }
        break;
    }

    pFielder->SetPos(pos);
}

void RPBsbFielderSequence::EnterCatcherCatch() {
    RPBsbFielder* pFielder = mpFielder;

    mStep = 0;
    mTimer = 0.0f;
    pFielder->mGloveBallRatio = 0.0f;
    pFielder->mGloveDistMax = sGloveDistCatch;
}

void RPBsbFielderSequence::CalcCatcherCatch() {
    static f32 sPushTime = 3.0f;
    static f32 sPushScale = 0.5f;
    static f32 sHoldTime = 80.0f;
    static f32 sPullScale = 0.8f;

    RPBsbBallPhysics* pPhysics;
    RPBsbFielder* pFielder = mpFielder;
    RPBsbBall* pBall = pFielder->mpBall;
    f32 step = pFielder->mTimeStep;
    pPhysics = pBall->mpPhysics;

    RPUtlVec3 vel = pPhysics->GetVel();
    f32 speed = nw4r::math::VEC3Len(&vel);
    speed = Clamp(speed * sReachRate, 0.25f, 0.5f);

    switch (mStep) {
    case 0:
        pFielder->mGloveBallRatio += speed * step;
        pFielder->mGloveBallRatio =
            Clamp(pFielder->mGloveBallRatio, 0.0f, 1.0f);

        if (pFielder->mGloveBallRatio >= 1.0f) {
            pFielder->mIsGloveFollow = false;
            pBall->PlayMittSound();
            pPhysics->SetOwner(pFielder->mPlayerNo);

            pFielder->mGlovePushVel = pPhysics->GetVel();
            pFielder->mGlovePushVel *= sPushScale;
            if (pFielder->mGlovePushVel.y < 0.0f) {
                pFielder->mGlovePushVel.y = 0.0f;
            }

            pFielder->mGlovePush = pFielder->mGlovePushVel * step;
            mTimer = 0.0f;
            mStep++;
        }
        break;

    case 1:
        pFielder->mGlovePushVel *= sPushScale;
        pFielder->mGlovePush += pFielder->mGlovePushVel * step;

        if (mTimer >= sPushTime) {
            mTimer = 0.0f;
            mStep++;
        }
        break;

    case 2:
        pFielder->mGlovePush *= sPullScale * step;

        if (mTimer >= sHoldTime) {
            pBall->Hide(false);
            SetNextState(&mCatcherWaitState);
        }
        break;
    }

    mTimer += step;
}

void RPBsbFielderSequence::CalcVel(f32 step) {
    static f32 sTurn = 0.05f;

    RPBsbBallPhysics* pPhysics;
    RPBsbFielder* pFielder = mpFielder;
    RPBsbBall* pBall = pFielder->mpBall;
    pPhysics = pBall->mpPhysics;

    RPUtlVec3 glovePos;
    glovePos = GetGlovePos();
    RPUtlVec3 diff = pFielder->mTargetPos - glovePos;

    RPUtlVec3 vel;
    if (IsZero(diff)) {
        vel.x = vel.y = vel.z = 0.0f;
    } else {
        f32 len = nw4r::math::VEC3Len(&diff);
        nw4r::math::VEC3Normalize(&diff, &diff);

        f32 max = pFielder->mSpeed * step;
        if (len > max) {
            vel = diff * max;
        } else {
            vel = diff * len;
        }
    }

    // Stops when another fielder will catch the ball
    RPBsbFielderManager* pManager = pFielder->mpManager;
    RPUtlVec3 zero(0.0f, 0.0f, 0.0f);
    f32 ratio = 0.1f;
    int owner = pManager->mLandingFielderNo;
    if (!pPhysics->mIsLanded && owner >= 0 &&
        owner != pFielder->mPlayerNo && !pBall->mIsDropped) {
        pFielder->mVel = RPBsbLerp(pFielder->mVel, zero, ratio);
    } else {
        pFielder->mVel = vel;
    }

    if ((pFielder->mIsBallPassed && pPhysics->mIsLanded) || pBall->mIsDropped) {
        RPUtlVec3 pos = pFielder->GetPos();
        RPUtlVec3 dir = pFielder->mTargetPos - pos;
        if (!IsZero(dir)) {
            nw4r::math::VEC3Normalize(&dir, &dir);
            pFielder->SetTargetFront(dir, sTurn);
        }
    }
}

void RPBsbFielderSequence::StartReturn(const RPUtlVec3& rPos, bool turn) {
    RPBsbFielder* pFielder = mpFielder;

    SetNextState(&mReturnState);
    pFielder->mTargetPos = rPos;

    if (turn) {
        RPUtlVec3 pos = pFielder->GetPos();
        RPUtlVec3 dir;
        dir = rPos - pos;
        if (!IsZero(dir)) {
            nw4r::math::VEC3Normalize(&dir, &dir);
            pFielder->SetTargetFront(dir, 1.0f);
        }
    }
}

RPUtlVec3 RPBsbFielderSequence::GetGlovePos() {
    RPBsbFielder* pFielder = mpFielder;

    RPUtlVec3 offset;
    if (pFielder->mpBall->mpPhysics->mIsLanded) {
        offset = sGlovePosGround;
    } else {
        offset = sGlovePosFly;
    }

    if (pFielder->mIsLeftHanded) {
        offset.x *= -1.0f;
    }

    RPUtlVec3 pos;
    pos = RPUtlMath::MultVec(pFielder->mMtx, offset);
    return pos;
}

RPUtlVec3 RPBsbFielderSequence::GetDiveGloveDir() {
    RPBsbFielder* pFielder = mpFielder;

    if (pFielder->mIsLeftHanded) {
        return static_cast<const nw4r::math::VEC3&>(
            pFielder->mDiveSide == 1 ? sGloveDirDive1 : sGloveDirDive0);
    }

    return static_cast<const nw4r::math::VEC3&>(
        pFielder->mDiveSide == 1 ? sGloveDirDive0 : sGloveDirDive1);
}
