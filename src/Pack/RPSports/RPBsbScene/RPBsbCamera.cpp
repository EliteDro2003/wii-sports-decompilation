#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPBsbScene/RPBsbAvatar.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCamera.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCameraData.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielder.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielderManager.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSequenceVs.h>
#include <Pack/RPUtility/RPUtlMath.h>
#include <egg/gfxe.h>
#include <nw4r/math.h>

// NOTE: Only the class name is official. The rest are guesses.

RPUtlVec3 RPBsbLerp(const RPUtlVec3& rFrom, const RPUtlVec3& rTo, f32 t);

static bool sIsApplied = true;
static f32 PITCH_FRAMES = 20.0f;
static f32 FLY_WAIT_TIME = 30.0f;
static f32 FLY_TARGET_RATE = 0.05f;
static f32 FLY_FOVY_RATE = 0.015f;
static f32 FLY_FOVY_MIN = 0.05f;
static f32 FLY_FOVY_MAX = 2.0f;
static bool sIsHeightZoom = true;
static f32 FLY_HEIGHT_0 = 100.0f;
static f32 FLY_HEIGHT_1 = 400.0f;
static f32 FLY_HEIGHT_2 = 600.0f;
static f32 FLY_HEIGHT_3 = 800.0f;
static bool sIsDistZoom = true;
static f32 FLY_ZOOM_DIST_0 = 50.0f;
static f32 FLY_ZOOM_DIST_1 = 250.0f;
static f32 FLY_RISE_HEIGHT = 350.0f;
static f32 FLY_RISE_DIST_0 = 140.0f;
static f32 FLY_RISE_DIST_1 = 400.0f;
static f32 FLY_RISE_ACCEL = 0.001f;
static f32 RISE_RATE_MAX = 0.01f;
static bool sIsHitEnd = true;
static f32 FLY_DIR_Y = 0.2f;
static f32 FLY_SPEED = 6.0f;
static f32 HIT_FALL_HEIGHT = 10000.0f;
static f32 HIT_FRAMES = 60.0f;
static f32 HIT_WAIT_FRAMES = 20.0f;
static f32 HIT_BACK_DIST = 12.0f;
static f32 HIT_DIR_Y = 0.3f;
static f32 HIT_POS_Y = 1.5f;
static f32 HIT_RATE = 0.1f;
static f32 HIT_FOVY = 60.0f;
static f32 HIT_MOVE_FRAMES = 30.0f;
static f32 HIT_TARGET_DIST = 200.0f;
static f32 HIT_FOVY_RATE = 0.001f;
static f32 HIT_FOVY_SCALE = 1.0f;
static f32 HIT_RISE_HEIGHT = 14.0f;
static f32 HIT_RISE_ACCEL = 0.0001f;
static f32 RETURN_STEP = 0.01f;
static f32 RETURN_STEP_MIN = 0.01f;
static f32 RETURN_STEP_DECEL = 0.0005f;
static f32 RETURN_FALL_ACCEL = 0.1f;
static f32 RETURN_FOVY_RATE = 0.01f;
static f32 RETURN_FOVY_SPEED = 0.02f;
static f32 RETURN_FOVY = 60.0f;
static f32 RETURN_WAIT_FRAMES = 40.0f;
static f32 RETURN_FRAMES = 140.0f;
static f32 BATTER_RATE = 0.05f;
static f32 FACE_FOVY = 26.5f;
static f32 FACE_OFFSET_Y = 11.0f;
static f32 FACE_OFFSET_SCALE = 1.0f;
static f32 FACE_TARGET_DIST = 40.0f;
static f32 FACE_FRAMES = 60.0f;
static f32 FACE_LOOK_FRAME = 40.0f;
static f32 FACE_ZOOM_START = 30.0f;
static f32 FACE_ZOOM_FRAMES = 40.0f;
static f32 FACE_WAIT_FRAMES = 160.0f;
static f32 SIDE_RATE = 0.05f;
static f32 SIDE_LOOK_STEP = 0.0075f;
static f32 SIDE_LOOK_HEIGHT = 10.0f;
static f32 SIDE_FOVY_NEAR = 40.0f;
static f32 SIDE_FOVY_FAR = 10.0f;
static f32 SIDE_FOVY_STEP = 0.07f;
static f32 SIDE_FOVY_MAX = 60.0f;
static f32 SIDE_DIST_NEAR = 200.0f;
static f32 SIDE_DIST_FAR = 800.0f;
static f32 SIDE_CATCH_FOVY = 0.12f;
static f32 SIDE_FIELDER_FOVY = 0.1f;
static f32 SIDE_CATCH_FOVY_RATE = 0.1f;
static f32 SIDE_FIELDER_HEIGHT = 10.0f;
static f32 TURN_FOVY = 23.5f;
static f32 TURN_SPEED_RATE = 0.999f;
static f32 TURN_SPEED = -0.0015f;
static f32 TURN_FRAMES = 200.0f;
static f32 ZOOM_FOVY_SCALE = 1.2f;
static f32 ZOOM_SPEED = 0.048f;
static f32 ZOOM_ACCEL = -0.0001f;
static f32 MOVE_STEP_0 = 0.005f;
static f32 MOVE_STEP_1 = 0.0025f;
static int MOVE_SKIP_FRAMES = 60;
static f32 TURN_BASE_SPEED = 0.0007f;
static f32 FOCUS_RANGE = 21.0f;
static f32 BLUR_RADIUS = 1.8f;
static f32 FOCUS_DIST = 16.0f;
static f32 PATH0_UNK = 200.0f;
static f32 PATH1_UNK = 200.0f;
static f32 FRAME_STEP = 1.0f;
static f32 START_RATE = 0.1f;
static f32 RETURN_RATE = 0.05f;
static f32 BASE_RATE = 0.1f;
static f32 RETURN_END_FRAMES = 0.0f;

