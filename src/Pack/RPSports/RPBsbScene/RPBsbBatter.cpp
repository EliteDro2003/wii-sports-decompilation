#include <Pack/RPSports/RPBsbScene/RPBsbBatter.h>

#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCtrl.h>
#include <Pack/RPSports/RPBsbScene/RPBsbModelAnm.h>
#include <Pack/RPSports/RPBsbScene/RPBsbPitcher.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSound3DActor.h>
#include <Pack/RPUtility/RPUtlKokeshi.h>
#include <Pack/RPUtility/RPUtlMath.h>

#include <math.h>

// NOTE: The names of the static variables are guesses.

enum {
    ANM_SWING,
    ANM_SWING_WAIT1, //!< Stands after the swing (Watch)
    ANM_SWING_WAIT2, //!< Goes back to the wait pose (Return)
    ANM_WAIT,
    ANM_BUNT,
    ANM_BUNT_WAIT,
    ANM_STANDBY, //!< Shared with the pitcher

    ANM_MAX
};

/**
 * @brief IDs for RPBsbSound3DActor
 * @details Most sounds are started in pairs. What the two sounds of a pair do
 * is unknown.
 */
enum ESound {
    ESound_Swing0 = 4,
    ESound_Swing1 = 5,
    ESound_JustHit0 = 6,
    ESound_JustHit1 = 7,
    ESound_JustHit2 = 10,
    ESound_JustHit3 = 11,
    ESound_Hit0 = 12,
    ESound_Hit1 = 13,
    ESound_HitBack0 = 14, //!< The ball goes backwards
    ESound_HitBack1 = 15,
    ESound_SwingEnd = 24, //!< At the end of the Swing state
};

/**
 * @brief Values of mStateStep in the Bunt state
 */
enum EBuntStep {
    EBuntStep_In,   //!< Moves the hand to the bunt pose
    EBuntStep_Hold, //!< Until the remote leaves the bunt pose
    EBuntStep_Out,  //!< Ends the bunt if the remote stays out of the pose
};

/**
 * @brief Values of mStateStep in the Follow state
 */
enum EFollowStep {
    EFollowStep_Aim, //!< The bat keeps the offset that meets the ball
    EFollowStep_End, //!< The offset goes away, then the state ends
};

/**
 * @brief Values of mStateStep in the Standby state
 */
enum EStandbyStep {
    EStandbyStep_Select, //!< Picks a place to look at
    EStandbyStep_Look,   //!< Looks at that place
    EStandbyStep_Delay,  //!< The camera went by, waits a moment
    EStandbyStep_Camera, //!< Looks at the camera
};

static const char* sBatFile = "model/G3D/bbl_Bat.brres";
static const char* sBatModel = "bbl_Bat";

static const char* sAnmNames[ANM_MAX] = {
    "bbl_b_swing1R", "bbl_b_swing_wait1R", "bbl_b_swing_wait2R", "bbl_b_waitR",
    "bbl_b_buntR",   "bbl_b_bunt_waitR",   "bbl_p_waitR"};

/**
 * @brief Matrix with the constructors that the table of the swing needs
 */
class RPBsbSwingMtx : public nw4r::math::MTX34 {
public:
    RPBsbSwingMtx(f32 value) {
        _00 = _01 = _02 = _03 = _10 = _11 = _12 = _13 = _20 = _21 = _22 = _23 =
            value;
    }

    // clang-format off
    RPBsbSwingMtx(f32 f00, f32 f01, f32 f02, f32 f03,
                  f32 f10, f32 f11, f32 f12, f32 f13,
                  f32 f20, f32 f21, f32 f22, f32 f23)
        : MTX34(f00, f01, f02, f03,
                f10, f11, f12, f13,
                f20, f21, f22, f23) {}
    // clang-format on
};

//! Uses other axes of the remote (guess: a test). Never set.
static bool sIsTestAcc;

static RPUtlVec3 sZero(0.0f, 0.0f, 0.0f);
//! Position of the bat in the hand
static RPUtlVec3 sHandOffset(0.875f, 0.0f, 0.25f);
//! Spin of a bunted ball
static RPUtlVec3 sBuntSpin(-12.0f, 0.0f, 12.0f);
//! Offset of the bat from the hand of the animation, in the wait and bunt poses
static RPUtlVec3 sBatPos(3.0f, 2.0f, 1.0f);
static nw4r::math::MTX34 sDebugMtx0;
static nw4r::math::MTX34 sDebugMtx1;
static nw4r::math::MTX34 sDebugMtx2;
//! Direction of the bat over the home base in the swing animation, for a
//! right-handed batter
static RPUtlVec3 sBatAxis(-1.0f, 0.0f, 1.0f);
static RPUtlVec3 sUnused0(0.0f, 0.0f, 0.0f);
static RPUtlVec3 sUnused1(0.0f, 0.0f, 0.0f);

//! Position and rotation from the joint of the hand to the bat
static EGG::Matrix34f sHandPosMtx;
static EGG::Matrix34f sHandRotMtx;

//! Part of the bat's speed that the ball gets, before all other factors
static f32 sHitScale = 0.48f;
//! Acceleration along the remote (Z) that starts a swing
static f32 sSwingAcc = 1.2f;
//! Distance from the hand to the part of the bat that can hit the ball
static f32 sGripLength = 1.0f;

// Places on the bat, from 0 (grip) to 1 (tip)
//! Hits below this are weaker by sWeakScale
static f32 sWeakRatio = 0.2f;
static f32 sWeakScale = 0.5f;
//! The best part of the bat, see GetHitPower
static f32 sSweetStart = 0.45f;
static f32 sSweetEnd = 0.85f;
//! The part that the swing brings to the ball
static f32 sTargetRatio = 0.68f;

//! Frames of the blend into the swing and the wait animation
static f32 sSwingBlend = 3.0f;
static f32 sWaitBlend = 10.0f;
//! Rotation of the bat in the hand, and of its model (radians)
static f32 sHandRotY = -1.0f;
static f32 sBatRotY = -1.5707964f;
//! Part of the way that mBatDir moves per frame
static f32 sBatDirSpeed = 0.1f;
//! Whether a hit stops the time for a moment
static bool sIsSlow = true;
//! Longest stop in frames
static f32 sSlowMax = 5.0f;
//! How far the bat moves with the remote, to the side and up or down
static f32 sSwayXZ = 0.75f;
static f32 sSwayY = 0.75f;
static f32 sBuntSwayY = 3.0f;
//! Part of the way that the bat moves per call in a bunt
static f32 sBatPosSpeed = 0.1f;
//! The batter follows a hit ball with the eyes from the first to the second
//! time (frames after the hit)
static f32 sLookStart = 10.0f;
static f32 sLookEnd = 200.0f;
//! Distance from which the batter looks at the pitch
static f32 sLookDistance = 150.0f;
//! X and Z distance from the home base to the plane of IsBehindPlate
static f32 sBehindOffset = 3.0f;
//! Speed of the swing animation
static f32 sSwingRate = 0.85f;
//! Part of the ball's speed that it keeps when it bounces off the bat
static f32 sBounce = 0.35f;
static f32 sBuntBounce = 1.9f;
//! Hits before these frames of the swing animation are weaker
static f32 sEarlyFrame2 = 6.28f;
static f32 sEarlyFrame1 = 6.0f;
static f32 sEarlyScale2 = 0.6f;
static f32 sEarlyScale1 = 0.4f;
//! The batter hits high balls harder. The scale is 1 at sHeightMiddle.
static f32 sHeightMax = 9.0f;
static f32 sHeightMiddle = 8.0f;
static f32 sHeightMin = 5.0f;
static f32 sHeightScaleMax = 1.25f;
static f32 sHeightScaleMin = 0.8f;
//! Limits of mBatDir in the wait pose. Z has no limit in effect, because the
//! direction has a length of 1.
static f32 sBatDirLimitY = 0.5f;
static f32 sBatDirLimitZ = -5.0f;
//! Height of the hands when the bat meets the ball
static f32 sPivotY = 7.85f;
//! The hands move up this far at most for a high ball
static f32 sPivotMoveMax = 2.0f;
//! The bat moves back this far at most for a near ball
static f32 sBatMoveMax = 1.0f;
//! Lowest Y of the direction of the bat for a low ball
static f32 sBatAxisLimitY = -0.435f;
//! Tilt of the swing (radians) for the change of the ball's height per frame,
//! which is negative when the ball falls
static f32 sDropScale = -0.5f;
//! Usual tilt of the swing (radians)
static f32 sBatAngle = 0.1f;

// Defaults of the members with the same names
static f32 sWatchTime = 180.0f;
static f32 sFollowTime = 40.0f;
static f32 sReturnBlend = 10.0f;

//! Frames of the blend into the watch animation
static f32 sWatchBlend = 15.0f;
//! Frames of the return animation in which the bat gets free, see CalcReturn
static f32 sReturnStart = 40.0f;
static f32 sReturnLength = 20.0f;
//! X and Z of sPivotRight, which sPivotLeft swaps
static f32 sPivotSide = 7.02f;
static f32 sPivotFront = 0.24f;
//! Frames of the steps EBuntStep_In and EBuntStep_Out, and of the BuntEnd state
static f32 sBuntTime = 20.0f;
static f32 sBuntWaitTime = 20.0f;
static f32 sBuntEndTime = 15.0f;
//! Limits of the Y of mBatDir in a bunt
static f32 sBuntDirMinY = -0.5f;
static f32 sBuntDirMaxY = 0.2f;
//! In the line-up, the batter looks at the camera when it has gone by this far
static f32 sStandbyDistance = 4.0f;
//! Longest delay before that look (frames)
static f32 sStandbyDelay = 10.0f;
//! Shortest time of that look (frames)
static f32 sStandbyLookTime = 70.0f;
//! Distance from the chest joint to the shoulder
static f32 sShoulderLength = 4.2f;
//! Part of the way that mChestDir moves per frame
static f32 sChestSpeed = 0.25f;
// The original keeps these zeros in .sdata
#pragma explicit_zero_data on
//! Values of mBatAngle after a reset
static f32 sAngleFrom = 0.0f;
static f32 sAngleTo = 0.0f;
#pragma explicit_zero_data reset
//! First frame of the swing animation
static f32 sSwingFrame;
//! Scale of the time after a hit. Never set, so the time stands still.
static f32 sSlowRate;
//! Default of mReturnFrame
static f32 sReturnFrame;

