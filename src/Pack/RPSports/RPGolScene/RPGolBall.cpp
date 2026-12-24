#include <Pack/RPSports/RPGolScene/RPGolBall.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/archive/rp_Gol_sound.h>
#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraManager.h>
#include <Pack/RPSports/RPGolScene/RPGolClubManager.h>
#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolEffect.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolSequenceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolSound.h>
// MATCH: The order of these two sets the order of the vtables
#include <Pack/RPSports/RPGolScene/RPGolRumble.h>
#include <Pack/RPSports/RPGolScene/RPGolSwing.h>
#include <Pack/RPSports/RPGolScene/RPGolTree.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlInline.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlMtx.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlMtx2.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>

#include <egg/gfxe.h>
#include <nw4r/ut.h>
#include <revolution/GX.h>

// Limits a value to a range. Defined in RPGolTree.cpp.
extern "C" f32 RPGolTreeClamp(f32 x, f32 min, f32 max);

static const char* sBallResource = "G3D/glf_ball1.brres";
static const char* sBallModel = "glf_ball1";
static const char* sMarkerResource = "G3D/glf_marker.brres";
static const char* sMarkerModel = "glf_marker";

//! Radius of the ball, see RPGolBall::GetRadius
static const f32 BALL_RADIUS = 0.5f;

//! Fraction of a new roll axis that the model takes over at the weakest hit
static const f32 ROLL_RATE_MIN = 0.07f;
//! Speed of a hit at which the model takes over all of the new roll axis
static const f32 ROLL_IMPACT_MAX = 0.25f;

f32 RPGolBall::sFriction[17];
f32 RPGolBall::sBounce[17];

RPGolBall* RPGolBall::spSimBall;
RPGolBall* RPGolBall::spSwingBall;
RPGolRing<RPGolVec3>* RPGolBall::spPosRing;
RPGolRing<bool>* RPGolBall::spFlagRing;
RPGolRing<u16>* RPGolBall::spAttrRing;

static inline f32 Dot(const RPGolVec3& rA, const RPGolVec3& rB) {
    return nw4r::math::VEC3Dot(&rA, &rB);
}

static inline f32 LenSq(const RPGolVec3& rVec) {
    return nw4r::math::VEC3LenSq(&rVec);
}

/**
 * @brief Splits a vector into the parts along a normal and across it
 *
 * @return Length along the normal, negative against its direction
 */
static inline f32 Split(const RPGolVec3& rVec, const RPGolVec3& rNormal,
                        RPGolVec3* pAlong, RPGolVec3* pAcross) {
    f32 dot = Dot(rVec, rNormal);
    nw4r::math::VEC3Scale(pAlong, &rNormal, dot);
    nw4r::math::VEC3Sub(pAcross, &rVec, pAlong);
    return dot;
}

/**
 * @brief Tests whether a ball touches the cup and is below the foot of the pin
 */
static inline BOOL IsInCupImpl(u16 attr, f32 y) {
    if ((attr == RPGolKColManager::EAttribute_CupSide ||
         attr == RPGolKColManager::EAttribute_Cup) &&
        y < RPGolFieldManager::GetInstance()->GetPinPos().y) {
        return TRUE;
    }
    return FALSE;
}

static inline bool IsGreenAttr(u16 attr) {
    return attr == RPGolKColManager::EAttribute_Green ||
           attr == RPGolKColManager::EAttribute_CupSide ||
           attr == RPGolKColManager::EAttribute_Cup;
}

/**
 * @brief Tests whether the mode is one of the normal games
 */
static inline BOOL IsStrokeMode() {
    int mode = RPGolConfig::GetInstance()->GetMode();
    return mode == RPGolConfig::EMode_NineHoles ||
           mode == RPGolConfig::EMode_Beginner ||
           mode == RPGolConfig::EMode_Intermediate ||
           mode == RPGolConfig::EMode_Expert;
}

/**
 * @brief Moves a point along a direction on the ground
 */
static inline void AddXZ(RPGolVec3* pPos, const RPGolVec2& rDir, f32 dist) {
    pPos->x += rDir.x * dist;
    pPos->z += rDir.y * dist;
}

static inline f32 DistSqXZ(const RPGolVec3& rA, const RPGolVec3& rB) {
    RPGolVec2 diff(rA.x - rB.x, rA.z - rB.z);
    return diff.LenSq();
}

static inline f32 Lerp(f32 t, f32 start, f32 end) {
    return start + (end - start) * t;
}

/**
 * @brief Stops the ball, unless the swing still changes the current shot
 *
 * @param last Whether to fade out the tail of a simulated ball too
 */
inline void RPGolBall::StopImpl(BOOL last) {
    const RPGolBall* pBall =
        RPGolBallManager::GetInstance()->GetCurrentBall();
    if (!pBall->mIsReady && pBall->mpSwing != NULL) {
        return;
    }

    mVelocity.x = 0.0f;
    mVelocity.y = 0.0f;
    mVelocity.z = 0.0f;
    mRollAxis.x = 0.0f;
    mRollAxis.y = 0.0f;
    mRollAxis.z = 0.0f;
    mIsMoving = false;
    if (!mIsSimulated || last) {
        mpTail->fade();
    }
    if (mAttr == RPGolKColManager::EAttribute_Target) {
        mIsOnTarget = true;
    }
}

/**
 * @brief Sets the friction and the bounce of each ground attribute
 * @details Both are factors for the speed of the ball into the ground. The
 * first gives the speed that it loses along the ground, the second the speed at
 * which it leaves the ground.
 */
void RPGolBall::InitTables() {
    sFriction[RPGolKColManager::EAttribute_None] = 0.3f;
    sFriction[RPGolKColManager::EAttribute_Fairway] = 0.4f;
    sFriction[RPGolKColManager::EAttribute_Rough] = 0.5f;
    sFriction[RPGolKColManager::EAttribute_Bunker] = 1.0f;
    sFriction[RPGolKColManager::EAttribute_OB] = 0.7f;
    sFriction[RPGolKColManager::EAttribute_OB2] = 1.0f;
    sFriction[RPGolKColManager::EAttribute_Green] = 0.15f;
    sFriction[RPGolKColManager::EAttribute_Water] = 1.0f;
    sFriction[RPGolKColManager::EAttribute_Forest] = 1.0f;
    sFriction[RPGolKColManager::EAttribute_GreenEdge] = 0.3f;
    sFriction[RPGolKColManager::EAttribute_CupSide] = 0.001f;
    sFriction[RPGolKColManager::EAttribute_Cup] = 0.3f;
    sFriction[RPGolKColManager::EAttribute_Cliff] = 0.3f;
    sFriction[RPGolKColManager::EAttribute_Valley] = 1.0f;
    sFriction[RPGolKColManager::EAttribute_Target] = 0.1f;
    sFriction[RPGolKColManager::EAttribute_Tee] = 0.4f;
    sFriction[RPGolKColManager::EAttribute_SandOB] = 1.0f;
    fn_802AA6B0();

    sBounce[RPGolKColManager::EAttribute_None] = 0.5f;
    sBounce[RPGolKColManager::EAttribute_Fairway] = 0.5f;
    sBounce[RPGolKColManager::EAttribute_Rough] = 0.4f;
    sBounce[RPGolKColManager::EAttribute_Bunker] = 0.001f;
    sBounce[RPGolKColManager::EAttribute_OB] = 0.3f;
    sBounce[RPGolKColManager::EAttribute_OB2] = 0.001f;
    sBounce[RPGolKColManager::EAttribute_Green] = 0.5f;
    sBounce[RPGolKColManager::EAttribute_Water] = 0.001f;
    sBounce[RPGolKColManager::EAttribute_Forest] = 0.001f;
    sBounce[RPGolKColManager::EAttribute_GreenEdge] = 0.5f;
    sBounce[RPGolKColManager::EAttribute_CupSide] = 0.13f;
    sBounce[RPGolKColManager::EAttribute_Cup] = 0.5f;
    sBounce[RPGolKColManager::EAttribute_Cliff] = 0.5f;
    sBounce[RPGolKColManager::EAttribute_Valley] = 0.001f;
    sBounce[RPGolKColManager::EAttribute_Target] = 0.5f;
    sBounce[RPGolKColManager::EAttribute_Tee] = 0.5f;
    sBounce[RPGolKColManager::EAttribute_SandOB] = 0.001f;
    fn_802AA6B0();
}