/**
 * @brief Fixed views
 */
static RPBsbCameraData sCameraData[] = {
    RPBsbCameraData(0, RPUtlVec3(-19.7f, 11.0f, -22.5f),
                    RPUtlVec3(483.9f, -57.7f, 483.5f), 39.0f),
    RPBsbCameraData(1, RPUtlVec3(-20.2f, 18.6f, -22.0f),
                    RPUtlVec3(461.1f, -201.8f, 462.0f), 39.5f),
    RPBsbCameraData(2, RPUtlVec3(-24.2f, 14.9f, -21.6f),
                    RPUtlVec3(509.2f, -111.3f, 440.8f), 32.5f),
    RPBsbCameraData(3, RPUtlVec3(-20.5f, 9.5f, -24.0f),
                    RPUtlVec3(492.0f, -15.3f, 477.0f), 36.5f),
    RPBsbCameraData(4, RPUtlVec3(-20.5f, 18.2f, -20.5f),
                    RPUtlVec3(469.7f, -165.8f, 469.7f), 39.0f),
    RPBsbCameraData(5, RPUtlVec3(-19.7f, 11.0f, -22.5f),
                    RPUtlVec3(483.9f, -57.7f, 483.5f), 62.4f),
    RPBsbCameraData(6, RPUtlVec3(300.1f, 14.9f, 248.7f),
                    RPUtlVec3(-261.2f, -1.8f, -197.4f), 4.5f),
    RPBsbCameraData(7, RPUtlVec3(159.1f, 14.6f, 144.3f),
                    RPUtlVec3(-385.3f, -18.1f, -321.5f), 22.0f),
    RPBsbCameraData(8, RPUtlVec3(321.2f, 19.6f, 280.9f),
                    RPUtlVec3(-223.7f, -3.4f, -184.9f), 3.5f),
    RPBsbCameraData(9, RPUtlVec3(188.8f, 14.6f, 166.0f),
                    RPUtlVec3(-364.9f, -5.6f, -289.4f), 12.5f),
    RPBsbCameraData(10, RPUtlVec3(154.0f, 8.6f, 137.6f),
                    RPUtlVec3(-424.2f, 42.4f, -285.6f), 19.8f),
    RPBsbCameraData(11, RPUtlVec3(140.4f, 16.0f, 127.7f),
                    RPUtlVec3(-408.0f, -84.8f, -323.4f), 35.5f),
    RPBsbCameraData(12, RPUtlVec3(-59.8f, 73.0f, -59.8f),
                    RPUtlVec3(400.0f, -223.3f, 400.0f), 39.0f),
    RPBsbCameraData(14, RPUtlVec3(-46.3f, 112.4f, -46.3f),
                    RPUtlVec3(362.1f, -308.3f, 362.1f), 54.0f),
    RPBsbCameraData(13, RPUtlVec3(-92.0f, 83.4f, -92.0f),
                    RPUtlVec3(375.2f, -188.9f, 375.2f), 44.0f),
    RPBsbCameraData(20, RPUtlVec3(-120.0f, 126.0f, -120.0f),
                    RPUtlVec3(345.5f, -153.5f, 345.5f), 39.0f),
    RPBsbCameraData(19, RPUtlVec3(-24.9f, 3.4f, 14.5f),
                    RPUtlVec3(8.6f, 8.5f, -6.8f), 29.0f),
    RPBsbCameraData(15, RPUtlVec3(89.1f, 9.4f, 100.7f),
                    RPUtlVec3(753.4f, 69.2f, 364.2f), 56.0f),
    RPBsbCameraData(16, RPUtlVec3(88.7f, 9.2f, 102.6f),
                    RPUtlVec3(756.0f, 71.7f, 357.6f), 55.5f),
    RPBsbCameraData(17, RPUtlVec3(11.7f, 4.6f, 11.7f),
                    RPUtlVec3(-227.6f, 114.3f, -655.4f), 66.0f),
    RPBsbCameraData(18, RPUtlVec3(3.8f, 5.0f, 21.9f),
                    RPUtlVec3(-397.1f, 99.3f, -565.2f), 64.5f),
    RPBsbCameraData(21, RPUtlVec3(-112.7f, 89.0f, 171.5f),
                    RPUtlVec3(589.5f, -37.4f, 98.9f), 21.0f),
    RPBsbCameraData(22, RPUtlVec3(112.7f, 89.0f, -171.5f),
                    RPUtlVec3(589.5f, -37.4f, 98.9f), 21.0f),
    RPBsbCameraData(23, RPUtlVec3(106.0f, 104.6f, 871.9f),
                    RPUtlVec3(-74.8f, 35.5f, 181.3f), 23.5f),
    RPBsbCameraData(24, RPUtlVec3(8.4f, 4.2f, 16.5f),
                    RPUtlVec3(7.4f, 6.8f, -23.3f), 57.1f),
    RPBsbCameraData(25, RPUtlVec3(-211.0f, 129.0f, -211.0f),
                    RPUtlVec3(290.0f, 26.5f, 290.0f), 39.0f),
    RPBsbCameraData(26, RPUtlVec3(-71.0f, 71.0f, -71.0f),
                    RPUtlVec3(395.0f, -207.8f, 395.0f), 39.0f),
    RPBsbCameraData(27, RPUtlVec3(104.0f, 7.6f, 91.9f),
                    RPUtlVec3(305.8f, 136.5f, 768.0f), 62.0f),
    RPBsbCameraData(28, RPUtlVec3(103.2f, 17.4f, 92.6f),
                    RPUtlVec3(340.6f, -252.7f, 713.1f), 62.0f),
    RPBsbCameraData(29, RPUtlVec3(13.9f, 4.0f, 10.4f),
                    RPUtlVec3(-268.1f, 123.3f, -638.1f), 62.0f),
    RPBsbCameraData(30, RPUtlVec3(13.1f, 15.0f, 8.7f),
                    RPUtlVec3(-245.2f, -292.5f, -585.5f), 62.0f),
    RPBsbCameraData(31, RPUtlVec3(-223.3f, 145.0f, -223.3f),
                    RPUtlVec3(275.0f, 11.6f, 275.0f), 39.0f),
    RPBsbCameraData(32, RPUtlVec3(293.0f, 335.0f, 293.0f),
                    RPUtlVec3(775.0f, 111.2f, 775.0f), 39.0f),
    RPBsbCameraData(33, RPUtlVec3(42.8f, 7.2f, 42.8f),
                    RPUtlVec3(530.5f, 298.3f, 530.5f), 59.0f),
    RPBsbCameraData(34, RPUtlVec3(-10.2f, 7.2f, -10.2f),
                    RPUtlVec3(477.5f, 298.3f, 477.5f), 59.0f),
    RPBsbCameraData(-1, RPUtlVec3(0.0f, 0.0f, 0.0f),
                    RPUtlVec3(0.0f, 0.0f, 0.0f), 0.0f),
};