//! Where the hands are when the bat meets the ball
static RPUtlVec3 sPivotRight(sPivotSide, sPivotY, sPivotFront);
static RPUtlVec3 sPivotLeft(sPivotFront, sPivotY, sPivotSide);
//! X and Z of the point where the pitch crosses the line of the two pivots
static f32 sHitPlane = 0.5f * (sPivotSide + sPivotFront);

static RPUtlVec3 sUnused2(2.0f, 5.0f, 2.0f);
static RPUtlVec3 sUnused3(-3.8729f, 9.8281f, -1.576f);
static RPUtlVec3 sUnused4(0.0f, 0.0f, 0.0f);

//! World matrices of the hand for each frame of the swing, for a right-handed
//! batter. CalcFollow uses 6 to 13, the frames in which the bat meets the ball.
static RPBsbSwingMtx sSwingMtx[] = {
    RPBsbSwingMtx(0.0f),
    RPBsbSwingMtx(0.0f),
    RPBsbSwingMtx(0.0f),
    RPBsbSwingMtx(0.0f),
    RPBsbSwingMtx(0.0f),
    RPBsbSwingMtx(0.0f),
    // clang-format off
    RPBsbSwingMtx(0.187f, -0.981f, 0.059f, 5.9f,
                  0.299f, 0.0f, -0.954f, 7.6f,
                  0.936f, 0.196f, 0.294f, -0.8f),
    RPBsbSwingMtx(0.74f, -0.6f, 0.303f, 6.5f,
                  0.372f, -0.011f, -0.928f, 7.8f,
                  0.56f, 0.8f, 0.215f, -0.3f),
    RPBsbSwingMtx(0.942f, 0.088f, -0.323f, 7.907f,
                  -0.323f, -0.013f, -0.946f, 8.0f,
                  -0.087f, 0.996f, 0.016f, 1.465f),
    RPBsbSwingMtx(0.65f, 0.614f, -0.448f, 10.002f,
                  -0.567f, 0.001f, -0.823f, 8.3f,
                  -0.505f, 0.789f, 0.349f, 2.121f),
    RPBsbSwingMtx(0.41f, 0.835f, -0.368f, 10.885f,
                  -0.717f, 0.045f, -0.695f, 8.4f,
                  -0.564f, 0.549f, 0.617f, 0.679f),
    RPBsbSwingMtx(0.248f, 0.95f, -0.189f, 11.261f,
                  -0.822f, 0.103f, -0.561f, 8.4f,
                  -0.513f, 0.294f, 0.806f, -0.665f),
    RPBsbSwingMtx(0.198f, 0.98f, 0.002f, 11.4f,
                  -0.905f, 0.183f, -0.384f, 8.5f,
                  -0.376f, 0.074f, 0.924f, -1.7f),
    RPBsbSwingMtx(0.246f, 0.948f, 0.202f, 11.5f,
                  -0.902f, 0.3f, -0.311f, 8.4f,
                  -0.355f, -0.106f, 0.929f, -2.4f),
    RPBsbSwingMtx(0.325f, 0.874f, 0.361f, 11.7f,
                  -0.913f, 0.389f, -0.12f, 8.4f,
                  -0.246f, -0.291f, 0.925f, -2.8f),
    // clang-format on
};

static RPUtlVec3 sUnused5;
static nw4r::math::MTX34 sDebugMtx3;
//! Offset from the wrist of the animation to the hand in a bunt
static RPUtlVec3 sBuntHandOffset(3.0f, 0.5f, 3.0f);
//! Acceleration when the controller has none. Not used, because IsAccEnabled is
//! TRUE for every controller.
static RPUtlVec3 sDefaultAcc(0.3f, 0.84f, 0.1f);

static inline f32 Clamp(f32 x, f32 min, f32 max) {
    if (x > max) {
        x = max;
    } else if (x < min) {
        x = min;
    }

    return x;
}

static inline void SetColumn(nw4r::math::MTX34* pMtx, int col,
                             const nw4r::math::VEC3& rVec) {
    pMtx->m[0][col] = rVec.x;
    pMtx->m[1][col] = rVec.y;
    pMtx->m[2][col] = rVec.z;
}

static inline void CopyColumn(const nw4r::math::MTX34& rMtx, int col,
                              nw4r::math::VEC3* pVec) {
    pVec->x = rMtx.m[0][col];
    pVec->y = rMtx.m[1][col];
    pVec->z = rMtx.m[2][col];
}

static inline bool IsZero(const nw4r::math::VEC3& rVec) {
    return rVec.LenSq() <= FLT_EPSILON;
}

static inline void Normalize(nw4r::math::VEC3* pVec) {
    if (0.0f != pVec->x || 0.0f != pVec->y || 0.0f != pVec->z) {
        nw4r::math::VEC3Normalize(pVec, pVec);
    }
}

static inline void CalcModel(RPGrpModel* pModel,
                             const nw4r::math::MTX34& rMtx) {
    if (pModel->GetScnObj() != NULL) {
        pModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &rMtx);
    }

    pModel->Calc();
}

RPBsbBat::~RPBsbBat() {}

void RPBsbBat::LoadResource() {
    mpEffect = new RPSysEffect("Bsb_batblur01", 0, 0);
    mpSound3D = new RPBsbSound3DActor();
}

void RPBsbBat::Create() {
    Load(sBatFile, sBatModel, RPUtlResourceManager::EArchive_GameCommon, 0, 0);
    CreateBoundingInfo();
}

/**
 * @brief Resets the matrices and sets up the drawing of the model
 */
void RPBsbBat::Reset() {
    RPUtlMath::Identity(&mMtx);
    RPUtlMath::Identity(&mEffectMtx);
    mpModel->SetPriorityOpa(12);
    mpModel->SetPriorityXlu(12);
}

/**
 * @brief Creates or removes the trail of the bat
 */
void RPBsbBat::SetTrail(bool on) {
    if (on) {
        if (mpEffect != NULL) {
            mpEffect->create();
        }
    } else {
        if (mpEffect != NULL) {
            mpEffect->forceKill();
        }
    }
}

/**
 * @brief Moves the model and the trail to mMtx
 */
void RPBsbBat::Calc() {
    static RPUtlVec3 scale(1.0f, 1.0f, 1.0f);
    SetMtx(scale, mMtx);
    RPUtlModelDebug::Calc();
    mEffectMtx = mMtx;
}

/**
 * @brief Draws the model and updates the trail
 */
void RPBsbBat::Draw() {
    Entry();
    mpEffect->setMtx(mEffectMtx);
    mpEffect->update();
}

/**
 * @brief Constructor. Sets the functions of the states, too.
 */
RPBsbBatter::RPBsbBatter()
    : RPBsbAvatar(6),
      mFrameTime(0.0f),
      mSwingStart(0.0f),
      mSlowTimer(0.0f),
      mSlowRate(0.0f),
      mSwingTime(0.0f),
      unk27C(0.0f),
      mIsSwing(false),
      mIsHit(false),
      mIsWatchEnabled(false),
      mIsFollowing(false),
      mIsBuntEnabled(false),
      mIsBunting(false),
      mIsBuntHitEnabled(false),
      mFollowTime(sFollowTime),
      mReturnBlend(sReturnBlend),
      mReturnFrame(sReturnFrame),
      mWatchTime(sWatchTime),
      mReturnRate(1.25f),
      unk2A0(0.0f),
      unk2A4(0.0f),
      mpBat(NULL),
      unk2AC(NULL),
      mpPredictBall(NULL),
      mpPitcher(NULL),
      mHandRatio(0.0f),
      mPredictTimer(0.0f),
      mBattingNo(0) {
    mpBat = new RPBsbBat();

    mBatDir.x = 0.0f;
    mBatDir.y = -1.0f;
    mBatDir.z = 0.0f;

    RPUtlMath::Identity(&mMtx);
    RPUtlMath::Identity(&mBatMtx);
    RPUtlMath::Identity(&mLastBatMtx);
    RPUtlMath::Identity(&mSwingFromMtx);
    RPUtlMath::Identity(&mBatHoldMtx);
    RPUtlMath::Identity(&mSwingToMtx);
    RPUtlMath::Identity(&mHandMtx);
    RPUtlMath::Identity(&unk2DC);

    for (int i = 0; i < HISTORY_MAX; i++) {
        mHistory[i] = EHistory_None;
    }

    mWaitState.Set(this, &RPBsbBatter::EnterWait, &RPBsbBatter::CalcWait);
    mBuntState.Set(this, &RPBsbBatter::EnterBunt, &RPBsbBatter::CalcBunt);
    mBuntEndState.Set(this, &RPBsbBatter::EnterBuntEnd,
                      &RPBsbBatter::CalcBuntEnd);
    mSwingState.Set(this, &RPBsbBatter::EnterSwing,
                    &RPBsbBatter::CalcSwingState);
    mFollowState.Set(this, &RPBsbBatter::EnterFollow,
                     &RPBsbBatter::CalcFollow);
    mWatchState.Set(this, &RPBsbBatter::EnterWatch, &RPBsbBatter::CalcWatch);
    mReturnState.Set(this, &RPBsbBatter::EnterReturn,
                     &RPBsbBatter::CalcReturn);
    mStandbyState.Set(this, &RPBsbBatter::EnterStandby,
                      &RPBsbBatter::CalcStandby);
}

RPBsbBatter::~RPBsbBatter() {}

/**
 * @brief Creates the Mii, the bat and the ball for the prediction
 */
void RPBsbBatter::LoadResource() {
    RPBsbAvatar::LoadResource();

    RPSysKokeshiGenInfo info;
    SetupGenInfo(&info);
    info.SetBodyType(3);
    info.SetHandType(1);
    info.SetResolution(RFLResolution_128M);
    info.SetExpressionFlag(RFLExpFlag_Normal | RFLExpFlag_Blink);
    mpKokeshi = new RPUtlKokeshi(&info);
    CreateFaceChanger();

    mpBat->LoadResource();
    mpPredictBall = new RPBsbBall();
}