RPGolBall::Contact::Contact() : attr(0), normal(RPGolUtlVec::Y) {}

/**
 * @brief Constructor
 *
 * @param simulated Whether to leave out the effects and the sound. Every ball
 * passes false, also the simulated ones
 */
RPGolBall::RPGolBall(bool simulated) : mContacts(STEP_NUM) {
    mIsSimulated = simulated;
    mpTail = simulated ? NULL : new RPSysEffect("Gol_balltail", 0, 0);
    mpTeeSet = simulated ? NULL : new RPSysEffect("Gol_tee_set", 0, 0);
    mpSound = simulated ? NULL : new RPGolSound();
}

/**
 * @brief Loads the ball of a player, its marker for the green and the rumble
 *
 * @param player Player (0-3), selects the texture of the marker
 */
void RPGolBall::LoadResource(int player) {
    RPGrpHandle ball = RPGolResourceManager::createModel(
        sBallResource, RPGolResourceManager::EArchive_GameCommon);
    Construct(ball, sBallModel, 1, 0, 1, 0, 0, 1);

    mpRumble = new RPGolRumble();
    mpRumble->Setup("**--***-------------------------", 20,
                    RPGolBallManager::GetInstance(),
                    "カップイン振動" /* Cup-in rumble */, 1);

    RPGrpHandle marker = RPGolResourceManager::createModel(
        sMarkerResource, RPGolResourceManager::EArchive_GameCommon);
    mMarker.Construct(marker, sMarkerModel, 1, 0, 1, 3, 0, 1);
    mMarker.RegistAnim(marker, RPGrpModelAnm::Anm_TexPat, sMarkerModel, false);
    mMarker.GetModel()->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_TexPat, 0,
                                                player);

    mpSound->setRemoteFlag(
        1 << RPGolPlayerManager::GetInstance()->GetPlayer(player).mChannel);
}

/**
 * @brief Puts the ball on the tee of the hole
 */
void RPGolBall::Reset() {
    const RPGolVec3& rTee = RPGolFieldManager::GetInstance()->GetTeePos();
    *mpPos = rTee;

    mpDir->SetIdentity();

    mStep = 0;
    mFrame = 0;
    mIsMoving = false;
    mIsReady = true;
    mPrevPos = *mpPos;
    mNormal.x = 0.0f;
    mNormal.y = 1.0f;
    mNormal.z = 0.0f;
    mVelocity.x = 0.0f;
    mVelocity.y = 0.0f;
    mVelocity.z = 0.0f;
    mRollAxis.x = 0.0f;
    mRollAxis.y = 0.0f;
    mRollAxis.z = 0.0f;
    mSpeed = 0.0f;
    mSpin = 0.0f;
    mSideSpin = 0.0f;
    mAttr = RPGolKColManager::EAttribute_Tee;
    mGroundAttr = RPGolKColManager::EAttribute_Tee;
    mRestCount = 0;
    mStateCount = 0;
    mIsOnTarget = false;
    mIsHitPin = false;
    mContacts.Fill(Contact(RPGolKColManager::EAttribute_None, RPGolUtlVec::Y));
}

/**
 * @brief Prepares the ball for the next shot from its current position
 */
void RPGolBall::SetupShot() {
    mIsReady = true;
    mSimPos = *mpPos;
    mLandPos.x = 0.0f;
    mLandPos.y = 0.0f;
    mLandPos.z = 0.0f;
    mEndPos.x = 0.0f;
    mEndPos.y = 0.0f;
    mEndPos.z = 0.0f;
    mNearestPos = *mpPos;
    mHighestPos = *mpPos;
    mNearestTargetPos.x = 0.0f;
    mNearestTargetPos.y = 0.0f;
    mNearestTargetPos.z = 0.0f;
    mSimFrame = -1;
    mLandFrame = -1;
    mCupInFrame = -1;
    mEndFrame = -1;
    mNearestFrame = 0;
    mHighestFrame = 0;
    mEndAttr = 0;
    mEndState = EState_Normal;
    mIsSimHitPin = false;
    mIsSimStarted = false;
    mState = EState_Normal;
    mIsLeafReady = true;
    mIsCupSoundPlayed = false;
    mIsFlagSoundPlayed = false;
    mContacts.Fill(Contact(mAttr, RPGolUtlVec::Y));

    if (!mIsSimulated && mAttr == RPGolKColManager::EAttribute_Tee) {
        mpTeeSet->create();
    }
}

/**
 * @brief Makes this a simulated ball with the state and the results of another
 *
 * @param pBall Ball to copy
 * @param pFlags Ball to copy the marks of the sounds that play once from, or
 * NULL to keep them
 */
void RPGolBall::CopyPrediction(const RPGolBall* pBall,
                               const RPGolBall* pFlags) {
    mIsSimulated = true;
    CopyState(pBall, FALSE);

    mLandPos = pBall->mLandPos;
    mEndPos = pBall->mEndPos;
    mNearestPos = pBall->mNearestPos;
    mHighestPos = pBall->mHighestPos;
    mLandFrame = pBall->mLandFrame;
    mCupInFrame = pBall->mCupInFrame;
    mEndFrame = pBall->mEndFrame;
    mNearestFrame = pBall->mNearestFrame;
    mHighestFrame = pBall->mHighestFrame;
    mEndAttr = pBall->mEndAttr;
    mEndState = pBall->mEndState;
    mIsSimHitPin = pBall->mIsSimHitPin;
    mNearestTargetPos = pBall->mNearestTargetPos;

    if (pFlags != NULL) {
        mIsLeafReady = pFlags->mIsLeafReady;
        mIsCupSoundPlayed = pFlags->mIsCupSoundPlayed;
        mIsFlagSoundPlayed = pFlags->mIsFlagSoundPlayed;
    }
}

/**
 * @brief Copies the position and the motion of another ball
 *
 * @param pBall Ball to copy
 * @param flags Whether to add its marks of the sounds that play once
 */