static RPUtlVec3 sFieldCorner(-50.0f, 0.0f, -50.0f);
static RPUtlVec3 sReturnTarget(500.0f, 700.0f, 500.0f);
static RPUtlVec3 sTurnPos(106.0f, 104.6f, 871.9f);
static RPUtlVec3 sTurnTarget(-74.8f, 35.5f, 181.3f);

static inline f32 Clamp(f32 x, f32 min, f32 max) {
    if (x > max) {
        x = max;
    } else if (x < min) {
        x = min;
    }

    return x;
}

static inline f32 Lerp(const f32& from, const f32& to, f32 t) {
    return t * (to - from) + from;
}

/**
 * @brief Position of a value between two others
 */
static inline f32 Rate(f32 x, f32 x0, f32 x1) {
    return (x - x0) / (x1 - x0);
}

static inline void Normalize(nw4r::math::VEC3* pVec) {
    if (0.0f != pVec->x || 0.0f != pVec->y || 0.0f != pVec->z) {
        nw4r::math::VEC3Normalize(pVec, pVec);
    }
}

/**
 * @brief Mirrors a position for a left-handed player
 */
static inline void SwapXZ(nw4r::math::VEC3* pVec) {
    f32 x = pVec->x;
    pVec->x = pVec->z;
    pVec->z = x;
}

static inline RPBsbCameraData& FindCameraData(int no) {
    for (int i = 0;; i++) {
        if (sCameraData[i].mNo == no) {
            return sCameraData[i];
        }
    }
}

inline void RPBsbCamera::SineCurve::Set(f32 from_, f32 to_) {
    from = from_;
    to = to_;
    sinFrom = nw4r::math::SinRad(from_);
    sinTo = nw4r::math::SinRad(to_);
    ratio = 0.0f;
}

inline void RPBsbCamera::SineCurve::Advance() {
    ratio += step;
    ratio = Clamp(ratio, 0.0f, 1.0f);
}

inline f32 RPBsbCamera::SineCurve::Get() const {
    f32 angle = Lerp(from, to, ratio);
    return (nw4r::math::SinRad(angle) - sinFrom) / (sinTo - sinFrom);
}

inline void RPBsbCamera::SetData(const RPBsbCameraData& rData) {
    mpData->mPos = rData.mPos;
    mpData->mUp = rData.mUp;
    mpData->mTarget = rData.mTarget;
    mpData->mFovy = rData.mFovy;
}

inline void RPBsbCamera::SetBase(const RPBsbCameraData& rData) {
    mBasePos = rData.mPos;
    mBaseUp = rData.mUp;
    mBaseTarget = rData.mTarget;
    mBaseFovy = rData.mFovy;
}

inline void RPBsbCamera::SetDataToBase() {
    mpData->mPos = mBasePos;
    mpData->mUp = mBaseUp;
    mpData->mTarget = mBaseTarget;
    mpData->mFovy = mBaseFovy;
}

RPBsbCamera::RPBsbCamera(RPBsbCameraData* pData, const nw4r::math::VEC3& rPos,
                         int view)
    : mView(view),
      mMode(0),
      mPath(0),
      unk20C(false),
      unk20D(false),
      unk20E(false),
      mIsNoCpu(false),
      mFovyScale(1.0f),
      mpData(pData),
      mpBall(NULL),
      mpAvatar(NULL),
      mpFielder(NULL),
      mpSequence(NULL),
      mpFielderManager(NULL),
      mHomePos(rPos),
      mIsBallFollowed(true),
      mStep(0),
      mTimer(0.0f),
      unk3B0(0) {

    SetPath0(0, TRUE);

    mState0.Set(this, &RPBsbCamera::EnterState0, &RPBsbCamera::CalcState0);
    mState1.Set(this, &RPBsbCamera::EnterState1, &RPBsbCamera::CalcState1);
    mState2.Set(this, &RPBsbCamera::EnterState2, &RPBsbCamera::CalcState2);
    mState3.Set(this, &RPBsbCamera::EnterState3, &RPBsbCamera::CalcState3);
    mState4.Set(this, &RPBsbCamera::EnterState4, &RPBsbCamera::CalcState4);
    mState5.Set(this, &RPBsbCamera::EnterState5, &RPBsbCamera::CalcState5);
    mState6.Set(this, &RPBsbCamera::EnterState6, &RPBsbCamera::CalcState6);
    mState7.Set(this, &RPBsbCamera::EnterState7, &RPBsbCamera::CalcState7);
    mState8.Set(this, &RPBsbCamera::EnterState8, &RPBsbCamera::CalcState8);
    mState9.Set(this, &RPBsbCamera::EnterState9, &RPBsbCamera::CalcState9);
    mState10.Set(this, &RPBsbCamera::EnterState10, &RPBsbCamera::CalcState10);
    mState11.Set(this, &RPBsbCamera::EnterState11, &RPBsbCamera::CalcState11);
    mState12.Set(this, &RPBsbCamera::EnterState12, &RPBsbCamera::CalcState12);
    mState13.Set(this, &RPBsbCamera::EnterState13, &RPBsbCamera::CalcState13);
}