/**
 * @brief Loads the models and the animations
 */
void RPBsbBatter::Create() {
    mpBat->Create();

    RPSysKokeshiOverloadInfo info;
    SetupOverloadInfo(&info);
    mpKokeshi->Load(&info);
    mpKokeshi->CreateBoundingInfo();

    mpModelAnm->SetModel(mpKokeshi->GetBodyModel());
    mBodyJoint = mpModelAnm->GetJointIndex("chest");
    mLeftWristJoint = mpModelAnm->GetJointIndex("wrist_l");

    mpKokeshi->GetBodyModel()->GetModelAnm()->CreateBuffer(
        RPGrpModelAnm::Anm_Chr, ANM_MAX);

    RPGrpHandle handle = LoadAnm();
    RegistAnm(ANM_SWING, sAnmNames[ANM_SWING], handle);
    RegistAnm(ANM_SWING_WAIT1, sAnmNames[ANM_SWING_WAIT1], handle);
    RegistAnm(ANM_SWING_WAIT2, sAnmNames[ANM_SWING_WAIT2], handle);
    RegistAnm(ANM_WAIT, sAnmNames[ANM_WAIT], handle);
    RegistAnm(ANM_BUNT, sAnmNames[ANM_BUNT], handle);
    RegistAnm(ANM_BUNT_WAIT, sAnmNames[ANM_BUNT_WAIT], handle);
    RegistAnm(ANM_STANDBY, sAnmNames[ANM_STANDBY], handle);

    mpKokeshi->GetBodyModel()->SetCallback(this);
}

/**
 * @brief Resets the pose, the swing and the state
 * @details Keeps mHistory and the settings from the sequence. The next
 * CalcSwing chooses the Wait state, unless StartStandby comes first.
 */
void RPBsbBatter::Reset() {
    RPBsbAvatar::Reset();

    mBatDir.x = 0.0f;
    mBatDir.y = -1.0f;
    mBatDir.z = 0.0f;
    mTargetDir.x = 0.0f;
    mTargetDir.y = -1.0f;
    mTargetDir.z = 0.0f;
    mChestDir.x = 0.0f;
    mChestDir.y = -1.0f;
    mChestDir.z = 0.0f;

    RPUtlMath::Identity(&sHandPosMtx);
    SetColumn(&sHandPosMtx, 3, sHandOffset);
    RPUtlMath::Identity(&sHandRotMtx);
    RPUtlMath::RotXYZRad(&sHandRotMtx, 0.0f, sHandRotY, 0.0f);

    RPUtlMath::Identity(&mBatRotMtx);
    if (mIsLeftHanded) {
        RPUtlMath::RotXYZRad(&mBatRotMtx, 0.0f, sBatRotY - 1.5707964f, 0.0f);
    } else {
        RPUtlMath::RotXYZRad(&mBatRotMtx, 0.0f, sBatRotY, 0.0f);
    }

    mpBat->Reset();
    RPUtlBaseSequence::Reset();

    mFrameTime = 0.0f;
    mSwingStart = 0.0f;
    mSwingTime = 0.0f;
    unk27C = 0.0f;
    mIsSwing = false;
    mIsHit = false;
    mIsFollowing = false;
    mIsBunting = false;
    mIsBatVisible = true;
    mIsNoBlend = false;
    mHasSeenCamera = false;
    mStandbyLookPos.x = mStandbyLookPos.y = mStandbyLookPos.z = 0.0f;
    mPredictTimer = -1.0f;
    mPredictPos.x = 0.0f;
    mPredictPos.y = 0.0f;
    mPredictPos.z = 0.0f;

    mBatPos.Set(sZero, sZero, 0.0f);
    mBatPos.SetSpeed(0.0f);
    RPUtlVec3 axis = GetBatAxis();
    mBatAxis.Set(axis, axis, 0.0f);
    mBatAxis.SetSpeed(0.0f);

    mBatAngle.mFrom = sAngleFrom;
    mBatAngle.mTo = sAngleTo;
    mBatAngle.mTime = 1.0f;
    mBatAngle.mSpeed = 0.0f;

    RPUtlMath::Identity(&mHandMtx);
    mHandRatio = 0.0f;
    RPUtlMath::Identity(&unk2DC);
    mStanceRatio = 0.0f;
}

/**
 * @brief Runs the batter for a part of a frame
 * @details Runs the state, poses the body and the bat, and hits the ball if the
 * bat touches it.
 *
 * @param isNoBlend Whether the Wait state starts its animation without a blend
 * @param step Length of the part, in frames
 * @param time Time since the start of the frame
 */
void RPBsbBatter::CalcSwing(bool isNoBlend, f32 step, f32 time) {
    if (mSlowTimer > 0.0f) {
        mSlowTimer -= step;
        step *= mSlowRate;
    }

    RPBsbAvatar::Move(step);
    mTimeStep = step;
    mFrameTime = time;
    mIsNoBlend = isNoBlend;

    if (mpPitcher != NULL && mpPitcher->mIsReleased) {
        mIsSwing = false;
        mPredictTimer = 0.0f;
    }

    Calc();
    CalcStance(step);
    CalcLookRatio(step);

    static RPUtlVec3 scale(1.0f, 1.0f, 1.0f);
    SetModelMtx(scale, mMtx);
    CalcAnm(step);
    CalcBatMtx(step);

    if (mpBall != NULL) {
        RPBsbBallPhysics* pPhysics = mpBall->mpPhysics;

        if (mpBall->mIsVisible && !pPhysics->mIsFlying && !pPhysics->mIsHeld) {
            if (HitBall(step)) {
                pPhysics->SetFlying();
            }
        }
    }

    mLastBatMtx = mBatMtx;
}

/**
 * @brief Poses the head and draws the batter and the bat
 */
void RPBsbBatter::CalcFace() {
    RPBsbAvatar::CalcFace();
    CalcLookPos();
    CalcParts();

    EGG::Matrix34f mtx;
    PSMTXConcat(mBatMtx, mBatRotMtx, mtx);
    mpBat->mMtx = mtx;
    mpBat->Calc();

    if (mIsVisible) {
        EntryBody();

        if (mIsBatVisible) {
            EntryLeftHand();
            mpBat->Draw();
        }
    }

    mpSound3D->set3DPosition(GetPos());
    mChestDir = RPBsbLerp(mChestDir, mTargetDir, sChestSpeed);
}

/**
 * @brief Tests whether the remote is held level, with its button side up
 * @details When the batter lets a pitch pass in this pose, RPBsbJudge counts a
 * strike.
 */
bool RPBsbBatter::IsBuntPose() {
    static f32 sMinX = -0.7f;
    static f32 sMaxX = 0.7f;
    static f32 sMinY = -0.5f;
    static f32 sMaxY = 0.2f;
    static f32 sMaxZ = 0.0f;

    RPUtlVec3 dir;
    dir = mBatDir;

    if (dir.x > sMinX && dir.x < sMaxX && dir.y > sMinY && dir.y < sMaxY &&
        dir.z < sMaxZ) {
        return true;
    }

    return false;
}

/**
 * @brief Adds the result of a time at bat
 * @details When mHistory is full, the oldest result goes away.
 *
 * @param value EHistory
 */
void RPBsbBatter::AddHistory(int value) {
    for (int i = 0; i < HISTORY_MAX; i++) {
        if (mHistory[i] < 0) {
            mHistory[i] = value;
            return;
        }
    }

    mHistory[0] = mHistory[1];
    mHistory[1] = mHistory[2];
    mHistory[2] = value;
}

int RPBsbBatter::GetHistory(int idx) {
    return mHistory[idx];
}

/**
 * @brief Stands without a bat, for the line-up before a game
 */
void RPBsbBatter::StartStandby() {
    SetNextState(&mStandbyState);
}

RPUtlVec3 RPBsbBatter::LerpVec3::Get() {
    return RPBsbLerp(mFrom, mTo, mTime);
}

/**
 * @brief Gets the value at mTime
 */
f32 RPBsbBatter::LerpF32::Get() {
    f32 to = mTo;
    f32 from = mFrom;
    f32 t = mTime;
    return from + t * (to - from);
}

/**
 * @brief Fades the trail of the bat in
 *
 * @param time Frames since the start of the swing
 */
inline void RPBsbBatter::CalcEffectIn(f32 time) {
    static f32 sSpeed = 15.0f;
    int alpha = Clamp(sSpeed * time, 0.0f, 180.0f);
    mpBat->SetEffectAlpha(alpha);
}

/**
 * @brief Fades the trail of the bat out
 *
 * @param time Frames since the start of the fade
 */
inline void RPBsbBatter::CalcEffectOut(f32 time) {
    static f32 sSpeed = 20.0f;
    int alpha = Clamp(180.0f - sSpeed * time, 0.0f, 180.0f);
    mpBat->SetEffectAlpha(alpha);
}

/**
 * @brief RPUtlMath::SlerpMtx, whose output can also be an input
 */
static inline void Slerp(EGG::Matrix34f* pOut, EGG::Matrix34f& rFrom,
                         EGG::Matrix34f& rTo, f32 t) {
    EGG::Matrix34f mtx;
    RPUtlMath::SlerpMtx(&mtx, rFrom, rTo, t);
    *pOut = mtx;
}

/**
 * @brief Places the hand that holds the bat
 * @details It starts at the hand of the animation, or at mHandMtx. The bat then
 * turns and moves to meet the ball (mBatAxis, mBatAngle and mBatPos). Last,
 * mBatHoldMtx tilts it with the remote.
 *
 * @param step Time in frames
 */