void RPGolBall::CopyState(const RPGolBall* pBall, BOOL flags) {
    CopyTransform(*pBall);
    mStep = pBall->mStep;
    mFrame = pBall->mFrame;
    mIsMoving = pBall->mIsMoving;
    mIsReady = pBall->mIsReady;
    mPrevPos = pBall->mPrevPos;
    mNormal = pBall->mNormal;
    mVelocity = pBall->mVelocity;
    mRollAxis = pBall->mRollAxis;
    mSpeed = pBall->mSpeed;
    mSpin = pBall->mSpin;
    mSideSpin = pBall->mSideSpin;
    mAttr = pBall->mAttr;
    mGroundAttr = pBall->mGroundAttr;
    mRestCount = pBall->mRestCount;
    mState = pBall->mState;
    mStateCount = pBall->mStateCount;
    mContacts.Copy(pBall->mContacts);
    mGroundPos = pBall->mGroundPos;
    mIsOnTarget = pBall->mIsOnTarget;
    mTarget = pBall->mTarget;
    mTargetPos = pBall->mTargetPos;

    if (flags) {
        if (!pBall->mIsLeafReady) {
            mIsLeafReady = pBall->mIsLeafReady;
        }
        if (pBall->mIsCupSoundPlayed) {
            mIsCupSoundPlayed = pBall->mIsCupSoundPlayed;
        }
        if (pBall->mIsFlagSoundPlayed) {
            mIsFlagSoundPlayed = pBall->mIsFlagSoundPlayed;
        }
    }

    mIsBounced = pBall->mIsBounced;
    mIsHitPin = pBall->mIsHitPin;
}

/**
 * @brief Draws the ball, or only its marker
 * @details The ball grows with its depth, so that it stays visible. At the
 * depth that the camera gives (GetBallScaleDepth), it looks as large as a ball
 * of normal size at GetScaleDepth.
 *
 * @param marker Whether to draw the marker instead of the ball
 */
void RPGolBall::CalcModel(BOOL marker) {
    if (marker) {
        mMarker.Calc();
        return;
    }

    RPGolCameraBase* pCamera =
        RPGolCameraManager::GetInstance()->GetCurrent();
    f32 dist = nw4r::ut::Max(pCamera->GetBallScaleDepth(this), 1.0f);
    f32 scale = nw4r::ut::Max(dist / GetScaleDepth(), 1.0f);

    f32 depth = pCamera->GetDepth(*mpPos);
    if (!(depth <= 0.0f)) {
        f32 s = nw4r::ut::Max(
            RPGolUtlInline::Map(1.0f, scale, 0.0f, dist, depth), 1.0f);
        mScale.x = s;
        mScale.y = s;
        mScale.z = s;
    }

    UpdateMtx();
    Calc();
}

/**
 * @brief Starts the shot, with its effects
 *
 * @param rVel Launch velocity
 * @param pSwing Swing that still changes the shot, or NULL to simulate all of
 * it now
 * @param spin Spin that lifts the ball
 * @param sideSpin Spin that curves the shot
 */
void RPGolBall::Shoot(const RPGolVec3& rVel, RPGolSwing* pSwing, f32 spin,
                      f32 sideSpin) {
    StartMove(rVel, spin, sideSpin);
    mpSwing = pSwing;

    if (!mIsSimulated && RPGolClubManager::GetInstance()->GetClubType() !=
                             RPGolClubManager::EClub_PT) {
        {
            RPGolEffect effect("Gol_shot1", *mpPos);
        }
        mpTeeSet->forceKill();
        mpTail->create();
    }

    if (mpSwing == NULL) {
        PredictAll();
    } else {
        spSwingBall->CopyPrediction(this, NULL);
    }
}

void RPGolBall::ShootDirect(const RPGolVec3& rVel, f32 spin, f32 sideSpin) {
    StartMove(rVel, spin, sideSpin);
    mpSwing = NULL;
}

/**
 * @brief Sets the ball in motion
 */
void RPGolBall::StartMove(const RPGolVec3& rVel, f32 spin, f32 sideSpin) {
    mStep = 0;
    mFrame = 0;
    mIsMoving = true;
    mIsReady = false;
    mVelocity = rVel;
    mSpin = spin;
    mSideSpin = sideSpin;
    mRestCount = 0;
    mState = EState_Normal;
    mStateCount = 0;
    mIsOnTarget = false;
    mIsLeafReady = true;
    mIsCupSoundPlayed = false;
    mIsFlagSoundPlayed = false;
    mIsBounced = false;
    mIsHitPin = false;

    if (!mIsSimulated) {
        // Backspin, faster with a higher vertical speed
        mRollAxis.x = -mVelocity.z;
        mRollAxis.y = 0.0f;
        mRollAxis.z = mVelocity.x;
        RPGolUtlVec::Normalize(mRollAxis, &mRollAxis);
        nw4r::math::VEC3Scale(&mRollAxis, &mRollAxis, mVelocity.y);
        mRollAxis.y -= 2.0f * sideSpin;
    }
}

void RPGolBall::CreateSimBalls() {
    spSimBall = new RPGolBall();
    spSwingBall = new RPGolBall();
    spPosRing = new RPGolRing<RPGolVec3>(3);
    spFlagRing = new RPGolRing<bool>(3);
    spAttrRing = new RPGolRing<u16>(3);
}

/**
 * @brief Moves the simulated ball on, and keeps the results in this ball
 *
 * @param frame Last frame to simulate, or negative to simulate until the end
 * @param copy Whether to copy the final state into this ball. The last frame
 * then also starts sounds and effects
 */
void RPGolBall::Predict(int frame, BOOL copy) {
    while (spSimBall->IsMoving() && (frame < 0 || mSimFrame != frame)) {
        BOOL last = FALSE;
        if (copy && mSimFrame == frame - 1) {
            last = TRUE;
        }
        spSimBall->Step(last);

        mSimPos = *spSimBall->mpPos;
        mSimFrame = spSimBall->mFrame;
        mIsSimHitPin = spSimBall->mIsHitPin;

        // End the shot two seconds after the ball is lost
        if (spSimBall->mState != EState_Normal &&
            spSimBall->mStateCount / STEP_NUM > 120) {
            spSimBall->Stop();
        }

        if (!spSimBall->mIsMoving) {
            mEndPos = mSimPos;
            mEndFrame = mSimFrame;
            mEndAttr = spSimBall->mAttr;
            mEndState = spSimBall->mState;
            if (mLandFrame < 0) {
                mLandPos = mSimPos;
                mLandFrame = mSimFrame;
            }
            if (mCupInFrame < 0 && spSimBall->IsInCup()) {
                mCupInFrame = mSimFrame;
            }
            break;
        }

        if (mLandFrame < 0 && !spSimBall->IsFlying()) {
            mLandPos = mSimPos;
            mLandFrame = mSimFrame;
        }
        if (mCupInFrame < 0 &&
            spSimBall->mAttr == RPGolKColManager::EAttribute_Cup) {
            mCupInFrame = mSimFrame;
        }

        const RPGolVec3& rCup = RPGolFieldManager::GetInstance()->GetPinPos();
        if (DistSqXZ(mSimPos, rCup) < DistSqXZ(mNearestPos, rCup)) {
            mNearestPos = mSimPos;
            mNearestFrame = mSimFrame;
        }

        if (mLandFrame < 0 && mSimPos.y > mHighestPos.y) {
            mHighestPos = mSimPos;
            mHighestFrame = mSimFrame;
        }
    }

    if (copy) {
        CopyState(spSimBall, TRUE);
    }

    if (RPGolConfig::GetInstance()->IsTarget()) {
        mNearestTargetPos =
            RPGolFieldManager::GetInstance()->GetNearestTargetPos(mLandPos);
    }
}