RPBsbCamera::~RPBsbCamera() {}

void RPBsbCamera::VF_0xC() {}

void RPBsbCamera::VF_0x10() {}

void RPBsbCamera::VF_0x14() {
    mStep = 0;
    mTimer = 0.0f;
    mRiseRate = 0.0f;
    unk3AC = 0.0f;
    mpFielder = NULL;

    Reset();
}

void RPBsbCamera::SetPath0(int /* view */, BOOL /* unk */) {
    unk20C = false;
    mPath = 0;
    unk3AC = PATH0_UNK;
}

void RPBsbCamera::SetPath1(int /* view */, BOOL /* unk */) {
    mPath = 1;
    unk3AC = PATH1_UNK;
}

void RPBsbCamera::SetMode(int mode) {
    unk20D = false;
    SetShadowEnable(false);
    mMode = mode;

    switch (mode) {
    case 3:
        SetNextState(&mState0);
        break;

    case 1:
        SetNextState(&mState9);
        break;

    case 2:
        SetNextState(&mState9);
        break;

    case 4:
        SetNextState(&mState0);
        break;

    case 5:
        SetNextState(&mState3);
        break;

    case 6:
        SetNextState(&mState1);
        break;

    case 7:
        SetNextState(&mState5);
        break;

    case 8:
        SetNextState(&mState0);
        break;

    case 11:
        SetNextState(&mState7);
        break;

    case 9:
        SetNextState(&mState4);
        break;

    case 10:
        SetNextState(&mState6);
        break;

    case 12:
        SetNextState(&mState10);
        break;

    case 13:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
        SetNextState(&mState11);
        break;

    case 20:
        SetNextState(&mState13);
        break;

    case 14:
    case 21:
        SetNextState(&mState12);
        break;
    }
}

bool RPBsbCamera::IsTurnEnd() const {
    if (IsCurrentState(&mState10) && mTimer > TURN_FRAMES) {
        return true;
    }

    return false;
}

BOOL RPBsbCamera::VF_0x18() {
    Calc();

    if (!IsInitState()) {
        RPGrpDrawPathDOF* pDOF = RPGrpModelManager::GetCurrent()
                                     ->GetDrawPathManager(0)
                                     ->GetDrawPathDOF();

        if (unk20E) {
            pDOF->SetFocusDist(FOCUS_DIST);

            if (FOCUS_RANGE <= 0.0f) {
                FOCUS_RANGE = 0.1f;
            }

            pDOF->SetFocusRange(FOCUS_RANGE);
            pDOF->SetBlurRadius(BLUR_RADIUS);
        }

        if (sIsApplied) {
            mpData->Apply(mFovyScale);
        }
    }

    return FALSE;
}

BOOL RPBsbCamera::VF_0x20() {
    return FALSE;
}

void RPBsbCamera::VF_0x24() {
    Remove();
}

void RPBsbCamera::CalcInit() {}

void RPBsbCamera::EnterState0() {
    mStep = 0;
    mTimer = 0.0f;

    const RPBsbCameraData* pData = &FindCameraData(0);

    switch (mPath) {
    case 0:
        unk3AC = PATH0_UNK;
        pData = &FindCameraData(0);
        break;

    case 1:
        unk3AC = PATH1_UNK;
        if (mIsNoCpu) {
            pData = &FindCameraData(8);
        } else {
            pData = &FindCameraData(10);
        }
        break;
    }

    SetBase(*pData);

    if (mpAvatar->mIsLeftHanded && mPath == 0) {
        SwapXZ(&mBasePos);
        SwapXZ(&mBaseTarget);
    }

    if (mpSequence != NULL) {
        mpSequence->HidePitcherFielder0();
    }
}

// NOTE: Only the loads of START_RATE differ. The original loads it before the
// stores to the camera data, as if it were const. A const static does not end up
// in .sdata, and a const reference or an inline getter did not change the order.
void RPBsbCamera::CalcState0() {
    switch (mStep) {
    case 0:
        mStep++;
        break;

    case 1:
        SetDataToBase();

        mpData->mPos = RPBsbLerp(mpData->mPos, mBasePos, START_RATE);
        mpData->mTarget = RPBsbLerp(mpData->mTarget, mBaseTarget, START_RATE);
        mpData->mFovy =
            Lerp(mpData->mFovy, mBaseFovy, START_RATE);
        break;
    }
}

void RPBsbCamera::EnterState1() {
    mStep = 0;
    mTimer = 0.0f;
}

void RPBsbCamera::CalcState1() {
    RPUtlVec3 ballPos = mpBall->mpPhysics->GetPos();
    RPUtlVec3 ballDir = mpBall->mpPhysics->GetVel();

    f32 speed = nw4r::math::VEC3Len(&ballDir);
    Normalize(&ballDir);

    if (mPath == 0) {
        if (ballDir.y > FLY_DIR_Y && speed > FLY_SPEED) {
            SetNextState(&mState3);
        } else if (mTimer > PITCH_FRAMES) {
            SetNextState(&mState8);
        } else if (!IsInField(ballPos)) {
            SetNextState(&mState0);
        }
    } else if (mTimer > PITCH_FRAMES) {
        SetNextState(&mState8);
    }

    mTimer += FRAME_STEP;
}

void RPBsbCamera::EnterState2() {
    mStep = 0;
    unk28C = 0.0f;
    unk288 = 0.0f;
    unk284 = 0.0f;
    mTimer = 0.0f;
}