void RPBsbBatter::CalcBatMtx(f32 step) {
    static f32 sMoveUp = 0.9f;
    static f32 sMoveDown = 0.9f;

    EGG::Matrix34f hand;
    mpKokeshi->GetBodyModel()->GetWorldMtx(mLeftWristJoint, &hand);
    MirrorMtx(&hand, 0);

    Slerp(&hand, hand, mHandMtx, mHandRatio);
    MirrorMtx(&hand, 0);

    // Split the position off, so that the rotations turn around the hand
    static RPUtlVec3 zero(0.0f, 0.0f, 0.0f);
    f32 x = hand._03;
    f32 y = hand._13;
    f32 z = hand._23;
    RPUtlVec3 pos(x, y, z);
    SetColumn(&hand, 3, zero);

    // Turn the bat of the animation to the direction that meets the ball
    RPUtlVec3 to;
    RPUtlVec3 from;
    from = GetBatAxis();
    to = mBatAxis.Get();
    nw4r::math::QUAT quat;
    RPUtlMath::MakeVectorRotation(&quat, from, to);
    EGG::Matrix34f rot;
    RPUtlMath::FromQuat(&rot, quat);

    // Tilt the path of the swing
    static RPUtlVec3 axis(-1.0f, 0.0f, 1.0f);
    mBatAngle.Calc(step);
    f32 angle = mBatAngle.Get();
    EGG::Matrix34f roll;
    RPUtlMath::RotAxisRad(&roll, &axis, angle);

    RPUtlVec3 offset;
    offset = mBatPos.Get();
    offset.y -= angle * (angle < 0.0f ? sMoveDown : sMoveUp);
    SetColumn(&rot, 3, pos + offset);

    EGG::Matrix34f bat;
    PSMTXConcat(rot, roll, bat);
    PSMTXConcat(bat, hand, bat);
    PSMTXConcat(bat, sHandPosMtx, bat);
    PSMTXConcat(bat, sHandRotMtx, bat);
    MirrorMtx(&bat, 0);
    PSMTXConcat(bat, mBatHoldMtx, mBatMtx);
}

/**
 * @brief Poses the head and the hand that holds the bat
 */
void RPBsbBatter::CalcParts() {
    EGG::Matrix34f head;
    CalcHeadMtx(&head);
    CalcModel(mpKokeshi->GetHeadModel(), head);
    CalcModel(mpKokeshi->GetLeftHand(), mBatMtx);
}

void RPBsbBatter::CalcInit() {
    SetNextState(&mWaitState);
}

/**
 * @brief Moves the bat in the hand
 *
 * @param rPos Position for a right-handed batter
 * @param t Part of the way to move, 1 = all of it
 */
inline void RPBsbBatter::SetBatPos(const RPUtlVec3& rPos, f32 t) {
    RPUtlVec3 pos;
    pos = rPos;
    if (mIsLeftHanded) {
        pos.x *= -1.0f;
    }

    RPUtlVec3 current;
    CopyColumn(mBatHoldMtx, 3, &current);
    pos = RPBsbLerp(current, pos, t);
    SetColumn(&mBatHoldMtx, 3, pos);
}

/**
 * @brief Takes the wait pose and clears the target of the last swing
 */
void RPBsbBatter::EnterWait() {
    mpModelAnm->mRate = 1.0f;
    mpModelAnm->Calc(mTimeStep);

    if (mIsNoBlend) {
        mpModelAnm->Start(ANM_WAIT, 0.0f);
    } else {
        mpModelAnm->StartAuto(ANM_WAIT, sWaitBlend, 0.0f);
    }

    mPredictTimer = -1.0f;

    static RPUtlVec3 zero(0.0f, 0.0f, 0.0f);
    mBatPos.Set(zero, zero, 0.0f);
    mBatPos.SetSpeed(0.0f);
    RPUtlVec3 axis = GetBatAxis();
    mBatAxis.Set(axis, axis, 0.0f);
    mBatAxis.SetSpeed(0.0f);

    mSwingStart = 99.9f;
    mPredictPos.x = mPredictPos.y = mPredictPos.z = 0.0f;
    mBatAngle.Set(sBatAngle, sBatAngle, 0.0f);
    mBatAngle.SetSpeed(0.0f);

    mIsFollowing = false;
    mIsBunting = false;
    mHandRatio = 0.0f;
    mIsBatVisible = true;
    SetBatPos(sBatPos, 1.0f);
}

/**
 * @brief Moves the bat with the remote and starts a swing or a bunt
 * @details 10 frames after the pitch, a copy of the ball shows where the ball
 * will meet the bat. A swing before that uses the place of the last pitch if
 * the batter let it pass. Otherwise the bat moves as the animation does.
 */
void RPBsbBatter::CalcWait() {
    static f32 sPredictDelay = 10.0f;
    static f32 sAngleSpeed = 0.25f;

    f32 step = mTimeStep;
    f32 time = mFrameTime;
    RPBsbCtrl* pCtrl = mpCtrl;

    RPUtlVec3 acc = GetAcc(time);
    CalcBatDir(acc, step, sBatDirLimitY, sBatDirLimitZ, 1, -1);
    RPUtlVec3 sway;
    sway = GetSway(acc, step);
    SetBatPos(sBatPos + sway, 1.0f);

    if (mPredictTimer >= 0.0f) {
        mPredictTimer += step;

        if (mPredictTimer > sPredictDelay && mpBall != NULL) {
            mpPredictBall->Copy(*mpBall);

            f32 drop = 0.0f;
            mPredictPos = PredictBallPos(&drop);
            f32 angle = Clamp(drop * sDropScale, 0.0f, 0.25f);
            mBatAngle.mFrom = sBatAngle;
            mBatAngle.mTo = angle;
            mPredictTimer = -1.0f;
        }
    }

    CalcEffectIn(0.0f);

    // Once per frame: find the time in the frame when the swing starts
    if (0.0f == time) {
        mSwingStart = pCtrl->GetSwingStart(sSwingAcc);
    }

    if (time >= mSwingStart) {
        RPUtlVec3 swing(0.0f, 0.0f, sSwingAcc);
        pCtrl->StartSwing(swing);
        f32 error = pCtrl->GetHeightError(mPredictPos.z - mPredictPos.x);
        f32 zero = 0.0f;
        f32 speed = sAngleSpeed;
        mBatAngle.mTime = zero;
        mBatAngle.mSpeed = speed;

        if (!IsZero(mPredictPos)) {
            // The controller decides how far the bat is above or below the ball
            mPredictPos.y += error;
            SetSwingTarget(mPredictPos);
        }

        mpModelAnm->mRate = sSwingRate;
        mpModelAnm->StartBlend(ANM_SWING, sSwingBlend, sSwingFrame);
        mIsSwing = true;
        mIsHit = false;
        mSwingFromMtx = mBatHoldMtx;

        f32 volume = 1.0f;
        if (mIsVisible) {
            mpSound3D->StartPlayer(ESound_Swing0, volume, mRemoteFlag);
            mpSound3D->StartPlayer(ESound_Swing1, volume, mRemoteFlag);
        }

        SetNextState(&mSwingState);
    } else if (mIsBuntEnabled) {
        if (IsBuntStart()) {
            SetNextState(&mBuntState);
        }
    }
}

/**
 * @brief Starts the bunt animation from the current hand
 */
void RPBsbBatter::EnterBunt() {
    mStateTimer = 0.0f;
    mStateStep = 0;
    mHandRatio = 0.0f;
    mIsBunting = true;
    mpModelAnm->StartBlend(ANM_BUNT, 5.0f, 0.0f);
    mpKokeshi->GetBodyModel()->GetWorldMtx(mLeftWristJoint, &mHandMtx);
    MirrorMtx(&mHandMtx, 0);
}

/**
 * @brief Holds the bat level and moves it with the remote
 */
void RPBsbBatter::CalcBunt() {
    f32 step = mTimeStep;
    f32 time = mFrameTime;
    nw4r::math::MTX34 hand;

    RPUtlVec3 acc = GetAcc(time);
    CalcBuntDir(acc, step, sBuntDirMinY, sBuntDirMaxY);
    RPUtlVec3 sway;
    sway = GetBuntSway(acc, step);
    SetBatPos(sBatPos + sway, sBatPosSpeed);
    mpKokeshi->GetBodyModel()->GetWorldMtx(mLeftWristJoint, &hand);
    RPUtlVec3 offset;
    offset = sBuntHandOffset;
    if (mIsLeftHanded) {
        f32 x = offset.x;
        offset.x = offset.z;
        offset.z = x;
    }

    RPUtlVec3 pos = RPUtlMath::GetColumn(hand, 3) + offset;
    SetColumn(&mHandMtx, 3, pos);

    switch (mStateStep) {
    case EBuntStep_In:
        mHandRatio += 1.0f / sBuntTime * step;
        if (mStateTimer > sBuntTime) {
            mpModelAnm->StartBlend(ANM_BUNT_WAIT, 10.0f, 0.0f);
            mHandRatio = 1.0f;
            mStateTimer = 0.0f;
            mStateStep++;
        }
        break;
    case EBuntStep_Hold:
        if (IsBuntEnd()) {
            mStateTimer = 0.0f;
            mStateStep++;
        }
        break;
    case EBuntStep_Out:
        if (mStateTimer > sBuntWaitTime) {
            SetNextState(&mBuntEndState);
        } else if (!IsBuntEnd()) {
            mStateStep = EBuntStep_Hold;
        }
        break;
    }

    mHandRatio = Clamp(mHandRatio, 0.0f, 1.0f);
    mStateTimer += step;
}

/**
 * @brief Starts to go back to the wait pose
 */
void RPBsbBatter::EnterBuntEnd() {
    mStateTimer = 0.0f;
    mStateStep = 0;
    mHandRatio = 1.0f;
    mIsBunting = false;
    mpModelAnm->StartAuto(ANM_WAIT, sBuntEndTime, 0.0f);
}

/**
 * @brief Moves the hand from the bunt back to the wait animation
 */
void RPBsbBatter::CalcBuntEnd() {
    f32 step = mTimeStep;
    f32 time = mFrameTime;
    nw4r::math::MTX34 hand;

    RPUtlVec3 acc = GetAcc(time);
    CalcBatDir(acc, step, sBatDirLimitY, sBatDirLimitZ, 1, -1);
    RPUtlVec3 sway;
    sway = GetSway(acc, step);
    SetBatPos(sBatPos + sway, sBatPosSpeed);
    mpKokeshi->GetBodyModel()->GetWorldMtx(mLeftWristJoint, &hand);
    RPUtlVec3 offset;
    offset = sBuntHandOffset;
    if (mIsLeftHanded) {
        f32 x = offset.x;
        offset.x = offset.z;
        offset.z = x;
    }

    RPUtlVec3 pos = RPUtlMath::GetColumn(hand, 3) + offset;
    SetColumn(&mHandMtx, 3, pos);

    switch (mStateStep) {
    case 0:
        mHandRatio -= 1.0f / sBuntEndTime * step;
        if (mStateTimer > sBuntEndTime) {
            SetNextState(&mWaitState);
        }
        break;
    }

    mHandRatio = Clamp(mHandRatio, 0.0f, 1.0f);
    mStateTimer += step;
}

