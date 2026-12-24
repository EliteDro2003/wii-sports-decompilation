#include <Pack/RPSports/RPBsbScene/RPBsbPitcher.h>

#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCtrl.h>
#include <Pack/RPSports/RPBsbScene/RPBsbModelAnm.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSound3DActor.h>
#include <Pack/RPUtility/RPUtlKokeshi.h>
#include <Pack/RPUtility/RPUtlMath.h>

// NOTE: The names of the static variables are guesses.

enum {
    ANM_PITCH, //!< Overhand
    ANM_PITCH_SIDE,
    ANM_WAIT,

    ANM_MAX
};

static const char* sAnmNames[ANM_MAX] = {"bbl_p_pitch1R", "bbl_p_pitch2R",
                                         "bbl_p_waitR"};

/**
 * @brief IDs for RPBsbSound3DActor (rp_Bsb_sound.h)
 * @details The sounds are started in pairs.
 */
enum ESound {
    ESound_WindUp0 = 2,  //!< SE_TR_Furikaburi
    ESound_WindUp1 = 3,  //!< SE_TR_Furikaburi_TVSP
    ESound_Release0 = 8, //!< SE_TR_Straight
    ESound_Release1 = 9, //!< SE_TR_Straight_TVSP
};

//! Only for unk478, which is never read
static f32 sPitchTime = 4.3f;
//! Frames in which the wait animation changes into the pitch
static f32 sPitchBlend = 5.0f;
//! Animation frames of the release
static f32 sReleaseFrame = 79.0f;
static f32 sReleaseFrameSide = 83.0f;
//! Default for mFollowTime
static f32 sFollowTime = 80.0f;
static f32 sSweatSize = 2.0f;
//! Animation frame of the first sounds
static f32 sSwingFrame = 68.0f;
//! Animation frame from which on the ball is visible
static f32 sShowBallFrame = 43.0f;
//! Emission of the sweat when he starts to get tired, and at the most
static f32 sSweatRatioMin = 0.06f;
static f32 sSweatRatioMax = 0.35f;
//! Default for mStartFrame
static f32 sPitchStartFrame = 0.0f;

// The first three are not used
static RPUtlVec3 sUnused0(1.0f, 0.0f, 1.0f);
static RPUtlVec3 sUnused1(3.5f, 3.5f, 3.5f);
static RPUtlVec3 sUnused2(0.0f, 11.0f, 0.0f);
//! Position of the ball in the hand
static RPUtlVec3 sBallOffset(0.875f, 0.0f, 0.25f);

static inline void SetColumn(nw4r::math::MTX34* pMtx, int col,
                             const nw4r::math::VEC3& rVec) {
    pMtx->m[0][col] = rVec.x;
    pMtx->m[1][col] = rVec.y;
    pMtx->m[2][col] = rVec.z;
}

static inline void CalcModel(RPGrpModel* pModel,
                             const nw4r::math::MTX34& rMtx) {
    if (pModel->GetScnObj() != NULL) {
        pModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &rMtx);
    }

    pModel->Calc();
}

RPBsbPitcher::RPBsbPitcher()
    : mIsPitching(true),
      unk478(0.0f),
      mIsPitchStarted(false),
      mIsReleased(false),
      mStartFrame(sPitchStartFrame),
      mFollowTime(sFollowTime),
      mpSweatEffect(NULL) {
    mWaitState.Set(this, &RPBsbPitcher::EnterWait, &RPBsbPitcher::CalcWait);
    mPitchState.Set(this, &RPBsbPitcher::EnterPitch, &RPBsbPitcher::CalcPitch);
    mFollowState.Set(this, &RPBsbPitcher::EnterFollow,
                     &RPBsbPitcher::CalcFollow);
}

RPBsbPitcher::~RPBsbPitcher() {}

/**
 * @brief Creates the Mii, the glove and the effects
 */