// NOTE: Six instructions differ, all in the registers of the first height scale
// (between FLY_HEIGHT_0 and FLY_HEIGHT_1). Lerp, a local for the ratio or the
// range, and other operand orders did not fix them.
void RPBsbCamera::CalcState2() {
    RPUtlVec3 ballPos = mpBall->mpPhysics->GetPos();
    RPUtlVec3 pos;
    pos = mpData->mPos;
    RPUtlVec3 target;
    target = mpData->mTarget;
    f32 fovy = mpData->mFovy;

    switch (mStep) {
    case 0: {
        target = target + (ballPos - target) * FLY_TARGET_RATE;

        if (mpBall->mpPhysics->mTime > FLY_WAIT_TIME) {
            mIsBallFollowed = true;
            mRiseRate = 0.0f;
            mStep++;
        }
        break;
    }

    case 1: {
        if (mpBall->mpPhysics->unkAA) {
            int attribute = mpBall->mpHit->attribute;
            if (attribute == 9 || attribute == 12 || attribute == 10) {
                mIsBallFollowed = false;
            }
        }

        if (mIsBallFollowed) {
            mLastBallPos = mpBall->mpPhysics->GetPos();
        }

        ballPos = mLastBallPos;
        target = target + (ballPos - target) * FLY_TARGET_RATE;

        RPUtlVec3 diff;
        diff = ballPos - mHomePos;
        f32 dist = nw4r::math::VEC3Len(&diff);

        f32 height = pos.y;
        if (dist > FLY_RISE_DIST_1) {
            height = FLY_RISE_HEIGHT;
        } else if (dist > FLY_RISE_DIST_0) {
            f32 t = (dist - FLY_RISE_DIST_0) /
                    (FLY_RISE_DIST_1 - FLY_RISE_DIST_0);
            height = t * (FLY_RISE_HEIGHT - height) + height;
        }

        mRiseRate += FLY_RISE_ACCEL;
        if (mRiseRate > RISE_RATE_MAX) {
            mRiseRate = RISE_RATE_MAX;
        }
        pos.y = mRiseRate * (height - pos.y) + pos.y;

        f32 heightScale = 1.0f;
        f32 height2 = ballPos.y;
        if (height2 <= FLY_HEIGHT_0) {
            heightScale = FLY_FOVY_MIN;
        } else if (height2 <= FLY_HEIGHT_1) {
            heightScale = (heightScale - FLY_FOVY_MIN) *
                              Rate(height2, FLY_HEIGHT_0, FLY_HEIGHT_1) +
                          FLY_FOVY_MIN;
        } else if (height2 > FLY_HEIGHT_3) {
            heightScale = FLY_FOVY_MAX;
        } else if (height2 > FLY_HEIGHT_2) {
            // The original uses the scale here instead of the height
            heightScale = (FLY_FOVY_MAX - heightScale) *
                              Rate(heightScale, FLY_HEIGHT_2, FLY_HEIGHT_3) +
                          heightScale;
        }

        f32 distScale = 1.0f;
        if (dist > FLY_ZOOM_DIST_1) {
            distScale = FLY_FOVY_MIN;
        } else if (dist > FLY_ZOOM_DIST_0) {
            distScale = distScale -
                        (distScale - FLY_FOVY_MIN) *
                            Rate(dist, FLY_ZOOM_DIST_0, FLY_ZOOM_DIST_1);
        }

        f32 scale = heightScale > distScale ? heightScale : distScale;
        if (!sIsHeightZoom) {
            scale = distScale;
        }
        if (!sIsDistZoom) {
            scale = heightScale;
        }
        if (!sIsDistZoom && !sIsHeightZoom) {
            scale = 1.0f;
        }

        fovy = FLY_FOVY_RATE * (mBaseFovy * scale - fovy) + fovy;
        fovy = Clamp(fovy, mBaseFovy * FLY_FOVY_MIN, mBaseFovy * FLY_FOVY_MAX);
        break;
    }
    }

    mpData->mPos = pos;
    mpData->mTarget = target;
    mpData->mFovy = fovy;
    mTimer += FRAME_STEP;
}

void RPBsbCamera::EnterState3() {
    mStep = 0;
    mTimer = 0.0f;
}

void RPBsbCamera::CalcState3() {
    RPUtlVec3 ballPos = mpBall->mpPhysics->GetPos();
    RPUtlVec3 ballVel = mpBall->mpPhysics->GetVel();
    RPUtlVec3 pos;
    pos = mpData->mPos;
    RPUtlVec3 target;
    target = mpData->mTarget;
    f32 fovy = mpData->mFovy;

    // Not used
    RPUtlVec3 diff = ballPos - pos;

    switch (mStep) {
    case 0:
        if (mTimer > HIT_WAIT_FRAMES) {
            mStep++;
            unk28C = 0.0f;
            unk288 = 0.0f;
            unk284 = 0.0f;
        }

        if (!IsInField(ballPos)) {
            SetNextState(&mState0);
        }
        break;

    case 1: {
        RPUtlVec3 dir = ballPos - mHomePos;
        dir.y = 0.0f;
        nw4r::math::VEC3Normalize(&dir, &dir);

        mPosTo = mHomePos - dir * HIT_BACK_DIST;
        mPosTo.y = HIT_POS_Y;

        RPUtlVec3 targetDir;
        targetDir = dir;
        targetDir.y = HIT_DIR_Y;
        mTargetTo = mPosTo + targetDir * HIT_TARGET_DIST;

        mFovyTo = HIT_FOVY;
        mTimer = 0.0f;
        mStep++;
        // fallthrough
    }

    case 2: {
        // The original does not use the ratio
        f32 ratio = mTimer / HIT_MOVE_FRAMES;
        if (ratio > 1.0f) {
            ratio = 1.0f;
        }

        pos = pos + (mPosTo - pos) * HIT_RATE;
        target = target + (mTargetTo - target) * HIT_RATE;
        fovy = HIT_RATE * (mFovyTo - fovy) + fovy;

        if (sIsHitEnd) {
            if (mMode == 6) {
                if (mTimer > HIT_FRAMES) {
                    SetNextState(&mState8);
                }
            } else if ((ballVel.y < 0.0f && ballPos.y < HIT_FALL_HEIGHT) ||
                       unk20D) {
                mIsBallFollowed = true;
                mRiseRate = 0.0f;
                mStep++;
            }
        }
        break;
    }

    case 3:
        mRiseRate += HIT_RISE_ACCEL;
        if (mRiseRate > RISE_RATE_MAX) {
            mRiseRate = RISE_RATE_MAX;
        }

        pos.y = mRiseRate * (HIT_RISE_HEIGHT - pos.y) + pos.y;
        fovy = HIT_FOVY_RATE * (mBaseFovy * HIT_FOVY_SCALE - fovy) + fovy;
        break;
    }

    mpData->mPos = pos;
    mpData->mTarget = target;
    mpData->mFovy = fovy;
    mTimer += FRAME_STEP;
}

