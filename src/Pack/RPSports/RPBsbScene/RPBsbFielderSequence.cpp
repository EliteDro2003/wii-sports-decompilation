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

// NOTE: The names of the static variables are guesses. Times are in frames,
// speeds in units per frame.

/**
 * @brief Values of RPBsbFielder::mPosition
 */
enum {
    POSITION_PITCHER = 1,
    POSITION_CATCHER = 2,
    POSITION_FIRST = 3 //!< First baseman
};

/**
 * @brief Values of RPBsbFielder::mLookMode
 */
enum {
    LOOK_BALL = 0,
    LOOK_CAMERA = 20,
    LOOK_BASE = 40 //!< First base
};

// Sound IDs (rp_Bsb_sound.h)
static const unsigned int SOUND_JUMP = 22; //!< SE_TR_FieldPlayerDiving
static const unsigned int SOUND_DIVE = 23; //!< SE_TR_FieldPlayerKokeru

//! Speed on the way home. An infielder uses it only when he ends a chase
static const f32 RETURN_SPEED = 1.5f;

// Factors for the speed in a chase. The first one is for the fielder with rank
// 0 in his group, the second one for all others. The pitcher and the catcher
// have no group, so they always use the second one.
static f32 sPitcherSpeeds[2] = {0.6f, 0.5f};
static f32 sInfielderSpeeds[2] = {0.6f, 0.4f};
static f32 sOutfielderSpeeds[2] = {1.0f, 0.8f};

// Distance from the shoulder to the glove
static f32 sGloveDistFar = 5.0f;
static f32 sGloveDistNear = 3.0f;
//! mGloveDistMax in a catch. It does not limit the glove there, it only scales
//! the chance of an error (RPBsbFielder::GetErrorRatio)
static f32 sGloveDistCatch = 8.0f;
//! Part of the way to a new distance per frame
static f32 sGloveDistSpeed = 0.1f;

//! A fielder this close to the line of a rolling ball runs to the ball
static f32 sChaseNearDist = 4.0f;
//! Part of the way to a new tilt of the body per frame
static f32 sUpRatio = 0.1f;
//! Time that a fielder needs to recover after he dropped the ball
static f32 sMissTime = 60.0f;
//! Part of the speed that a dive keeps per frame
static f32 sDiveFriction = 0.98f;

// How fast the glove reaches the ball: part of the way per frame. In a catch
// without a dive it is sReachRate times the speed of the ball, within limits.
static f32 sReachRate = 0.15f;
static f32 sDiveReachSpeed = 0.5f;
static f32 sReachSpeedMin = 0.25f;
static f32 sReachSpeedMax = 0.5f;
//! Part of the speed that a fielder with the ball keeps per frame
static f32 sFriction = 0.95f;

// Throw to first base (see EThrowStep). The values for an outfielder are not
// used, because RPBsbJudge asks only infielders to throw.
//! Before the throw the body turns toward this angle from the base (radians)
static f32 sThrowAngle = -2.5f;
static f32 sThrowAngleLeft = 1.5f;
//! Part of the turn per frame, away from the base and back to it
static f32 sThrowTurn = 0.1f;
static f32 sThrowTurnLeft = 0.2f;
static f32 sThrowTurnBack = 0.15f;
static f32 sThrowTurnTime = 8.0f;
static f32 sThrowTurnTimeLeft = 20.0f;
static f32 sThrowTakeTime = 2.0f;
static f32 sThrowSwingTime = 12.0f;
static f32 sThrowFlyTimeInfield = 20.0f;
static f32 sThrowFlyTimeOutfield = 30.0f;
static f32 sThrowLookDelay = 20.0f;
//! Part of the way from the glove to mShoulderPos per frame, for the ball
static f32 sThrowBallRatio = 0.2f;
static f32 sThrowSpeedInfield = 8.0f;
static f32 sThrowSpeedOutfield = 10.0f;
//! Part of the throwing speed that goes up
static f32 sThrowDirY = 0.2f;

// Runner
static f32 sBaseRunSpeed = 2.5f;
//! Speed of a cheering runner before the home plate
static f32 sHappySpeed = 1.5f;
static f32 sBaseRunAnmRate = 1.5f;
//! Part of the turn to a base per frame
static f32 sBaseTurn = 0.3f;
static f32 sBaseStopTime = 30.0f;
//! Time from third base until the runner cheers
static f32 sHappyTime = 52.0f;
//! Time from third base until the run counts
static f32 sBaseRunTime = 80.0f;