/**
 * @brief Simulates the shot until the end
 */
void RPGolBall::PredictAll() {
    spSimBall->CopyPrediction(this, NULL);
    mIsSimStarted = true;
    Predict(-1, FALSE);
}

/**
 * @brief Simulates one more second of the shot, unless its end is known
 */
void RPGolBall::CalcPredict() {
    if (!IsPredicted()) {
        Predict(mSimFrame + 60, FALSE);
    }
}

/**
 * @brief Moves the ball while the swing still changes the shot
 * @details The power of the swing can change after the club hits the ball. So
 * each frame launches the shot again from its start with the new power, and
 * simulates it up to the next frame. Once the swing reaches the follow-through,
 * the power above the limit becomes side spin, and the shot is final.
 */
void RPGolBall::CalcSwing() {
    f32 power = mpSwing->GetShotPower(FALSE);

    RPGolVec3 vel;
    f32 spin;
    RPGolPlayer* pPlayer =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer();
    RPGolClubManager::GetInstance()->GetClub()->Shoot(
        power, pPlayer->mShotDir, pPlayer->mGroundAttr, &vel, &spin);
    spSwingBall->StartMove(vel, spin, 0.0f);

    spSimBall->CopyPrediction(spSwingBall, this);
    mIsSimStarted = true;
    Predict(mFrame + 1, TRUE);

    if (mpSwing->mPhase == RPGolSwing::EPhase_Follow) {
        f32 over = mpSwing->mOverPower;
        if (mpSwing->mOverSide != RPGolSwing::ESide_Left) {
            over *= -1.0f;
        }
        RPGolClubManager::GetInstance()->GetClub()->CalcSideSpin(over,
                                                                 &mSideSpin);
        spSimBall->CopyPrediction(this, NULL);
        mpSwing = NULL;
    }
}

static inline void StartSplash(const RPGolVec3& rPos) {
    RPGolEffect effect("Gol_ikepocha", rPos);
}

/**
 * @brief Smallest and largest components of a set of vectors and zero
 * @details The sum of both combines several contacts: along each axis only the
 * strongest one in each direction counts.
 */
struct VecRange {
    VecRange() : min(0.0f, 0.0f, 0.0f), max(0.0f, 0.0f, 0.0f) {}

    void Add(const RPGolVec3& rVec) {
        nw4r::math::VEC3Maximize(&max, &rVec, &max);
        nw4r::math::VEC3Minimize(&min, &rVec, &min);
    }

    RPGolVec3 min;
    RPGolVec3 max;
};

/**
 * @brief Smallest and largest of a set of values and zero
 */
struct FloatRange {
    FloatRange() {
        max = 0.0f;
        min = 0.0f;
    }

    f32 GetSum() const {
        return min + max;
    }

    void Add(f32 value) {
        if (value < min) {
            min = value;
        } else if (value > max) {
            max = value;
        }
    }

    f32 min;
    f32 max;
};

/**
 * @brief Lets the ball bounce off a target, and reports the score
 *
 * @return Whether the ball touches a target
 */
inline BOOL RPGolBall::HitTarget(BOOL last) {
    RPGolVec3 normal;
    int score;
    f32 depth;
    if (RPGolFieldManager::GetInstance()->TestHitTarget(
            *mpPos, &normal, &depth, &score, &mTarget, &mTargetPos,
            BALL_RADIUS)) {
        Reflect(normal, FALSE, depth, 0.5f, 0.6f);
        if (!mIsSimulated || last) {
            RPGolSequenceManager::HitTarget(*mpPos, score, mTarget);
        }
        return TRUE;
    }
    return FALSE;
}

/**
 * @brief Moves the ball by one step
 *
 * @param last Whether a simulated ball starts sounds and effects too
 */
void RPGolBall::Step(BOOL last) {
    BOOL target = FALSE;

    Move(last);
    HitTree(last);

    // The pin does not get in the way of a shot from the green
    if (!RPGolConfig::GetInstance()->IsTarget() &&
        !IsGreenAttr(RPGolPlayerManager::GetInstance()
                         ->GetCurrentPlayer()
                         ->mGroundAttr)) {
        if (HitFlag(last)) {
            mIsHitPin = true;
        }
        HitPole(last);
    }

    if (RPGolConfig::GetInstance()->IsTarget()) {
        target = HitTarget(last);
    }

    HitGround(target, last);
    UpdateContact();

    // On the ground the ball gets no points. This has no effect if it hit a
    // target before
    if (RPGolConfig::GetInstance()->IsTarget() && (!mIsSimulated || last) &&
        (!IsFlying() || mState != EState_Normal)) {
        RPGolSequenceManager::HitTarget(*mpPos, 0, 0);
    }
}

/**
 * @brief Updates the ground attribute, the normal and the speed after a step
 * @details The contacts of the last STEP_NUM steps count together, so that
 * small bounces do not lose the ground. The attribute with the highest number
 * wins.
 *
 * Once the ball has stopped, this places the marker on the green.
 */
void RPGolBall::UpdateContact() {
    mSpeed = nw4r::math::VEC3Len(&mVelocity);

    if (mIsMoving) {
        mAttr = RPGolKColManager::EAttribute_None;
        mNormal.x = 0.0f;
        mNormal.y = 0.0f;
        mNormal.z = 0.0f;
        for (int i = 0; i < STEP_NUM; i++) {
            const Contact& rContact = mContacts[i];
            if (rContact.attr > mAttr) {
                mAttr = rContact.attr;
            }
            nw4r::math::VEC3Add(&mNormal, &mNormal, &rContact.normal);
        }
        if (RPGolUtlVec::Normalize(mNormal, &mNormal) == 0.0f) {
            mNormal = RPGolUtlVec::Y;
        }
    } else {
        if (!(1 << mAttr & RPGolKColManager::MASK_BALL_REST)) {
            mAttr = RPGolKColManager::EAttribute_OB;
        }
        if (!mIsSimulated) {
            mAttr = RPGolKColManager::GetInstance()->CheckBunker(*mpPos, mAttr);
        }
        if (!mIsSimulated && mAttr == RPGolKColManager::EAttribute_Green) {
            RPGolVec3 pos(*mpPos);
            RPGolVec3 normal(RPGolUtlVec::Y);
            RPGolDir dir(RPGolUtlMtx::IDENTITY);
            RPGolVec2 xz;
            RPGolMath::GetXZ(&xz, pos);
            RPGolKColManager::GetInstance()->FindGround(xz, &pos, &normal,
                        NULL, NULL);
            dir.y = normal;
            RPGolUtlMtx::Normalize(&dir);
            mMarker.GetPos() = pos;
            mMarker.GetDir() = dir;
            mMarker.SetScale(RPGolVec3(1.35f, 0.6f, 1.35f));
            mMarker.UpdateMtx();
        }
    }

    if (!IsFlying()) {
        mGroundAttr = mAttr;
    }
}

/**
 * @brief Same as IsFlying
 */
inline BOOL RPGolBall::IsFlyingImpl() const {
    return (mStep < 8 || mAttr == RPGolKColManager::EAttribute_None) &&
           mState != EState_Water;
}

/**
 * @brief Applies the forces and moves the ball by one step, without collisions
 * @details This also stops a ball that came to rest, and one that takes too
 * long.
 *
 * @param last Whether a simulated ball turns its model and starts the rumble
 * too
 */