void RPBsbPitcher::LoadResource() {
    RPBsbAvatar::LoadResource();

    RPSysKokeshiGenInfo info;
    SetupGenInfo(&info);
    info.SetBodyType(3);
    info.SetHandType(1);
    info.SetResolution(RFLResolution_128M);
    info.SetExpressionFlag(RFLExpFlag_Normal | RFLExpFlag_Blink);
    mpKokeshi = new RPUtlKokeshi(&info);
    CreateFaceChanger();

    mpGlove = new RPBsbGlove();
    mpShockEffect = new RPSysEffect("Bsb_error_shock", 0, 0);
    mpDelayedShock = new RPBsbDelayedEffect(mpShockEffect);
    mpSweatEffect = new RPSysEffect("Bsb_sweat01", 0, 0);
}

/**
 * @brief Loads the models and the animations of the body
 */
void RPBsbPitcher::Create() {
    RPSysKokeshiOverloadInfo info;
    SetupOverloadInfo(&info);
    mpKokeshi->Load(&info);
    mpKokeshi->CreateBoundingInfo();
    LoadGlove();

    mBodyJoint = mpModelAnm->GetJointIndex("chest");
    mLeftWristJoint = mpModelAnm->GetJointIndex("wrist_l");
    mRightWristJoint = mpModelAnm->GetJointIndex("wrist_r");

    mpKokeshi->GetBodyModel()->GetModelAnm()->CreateBuffer(
        RPGrpModelAnm::Anm_Chr, ANM_MAX);

    RPGrpHandle handle = LoadAnm();
    RegistAnm(ANM_PITCH, sAnmNames[ANM_PITCH], handle);
    RegistAnm(ANM_PITCH_SIDE, sAnmNames[ANM_PITCH_SIDE], handle);
    RegistAnm(ANM_WAIT, sAnmNames[ANM_WAIT], handle);
}

/**
 * @brief Goes back to the start, without a pitch
 */
void RPBsbPitcher::Reset() {
    RPBsbFielder::Reset();
    RPUtlBaseSequence::Reset();

    unk478 = sPitchTime;
    mStateTimer = 0.0f;
    unk494 = -1.0f;
    mIsCollidable = false;
    mIsPitchStarted = false;
    mIsReleased = false;
    mIsPitching = true;
    mIsSideThrow = false;
}

void RPBsbPitcher::StartWait() {
    SetNextState(&mWaitState);
}

/**
 * @brief Moves the pitcher to mHomePos
 * @details Not used. Only RPBsbFielderManager calls it, and that has only
 * normal fielders.
 */
void RPBsbPitcher::StartReady() {
    SetPos(mHomePos);
    mIsCollidable = false;
}

/**
 * @brief Removes the sweat at once
 */
void RPBsbPitcher::ResetSweat() {
    if (mIsCpuTeam) {
        mpSweatEffect->forceKill();
    }
}

/**
 * @brief Starts to throw the ball
 * @details The pitcher owns the ball until the release. Its model is hidden
 * until sShowBallFrame.
 *
 * @param isSideThrow Whether to throw from the side
 */
void RPBsbPitcher::StartPitch(bool isSideThrow) {
    mIsSideThrow = isSideThrow;

    RPBsbBallPhysics* pPhysics = mpBall->mpPhysics;
    pPhysics->SetOwner(mPlayerNo);

    // CalcHeldBall moves it to the hand in the next Move
    RPUtlVec3 pos = GetPos();
    static RPUtlVec3 offset(6.7f, 9.2f, 4.1f);
    pPhysics->SetPos(pos + offset);

    mpBall->mIsModelVisible = false;
    SetNextState(&mPitchState);
    unk478 = sPitchTime;
}

/**
 * @brief Runs the current state, poses the body and moves the held ball
 * @details mIsPitching is never false, so the pitcher does not move like a
 * normal fielder.
 *
 * @param step Time in frames
 */