/**
 * @brief Starts to move the bat into line with the hand
 */
void RPBsbBatter::EnterSwing() {
    mSwingTime = 0.0f;
    mStateTimer = 0.0f;
    RPUtlMath::Identity(&mSwingToMtx);
}

/**
 * @brief Moves the bat from the wait pose into line with the hand
 */
void RPBsbBatter::CalcSwingState() {
    static f32 sTime = 3.0f;

    f32 step = mTimeStep;
    mStateTimer += step;

    EGG::Matrix34f mtx;
    RPUtlMath::SlerpMtx(&mtx, mSwingFromMtx, mSwingToMtx,
                        Clamp(mStateTimer / sTime, 0.0f, 1.0f));
    mBatHoldMtx = mtx;

    CalcLerps(step);
    mSwingTime += step;
    CalcEffectIn(mSwingTime);

    if (mStateTimer >= sTime) {
        if (mIsVisible) {
            mpSound3D->StartPlayer(ESound_SwingEnd, 1.0f, 0);
        }

        SetNextState(&mFollowState);
    }
}

/**
 * @brief Lets a hit stop the time from now on (StartSlow)
 */
void RPBsbBatter::EnterFollow() {
    RPUtlMath::Identity(&mSwingToMtx);
    mStateStep = 0;
    mIsFollowing = true;
}

/**
 * @brief Runs the rest of the swing
 * @details While the bat can meet the ball, the hand comes from sSwingMtx, not
 * from the animation.
 */
void RPBsbBatter::CalcFollow() {
    static f32 sMoveTime = 10.0f;
    static f32 sSlowFrame = 9.0f;

    f32 step = mTimeStep;
    CalcLerps(step);
    mSwingTime += step;
    CalcEffectIn(mSwingTime);

    // The start of the swing is slower (sSwingRate)
    f32 frame = mpModelAnm->mFrame;
    if (frame > sSlowFrame) {
        mpModelAnm->mRate = 1.0f;
    }

    // Place the hand while the bat can meet the ball
    if (frame >= 6.0f && frame < 13.0f) {
        int idx = static_cast<int>(frame);

        EGG::Matrix34f mtx;
        f32 t = frame - idx;
        RPUtlMath::LerpBasis(&mtx, sSwingMtx[idx], sSwingMtx[idx + 1], 0, 1, 2,
                             t);
        mHandMtx = mtx;

        // A left-handed batter is the mirror image: swap X and Z
        if (mIsLeftHanded) {
            f32 m00 = mHandMtx._00;
            f32 m01 = mHandMtx._01;
            f32 m02 = mHandMtx._02;
            f32 m03 = mHandMtx._03;
            mHandMtx._00 = mHandMtx._20;
            mHandMtx._20 = m00;
            mHandMtx._01 = mHandMtx._21;
            mHandMtx._21 = m01;
            mHandMtx._02 = mHandMtx._22;
            mHandMtx._22 = m02;
            mHandMtx._03 = mHandMtx._23;
            mHandMtx._23 = m03;
            MirrorMtx(&mHandMtx, 0);
        }

        mHandRatio = 1.0f;
    } else {
        mHandRatio = 0.0f;
    }

    // Take the bat back to the animation, then choose the next state
    switch (mStateStep) {
    case EFollowStep_Aim:
        if (mSwingTime > sMoveTime) {
            mBatPos.mFrom = mBatPos.mTo;
            mBatPos.mTo = sZero;
            mBatPos.mTime = 0.0f;
            mStateStep++;
        }
        break;
    case EFollowStep_End:
        if (mSwingTime > mFollowTime) {
            if (mIsWatchEnabled && mIsHit) {
                if (IsBallBehind()) {
                    SetNextState(&mReturnState);
                } else {
                    SetNextState(&mWatchState);
                }
            } else {
                SetNextState(&mReturnState);
            }

            mBatDir.x = 0.0f;
            mBatDir.y = -1.0f;
            mBatDir.z = 0.0f;
        }
        break;
    }
}

/**
 * @brief Starts the pose after the swing
 */
void RPBsbBatter::EnterWatch() {
    mIsFollowing = false;
    mSwingTime = 0.0f;
    mStateTimer = 0.0f;
    mpModelAnm->mRate = 1.0f;
    mpModelAnm->StartBlend(ANM_SWING_WAIT1, sWatchBlend, 0.0f);
}

/**
 * @brief Stands still until the ball lands or goes foul, or for mWatchTime
 */
void RPBsbBatter::CalcWatch() {
    f32 step = mTimeStep;
    CalcLerps(step);
    mSwingTime += step;
    CalcEffectOut(mSwingTime);

    mStateTimer += step;
    if (mStateTimer > mWatchTime || IsBallBehind() ||
        (mpBall != NULL && mpBall->mpPhysics->mIsLanded)) {
        SetNextState(&mReturnState);
    }
}

/**
 * @brief Starts to go back to the wait pose
 */
void RPBsbBatter::EnterReturn() {
    static f32 sAxisSpeed = 0.1f;
    static f32 sAngleSpeed = 0.05f;

    mIsFollowing = false;
    mSwingTime = 0.0f;
    mpModelAnm->SetRate(mReturnRate);
    mpModelAnm->StartBlend(ANM_SWING_WAIT2, mReturnBlend, mReturnFrame);

    RPUtlVec3 axis = GetBatAxis();
    mBatAxis.SetNext(axis, 0.0f);
    mBatAxis.SetSpeed(sAxisSpeed);
    mBatAngle.SetNext(sBatAngle, 0.0f);
    mBatAngle.SetSpeed(sAngleSpeed);
}

/**
 * @brief Goes back to the wait pose
 * @details At first the bat can only tilt a little with the remote. From
 * sReturnStart on, the limits open and the bat moves to its wait position.
 */
void RPBsbBatter::CalcReturn() {
    static f32 sLimitY = -0.6f;
    static f32 sLimitZ = -0.2f;

    RPUtlVec3 acc = mpCtrl->GetAcc(0);
    f32 step = mTimeStep;
    RPUtlVec3 sway;
    sway = GetSway(acc, step);

    // From 0 to 1: how far the limits are open
    f32 t = 0.0f;
    f32 frame = mpModelAnm->mFrame;
    if (frame >= sReturnStart) {
        t = Clamp((frame - sReturnStart) / sReturnLength, 0.0f, 1.0f);
    }

    CalcBatDir(acc, step, sLimitY + t * (sBatDirLimitY - sLimitY),
               sLimitZ + t * (sBatDirLimitZ - sLimitZ), 1, -1);
    sway = (sBatPos + sway) * t;
    SetBatPos(sway, 1.0f);

    CalcLerps(step);
    mSwingTime += step;
    CalcEffectOut(mSwingTime);

    if (mpModelAnm->IsFinished()) {
        SetNextState(&mWaitState);
    }
}

/**
 * @brief Starts to stand without a bat, with a random animation speed
 */
void RPBsbBatter::EnterStandby() {
    mpModelAnm->mRate = 0.5f + RPUtlMath::RandF(1.0f);
    mpModelAnm->Calc(mTimeStep);
    mpModelAnm->StartAuto(ANM_STANDBY, 10.0f, 0.0f);

    mIsBatVisible = false;
    mHasSeenCamera = false;
    mIsLooking = true;
    mStateTimer = 0.0f;
    mStateStep = 0;
}

/**
 * @brief Looks around in the line-up, and once at the camera when it goes by
 * @details The timers count calls, not mTimeStep.
 */
void RPBsbBatter::CalcStandby() {
    static f32 sRange = 20.0f;
    static f32 sLookSpeed = 0.05f;
    static f32 sLookSpeedFast = 0.1f;

    RPUtlVec3 pos = GetPos();
    RPUtlVec3 front = RPUtlMath::GetColumn(mMtx, 2);
    RPUtlVec3 target;
    RPUtlVec3 offset;
    RPUtlVec3 look = GetLookPos();
    f32 speed = sLookSpeed;

    // The places to look at are around a point in front of the batter
    target = pos + front * 20.0f;
    target.y = 14.0f;

    // Distance to the camera, which moves along this axis to the home base. It
    // is negative until the camera has gone by.
    RPUtlVec3 axis(1.0f, 0.0f, 1.0f);
    RPUtlVec3 proj;
    proj = RPUtlMath::Project(pos, axis);
    RPUtlVec3 camera;
    camera = mCameraPos;
    camera.y = 0.0f;

    RPUtlVec3 diff = proj - camera;
    f32 distance = nw4r::math::VEC3Len(&diff);
    if (nw4r::math::VEC3Dot(&diff, &axis) < 0.0f) {
        distance *= -1.0f;
    }

    if (mStateStep == EStandbyStep_Look && distance > sStandbyDistance &&
        !mHasSeenCamera) {
        mStateStep = EStandbyStep_Delay;
        mStateTimer = RPUtlMath::RandF(sStandbyDelay);
    }

    switch (mStateStep) {
    case EStandbyStep_Select:
        offset.x = RPUtlMath::RandF(sRange) - 0.5f * sRange;
        offset.y = RPUtlMath::RandF(sRange) - 0.5f * sRange;
        offset.z = RPUtlMath::RandF(sRange) - 0.5f * sRange;
        mStandbyLookPos = target + offset;
        mStateTimer = 30.0f + RPUtlMath::RandF(90.0f);
        mStateStep++;
        break;
    case EStandbyStep_Look:
        mStateTimer -= 1.0f;
        if (mStateTimer < 0.0f) {
            mStateStep = EStandbyStep_Select;
        }
        break;
    case EStandbyStep_Delay:
        mStateTimer -= 1.0f;
        if (mStateTimer < 0.0f) {
            mStateTimer = sStandbyLookTime + RPUtlMath::RandF(30.0f);
            mHasSeenCamera = true;
            mStateStep = EStandbyStep_Camera;
        }
        break;
    case EStandbyStep_Camera:
        mStandbyLookPos = mCameraPos;
        speed = sLookSpeedFast;
        mStateTimer -= 1.0f;
        if (mStateTimer < 0.0f) {
            mStateStep = EStandbyStep_Select;
        }
        break;
    }

    // Turn the look a part of the way in each call
    RPUtlVec3 next;
    next = RPBsbLerp(look, mStandbyLookPos, speed);
    mLookPos = next;
}