void RPGolBall::Move(BOOL last) {
    mStep++;
    mFrame = mStep / STEP_NUM;

    // Lift, at a right angle to the velocity
    RPGolVec3 up;
    RPGolUtlVec::MakeUp(mVelocity, &up);
    nw4r::math::VEC3Scale(&up, &up, mSpeed * (0.0012f * mSpin));
    nw4r::math::VEC3Add(&mVelocity, &mVelocity, &up);
    mSpin *= 0.9985f;

    // Curve, to the left for a positive side spin
    RPGolVec3 side(mVelocity.z, 0.0f, -mVelocity.x);
    RPGolUtlVec::Normalize(side, &side);
    nw4r::math::VEC3Scale(&side, &side, mSpeed * (0.001f * mSideSpin));
    nw4r::math::VEC3Add(&mVelocity, &mVelocity, &side);
    mSideSpin *= 0.997f;

    // Wind. The part along the direction of the ball is weaker
    if (IsFlying()) {
        RPGolVec3 dir(mVelocity.x, 0.0f, mVelocity.z);
        if (RPGolUtlVec::Normalize(dir, &dir) != 0.0f) {
            RPGolVec3 wind;
            RPGolFieldManager::GetInstance()->GetWindVelocity(&wind,
                                                              mpPos->y);
            RPGolVec3 along;
            RPGolVec3 across;
            Split(wind, dir, &along, &across);
            mVelocity.x += 0.00008f * (0.6f * along.x + across.x);
            mVelocity.z += 0.00008f * (0.6f * along.z + across.z);
        }
    }

    // Gravity, between straight down and straight into the ground
    RPGolVec3 gravity;
    nw4r::math::VEC3Scale(&gravity, &mNormal, 0.5f);
    gravity.y += 0.5f;
    if (RPGolUtlVec::SetLength(gravity, &gravity, -0.002f) == 0.0f) {
        nw4r::math::VEC3Scale(&gravity, &RPGolUtlVec::Y, -0.002f);
    }
    nw4r::math::VEC3Add(&mVelocity, &mVelocity, &gravity);
    nw4r::math::VEC3Add(mpPos, mpPos, &mVelocity);
    nw4r::math::VEC3Scale(&mVelocity, &mVelocity, 0.999f);

    if (!mIsSimulated || last) {
        // Turn the model around the roll axis. The Y axis is made perpendicular
        // to the X axis again
        RPGolVec3 work;
        nw4r::math::VEC3Cross(&work, &mRollAxis, &mpDir->x);
        nw4r::math::VEC3Add(&mpDir->x, &mpDir->x, &work);
        RPGolUtlVec::Normalize(mpDir->x, &mpDir->x);
        nw4r::math::VEC3Cross(&work, &mRollAxis, &mpDir->y);
        nw4r::math::VEC3Add(&mpDir->y, &mpDir->y, &work);
        nw4r::math::VEC3Scale(&work, &GetDir().x, Dot(mpDir->y, GetDir().x));
        nw4r::math::VEC3Sub(&work, &mpDir->y, &work);
        RPGolUtlVec::Normalize(work, &mpDir->y);
        nw4r::math::VEC3Cross(&mpDir->z, &mpDir->x, &mpDir->y);
        nw4r::math::VEC3Scale(&mRollAxis, &mRollAxis, 0.998f);
    }

    // Rest: stop the ball after it hardly moved for more than 20 steps. Where
    // it cannot stay, push it down the slope instead
    f32 limit = mAttr == RPGolKColManager::EAttribute_Target ? 0.05f : 0.0015f;
    if (!IsFlyingImpl() && LenSq(*mpPos - mPrevPos) < limit * limit) {
        mRestCount++;
    } else {
        mRestCount = 0;
    }

    if (mRestCount > 20) {
        if (1 << mAttr & RPGolKColManager::MASK_BALL_REST) {
            StopImpl(last);
        } else {
            mRestCount = 0;
            mVelocity.Set(mNormal.x, 0.0f, mNormal.z);
            RPGolUtlVec::SetLength(mVelocity, &mVelocity, 0.02f);
        }
    }

    if (mStep > MAX_STEP) {
        StopImpl(last);
    }

    // Rumble just before the ball falls into the cup
    if ((!mIsSimulated || last) && mCupInFrame > 0 &&
        mFrame == mCupInFrame - 5) {
        mpRumble->Start(RPGolPlayerManager::GetInstance()
                            ->GetCurrentPlayer()
                            ->GetController());
    }

    mPrevPos = *mpPos;
}

/**
 * @brief Lets the ball bounce off trunks, and slows it down in leaves
 * @details Leaves slow a ball of at most 0.8 units per step down in only 12 of
 * 60 steps.
 */
void RPGolBall::HitTree(BOOL last) {
    RPGolVec3 normal;
    f32 depth;
    int hit = RPGolFieldManager::GetInstance()->TestHitTree(
        *mpPos, &normal, &depth, BALL_RADIUS);
    if (hit == RPGolTree::EHit_None) {
        return;
    }

    if (hit == RPGolTree::EHit_Trunk) {
        if ((!mIsSimulated || last) && mSpeed > 0.1f) {
            mpSound->startSound(static_cast<unsigned int>(SE_TR_BallHitTree),
                                0);
        }
        Reflect(normal, TRUE, depth, 0.5f, 0.5f);
    } else if (mSpeed > 0.8f || mStep % 60 < 12) {
        if ((!mIsSimulated || last) && mIsLeafReady) {
            mpSound->startSound(static_cast<unsigned int>(SE_TR_BallInForest),
                                0);
            if (hit == RPGolTree::EHit_Sphere) {
                RPGolEffect effect("Gol_tree_leaf", *mpPos);
            }
            if (hit == RPGolTree::EHit_Cone) {
                RPGolEffect effect("Gol_tree_conifer", *mpPos);
            }
            mIsLeafReady = false;
        }
        nw4r::math::VEC3Scale(&mVelocity, &mVelocity, 0.98f);
    }
}

/**
 * @brief Moves the ball out of an object, and lets it bounce off
 * @details The impact is the speed into the object. The ball leaves at the
 * speed impact * bounce, and slides along the surface at most at
 * impact * friction. It loses all spin.
 *
 * A ball that already moves away has a negative impact. It keeps its speed
 * along the normal, but its direction along the surface turns around.
 *
 * @param normal Direction out of the object
 * @param flat Whether the ball bounces off a vertical surface
 * @param depth Distance to move the ball along the normal
 * @param bounce Factor for the speed along the normal
 * @param friction Factor for the speed along the surface
 */