// Catcher before and during a pitch
//! Part of the way back to the home position per frame
static f32 sCatcherHomeRatio = 0.1f;
//! Part of the way to the side of the pitch per frame
static f32 sCatcherSideRatio = 0.5f;
//! The catcher stays in the middle for a pitch closer to it than this
static f32 sCatcherSideMin = 3.0f;
//! Distance from the home plate at which he reacts to the pitch
static f32 sCatcherBallDist = 40.0f;
//! How far he follows the pitch to the side
static f32 sCatcherSideScale = 0.7f;

static RPUtlVec3 sUp(0.0f, 1.0f, 0.0f);
static RPUtlVec3 sZero(0.0f, 0.0f, 0.0f);
// Where a chasing fielder wants the ball, from his feet. X points to the side
// of the glove (GetGlovePos mirrors it), Z to the front.
static RPUtlVec3 sGlovePosGround(3.0f, 0.0f, 2.0f);
static RPUtlVec3 sGlovePosFly(3.0f, 0.0f, 0.0f);
// Directions of the glove: X to the side of the glove, Y up, Z to the front
static RPUtlVec3 sGloveDirCatcher(-1.0f, 0.2f, 1.0f);
static RPUtlVec3 sGloveDirWait(0.8f, -1.0f, 0.7f);
static RPUtlVec3 sGloveDirHigh(0.5f, 1.0f, 0.1f);
//! Dive to the side of the glove
static RPUtlVec3 sGloveDirDive0(0.3f, 1.0f, 0.1f);
//! Dive to the other side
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

/**
 * @brief Moves the glove a part of the way to a distance from the shoulder
 */
static inline void MoveGloveDist(RPBsbFielder* pFielder, const f32& target,
                                 f32 step) {
    pFielder->mGloveDist +=
        sGloveDistSpeed * step * (target - pFielder->mGloveDist);
}

/**
 * @brief Slows down a fielder with the ball
 */
static inline void ApplyFriction(RPBsbFielder* pFielder) {
    pFielder->mVel.x *= sFriction;
    pFielder->mVel.z *= sFriction;
}

/**
 * @brief Slows down a fielder who slides on the ground
 */
static inline void ApplyDiveFriction(RPBsbFielder* pFielder) {
    pFielder->mVel.x *= sDiveFriction;
    pFielder->mVel.z *= sDiveFriction;
}

/**
 * @brief Shows the smoke of a runner who reaches a base
 */
static inline void StartSmoke(RPBsbFielder* pFielder) {
    RPUtlVec3 pos = pFielder->GetPos();
    RPSysEffect effect("Bsb_base_smoke01", 0, 0);
    effect.create();
    effect.setPos(pos);
    effect.update();
}

/**
 * @brief Constructor. Connects each state with its two functions.
 */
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

/**
 * @brief Tests whether the fielder is ready for the next pitch
 */
bool RPBsbFielderSequence::IsWaiting() const {
    if (IsCurrentState(&mWaitState) || IsCurrentState(&mReadyState) ||
        IsCurrentState(&mCatcherWaitState)) {
        return true;
    }

    return false;
}

/**
 * @brief Gets the fielder ready for the pitch
 */
void RPBsbFielderSequence::StartReady() {
    RPBsbFielder* pFielder = mpFielder;

    if (pFielder->mPosition == POSITION_CATCHER) {
        SetNextState(&mCatcherWaitState);
    } else {
        SetNextState(&mReadyState);
    }

    pFielder->SetFaceNormal();
}

/**
 * @brief Puts the fielder on his home position at once
 */
void RPBsbFielderSequence::ResetToHome() {
    RPBsbFielder* pFielder = mpFielder;

    pFielder->SetPos(pFielder->mHomePos);
    pFielder->ResetLastPos();
    pFielder->SetSpeed(1.0f, 1.0f);
    pFielder->ResetWaitAnm();
    SetNextState(&mWaitState);
}