void RPBsbCamera::EnterState4() {
    const RPBsbCameraData* pData = mpData;

    mStep = 0;
    mTimer = 0.0f;
    mReturnStep = RETURN_STEP;
    mFallSpeed = 0.0f;
    mPosFrom = pData->mPos;
    mTargetFrom = pData->mTarget;
}

void RPBsbCamera::CalcState4() {
    RPUtlVec3 pos;
    pos = mpData->mPos;
    RPUtlVec3 target;
    target = mpData->mTarget;
    f32 fovy = mpData->mFovy;

    switch (mStep) {
    case 0:
        if (mTimer > RETURN_WAIT_FRAMES) {
            mStep++;
            mReturnRatio = 0.0f;
            mTimer = 0.0f;
        }
        break;

    case 1:
        sReturnTarget.x = mBaseTarget.x;
        sReturnTarget.z = mBaseTarget.z;

        mReturnStep -= RETURN_STEP_DECEL;
        if (mReturnStep < RETURN_STEP_MIN) {
            mReturnStep = RETURN_STEP_MIN;
        }

        target = mTargetFrom + (sReturnTarget - mTargetFrom) * mReturnRatio;
        pos = mPosFrom + (mBasePos - mPosFrom) * mReturnRatio;
        fovy = RETURN_FOVY_RATE * (RETURN_FOVY - fovy) + fovy;

        mReturnRatio += mReturnStep;
        if (mReturnRatio > 1.0f) {
            mTimer = 0.0f;
            mStep++;
        }
        break;

    case 2:
        if (mTimer > RETURN_END_FRAMES) {
            mStep++;
            mFallSpeed = 0.0f;
            mTimer = 0.0f;
        }
        break;

    case 3:
        mFallSpeed += RETURN_FALL_ACCEL;
        target.y -= mFallSpeed;
        if (target.y < mBaseTarget.y) {
            target.y = mBaseTarget.y;
        }

        target.x = RETURN_RATE * (mBaseTarget.x - target.x) + target.x;
        target.z = RETURN_RATE * (mBaseTarget.z - target.z) + target.z;
        pos = pos + (mBasePos - pos) * RETURN_RATE;

        fovy -= mFallSpeed * RETURN_FOVY_SPEED;
        if (fovy < mBaseFovy) {
            fovy = mBaseFovy;
        }

        if (mTimer > RETURN_FRAMES) {
            mStep++;
        }
        break;

    case 4:
        break;
    }

    mpData->mPos = pos;
    mpData->mTarget = target;
    mpData->mFovy = fovy;
    mTimer += FRAME_STEP;
}

void RPBsbCamera::EnterState5() {}

void RPBsbCamera::CalcState5() {
    RPUtlVec3 pos;
    pos = mpData->mPos;
    RPUtlVec3 target;
    target = mpData->mTarget;
    const RPBsbCameraData& rData = FindCameraData(20);

    mpData->mPos = RPBsbLerp(pos, rData.mPos, BATTER_RATE);
    mpData->mTarget = RPBsbLerp(target, rData.mTarget, BATTER_RATE);
}

void RPBsbCamera::EnterState6() {
    mStep = 0;
    mTimer = 0.0f;
    mFovyTo = FACE_FOVY;
    mFovyFrom = mpData->mFovy;

    const RPBsbCameraData& rData = FindCameraData(19);
    RPBsbAvatar* pAvatar = mpAvatar;
    mFacePosFrom = mpData->mPos;
    mPosTo = rData.mPos;

    if (pAvatar->mIsLeftHanded) {
        SwapXZ(&mPosTo);
    }

    RPUtlVec3 dir;
    RPUtlVec3 offset(1.0f, 0.0f, 1.0f);
    offset *= FACE_OFFSET_SCALE;

    RPUtlVec3 face = pAvatar->GetPos();
    face.y += FACE_OFFSET_Y;
    face += offset;

    dir = face - mPosTo;
    nw4r::math::VEC3Normalize(&dir, &dir);
    dir *= FACE_TARGET_DIST;
    mTargetTo = mPosTo + dir;

    dir = mpData->mTarget - mpData->mPos;
    nw4r::math::VEC3Normalize(&dir, &dir);
    dir *= FACE_TARGET_DIST;
    mFaceTargetFrom = mpData->mPos + dir;
}