void RPGolBall::Reflect(RPGolVec3 normal, BOOL flat, f32 depth, f32 bounce,
                        f32 friction) {
    mpPos->AddScaled(normal, depth);

    if (flat) {
        normal.y = 0.0f;
        RPGolUtlVec::Normalize(normal, &normal);
    }

    RPGolVec3 along;
    RPGolVec3 across;
    f32 impact = -Split(mVelocity, normal, &along, &across);

    // Roll without sliding: the speed divided by the radius
    RPGolVec3 axis;
    nw4r::math::VEC3Cross(&axis, &normal, &across);
    axis *= 2.0f;
    f32 t = RPGolUtlInline::Clamp(
        RPGolUtlInline::Map(ROLL_RATE_MIN, 1.0f, 0.0f, ROLL_IMPACT_MAX, impact),
        ROLL_RATE_MIN, 1.0f);
    nw4r::math::VEC3Lerp(&mRollAxis, &mRollAxis, &axis, t);

    if (impact > 0.0f) {
        nw4r::math::VEC3Scale(&along, &along, -bounce);
    }

    f32 maxLen = impact * friction;
    f32 len = nw4r::math::VEC3Len(&across);
    if (maxLen < len) {
        nw4r::math::VEC3Scale(&across, &across, maxLen / len);
    }

    mSpin = 0.0f;
    mSideSpin = 0.0f;
    mVelocity = across;
    nw4r::math::VEC3Add(&mVelocity, &mVelocity, &along);
}

/**
 * @brief Lets the ball bounce off the pole of the pin
 */
void RPGolBall::HitPole(BOOL last) {
    RPGolVec3 normal;
    f32 depth;
    if (RPGolFieldManager::GetInstance()->TestHitPole(*mpPos, &normal, &depth,
                                                      BALL_RADIUS)) {
        if ((!mIsSimulated || last) && mSpeed > 0.1f) {
            mpSound->startSound(static_cast<unsigned int>(SE_TR_FLAG_POLE_HIT),
                                0);
            if (IsStrokeMode()) {
                RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->StartSe(
                    RPGolPlayer::ESe_Admire);
            }
        }

        // MATCH: Not used, but without it the function has a smaller frame.
        RPGolVec3 along;
        f32 dot = nw4r::math::VEC3Dot(&mVelocity, &normal);
        f32 impact = -dot;
        nw4r::math::VEC3Scale(&along, &normal, dot);
        f32 friction = RPGolUtlInline::Clamp(
            RPGolUtlInline::MapBias(0.3f, 0.001f, 0.3f, 0.5f, 0.0f, impact),
            0.001f, 0.3f);
        Reflect(normal, TRUE, depth, 0.7f, friction);
    }
}

/**
 * @brief Slows the ball down in the flag of the pin, and pulls it to the pole
 *
 * @return Whether the ball flies into the flag
 */
BOOL RPGolBall::HitFlag(BOOL last) {
    BOOL hit = FALSE;

    RPGolVec3 normal;
    f32 depth;
    // The depth is the distance to the cloth, and negative inside it
    if (RPGolFieldManager::GetInstance()->TestHitFlag(*mpPos, &normal, &depth,
                                                      BALL_RADIUS)) {
        RPGolVec3 along;
        RPGolVec3 across;
        f32 impact = -Split(mVelocity, normal, &along, &across);
        if (impact < 0.0f) {
            return FALSE;
        }

        if (!mIsSimulated || last) {
            if (!mIsFlagSoundPlayed) {
                mIsFlagSoundPlayed = true;
                RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_FlagHit);
            }
            if (IsStrokeMode()) {
                RPGolPlayerManager::GetInstance()
                    ->GetCurrentPlayer()
                    ->RequestSe(RPGolPlayer::ESe_Admire);
            }
        }

        // Slow speed towards the pole
        RPGolVec2 dir;
        RPGolMath::SubXZ(&dir, *mpPos,
                         RPGolFieldManager::GetInstance()->GetPinPos());
        RPGolMath::Normalize(&dir);
        dir.x *= 0.013f;
        dir.y *= 0.013f;

        // Come closer to the cloth by at most half of the distance
        if (depth < 0.0f) {
            mpPos->AddScaled(normal, -depth);
        }
        depth = nw4r::ut::Max(depth, 0.0f);
        RPGolUtlVec::SetLength(along, &along,
                               nw4r::ut::Min(impact, depth / 2.0f));

        // The ball quickly stops rising, and then slides down
        f32 rate = mVelocity.y > 0.0f ? 0.1f : 0.98f;
        across.y *= rate;
        across.x = Lerp(0.9f, across.x, dir.x);
        across.z = Lerp(0.9f, across.z, dir.y);

        mVelocity = along;
        nw4r::math::VEC3Add(&mVelocity, &mVelocity, &across);
        if (mVelocity.y < -0.15f) {
            mVelocity.y *= 0.95f;
        }
        if (mVelocity.y < -0.05f && (!mIsSimulated || last)) {
            RPGolFieldManager::GetInstance()->AddPinShake(0.035f);
        }

        hit = TRUE;
    }

    return hit;
}

/**
 * @brief Tests the ball against the ground, and lets it bounce, roll or sink
 * @details This also detects water, valleys and out of bounds. It starts the
 * sounds and the effects of a bounce, and records the contact of this step.
 *
 * @param target Whether the ball touches a target in this step
 */