/**
 * @brief Tests whether the remote points below level, with its button side up
 */
inline bool RPBsbBatter::IsBuntStart() {
    static f32 sMaxX = 0.5f;
    static f32 sMinY = 0.1f;
    static f32 sMaxZ = 0.0f;

    if (nw4r::math::FAbs(mBatDir.x) < sMaxX && mBatDir.y > sMinY &&
        mBatDir.z < sMaxZ) {
        return true;
    }

    return false;
}

/**
 * @brief Tests whether the remote points up, or its button side is down
 */
inline bool RPBsbBatter::IsBuntEnd() {
    static f32 sMinY = -0.75f;
    static f32 sMaxZ = 0.0f;

    if (mBatDir.y < sMinY || mBatDir.z > sMaxZ) {
        return true;
    }

    return false;
}

/**
 * @brief Gets the acceleration of the remote
 *
 * @param time Time since the start of the frame
 */
RPUtlVec3 RPBsbBatter::GetAcc(f32 time) {
    RPBsbCtrl* pCtrl = mpCtrl;
    RPUtlVec3 acc = pCtrl->GetAccAt(time);
    RPUtlVec3 out;

    if (sIsTestAcc) {
        out.y = -1.0f * acc.x;
        out.x = acc.y;
        out.z = acc.z;
    } else if (pCtrl->IsAccEnabled()) {
        out = acc;
    } else {
        out = sDefaultAcc;
        if (mIsLeftHanded) {
            out.x *= -1.0f;
        }
    }

    return out;
}

/**
 * @brief Gets how far the bat moves with the remote in the wait pose
 * @details To the side with the acceleration, up or down with the tilt.
 *
 * @param rAcc Acceleration of the remote
 */
RPUtlVec3 RPBsbBatter::GetSway(const RPUtlVec3& rAcc, f32 /* step */) {
    RPUtlVec3 out;
    out.z = rAcc.y * sSwayXZ;
    out.x = -rAcc.x * sSwayXZ;

    f32 y = mBatDir.z;
    if (y < -0.6f) {
        y = -0.6f;
    }
    out.y = y * sSwayY;

    return out;
}

/**
 * @brief Gets how far the bat moves up or down with the remote in a bunt
 *
 * @param rAcc Acceleration of the remote
 */
RPUtlVec3 RPBsbBatter::GetBuntSway(const RPUtlVec3& rAcc, f32 /* step */) {
    RPUtlVec3 out(0.0f, 0.0f, 0.0f);
    f32 z = Clamp(rAcc.z, -0.9f, 0.9f);
    out.y = -z * sBuntSwayY;
    return out;
}

/**
 * @brief Interpolates two vectors
 *
 * @param t 0 = rFrom, 1 = rTo. It has no limits.
 */
RPUtlVec3 RPBsbLerp(const RPUtlVec3& rFrom, const RPUtlVec3& rTo, f32 t) {
    RPUtlVec3 out;
    out = rFrom + (rTo - rFrom) * t;
    return out;
}

/**
 * @brief Tilts the bat in the hand as the player tilts the remote
 *
 * @param rAcc Acceleration of the remote. Zero keeps the last target.
 * @param step Time in frames
 * @param limitY Limit for the Y of the direction
 * @param limitZ Limit for the Z of the direction
 * @param signY 1 when limitY is the highest value, -1 when it is the lowest
 * @param signZ The same for limitZ
 */
void RPBsbBatter::CalcBatDir(const RPUtlVec3& rAcc, f32 step, f32 limitY,
                             f32 limitZ, int signY, int signZ) {
    if (!IsZero(rAcc)) {
        mTargetDir.x = -rAcc.x;
        mTargetDir.y = rAcc.z;
        mTargetDir.z = rAcc.y;
        nw4r::math::VEC3Normalize(&mTargetDir, &mTargetDir);
    }

    RPUtlMath::ClampComponent(&mTargetDir, 1, signY, limitY);
    RPUtlMath::ClampComponent(&mTargetDir, 2, signZ, limitZ);
    mBatDir = mBatDir + (mTargetDir - mBatDir) * sBatDirSpeed * step;

    RPUtlVec3 up(0.0f, 1.0f, 0.0f);
    RPUtlVec3 dir = mBatDir * -1.0f;
    nw4r::math::QUAT quat;
    RPUtlMath::MakeVectorRotation(&quat, dir, up);
    RPUtlVec3 pos = RPUtlMath::GetColumn(mBatHoldMtx, 3);
    RPUtlMath::FromQuat(&mBatHoldMtx, quat);
    SetColumn(&mBatHoldMtx, 3, pos);
}

/**
 * @brief Tilts the bat in the hand in a bunt, where it stays nearly level
 *
 * @param rAcc Acceleration of the remote. Zero keeps the last target.
 * @param step Time in frames
 * @param minY Lowest Y of the direction
 * @param maxY Highest Y of the direction
 */
void RPBsbBatter::CalcBuntDir(const RPUtlVec3& rAcc, f32 step, f32 minY,
                              f32 maxY) {
    if (!IsZero(rAcc)) {
        mTargetDir.x = -rAcc.x;
        mTargetDir.y = rAcc.z;
        mTargetDir.z = rAcc.y;
        nw4r::math::VEC3Normalize(&mTargetDir, &mTargetDir);
    }

    RPUtlMath::ClampComponent(&mTargetDir, 1, -1, minY);
    RPUtlMath::ClampComponent(&mTargetDir, 1, 1, maxY);
    mBatDir = mBatDir + (mTargetDir - mBatDir) * sBatDirSpeed * step;

    RPUtlVec3 up(0.0f, 1.0f, 0.0f);
    RPUtlVec3 dir = mBatDir * -1.0f;
    nw4r::math::QUAT quat;
    RPUtlMath::MakeVectorRotation(&quat, dir, up);
    RPUtlVec3 pos = RPUtlMath::GetColumn(mBatHoldMtx, 3);
    RPUtlMath::FromQuat(&mBatHoldMtx, quat);
    SetColumn(&mBatHoldMtx, 3, pos);
}

/**
 * @brief Gets how strong a hit is, from the place on the bat
 * @details The power goes up to sMiddle at sSweetStart, then faster up to sMax.
 * It stays there until sSweetEnd and falls to sTip at the tip.
 *
 * @param ratio Where the ball hits the bat, from 0 (grip) to 1 (tip)
 */
f32 RPBsbBatter::GetHitPower(f32 ratio) {
    static f32 sMin = 0.4f;
    static f32 sMiddle = 0.8f;
    static f32 sTip = 0.1f;
    static f32 sMax = 1.25f;
    static f32 sLength = 0.2f;

    if (ratio < sSweetEnd) {
        f32 power;

        if (ratio < sSweetStart) {
            power = sMin + ratio * ((sMiddle - sMin) / sSweetStart);
            if (ratio < sWeakRatio) {
                power *= sWeakScale;
            }
        } else {
            power =
                sMiddle + (sMax - sMiddle) / sLength * (ratio - sSweetStart);
        }

        if (power > sMax) {
            power = sMax;
        }

        return power;
    }

    return sMax - (ratio - sSweetEnd) / (1.0f - sSweetEnd) * (sMax - sTip);
}

/**
 * @brief Tests whether the bat hits the ball, and gets the new velocity
 * @details The ball bounces off the bat, and the motion of the bat pushes it.
 * The bat is thin at the grip and thick at the tip.
 *
 * @param step Time since the last call, in frames
 * @param rPos Position of the ball
 * @param rVel Velocity of the ball, per frame
 * @param radius Radius of the ball
 * @param[out] pNormal Direction from the bat to the ball
 * @param[out] pVel New velocity of the ball
 * @param[out] pAngle Angle between pNormal and rVel, pi = head-on
 * @param[out] pIsJust Whether the hit is perfect
 * @return Whether there is a hit. If not, the outputs keep their values.
 */