/**
 * @brief Ends the play and sends the fielder home
 * @details A fielder who has not left his place stays there. The catcher does
 * not run either while he waits for a pitch or has caught one.
 */
void RPBsbFielderSequence::ReturnHome() {
    RPBsbFielder* pFielder = mpFielder;

    if (IsCurrentState(&mWaitState) || IsCurrentState(&mReadyState)) {
        SetNextState(&mWaitState);
    } else if (!IsCurrentState(&mCatcherWaitState) &&
               !IsCurrentState(&mCatcherCatchState)) {
        if (pFielder->IsInfielder()) {
            pFielder->SetSpeed(1.0f, 1.0f);
        } else {
            pFielder->SetSpeed(RETURN_SPEED, 1.0f);
        }

        StartReturn(pFielder->mHomePos, true);
    }

    pFielder->mIsLooking = false;
    pFielder->SetTargetUp(sUp, sUpRatio);
}

/**
 * @brief Makes a runner go to the next base
 */
void RPBsbFielderSequence::StartBaseRun() {
    SetNextState(&mBaseRunState);
}

/**
 * @brief Tests whether the fielder has caught the ball
 * @details True in mHoldState and mThrowState: from about 13 frames after the
 * glove has closed (60 after a dive) until he goes back to his place, also when
 * he has thrown the ball. The catch of a pitch does not count.
 */
bool RPBsbFielderSequence::HasCaught() const {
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

/**
 * @brief Tests whether the ball is falling out of the glove (an error)
 * @details Only for the few frames between the catch and the moment when the
 * ball bounces away.
 */
bool RPBsbFielderSequence::IsDropping() const {
    if ((IsCurrentState(&mCatchState) && mStep == ECatchStep_Drop) ||
        (IsCurrentState(&mDiveCatchState) &&
         mStep == EDiveCatchStep_Drop)) {
        return true;
    }

    return false;
}

/**
 * @brief Same as IsDropping
 */
bool RPBsbFielderSequence::IsDropping2() const {
    if ((IsCurrentState(&mCatchState) && mStep == ECatchStep_Drop) ||
        (IsCurrentState(&mDiveCatchState) &&
         mStep == EDiveCatchStep_Drop)) {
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

/**
 * @brief Leaves the initial state for mWaitState
 */
void RPBsbFielderSequence::CalcInit() {
    SetNextState(&mWaitState);
}

/**
 * @brief Stops the player where he is and turns him to the home plate
 */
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

/**
 * @brief Does nothing until StartReady, StartReturn or StartBaseRun
 */
void RPBsbFielderSequence::CalcWait() {}

/**
 * @brief Starts to run to the target position
 */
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

/**
 * @brief Runs to the target position
 */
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
            // The last step ends exactly at the target
            vel = diff * len;
            pFielder->StopRunEffect();
            SetNextState(&mArriveState);
        }
    }

    pFielder->mVel = vel;
}

/**
 * @brief Stops the fielder
 * @details CalcReturn has already reached the target, so the way that is left
 * is about 0.
 */
void RPBsbFielderSequence::EnterArrive() {
    RPBsbFielder* pFielder = mpFielder;

    mTimer = 0.0f;
    RPUtlVec3 pos = pFielder->GetPos();
    pFielder->mVel = pFielder->mTargetPos - pos;
}

/**
 * @brief Turns to the home plate for 30 frames, then waits
 */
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

/**
 * @brief Waits for the hit
 */
void RPBsbFielderSequence::EnterReady() {
    RPBsbFielder* pFielder = mpFielder;

    pFielder->SetSpeed(1.0f, 1.0f);
    pFielder->ResetWaitAnm();
    pFielder->mIsLooking = false;
    mTimer = 0.0f;
}

/**
 * @brief Decides whether the fielder goes after a batted ball
 * @details He looks at the ball at once and starts to run a little later. Only
 * the two best fielders of the infield (bases and shortstop) and of the
 * outfield run. Their rank depends on the angle between them and the place
 * where the ball will be in 60 frames, seen from the home plate. The pitcher
 * runs when he is one of the two fielders who are nearest to this place.
 */