void RPGolBall::HitGround(BOOL target, BOOL last) {
    RPGolKColManager* pKCol = RPGolKColManager::GetInstance();
    int count = 0;
    u16 maxAttr = RPGolKColManager::EAttribute_None;
    if (target) {
        maxAttr = RPGolKColManager::EAttribute_Target;
    }

    VecRange normals;
    VecRange pushes;
    VecRange vels;
    FloatRange impacts;
    RPGolVec3 push;
    RPGolVec3 along;
    RPGolVec3 across;
    RPGolVec3 normal;

    pKCol->StartBlock(*mpPos, BALL_RADIUS);

    RPGolVec3 axis(0.0f, 0.0f, 0.0f);
    f32 impactSum = 0.0f;
    f32 impactTop = 0.0f;
    f32 depth;
    u16 attr;
    // Collect the push and the change of the velocity from each prism that the
    // ball touches
    while (TRUE) {
        if (!pKCol->Next(&depth, &normal, &attr, TRUE)) {
            break;
        }
        if (attr == RPGolKColManager::EAttribute_None) {
            continue;
        }

        // The ball passes through water, valleys and a few other attributes
        if (!(1 << attr & RPGolKColManager::MASK_BALL_HIT)) {
            switch (attr) {
            case RPGolKColManager::EAttribute_Water: {
                if (mState != EState_Normal) {
                    break;
                }
                mState = EState_Water;
                if (!mIsSimulated || last) {
                    StartSplash(*mpPos);
                    PlayBound(RPGolKColManager::EAttribute_Water, last, mSpeed);
                }
                break;
            }
            case RPGolKColManager::EAttribute_Valley: {
                if (mState != EState_Normal) {
                    break;
                }
                mState = EState_Valley;
                PlayBound(RPGolKColManager::EAttribute_Valley, last, mSpeed);
                break;
            }
            }
            continue;
        }

        // A ball that flies up fast does not count as on the ground
        count++;
        if (mVelocity.y < 0.25f && attr > maxAttr) {
            maxAttr = attr;
        }

        normals.Add(normal);
        nw4r::math::VEC3Scale(&push, &normal, depth);
        pushes.Add(push);

        f32 impact = -Split(mVelocity, normal, &along, &across);
        // The ball already moves away
        if (impact < 0.0f) {
            continue;
        }

        impacts.Add(impact);

        RPGolVec3 cross;
        nw4r::math::VEC3Cross(&cross, &normal, &across);
        axis += cross * impact;
        impactSum += impact;
        if (impact > impactTop) {
            impactTop = impact;
        }

        f32 friction = sFriction[attr];
        f32 bounce = sBounce[attr];
        // An iron shot loses more speed if its first bounce is on the green
        if (!mIsBounced &&
            RPGolClubManager::GetInstance()->GetClubType() ==
                RPGolClubManager::EClub_IR &&
            (attr == RPGolKColManager::EAttribute_Green ||
             attr == RPGolKColManager::EAttribute_GreenEdge)) {
            friction = 0.48f;
            bounce = 0.5f;
        }

        f32 loss = impact * friction;
        f32 len = nw4r::math::VEC3Len(&across);
        if (loss < len) {
            nw4r::math::VEC3Scale(&across, &across, loss / len);
        }

        nw4r::math::VEC3Scale(&push, &along, -(1.0f + bounce));
        // The edge of the cup does not throw the ball up high
        if (attr == RPGolKColManager::EAttribute_CupSide) {
            push.y = nw4r::ut::Min(push.y, 0.1f);
        }
        nw4r::math::VEC3Sub(&push, &push, &across);
        vels.Add(push);
        mSpin = 0.0f;
        mSideSpin = 0.0f;
    }

    nw4r::math::VEC3Add(mpPos, mpPos, &pushes.min);
    nw4r::math::VEC3Add(mpPos, mpPos, &pushes.max);
    nw4r::math::VEC3Add(&mVelocity, &mVelocity, &vels.min);
    nw4r::math::VEC3Add(&mVelocity, &mVelocity, &vels.max);

    // Roll without sliding: the mean of the contacts, divided by the radius
    if (impactSum > 0.0f) {
        axis *= 1.0f / (impactSum / 2.0f);
        f32 t = RPGolUtlInline::Clamp(
            RPGolUtlInline::Map(ROLL_RATE_MIN, 1.0f, 0.0f, ROLL_IMPACT_MAX,
                                impactTop),
            ROLL_RATE_MIN, 1.0f);
        nw4r::math::VEC3Lerp(&mRollAxis, &mRollAxis, &axis, t);
    }

    // Sink slowly
    if (mState == EState_Water) {
        mVelocity.x *= 0.96f;
        mVelocity.y *= 0.97f;
        mVelocity.z *= 0.96f;
    }

    // Sound and effect of the bounce
    if (count > 0) {
        if (count > 1) {
            nw4r::math::VEC3Add(&normal, &normals.min, &normals.max);
            if (RPGolUtlVec::Normalize(normal, &normal) == 0.0f) {
                normal = RPGolUtlVec::Y;
            }
        }

        mIsBounced = true;
        f32 impact = impacts.GetSum();
        PlayBound(maxAttr, last, impact);

        if ((!mIsSimulated || last) && impact > 0.05f &&
            mState != EState_Water) {
            // @bug This also skips the contact and the look at the ground
            // below. A simulated step without effects does not return here, so
            // the predicted path can differ from the real one.
            if (mFrame < 15) {
                return;
            }

            f32 t = RPGolUtlInline::Clamp(
                RPGolUtlInline::Map(0.0f, 1.0f, 0.05f, 0.5f, impact), 0.0f,
                1.0f);
            switch (maxAttr) {
            case RPGolKColManager::EAttribute_Cliff: {
                RPGolEffect effect("Gol_rock_bound", *mpPos, normal);
                break;
            }
            case RPGolKColManager::EAttribute_Fairway: {
                RPGolEffect effect("Gol_fairway_bound", *mpPos, normal, 0.5f);
                effect.setLife(Lerp(t, 35.0f, 45.0f));
                effect.setEmitRatio(Lerp(t, 5.0f, 15.0f));
                effect.setPowerSpecDir(Lerp(t, 0.1f, 0.3f));
                effect.setPowerRadiationDir(Lerp(t, 0.2f, 0.4f));
                break;
            }
            case RPGolKColManager::EAttribute_Rough:
            case RPGolKColManager::EAttribute_OB: {
                RPGolEffect effect("Gol_rough_bound", *mpPos, normal, 0.5f);
                effect.setLife(Lerp(t, 35.0f, 45.0f));
                effect.setEmitRatio(Lerp(t, 5.0f, 15.0f));
                effect.setPowerSpecDir(Lerp(t, 0.1f, 0.3f));
                effect.setPowerRadiationDir(Lerp(t, 0.2f, 0.4f));
                break;
            }
            case RPGolKColManager::EAttribute_Bunker:
            case RPGolKColManager::EAttribute_SandOB: {
                if (mState != EState_Water) {
                    nw4r::math::VEC2 scale(Lerp(t, 0.8f, 1.0f),
                                           Lerp(t, 0.6f, 0.8f));
                    RPGolEffect effect("Gol_bunker_fall", *mpPos, normal, 0.5f);
                    effect.setPowerSpecDir(Lerp(t, 0.25f, 0.5f));
                    effect.setPowerRadiationDir(Lerp(t, 0.2f, 0.4f));
                    effect.setEmitEmitDiv(Lerp(t, 3.0f, 8.0f));
                    effect.setParticleScale(scale);
                }
                break;
            }
            }
        }
    } else {
        normal.x = 0.0f;
        normal.y = 1.0f;
        normal.z = 0.0f;
    }

    // The ball fell off the course
    if (mState == EState_Normal &&
        mpPos->y < RPGolKColManager::GetInstance()->GetMinHeight() - 100.0f) {
        maxAttr = RPGolKColManager::EAttribute_OB;
        Stop();
    }

    mContacts.Push(Contact(maxAttr, normal));

    // Look at the ground below the ball, also while it flies
    if (mState == EState_Normal) {
        RPGolVec2 xz;
        RPGolMath::GetXZ(&xz, *mpPos);
        RPGolVec3 ground;
        u16 groundAttr;
        u32 attrMask;
        if (pKCol->FindGround(xz, &ground, NULL, &groundAttr, &attrMask)) {
            if (attrMask & 1 << RPGolKColManager::EAttribute_OB2) {
                mState = EState_OB;
            }
            if (groundAttr != RPGolKColManager::EAttribute_Water &&
                groundAttr != RPGolKColManager::EAttribute_Cliff) {
                mGroundPos = ground;
            }
        }
    } else {
        mStateCount++;
    }
}

/**
 * @brief Draws the shadow volume of the ball, a cone that points down
 * @details The back faces add and the front faces subtract, where they are
 * behind the scene. The ground inside the cone is left over.
 */
void RPGolBall::DrawShadow() {
    nw4r::math::MTX34 mtx;
    RPGolUtlMtx2::MakeFlipMtx(*mpPos, &mtx, 500.0f, 1.0f);

    EGG::DrawGX::BeginDrawCornY();
    GXSetZMode(GX_TRUE, GX_GEQUAL, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_NOOP);
    GXSetCullMode(GX_CULL_FRONT);
    EGG::DrawGX::DrawCornY(EGG::DrawGX::CIRCLE_32, mtx);

    GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ONE, GX_BL_ONE, GX_LO_NOOP);
    GXSetCullMode(GX_CULL_BACK);
    EGG::DrawGX::DrawCornY(EGG::DrawGX::CIRCLE_32, mtx);
}

f32 RPGolBall::GetRadius() {
    return BALL_RADIUS;
}

/**
 * @brief Gets the depth that sets the size of the ball on the screen
 *
 * @see CalcModel
 */
f32 RPGolBall::GetScaleDepth() {
    return 200.0f;
}

/**
 * @brief Tests whether the ball does not touch the ground
 * @details The first two frames of a shot always count as flying, and a ball in
 * the water never does.
 */