bool RPBsbBatter::CheckHit(f32 step, const RPUtlVec3& rPos,
                           const RPUtlVec3& rVel, f32 radius,
                           RPUtlVec3* pNormal, RPUtlVec3* pVel, f32* pAngle,
                           bool* pIsJust) {
    static f32 sPowerMin = 0.7f;
    static f32 sPowerMax = 1.5f;
    static f32 sRadiusTip = 0.9f;
    static f32 sRadiusGrip = 0.2f;
    static f32 sJustAngle = 2.2f;
    static f32 sJustStart = 0.3f;
    static f32 sJustEnd = 0.96f;
    static f32 sJustSpeed = 0.1f;

    f32 frame = mpModelAnm->mFrame;

    RPUtlVec3 grip;
    RPUtlVec3 tip;
    GetBatEnds(mBatMtx, &grip, &tip);

    // Quick test with the thickest part of the bat
    f32 range = radius + sRadiusTip;
    f32 distance = 0.0f;
    if (RPUtlMath::IsSegmentNear(grip, tip, rPos, &distance, range)) {
        // Nearest point of the bat
        RPUtlVec3 toBall = rPos - grip;
        RPUtlVec3 bat = tip - grip;
        f32 lengthSq = mpBat->mLengthSq;
        f32 t =
            Clamp(nw4r::math::VEC3Dot(&toBall, &bat) / lengthSq, 0.0f, 1.0f);

        RPUtlVec3 point = grip + bat * t;
        RPUtlVec3 normal = rPos - point;
        nw4r::math::VEC3Normalize(&normal, &normal);

        // They touch, and the ball comes towards the bat
        f32 max = radius + (sRadiusGrip + t * (sRadiusTip - sRadiusGrip));
        if (distance < max &&
            nw4r::math::VEC3Dot(&normal, &rVel) < 0.0f) {
            // Motion of the bat since the last call
            RPUtlVec3 lastGrip;
            RPUtlVec3 lastTip;
            GetBatEnds(mLastBatMtx, &lastGrip, &lastTip);

            RPUtlVec3 gripVel = grip - lastGrip;
            RPUtlVec3 tipVel = tip - lastTip;
            RPUtlVec3 toPoint = point - grip;
            // MATCH: The length reuses the variable of the radius. With its own
            // variable, the register changes.
            radius = mpBat->mLength;
            f32 ratio = nw4r::math::VEC3Len(&toPoint) / radius;
            f32 power = GetHitPower(ratio);

            // The power takes the place of the position on the bat, so a good
            // hit counts as faster than the bat really is there
            RPUtlVec3 batVel;
            batVel = gripVel + (tipVel - gripVel) * power;
            if (nw4r::math::VEC3Len(&batVel) > 0.5f) {
                Normalize(&batVel);
                batVel *= 0.5f;
            }

            // Scale it by the timing, the swing of the player and the height
            if (frame < sEarlyFrame1) {
                batVel *= sEarlyScale1;
            } else if (frame < sEarlyFrame2) {
                batVel *= sEarlyScale2;
            }

            f32 swing = mpCtrl->GetPower();
            batVel *= sPowerMin + swing * (sPowerMax - sPowerMin);

            f32 y = rPos.y;
            f32 scale;
            if (y > sHeightMax) {
                scale = sHeightScaleMax;
            } else if (y > sHeightMiddle) {
                f32 t = (y - sHeightMiddle) / (sHeightMax - sHeightMiddle);
                scale = 1.0f + (sHeightScaleMax - 1.0f) * t;
            } else if (y > sHeightMin) {
                f32 t = (y - sHeightMin) / (sHeightMiddle - sHeightMin);
                scale = sHeightScaleMin + (1.0f - sHeightScaleMin) * t;
            } else {
                scale = sHeightScaleMin;
            }
            batVel *= scale;
            batVel *= sHitScale / sSwingRate;

            // Only the part towards the ball pushes it. Change it to a velocity
            // per frame.
            RPUtlVec3 push;
            push = RPUtlMath::Project(batVel, normal);
            if (0.0f != step) {
                push *= 1.0f / step;
            }

            // Turn the part of the ball's velocity towards the bat around
            RPUtlVec3 bounce;
            bounce = RPUtlMath::Project(rVel, normal);
            f32 bounceScale = IsBunt() ? sBuntBounce : sBounce;
            bounce *= -1.0f;
            RPUtlVec3 vel;
            vel = rVel + bounce * (1.0f + bounceScale);

            *pNormal = normal;
            *pVel = push + vel;

            // Stop the time for a moment and judge the hit
            RPUtlVec3 dir;
            dir = rVel;
            nw4r::math::VEC3Normalize(&dir, &dir);
            *pAngle = acos(nw4r::math::VEC3Dot(&normal, &dir));
            StartSlow(ratio, *pAngle);

            f32 speed = nw4r::math::VEC3Len(&batVel);
            if (*pAngle > sJustAngle && ratio > sJustStart &&
                ratio <= sJustEnd && speed > sJustSpeed) {
                *pIsJust = true;
            } else {
                *pIsJust = false;
            }

            return true;
        }
    }

    return false;
}

/**
 * @brief Hits the ball if the bat touches it
 * @details Gives the ball its new velocity and spin, and starts the effects.
 *
 * @param step Time since the last call, in frames
 * @return Whether there is a hit
 */
bool RPBsbBatter::HitBall(f32 step) {
    RPBsbBall* pBall = mpBall;
    RPBsbBallPhysics* pPhysics = pBall->mpPhysics;
    RPUtlVec3 pos = pPhysics->GetPos();
    RPUtlVec3 vel = pPhysics->GetVel();

    bool isJust = false;
    f32 angle = 0.0f;
    RPUtlVec3 normal;
    RPUtlVec3 newVel;

    if (CheckHit(step, pos, vel, pBall->mRadius, &normal, &newVel, &angle,
                 &isJust)) {
        RPBsbCtrl* pCtrl = mpCtrl;

        // Effect, sounds and rumble
        if (isJust || (mIsBuntHitEnabled && mIsBunting)) {
            RPUtlVec3 effectPos;
            effectPos = pos;
            {
                RPSysEffect effect("Bsb_justmeet02", 0, 0);
                effect.create();
                effect.setPos(effectPos);
                effect.update();
            }

            if (mpBall != NULL) {
                f32 volume = mpBall->mpPhysics->GetSpeedRatio();
                mpSound3D->StartPlayer(ESound_JustHit0, volume, mRemoteFlag);
                mpSound3D->StartPlayer(ESound_JustHit1, volume, mRemoteFlag);
            }

            if (mpBall != NULL) {
                f32 volume = mpBall->mpPhysics->GetSpeedRatio();
                mpSound3D->StartPlayer(ESound_JustHit2, volume, mRemoteFlag);
                mpSound3D->StartPlayer(ESound_JustHit3, volume, mRemoteFlag);
            }

            pCtrl->StartRumble(10);
        } else {
            static RPUtlVec3 front(1.0f, 0.0f, 1.0f);

            if (nw4r::math::VEC3Dot(&front, &newVel) < 0.0f) {
                if (mpBall != NULL) {
                    f32 volume = mpBall->mpPhysics->GetSpeedRatio();
                    mpSound3D->StartPlayer(ESound_HitBack0, volume,
                                           mRemoteFlag);
                    mpSound3D->StartPlayer(ESound_HitBack1, volume,
                                           mRemoteFlag);
                }
            } else {
                if (mpBall != NULL) {
                    f32 volume = mpBall->mpPhysics->GetSpeedRatio();
                    mpSound3D->StartPlayer(ESound_Hit0, volume, mRemoteFlag);
                    mpSound3D->StartPlayer(ESound_Hit1, volume, mRemoteFlag);
                }
            }

            pCtrl->StartRumble(5);
        }

        // The ball spins more when the bat only grazes it
        f32 spin = Clamp(1.0f + (3.1415927f - angle), 1.0f, 3.0f);
        if (mIsBuntHitEnabled && mIsBunting) {
            pPhysics->mSpin.x = sBuntSpin.x;
            pPhysics->mSpin.y = sBuntSpin.y;
            pPhysics->mSpin.z = sBuntSpin.z;
        } else if (!IsZero(normal)) {
            pPhysics->SetSpin(normal, spin);
        }

        // A breaking ball stops changing its spin
        pPhysics->mVel.x = newVel.x;
        pPhysics->mVel.y = newVel.y;
        pPhysics->mVel.z = newVel.z;
        pPhysics->mSpinAcc.x = sZero.x;
        pPhysics->mSpinAcc.y = sZero.y;
        pPhysics->mSpinAcc.z = sZero.z;
        mIsHit = true;
        return true;
    }

    return false;
}

/**
 * @brief Stops the batter and the ball for a moment after a hit
 * @details Only in the Follow state. The stop is longer for a head-on hit, and
 * shorter near the two ends of the bat. The ball stops one frame less.
 *
 * @param ratio Where the ball hits the bat, from 0 (grip) to 1 (tip)
 * @param angle Angle from CheckHit
 */
void RPBsbBatter::StartSlow(f32 ratio, f32 angle) {
    static f32 sTipMax = 2.5f;
    static f32 sRate = 0.2f;
    static f32 sBallRate = 0.2f;

    RPBsbBall* pBall = mpBall;
    angle = Clamp(angle, 2.0f, 3.0f);

    f32 max = ratio < 0.9f ? sSlowMax : sTipMax;
    f32 time = (angle - 2.0f) * max;

    if (ratio < 0.4f) {
        time *= ratio;
        if (time < 0.0f) {
            time = 0.0f;
        }
    } else {
        if (time < 1.0f) {
            time = 1.0f;
        }
    }

    if (sIsSlow && mIsFollowing) {
        f32 timer = static_cast<int>(time);
        f32 ballTimer = timer - 1.0f;
        if (ballTimer < 0.0f) {
            ballTimer = 0.0f;
        }

        SetSlow(timer, sRate * sSlowRate);
        pBall->mpPhysics->SetSlow(ballTimer, sBallRate * sSlowRate);
    }
}

/**
 * @brief Blends mStanceRatio to 1 in a bunt and to 0 otherwise
 *
 * @param step Time in frames
 */
inline void RPBsbBatter::CalcStance(f32 step) {
    static f32 sSpeed = 0.1f;

    if (mIsBunting) {
        mStanceRatio += sSpeed * step;
        if (mStanceRatio > 1.0f) {
            mStanceRatio = 1.0f;
        }
    } else {
        mStanceRatio -= sSpeed * step;
        if (mStanceRatio < 0.0f) {
            mStanceRatio = 0.0f;
        }
    }
}

/**
 * @brief Gets the head matrix, turned to the look position
 * @details The chest limits how far the head can turn. In a bunt the root joint
 * does.
 */
void RPBsbBatter::CalcHeadMtx(EGG::Matrix34f* pOut) {
    EGG::Matrix34f head;
    mpKokeshi->GetHeadJointMtx(&head);
    RPUtlVec3 pos = RPUtlMath::GetColumn(head, 3);

    nw4r::math::MTX34 root;
    nw4r::math::MTX34 chest;
    mpKokeshi->GetBodyModel()->GetWorldMtx(mBodyJoint, &chest);
    MirrorMtx(&chest, 2);
    SetColumn(&chest, 3, pos);

    mpKokeshi->GetBodyModel()->GetWorldMtx(0, &root);

    // Up, front and side of the root joint are its Y, Z and X axes
    static RPUtlVec3 axes[3];
    for (int i = 0; i < 3; i++) {
        axes[i] = RPUtlMath::GetColumn(root, i);
    }

    nw4r::math::MTX34 base;
    SetColumn(&base, 0, axes[1]);
    SetColumn(&base, 1, axes[2]);
    SetColumn(&base, 2, axes[0]);
    SetColumn(&base, 3, pos);
    MirrorMtx(&base, 2);

    EGG::Matrix34f mtx;
    EGG::Matrix34f slerp;
    RPUtlMath::SlerpMtx(&slerp, chest, base, mStanceRatio);
    mtx = slerp;
    GetHeadMtx(mtx, pOut);
}