void RPBsbPitcher::Move(f32 step) {
    if (mIsPitching) {
        mTimeStep = step;
        RPBsbAvatar::Move(step);

        mIsPitchStarted = false;
        mIsReleased = false;
        Calc();
        CalcLookRatio(step);

        static RPUtlVec3 scale(1.0f, 1.0f, 1.0f);
        SetModelMtx(scale, mMtx);
        CalcAnm(step);
        CalcGloveMtx(step);
        CalcHeldBall(1.0f);
    } else {
        RPBsbFielder::Move(step);
    }
}

/**
 * @brief Poses the head and the hand, and draws the models and the effects
 * @details The pitcher of a CPU team sweats more, the more tired he is.
 */
void RPBsbPitcher::CalcFace() {
    RPBsbAvatar::CalcFace();
    CalcLookPos();
    CalcParts();
    CalcGlove();

    if (mIsVisible) {
        mpGlove->Draw();
        EntryBody();
        EntryRightHand();
    }

    mpShockEffect->setMtx(mHeadMtx);
    mpShockEffect->update();

    if (mIsCpuTeam) {
        SetSweatVisible(mIsVisible);

        f32 sweat = mpCtrl->GetSweat();
        f32 range = sSweatRatioMax;
        f32 min = sSweatRatioMin;
        range -= min;
        f32 ratio = min + sweat * range;
        nw4r::math::VEC2 size(sSweatSize, sSweatSize);
        mpSweatEffect->setParticleScale(size);
        mpSweatEffect->setEmitRatio(ratio);
        mpSweatEffect->setMtx(mHeadMtx);
        mpSweatEffect->update();
    }

    mpSound3D->set3DPosition(GetPos());
}

void RPBsbPitcher::DrawShadow() {}

bool RPBsbPitcher::HasCaught() {
    return false;
}

bool RPBsbPitcher::IsJumping() {
    return false;
}

bool RPBsbPitcher::IsDiving() {
    return false;
}

bool RPBsbPitcher::IsDropping() {
    return false;
}

bool RPBsbPitcher::IsDropping2() {
    return false;
}

/**
 * @brief Tests whether the pitcher waits for the next pitch
 * @details Not used, for the same reason as StartReady
 */
bool RPBsbPitcher::IsWaiting() {
    return IsCurrentState(&mWaitState);
}

void RPBsbPitcher::CalcInit() {
    SetNextState(&mWaitState);
}

void RPBsbPitcher::EnterWait() {
    static f32 sBlend = 20.0f;

    mIsLooking = false;
    mpModelAnm->mRate = 1.0f;
    mpModelAnm->StartAuto(ANM_WAIT, sBlend, 0.0f);

    if (mIsCpuTeam && mpCtrl->GetSweat() > 0.0f) {
        mpSweatEffect->create();
    }
}

void RPBsbPitcher::CalcWait() {}

void RPBsbPitcher::EnterPitch() {
    mIsPitchStarted = true;
    mStateStep = 0;

    if (mIsSideThrow) {
        mpModelAnm->StartBlend(ANM_PITCH_SIDE, sPitchBlend, mStartFrame);
    } else {
        mpModelAnm->StartBlend(ANM_PITCH, sPitchBlend, mStartFrame);
    }
}

/**
 * @brief Shows the ball, plays the sounds and releases the ball
 * @details CalcHeldBall lets go of the ball in the same Move.
 */
void RPBsbPitcher::CalcPitch() {
    f32 frame = mpModelAnm->mFrame;
    f32 releaseFrame = mIsSideThrow ? sReleaseFrameSide : sReleaseFrame;

    switch (mStateStep) {
    case 0:
        if (frame >= sShowBallFrame) {
            mpBall->mIsModelVisible = true;
        }

        if (frame >= sSwingFrame) {
            f32 volume = 1.0f;
            mpSound3D->StartPlayer(ESound_WindUp0, volume, mRemoteFlag);
            mpSound3D->StartPlayer(ESound_WindUp1, volume, mRemoteFlag);
            mStateStep++;
        }
        break;
    case 1:
        if (frame >= releaseFrame) {
            mIsReleased = true;

            f32 volume = mpBall->mpPhysics->GetSpeedRatio();
            mpSound3D->StartPlayer(ESound_Release0, volume, mRemoteFlag);
            mpSound3D->StartPlayer(ESound_Release1, volume, mRemoteFlag);
            SetNextState(&mFollowState);
        }
        break;
    }
}