BOOL RPGolBall::IsFlying() const {
    BOOL flying = FALSE;
    if ((mStep < 8 || mAttr == RPGolKColManager::EAttribute_None) &&
        mState != EState_Water) {
        flying = TRUE;
    }
    return flying;
}

/**
 * @brief Shoots the ball with the club and the direction of the current player
 */
void RPGolBall::ShootSwing(f32 power, RPGolSwing* pSwing) {
    RPGolVec3 vel;
    f32 spin;
    RPGolPlayer* pPlayer =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer();
    RPGolClubManager::GetInstance()->GetClub()->Shoot(
        power, pPlayer->mShotDir, pPlayer->mGroundAttr, &vel, &spin);
    Shoot(vel, pSwing, spin, 0.0f);
}

/**
 * @brief Stops the ball, unless the swing still changes the current shot
 */
void RPGolBall::Stop() {
    StopImpl(FALSE);
}

// MATCH: Without this helper, the registers of the pin position are swapped.
static inline const RPGolVec3& GetPinPos() {
    return RPGolFieldManager::GetInstance()->GetPinPos();
}

/**
 * @brief Finds the place of the next shot after the ball fell into water
 * @details The search starts at the last ground that the ball passed over, and
 * moves straight away from the pin in steps of 15 units. It needs three good
 * points in a row, and takes the middle one.
 *
 * @param[out] pPos Position on the ground, or NULL
 * @param[out] pAttr Ground attribute, or NULL
 * @return Whether there is such a place. Out of bounds ends the search, and the
 * place must not be farther from the pin than the start of the shot
 */
BOOL RPGolBall::FindDropPos(RPGolVec3* pPos, u16* pAttr) const {
    const RPGolVec3& rCup = GetPinPos();

    RPGolVec2 dir;
    RPGolMath::SubXZ(&dir, rCup, mGroundPos);
    RPGolVec3 pos(mGroundPos);
    RPGolMath::Normalize(&dir);

    spFlagRing->Fill(false);
    RPGolKColManager* pKCol = RPGolKColManager::GetInstance();

    while (!spFlagRing->GetLast(0) || !spFlagRing->GetLast(1) ||
           !spFlagRing->GetLast(2)) {
        AddXZ(&pos, dir, 15.0f);

        RPGolVec2 xz;
        RPGolMath::GetXZ(&xz, pos);
        u16 attr;
        if (pKCol->FindGround(xz, &pos, NULL, &attr, NULL)) {
            spPosRing->Push(pos);
            spFlagRing->Push(1 << attr &
                             (1 << RPGolKColManager::EAttribute_Fairway |
                              1 << RPGolKColManager::EAttribute_Rough |
                              1 << RPGolKColManager::EAttribute_Green |
                              1 << RPGolKColManager::EAttribute_GreenEdge |
                              1 << RPGolKColManager::EAttribute_Tee));
            spAttrRing->Push(attr);
            if (1 << attr & (1 << RPGolKColManager::EAttribute_OB |
                             1 << RPGolKColManager::EAttribute_OB2 |
                             1 << RPGolKColManager::EAttribute_SandOB)) {
                return FALSE;
            }
        } else {
            return FALSE;
        }
    }

    const RPGolVec3& rPos = spPosRing->GetLast(1);
    if (nw4r::math::VEC3DistSq(
            &RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mBallPos,
            &rCup) < nw4r::math::VEC3DistSq(&rPos, &rCup)) {
        return FALSE;
    }

    if (pPos != NULL) {
        *pPos = rPos;
    }
    if (pAttr != NULL) {
        *pAttr = spAttrRing->GetLast(1);
    }
    return TRUE;
}

/**
 * @brief Moves the tail with the ball, and keeps the tee effect at the start of
 * the shot
 */
void RPGolBall::CalcEffect() {
    if (!mIsSimulated) {
        RPGolVec3 pos(
            RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mBallPos);
        pos.y += 0.15f;
        mpTail->setPos(*mpPos);
        mpTeeSet->setPos(pos);
        mpTail->update();
        mpTeeSet->update();
    }
}

/**
 * @brief Moves a ball that stopped on a target with the target
 */
void RPGolBall::FollowTarget() {
    RPGolFieldManager::GetInstance()->GetTargetWorldPos(mTarget, mTargetPos,
                                                        mpPos);
}

BOOL RPGolBall::IsTimeUp() const {
    return mStep > MAX_STEP;
}

/**
 * @brief Holds the sound of the rolling ball, louder at a higher speed
 */
void RPGolBall::CalcSound() {
    if (mIsMoving && !IsFlying()) {
        f32 volume = RPGolUtlInline::Clamp(
            RPGolUtlInline::Map(0.0f, 1.0f, 0.0f, 0.5f, mSpeed), 0.0f, 1.0f);
        mpSound->HoldRoll(mAttr, volume);
    }
    mpSound->set3DPosition(*mpPos);
}

/**
 * @brief Plays the sound of a bounce
 * @details The bottom of the cup sounds once in each shot. All other ground but
 * the side of the cup is silent in the first 15 frames and at a low speed. In
 * water the bounces are silent once mStateCount reaches 20.
 *
 * @param attr Ground attribute
 * @param speed Speed of the hit, for the volume
 */
void RPGolBall::PlayBound(u16 attr, BOOL last, f32 speed) {
    if (mIsSimulated && !last) {
        return;
    }

    if (attr == RPGolKColManager::EAttribute_Cup) {
        if (!mIsCupSoundPlayed) {
            mIsCupSoundPlayed = true;
            mpSound->StartBound(RPGolKColManager::EAttribute_Cup, 1.0f);
        }
    } else if (attr == RPGolKColManager::EAttribute_CupSide) {
        f32 volume = RPGolTreeClamp(
            RPGolUtlInline::Map(0.0f, 1.0f, 0.01f, 0.1f, speed), 0.0f, 1.0f);
        mpSound->StartBound(attr, volume);
    } else if (speed > 0.05f && mFrame >= 15) {
        f32 volume = RPGolTreeClamp(
            RPGolUtlInline::Map(0.0f, 1.0f, 0.05f, 0.5f, speed), 0.0f, 1.0f);
        if (mState == EState_Water) {
            mStateCount++;
            if (mStateCount >= 20) {
                return;
            }
        }
        mpSound->StartBound(attr, volume);
    }
}

BOOL RPGolBall::IsInCup() const {
    return IsInCupImpl(mAttr, mpPos->y);
}

BOOL RPGolBall::IsEndInCup() const {
    return IsInCupImpl(mEndAttr, mEndPos.y);
}

/**
 * @brief Tests whether the ball touches the green or the cup
 */
bool RPGolBall::IsOnGreen() const {
    return IsGreenAttr(mAttr);
}

BOOL RPGolBall::IsOnTee() const {
    return mAttr == RPGolKColManager::EAttribute_Tee;
}

f32 RPGolBall::GetCupDistance() const {
    const RPGolVec3& rPos = *mpPos;
    const RPGolVec3& rCup = RPGolFieldManager::GetInstance()->GetPinPos();
    RPGolVec2 diff(rPos.x - rCup.x, rPos.z - rCup.z);
    return nw4r::math::FSqrt(diff.LenSq());
}

void RPGolBall::HideTee() {
    mpTeeSet->forceKill();
}