/**
 * @brief Gets the two ends of the part of the bat that can hit the ball
 *
 * @param rMtx mBatMtx or mLastBatMtx
 * @param[out] pGrip End at the hand
 * @param[out] pTip End at the tip
 */
void RPBsbBatter::GetBatEnds(nw4r::math::MTX34& rMtx, RPUtlVec3* pGrip,
                             RPUtlVec3* pTip) {
    RPUtlVec3 pos;
    CopyColumn(rMtx, 3, &pos);
    RPUtlVec3 axis = RPUtlMath::GetColumn(rMtx, 1);
    nw4r::math::VEC3Normalize(&axis, &axis);

    *pGrip = pos + axis * sGripLength;
    *pTip = *pGrip + axis * mpBat->mLength;
}

/**
 * @brief Tests whether a position is behind the home base
 */
inline bool RPBsbBatter::IsBehindPlate(const RPUtlVec3& rPos) {
    RPUtlVec3 offset(-sBehindOffset, 0.0f, -sBehindOffset);
    RPUtlVec3 plane = mHomePlatePos + offset;

    if (rPos.x + rPos.z + -1.0f * plane.x + -1.0f * plane.z < 0.0f) {
        return true;
    }

    return false;
}

RPUtlVec3 RPBsbBatter::GetLookPos() {
    RPUtlVec3 out;
    out = mLookPos;
    return out;
}

/**
 * @brief Chooses what the batter looks at
 * @details The batter looks at the pitch when it is near, and keeps the last
 * point when it is behind the home base. After a hit the eyes follow the ball
 * slowly for some time.
 */
void RPBsbBatter::CalcLookPos() {
    static f32 sFlySpeed = 0.01f;

    if (mpBall == NULL) {
        return;
    }

    RPBsbBallPhysics* pPhysics = mpBall->mpPhysics;
    RPUtlVec3 pos = pPhysics->GetPos();
    if (!mpBall->mIsVisible) {
        return;
    }

    if (pPhysics->mIsFlying) {
        if (pPhysics->mTime > sLookEnd) {
            mIsLooking = false;
        } else if (pPhysics->mTime > sLookStart) {
            RPUtlVec3 look = GetLookPos();
            look = look + (pos - look) * sFlySpeed;
            mIsLooking = true;
            mLookPos = look;
        } else {
            mIsLooking = true;
        }
    } else {
        if (mpPitcher != NULL && mpPitcher->mIsPitchStarted) {
            mIsLooking = false;
        }

        RPUtlVec3 diff = pos - GetPos();
        f32 distance = nw4r::math::VEC3Len(&diff);

        if (IsBehindPlate(pos)) {
            mIsLooking = true;
        } else if (distance < sLookDistance) {
            mIsLooking = true;
            mLookPos = pos;
        }
    }
}

/**
 * @brief Tests whether the ball is outside of the two foul lines
 */
inline bool RPBsbBatter::IsBallBehind() {
    static f32 sLimit = -2.0f;

    if (mpBall != NULL) {
        RPUtlVec3 pos = mpBall->mpPhysics->GetPos();
        if (pos.x < sLimit || pos.z < sLimit) {
            return true;
        }
    }

    return false;
}

/**
 * @brief Gets the direction of the bat over the home base in the animation
 */
RPUtlVec3 RPBsbBatter::GetBatAxis() {
    if (mIsLeftHanded) {
        return sBatAxis * -1.0f;
    }

    return static_cast<const nw4r::math::VEC3&>(sBatAxis);
}

/**
 * @brief Makes the swing go through a position
 * @details The hands move up for a high ball, or the bat turns to a lower one.
 * They also move back for a ball that is too near.
 *
 * @param rPos Where the best part of the bat should be
 */
void RPBsbBatter::SetSwingTarget(const RPUtlVec3& rPos) {
    static f32 sSpeed = 0.2f;

    RPUtlVec3 move;
    RPUtlVec3 pivot;
    pivot = mIsLeftHanded ? sPivotLeft : sPivotRight;

    // Move the hands up to the height of the ball
    bool isHigh = false;
    f32 up = 0.0f;
    if (rPos.y > sPivotY) {
        up = rPos.y - sPivotY;
        isHigh = true;
        if (up > sPivotMoveMax) {
            up = sPivotMoveMax;
        }
        pivot.y += up;
    }

    // Move the hands back when the ball is nearer than the bat reaches
    static RPUtlVec3 sFront(-1.0f, 0.0f, 1.0f);
    RPUtlVec3 front;
    front = mIsLeftHanded ? sFront * -1.0f : sFront;

    RPUtlVec3 diff = rPos - pivot;
    f32 height = diff.y;
    diff.y = 0.0f;
    f32 distance = nw4r::math::VEC3Len(&diff);

    // 8.2 is the length of the bat
    f32 reach = 8.2f * sTargetRatio + sGripLength;
    f32 lengthSq = reach * reach - height * height;
    f32 length = 0.0f;
    if (lengthSq > 0.0f) {
        length = nw4r::math::FSqrt(lengthSq);
    }

    move = front * Clamp(distance - length, -sBatMoveMax, 0.0f);
    move.y = up;

    // Turn the bat to the ball
    if (!isHigh) {
        RPUtlVec3 axis = rPos - pivot - move;
        if (IsZero(axis)) {
            axis = mIsLeftHanded ? sFront * -1.0f : sFront;
        } else {
            nw4r::math::VEC3Normalize(&axis, &axis);
        }
        RPUtlMath::ClampComponent(&axis, 1, -1, sBatAxisLimitY);

        RPUtlVec3 side(-1.0f, 0.0f, 1.0f);
        if (mIsLeftHanded) {
            side *= -1.0f;
        }
        if (nw4r::math::VEC3Dot(&axis, &side) < 0.0f) {
            axis.x *= -1.0f;
            axis.z *= -1.0f;
        }

        mBatAxis.Set(GetBatAxis(), axis, 0.0f);
        mBatAxis.SetSpeed(sSpeed);
    }

    mBatPos.Set(sZero, move, 0.0f);
    mBatPos.SetSpeed(sSpeed);
}

/**
 * @brief Moves mpPredictBall ahead to the place where the bat can meet it
 *
 * @param[out] pDrop Change of its height in the last step, negative = it falls
 * @return Position, or 0 when the ball does not get there in time
 */
RPUtlVec3 RPBsbBatter::PredictBallPos(f32* pDrop) {
    static int sStepMax = 60;
    static f32 sStep = 1.0f;

    RPBsbBallPhysics* pPhysics;
    RPBsbBall* pBall = mpPredictBall;
    pPhysics = pBall->mpPhysics;
    RPUtlVec3 pos;
    RPUtlVec3 last = pPhysics->GetPos();
    RPUtlVec3 out(0.0f, 0.0f, 0.0f);

    for (int i = 0; i < sStepMax; i++) {
        pBall->Calc(sStep);

        pos = pPhysics->GetPos();
        *pDrop = pos.y - last.y;

        if (pos.x + pos.z < 2.0f * sHitPlane) {
            RPUtlVec3 hit;
            RPUtlVec3 point(sHitPlane, 0.0f, sHitPlane);
            RPUtlVec3 normal(1.0f, 0.0f, 1.0f);

            if (RPUtlMath::IntersectSegmentPlane(&hit, point, normal, pos,
                                                 last)) {
                out = hit;
            } else {
                out = pos;
            }
            break;
        }

        last = pos;
    }

    return out;
}

/**
 * @brief Leans the chest to the side with the remote, with the shoulder joints
 * @details The model calls this while it calculates its world matrices.
 */
void RPBsbBatter::EditWorldMtx(RPGrpModel* pModel) {
    static u16 sChestJoint = 2;
    static u16 sShoulderJoint0 = 19;
    static u16 sShoulderJoint1 = 20;
    static f32 sLeanY = -0.2f;
    static f32 sLeanZ = -0.2f;

    nw4r::math::MTX34* pChest = pModel->ReferWorldMtx(sChestJoint);

    f32 lean = mChestDir.x;
    if (mIsLeftHanded) {
        lean *= -1.0f;
    }

    EGG::Matrix34f rot;
    RPUtlMath::Identity(&rot);
    RPUtlMath::RotXYZRad(&rot, 0.0f, lean * sLeanY, lean * -sLeanZ);
    PSMTXConcat(*pChest, rot, *pChest);

    RPUtlVec3 pos(pChest->_03, pChest->_13, pChest->_23);
    RPUtlVec3 axis(pChest->_00, pChest->_10, pChest->_20);
    Normalize(&axis);
    axis *= sShoulderLength;

    RPUtlVec3 shoulder;
    shoulder = pos + axis;
    SetColumn(pModel->ReferWorldMtx(sShoulderJoint1), 3, shoulder);
    SetColumn(pModel->ReferWorldMtx(sShoulderJoint0), 3, shoulder);
}

// Not in the final game (stripped by the linker), but needed to order the
// float constants and to keep the matrices that nothing else uses. The name and
// body are guesses.
void RPBsbBatterStripped(const nw4r::math::MTX34& rMtx, f32 t) {
    static nw4r::math::MTX34 sMtx0;
    static nw4r::math::MTX34 sMtx1;
    static nw4r::math::MTX34 sMtx2;
    static nw4r::math::MTX34 sMtx3;
    static nw4r::math::MTX34 sMtx4;

    sDebugMtx0._03 = 0.0f;
    sDebugMtx1._03 = t * 14.0f;
    sDebugMtx2._03 = t * 5.0f;
    sDebugMtx3._03 = t * 8.0f;
    sMtx0._03 = t * 6.0f;
    sMtx1._03 = t * 10.0f;
    sMtx1._13 = t * -1.0f;
    sMtx1._23 = t + 1.0f;
    PSMTXConcat(rMtx, sMtx0, sMtx2);
    PSMTXConcat(rMtx, sMtx1, sMtx3);
    PSMTXConcat(sMtx2, sMtx3, sMtx4);
}