void RPBsbPitcher::EnterFollow() {
    mIsLooking = true;
    mStateTimer = 0.0f;

    if (mIsCpuTeam) {
        mpSweatEffect->fade();
    }
}

void RPBsbPitcher::CalcFollow() {
    mStateTimer += mTimeStep;

    if (mStateTimer > mFollowTime) {
        SetNextState(&mWaitState);
    }
}

/**
 * @brief Keeps the ball in the right hand until the release
 *
 * @param step Not used
 */
void RPBsbPitcher::CalcHeldBall(f32 /* step */) {
    if (mpBall == NULL) {
        return;
    }

    RPBsbBallPhysics* pPhysics = mpBall->mpPhysics;
    if (pPhysics == NULL) {
        return;
    }

    if (!pPhysics->IsHeldBy(mPlayerNo)) {
        return;
    }

    RPUtlVec3 offset;
    offset = sBallOffset;

    nw4r::math::MTX34 hand;
    mpKokeshi->GetBodyModel()->GetWorldMtx(mRightWristJoint, &hand);

    EGG::Matrix34f mtx;
    RPUtlMath::Identity(&mtx);
    SetColumn(&mtx, 3, offset);
    PSMTXConcat(hand, mtx, mtx);
    MirrorMtx(&mtx, 2);
    PSMTXConcat(mtx, pPhysics->mHeldRotMtx, mtx);
    pPhysics->mMtx = mtx;

    if (mIsReleased) {
        pPhysics->mIsHeld = false;
        pPhysics->mOwner = -1;
    }
}

/**
 * @brief Looks at the ball while it is visible
 */
void RPBsbPitcher::CalcLookPos() {
    if (mpBall != NULL) {
        RPUtlVec3 pos = mpBall->mpPhysics->GetPos();

        if (mpBall->mIsVisible) {
            mLookPos = pos;
        }
    }
}

/**
 * @brief Poses the head and the right hand
 * @details The directions that limit the turn of the head come from joint 1 of
 * the body.
 */
void RPBsbPitcher::CalcParts() {
    EGG::Matrix34f head;
    mpKokeshi->GetHeadJointMtx(&head);

    nw4r::math::MTX34 neck;
    mpKokeshi->GetBodyModel()->GetWorldMtx(1, &neck);

    static RPUtlVec3 axes[4];
    for (int i = 0; i < 3; i++) {
        axes[i] = RPUtlMath::GetColumn(neck, i);
    }
    axes[3] = RPUtlMath::GetColumn(head, 3);

    nw4r::math::MTX34 base;
    SetColumn(&base, 0, axes[1]);
    SetColumn(&base, 1, axes[2]);
    SetColumn(&base, 2, axes[0]);
    SetColumn(&base, 3, axes[3]);
    GetHeadMtx(base, &head);

    CalcModel(mpKokeshi->GetHeadModel(), head);
    mHeadMtx = head;

    EGG::Matrix34f hand;
    mpKokeshi->GetRightHandJointMtx(&hand);
    MirrorMtx(&hand, 0);
    CalcModel(mpKokeshi->GetRightHand(), hand);
}

/**
 * @brief Puts the glove on the left wrist of the body animation
 *
 * @param step Not used
 */
void RPBsbPitcher::CalcGloveMtx(f32 /* step */) {
    mpKokeshi->GetBodyModel()->GetWorldMtx(mLeftWristJoint, &mGloveMtx);
    MirrorMtx(&mGloveMtx, 2);
}