void RPBsbFielderSequence::CalcReady() {
    // Frames from the hit to the start of the chase. The one for the catcher is
    // not used: he waits in mCatcherWaitState.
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

/**
 * @brief Starts to run after the ball
 */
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

/**
 * @brief Runs to the ball and picks the way to catch it
 * @details The target depends on where the ball is and where it will be in 60
 * frames (RPBsbFielderManager::GetPredictedPos). While the ball comes toward
 * him, the fielder goes to its path or to the place where it lands. When it has
 * passed, he follows it.
 */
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

    // The ball moves along "way". crossPos is the point of its path that is the
    // nearest one to the glove. A dot below 0 means that the ball is nearer to
    // the home plate than the glove, now or in 60 frames.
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

    // Choose where to run
    if (pFielder->mPosition == POSITION_CATCHER) {
        target = ballPos;
    } else if (isInfielder) {
        if (pFielder->mIsBallPassed) {
            mTimer += step;

            // Too far from the home plate for an infielder
            if (pFielder->mPosition == POSITION_PITCHER) {
                if (ballDist > 180.0f) {
                    isGiveUp = true;
                }
            } else if (ballDist > 380.0f) {
                isGiveUp = true;
            }

            target = ballPos;
        } else if (predictedDot < 0.0f) {
            // The ball will not get here in time, so go to meet it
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
            // The ball will come past, so go to its path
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

    // Set the speed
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

    // Pick the next state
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
        pFielder->SetSpeed(RETURN_SPEED, 1.0f);
        pFielder->SetGloveTarget(sGloveDistNear, sGloveDirWait, false);
        StartReturn(pFielder->mHomePos, true);
    }

    CalcVel(pFielder->mTimeStep);
}

/**
 * @brief Jumps straight up
 */
void RPBsbFielderSequence::EnterJump() {
    RPBsbFielder* pFielder = mpFielder;

    mTimer = 0.0f;
    mStep = 0;

    f32 speed = pFielder->GetJumpSpeed();
    pFielder->mVel.x = 0.0f;
    pFielder->mVel.y = speed;
    pFielder->mVel.z = 0.0f;
    pFielder->StartWaitAnm();
    pFielder->mpSound3D->startSound(SOUND_JUMP, 0);
}

/**
 * @brief Catches the ball in the air, or lands and runs on
 */
void RPBsbFielderSequence::CalcJump() {
    RPBsbFielder* pFielder = mpFielder;
    pFielder->CheckBallPassed();

    switch (mStep) {
    case 0:
        // The glove follows the ball until it has passed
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
        // RPBsbField clears the speed when the feet touch the ground
        SetNextState(&mChaseState);
    }
}

/**
 * @brief Jumps to the side of mDiveSide and tilts the body to the ground
 */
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
    // The effects of the run appear at the body, not at the feet
    RPUtlVec3 front = RPUtlMath::GetColumn(pFielder->mMtx, 2);
    pFielder->mEffectOffset = side * sOffsetSide + front * sOffsetFront;
    pFielder->mEffectOffset.y = sOffsetY;
    pFielder->mpSound3D->startSound(SOUND_DIVE, 0);
}

/**
 * @brief Slides over the ground until the catch or until the time is over
 */