void RPBsbCamera::CalcState6() {
    RPUtlVec3 pos;
    pos = mpData->mPos;
    RPUtlVec3 target;
    target = mpData->mTarget;
    f32 fovy = mpData->mFovy;

    switch (mStep) {
    case 0: {
        f32 ratio = mTimer / FACE_FRAMES;
        f32 zoom = (mTimer - FACE_ZOOM_START) / FACE_ZOOM_FRAMES;
        ratio = Clamp(ratio, 0.0f, 1.0f);
        zoom = Clamp(zoom, 0.0f, 1.0f);

        target = RPBsbLerp(mFaceTargetFrom, mTargetTo, ratio);
        pos = RPBsbLerp(mFacePosFrom, mPosTo, ratio);
        fovy = Lerp(mFovyFrom, mFovyTo, zoom);
        mTimer += FRAME_STEP;

        if (mTimer > FACE_LOOK_FRAME) {
            mpAvatar->mIsLooking = true;
            mpAvatar->mLookPos = pos;
        }

        if (mTimer > FACE_ZOOM_START + FACE_ZOOM_FRAMES) {
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 1:
        mTimer += FRAME_STEP;
        if (mTimer > FACE_WAIT_FRAMES) {
            SetNextState(&mState6);
        }
        break;
    }

    mpData->mPos = pos;
    mpData->mTarget = target;
    mpData->mFovy = fovy;
    mTimer += FRAME_STEP;
}

void RPBsbCamera::EnterState7() {
    const RPBsbCameraData* pData;

    if (EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_STD) {
        pData = &FindCameraData(14);
    } else {
        pData = &FindCameraData(12);
    }

    mpData->mPos = pData->mPos;
    mpData->mTarget = pData->mTarget;
    mpData->mFovy = pData->mFovy;
}

void RPBsbCamera::CalcState7() {}

void RPBsbCamera::EnterState8() {
    mTimer = 0.0f;
    mStep = 0;
    mLookRatio = 0.0f;

    RPUtlVec3 ballPos = mpBall->mpPhysics->GetPos();
    const RPBsbCameraData* pData;

    if (ballPos.x > ballPos.z) {
        pData = &FindCameraData(21);
    } else {
        pData = &FindCameraData(22);
    }

    mpData->mPos = pData->mPos;
    mpData->mTarget = ballPos;

    if (mpSequence != NULL) {
        mpSequence->ShowPitcher(FALSE, TRUE);
    }
}

void RPBsbCamera::CalcState8() {
    RPUtlVec3 ballPos = mpBall->mpPhysics->GetPos();
    RPUtlVec3 ballVel = mpBall->mpPhysics->GetVel();
    RPUtlVec3 ground;
    ground = ballPos;
    ground.y = SIDE_LOOK_HEIGHT;
    RPUtlVec3 look;
    RPBsbFielderManager* pFielderManager = mpFielderManager;
    RPUtlVec3 target;
    target = mpData->mTarget;

    if (ballVel.y > 0.0f && 0.0f == mLookRatio) {
        look = ballPos;
    } else {
        look = ballPos + (ground - ballPos) * mLookRatio;

        mLookRatio += SIDE_LOOK_STEP;
        if (mLookRatio > 1.0f) {
            mLookRatio = 1.0f;
        }
    }

    ground.y = 0.0f;
    f32 dist = nw4r::math::VEC3Len(&ground);
    f32 ratio = Clamp((dist - SIDE_DIST_NEAR) /
                          (SIDE_DIST_FAR - SIDE_DIST_NEAR),
                      0.0f, 1.0f);

    f32 fovy;
    if (unk20D) {
        fovy = mpData->mFovy;
        fovy += SIDE_FOVY_STEP;
        if (fovy > SIDE_FOVY_MAX) {
            fovy = SIDE_FOVY_MAX;
        }
    } else {
        fovy = ratio * (SIDE_FOVY_FAR - SIDE_FOVY_NEAR) + SIDE_FOVY_NEAR;
    }

    switch (mStep) {
    case 0:
        if (!unk20D && mpBall->mpPhysics->unkA9) {
            mTimer = 0.0f;
            mCatchCurve.Set(0.0f, NW4R_MATH_PI / 2.0f);
            mStep++;
        }
        break;

    case 1:
        fovy = Lerp(mpData->mFovy, fovy * SIDE_CATCH_FOVY,
                        SIDE_CATCH_FOVY_RATE);

        if (pFielderManager != NULL) {
            int position;
            if (pFielderManager->IsAnyVF_0x50(&position)) {
                mpFielder = pFielderManager->FindFielder(position);
                mStep++;
            }
        }
        break;

    case 2:
        if (mpFielder->unk408) {
            fovy = Lerp(mpData->mFovy, fovy * SIDE_FIELDER_FOVY,
                        SIDE_CATCH_FOVY_RATE);

            look = mpFielder->GetPos();
            look.y += SIDE_FIELDER_HEIGHT;
        } else {
            fovy = Lerp(mpData->mFovy, fovy * SIDE_CATCH_FOVY,
                        SIDE_CATCH_FOVY_RATE);
        }
        break;
    }

    target = target + (look - target) * SIDE_RATE;
    mTimer += FRAME_STEP;
    mpData->mTarget = target;
    mpData->mFovy = fovy;
}

void RPBsbCamera::EnterState9() {
    RPBsbAvatar* pAvatar = mpAvatar;

    mStep = 0;
    mTimer = 0.0f;

    switch (mMode) {
    case 1:
        if (pAvatar != NULL && pAvatar->mIsLeftHanded) {
            SetBase(FindCameraData(16));
        } else {
            SetBase(FindCameraData(15));
        }
        break;

    case 2:
        if (pAvatar != NULL && pAvatar->mIsLeftHanded) {
            SetBase(FindCameraData(18));
        } else {
            SetBase(FindCameraData(17));
        }
        break;
    }

    SetDataToBase();
}

// NOTE: Only the load of BASE_RATE differs, see CalcState0.
void RPBsbCamera::CalcState9() {
    RPUtlVec3 pos;
    pos = mpData->mPos;
    RPUtlVec3 target;
    target = mpData->mTarget;
    f32 fovy = mpData->mFovy;

    mpData->mPos = pos + (mBasePos - pos) * BASE_RATE;
    mpData->mTarget = target + (mBaseTarget - target) * BASE_RATE;
    mpData->mFovy = BASE_RATE * (mBaseFovy - fovy) + fovy;
}

void RPBsbCamera::EnterState10() {
    mStep = 0;
    mTimer = 0.0f;
    mTurnSpeed = TURN_SPEED;

    RPBsbCameraData data;
    data.mPos = sTurnPos;
    data.mUp.x = 0.0f;
    data.mUp.y = 1.0f;
    data.mUp.z = 0.0f;
    data.mTarget = sTurnTarget;
    data.mFovy = TURN_FOVY;
    SetData(data);

    if (mpSequence != NULL) {
        mpSequence->ShowPitcher(FALSE, TRUE);
    }
}

void RPBsbCamera::CalcState10() {
    nw4r::math::MTX34 mtx;
    RPUtlVec3 pos;
    pos = mpData->mPos;
    RPUtlVec3 target;
    target = mpData->mTarget;
    RPUtlVec3 dir = target - pos;

    RPUtlVec3 axis(0.0f, 1.0f, 0.0f);
    RPUtlMath::RotAxisRad(&mtx, &axis, mTurnSpeed);
    dir = RPUtlMath::MultVec(mtx, dir);

    mTurnSpeed *= TURN_SPEED_RATE;
    mTimer += FRAME_STEP;
    mpData->mTarget = pos + dir;
}

void RPBsbCamera::EnterState11() {
    bool isZoom = true;

    mStep = 0;
    mTimer = 0.0f;

    RPBsbCameraData data;

    switch (mMode) {
    case 13:
        data = FindCameraData(24);
        break;

    case 15:
        data = FindCameraData(27);
        break;

    case 16:
        data = FindCameraData(28);
        break;

    case 17:
        data = FindCameraData(29);
        break;

    case 18:
        data = FindCameraData(30);
        break;

    case 19:
        data = FindCameraData(31);
        isZoom = false;
        break;
    }

    if (isZoom) {
        data.mFovy *= ZOOM_FOVY_SCALE;
        mZoomSpeed = ZOOM_SPEED;
        mZoomAccel = ZOOM_ACCEL;
    } else {
        mZoomSpeed = 0.0f;
        mZoomAccel = 0.0f;
    }

    if (mpAvatar->mIsLeftHanded) {
        SwapXZ(&data.mPos);
        SwapXZ(&data.mTarget);
    }

    SetData(data);

    if (mpSequence != NULL) {
        mpSequence->HidePitcherFielder1();
    }
}

void RPBsbCamera::CalcState11() {
    f32 fovy = mpData->mFovy;

    mZoomSpeed += mZoomAccel;
    if (mZoomSpeed < 0.0f) {
        mZoomSpeed = 0.0f;
    }

    fovy -= mZoomSpeed;
    mpData->mFovy = fovy;
}

void RPBsbCamera::EnterState12() {
    mTimer = 0.0f;
    mStep = 0;
    mMoveCurve.Set(-NW4R_MATH_PI / 2.0f, NW4R_MATH_PI / 2.0f);

    switch (mMode) {
    case 14:
        mMoveFrom = FindCameraData(25);
        mMoveTo = FindCameraData(26);
        mMoveCurve.step = MOVE_STEP_0;
        break;

    case 21:
        mMoveFrom = FindCameraData(33);
        mMoveTo = FindCameraData(34);
        mMoveCurve.step = MOVE_STEP_1;

        for (int i = 0; i < MOVE_SKIP_FRAMES; i++) {
            mMoveCurve.Advance();
        }
        break;
    }

    SetData(mMoveFrom);
}

void RPBsbCamera::CalcState12() {
    mMoveCurve.Advance();
    f32 ratio = mMoveCurve.Get();

    mpData->mPos = RPBsbLerp(mMoveFrom.mPos, mMoveTo.mPos, ratio);
    mpData->mTarget = RPBsbLerp(mMoveFrom.mTarget, mMoveTo.mTarget, ratio);
}

void RPBsbCamera::EnterState13() {
    mStep = 0;
    mTimer = 0.0f;
    mTurnAngle = 0.0f;
    unk3A8 = 0.0f;

    RPBsbCameraData data;

    switch (mMode) {
    case 20:
        data = FindCameraData(32);
        break;
    }

    SetData(data);
    SetBase(data);
}

void RPBsbCamera::CalcState13() {
    nw4r::math::MTX34 mtx;
    RPUtlVec3 dir = mBaseTarget - mBasePos;

    mTurnAngle += TURN_BASE_SPEED;
    if (mTurnAngle > 2.0f * NW4R_MATH_PI) {
        mTurnAngle -= 2.0f * NW4R_MATH_PI;
    }

    RPUtlVec3 axis(0.0f, 1.0f, 0.0f);
    RPUtlMath::Identity(&mtx);
    RPUtlMath::RotAxisRad(&mtx, &axis, mTurnAngle);
    dir = RPUtlMath::MultVec(mtx, dir);

    mpData->mTarget = mBasePos + dir;
}

bool RPBsbCamera::IsInField(const nw4r::math::VEC3& rPos) const {
    static RPUtlVec3 sOffset(-5.0f, 0.0f, -5.0f);

    RPUtlVec3 corner = mHomePos + sOffset;
    if (rPos.x + rPos.z + -1.0f * corner.x + -1.0f * corner.z < 0.0f) {
        return false;
    }

    if (rPos.x < sFieldCorner.x || rPos.z < sFieldCorner.z) {
        return false;
    }

    return true;
}

void RPBsbCamera::SetShadowEnable(bool enable) {
    RPGrpDrawPathDOF* pDOF = RPGrpModelManager::GetCurrent()
                                 ->GetDrawPathManager(0)
                                 ->GetDrawPathDOF();

    if (enable) {
        pDOF->On();
    } else {
        pDOF->Off();
    }

    unk20E = enable;
}