void RPBsbFielderSequence::CalcDive() {
    RPBsbFielder* pFielder = mpFielder;

    // Time on the ground: 80 frames for a player, 70 to 90 for the CPU
    f32 time = 180.0f - 100.0f * pFielder->mpCtrl->GetFielderSpeed();
    f32 step = pFielder->mTimeStep;
    pFielder->CheckBallPassed();

    switch (mStep) {
    case 0:
        // The glove follows the ball until it has passed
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
        pFielder->SetSpeed(RETURN_SPEED, 1.0f);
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

/**
 * @brief Runs on for a moment, slows down and goes home
 */
void RPBsbFielderSequence::CalcGiveUp() {
    static f32 sSlowTime = 30.0f;
    static f32 sEndTime = 60.0f;
    static f32 sBrake = 0.1f;

    RPBsbFielder* pFielder = mpFielder;
    f32 step = pFielder->mTimeStep;

    mTimer += step;
    if (mTimer > sEndTime) {
        pFielder->SetSpeed(RETURN_SPEED, 1.0f);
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

/**
 * @brief Starts to close the glove around the ball
 */
void RPBsbFielderSequence::EnterCatch() {
    RPBsbFielder* pFielder = mpFielder;

    mStep = 0;
    mTimer = 0.0f;
    pFielder->mGloveBallRatio = 0.0f;
    pFielder->StartWaitAnm();
    pFielder->mGloveDistMax = sGloveDistCatch;
}

/**
 * @brief Catches the ball, or drops it by chance
 * @details See ECatchStep for the steps.
 */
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

    // The glove reaches a fast ball faster
    RPUtlVec3 vel = pPhysics->GetVel();
    f32 len = nw4r::math::VEC3Len(&vel);
    f32 speed = len * sReachRate;
    speed = Clamp(speed, sReachSpeedMin, sReachSpeedMax);

    switch (mStep) {
    // The glove reaches the ball
    case ECatchStep_Reach:
        pFielder->mGloveBallRatio += speed * step;
        pFielder->mGloveBallRatio =
            Clamp(pFielder->mGloveBallRatio, 0.0f, 1.0f);

        if (pFielder->mGloveBallRatio >= 1.0f && !pPhysics->mIsHeld) {
            pFielder->mIsGloveFollow = false;
            pBall->PlayGloveSound();
            pBall->SetHitEffect(false);

            if (pFielder->IsError(1.0f)) {
                // The ball stays in the glove without an owner for a moment
                pFielder->mIsBallCaught = true;
                pFielder->mVel.x = pFielder->mVel.y = pFielder->mVel.z = 0.0f;
                pFielder->StopRunEffect();
                pFielder->StartShock();
                pBall->mIsDropped = true;
                mStep = ECatchStep_Drop;
                mTimer = 0.0f;
            } else {
                pPhysics->SetOwner(pFielder->mPlayerNo);

                // The ball pushes the glove, but not down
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

    // The ball pushes the glove
    case ECatchStep_Push:
        MoveGloveDist(pFielder, sGloveDistFar, step);
        pFielder->mGlovePushVel *= sPushScale;
        pFielder->mGlovePush += pFielder->mGlovePushVel * step;

        if (mTimer >= sPushTime) {
            mTimer = 0.0f;
            mStep++;
        }
        break;

    // The fielder has the ball
    case ECatchStep_Hold:
        // No effect: mOffset is always 0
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

    // Error: the ball is still in the glove
    case ECatchStep_Drop:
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

    // Error: the ball bounces away, the fielder recovers
    case ECatchStep_Recover:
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

/**
 * @brief Starts to close the glove around the ball in a dive
 */
void RPBsbFielderSequence::EnterDiveCatch() {
    RPBsbFielder* pFielder = mpFielder;

    mStep = 0;
    mTimer = 0.0f;
    pFielder->mGloveBallRatio = 0.0f;
    pFielder->StartWaitAnm();
    pFielder->mGloveDistMax = sGloveDistCatch;
}

/**
 * @brief Catches the ball in a dive, or drops it by chance
 * @details The chance of an error is three times the one in CalcCatch, up to 1.
 * See EDiveCatchStep for the steps.
 */
void RPBsbFielderSequence::CalcDiveCatch() {
    static f32 sEffectTime = 50.0f;
    static f32 sHoldTime = 60.0f;
    static f32 sDropTime = 8.0f;

    RPBsbFielder* pFielder = mpFielder;
    RPBsbBall* pBall = pFielder->mpBall;
    f32 step = pFielder->mTimeStep;
    RPBsbBallPhysics* pPhysics = pBall->mpPhysics;

    switch (mStep) {
    // The glove reaches the ball
    case EDiveCatchStep_Reach:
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
                mStep = EDiveCatchStep_Drop;
                mTimer = 0.0f;
            } else {
                pPhysics->SetOwner(pFielder->mPlayerNo);
                mTimer = 0.0f;
                mStep++;
            }
        }
        break;

    // The fielder lies on the ground with the ball, then gets up
    case EDiveCatchStep_Hold:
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

    // Error: the ball is still in the glove
    case EDiveCatchStep_Drop:
        pFielder->mIsBallCaught = true;

        if (mTimer >= sDropTime) {
            pBall->SetHitEffect(true);
            pPhysics->mIsCaught = false;
            pFielder->BounceBall();
            mTimer = 0.0f;
            mStep++;
        }
        break;

    // Error: the ball bounces away, the fielder recovers
    case EDiveCatchStep_Recover:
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

/**
 * @brief Holds the ball after a catch
 * @details Throws it when RPBsbJudge asks for a throw to first base (unk408).
 * Otherwise the fielder stops, raises the glove and turns to the home plate.
 */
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

            // Show the ball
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

/**
 * @brief Throws the ball to first base
 * @details The batter is already out, this is only for show. Nobody catches the
 * ball, it disappears after a short flight. See EThrowStep for the steps.
 */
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

    // Direction to first base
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
    // Turn away from the base
    case EThrowStep_Start: {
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

    case EThrowStep_Turn: {
        f32 time =
            pFielder->mIsLeftHanded ? sThrowTurnTimeLeft : sThrowTurnTime;
        if (mTimer > time) {
            // From now on, the ball does not follow the glove
            pFielder->mIsBallTaken = true;
            pFielder->CalcShoulderPos();
            pFielder->PlayThrowSound();
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    // The ball goes from the glove to the other side of the body
    case EThrowStep_Take:
        ballPos = RPBsbLerp(ballPos, pFielder->mShoulderPos, sThrowBallRatio);
        pPhysics->SetPos(ballPos);

        if (mTimer > sThrowTakeTime) {
            mTimer = 0.0f;
            mStep++;
        }
        break;

    // Turn to the base and let the ball go
    case EThrowStep_Swing:
        pFielder->CalcShoulderPos();
        ballPos = RPBsbLerp(ballPos, pFielder->mShoulderPos, sThrowBallRatio);
        pPhysics->SetPos(ballPos);
        pFielder->SetTargetFront(dir, sThrowTurnBack);

        if (mTimer > sThrowSwingTime) {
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

    // The ball flies, then disappears
    case EThrowStep_Fly: {
        pFielder->SetTargetFront(dir, sThrowTurnBack);

        f32 time = pFielder->IsInfielder() ? sThrowFlyTimeInfield
                                           : sThrowFlyTimeOutfield;
        if (mTimer > time) {
            pBall->Hide(false);
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case EThrowStep_End:
        pFielder->SetTargetFront(dir, sThrowTurnBack);

        if (mTimer > sThrowLookDelay) {
            // The pitcher and the catcher keep looking at the base when the
            // camera is on the side of third base. The reason is unknown.
            if (!(pFielder->mCameraPos.x > pFielder->mCameraPos.z) ||
                (pFielder->mPosition != POSITION_PITCHER &&
                 pFielder->mPosition != POSITION_CATCHER)) {
                pFielder->mLookMode = LOOK_CAMERA;
            }
        }
        break;
    }

    mTimer += step;
    ApplyFriction(pFielder);
}

/**
 * @brief Starts to run to the next base
 */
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

/**
 * @brief Runs to the next base, and on to more bases while mRunNum allows it
 * @details From third base the runner goes over the home plate to a point
 * behind it. On this way he cheers and the run counts. After it he goes to
 * mWaitState and is no runner any more.
 */
void RPBsbFielderSequence::CalcBaseRun() {
    RPBsbFielder* pFielder = mpFielder;

    RPUtlVec3 pos = pFielder->GetPos();
    f32 homeDist = nw4r::math::VEC3Len(&pos);
    f32 step = pFielder->mTimeStep;
    pFielder->mIsRunScored = false;

    // The way from third base to the home plate
    switch (mStep) {
    case 0:
        if (pFielder->mBase == 3 && mTimer > sHappyTime) {
            pFielder->SetSpeed(sHappySpeed, sBaseRunAnmRate);
            pFielder->StartHappyAnm();
            mStep++;
        }
        break;
    case 1:
        // True for one frame, in which RPBsbJudge counts the run
        if (mTimer > sBaseRunTime) {
            pFielder->mIsRunScored = true;
            mStep++;
        }
        break;
    case 2:
        // The home plate is at the origin
        if (homeDist < 2.0f) {
            StartSmoke(mpFielder);
            mStep++;
        }
        break;
    case 3:
        break;
    }

    // Move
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

    // Go on to the next base, or stop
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

/**
 * @brief Stops the runner on a base
 */
void RPBsbFielderSequence::EnterBaseStop() {
    RPBsbFielder* pFielder = mpFielder;

    pFielder->mVel.x = pFielder->mVel.y = pFielder->mVel.z = 0.0f;
    pFielder->StopRunEffect();
    mStep = 0;
    mTimer = 0.0f;
}

/**
 * @brief Turns to the next base, then to the home plate
 */
void RPBsbFielderSequence::CalcBaseStop() {
    RPBsbFielder* pFielder = mpFielder;

    RPUtlVec3 dir;
    RPUtlVec3 pos = pFielder->GetPos();
    f32 step = pFielder->mTimeStep;

    // Half of the time for each direction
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

/**
 * @brief Stands on a base until the next run
 */
void RPBsbFielderSequence::EnterBaseWait() {
    RPBsbFielder* pFielder = mpFielder;

    pFielder->SetSpeed(0.1f, sBaseRunAnmRate);
    pFielder->mVel.x = pFielder->mVel.y = pFielder->mVel.z = 0.0f;
    mTimer = 0.0f;
    mStep = 0;
}

void RPBsbFielderSequence::CalcBaseWait() {}

/**
 * @brief Gets the catcher ready for a pitch
 */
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

/**
 * @brief Follows the pitch to the side and reaches for it
 * @details The pitch comes about along the line X = Z, so the side is the
 * direction (1, 0, -1). After a hit the catcher runs only when he is the
 * nearest fielder.
 */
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
    // Before the pitch
    case 0:
        pos = RPBsbLerp(pos, pFielder->mHomePos, sCatcherHomeRatio);
        if (pFielder->mIsPitched) {
            pFielder->mIsLooking = true;
            mStep++;
        }
        break;

    // From the moment when the pitcher lets the ball go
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

/**
 * @brief Starts to close the mitt around the pitch
 */
void RPBsbFielderSequence::EnterCatcherCatch() {
    RPBsbFielder* pFielder = mpFielder;

    mStep = 0;
    mTimer = 0.0f;
    pFielder->mGloveBallRatio = 0.0f;
    pFielder->mGloveDistMax = sGloveDistCatch;
}

/**
 * @brief Catches the pitch, holds it for a moment and hides it
 * @details Unlike a fielder, the catcher never drops it.
 */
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
    // The mitt reaches the ball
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

    // The ball pushes the mitt
    case 1:
        pFielder->mGlovePushVel *= sPushScale;
        pFielder->mGlovePush += pFielder->mGlovePushVel * step;

        if (mTimer >= sPushTime) {
            mTimer = 0.0f;
            mStep++;
        }
        break;

    // The mitt goes back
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

/**
 * @brief Sets the velocity that brings the glove to the target position
 * @details Used in CalcChase and CalcGiveUp. The fielder turns to the target
 * only when the ball has landed and passed him, or was dropped.
 *
 * @param step Time in frames
 */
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

    // Stops when another fielder stands where the ball will land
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

    // Turns to the way he runs
    if ((pFielder->mIsBallPassed && pPhysics->mIsLanded) || pBall->mIsDropped) {
        RPUtlVec3 pos = pFielder->GetPos();
        RPUtlVec3 dir = pFielder->mTargetPos - pos;
        if (!IsZero(dir)) {
            nw4r::math::VEC3Normalize(&dir, &dir);
            pFielder->SetTargetFront(dir, sTurn);
        }
    }
}

/**
 * @brief Runs to a position and waits there
 *
 * @param rPos Target position
 * @param turn Whether to face the target
 */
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

/**
 * @brief Gets the place beside the fielder where he wants to have the ball
 * @details For a rolling ball it is a little in front of him.
 */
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

/**
 * @brief Gets the direction of the glove in a dive
 * @details Side 1 is the left side. A right-handed player has the glove on the
 * left hand, a left-handed one on the right hand.
 */
RPUtlVec3 RPBsbFielderSequence::GetDiveGloveDir() {
    RPBsbFielder* pFielder = mpFielder;

    if (pFielder->mIsLeftHanded) {
        return static_cast<const nw4r::math::VEC3&>(
            pFielder->mDiveSide == 1 ? sGloveDirDive1 : sGloveDirDive0);
    }

    return static_cast<const nw4r::math::VEC3&>(
        pFielder->mDiveSide == 1 ? sGloveDirDive0 : sGloveDirDive1);
}
