#include <Pack/RPSports/RPGolScene/RPGolPin.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCollision.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlInline.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlMtx.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>

#include <egg/gfxe.h>

#include <revolution/MTX.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

// Limits a value to a range. Defined in RPGolTree.cpp.
extern "C" f32 RPGolTreeClamp(f32 x, f32 min, f32 max);

static const char* sResourceName = "G3D/glf_pin1.brres";
static const char* sModelName = "glf_pin1";
static const char* sShadowName = "glf_pin1b";

//! Flag animations for a weak, a medium and a strong wind
static const char* sAnimNames[] = {"glf_pin1_S", "glf_pin1_M", "glf_pin1_L"};

//! Blend position between the flag animations, by wind speed
static const f32 sWindBlend[] = {0.0f,       0.133f,     0.266f, 0.4f,
                                 0.533f,     0.666f,     0.8f,   0.933f,
                                 1.066f,     1.3f,       1.433f, 1.566f,
                                 1.6f,       1.733f,     1.866f, 2.0f};
//! Speed of the flag animations, by wind speed. UpdateFlag replaces it for the
//! three blended animations, so it only lasts for the shape animation.
static const f32 sWindRate[] = {1.0f, 1.2f, 1.4f, 1.8f, 2.0f, 2.2f, 2.4f, 2.8f,
                                3.0f, 3.2f, 3.4f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f};

//! Height of the pole
static const f32 POLE_HEIGHT = 30.0f;
//! Radius of the pole for the ball
static const f32 POLE_RADIUS = 0.1f;

//! Distance from the ball to the pin at which it fades out, on the green
static const f32 HIDE_DISTANCE = 75.0f;
//! Change of the opacity per frame while the pin fades out
static const f32 FADE_SPEED = 0.02f;

//! Distance from the camera at which the pin starts to grow
static const f32 GROW_DEPTH_MIN = 1000.0f;
//! Distance from the camera at which the pin has its largest size
static const f32 GROW_DEPTH_MAX = 2000.0f;

//! Half length of the sides of the plate that stands for the flag
static const f32 FLAG_HALF_SIZE = 2.8f;
//! Distance from the middle of the plate at which a ball hits it
static const f32 FLAG_HALF_THICKNESS = 2.0f;

RPGolPin::RPGolPin() : mShake(0.0f) {}

static inline void Swap(u16& rA, u16& rB) {
    u16 tmp = rA;
    rA = rB;
    rB = tmp;
}

/**
 * @brief Creates the models of the pin and its shadow, and their animations
 *
 * @param pPlacement Placement in the course data
 * @param unused Number of the object in the course data (not used)
 */
void RPGolPin::Create(Placement* pPlacement, int unused) {
    RPGrpHandle handle = RPGolResourceManager::createModel(
        sResourceName, RPGolResourceManager::EArchive_GameCommon);

    Construct(pPlacement, unused, handle, sModelName, 0, 0, 1, 0x7000, 0);
    RegistAnim(handle, RPGrpModelAnm::Anm_Clr, sModelName, true);
    RegistAnim(handle, RPGrpModelAnm::Anm_Shp, sModelName, true);
    mpModel->SetOptionFlag(RPGrpModel::OptionFlag_10);

    {
        RPGrpModel* pModel = mpModel;
        pModel->CreateBoundingInfo(1);
        pModel->SetCallback(this);

        mFlagJoint1 = pModel->GetJointIndex("glf_flag1");
        mFlagJoint2 = pModel->GetJointIndex("glf_flag2");
        if (mFlagJoint2 < mFlagJoint1) {
            Swap(mFlagJoint1, mFlagJoint2);
        }
    }

    RPGrpModelAnm* pAnm = mpModel->GetModelAnm();
    pAnm->CreateBuffer(RPGrpModelAnm::Anm_Chr, ARRAY_SIZE(sAnimNames));
    for (u32 i = 0; i < ARRAY_SIZE(sAnimNames); i++) {
        pAnm->RegistFromResFile(RPGrpModelAnm::Anm_Chr, static_cast<u8>(i),
                                handle, sAnimNames[static_cast<u8>(i)]);
        pAnm->Start(RPGrpModelAnm::Anm_Chr, static_cast<u8>(i));
        pAnm->SetBlendAnm(RPGrpModelAnm::Anm_Chr, static_cast<u8>(i),
                          static_cast<u8>(i));
        pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Chr, static_cast<u8>(i), 1.0f);
        pAnm->SetBlendWeight(RPGrpModelAnm::Anm_Chr, static_cast<u8>(i), 1.0f,
                             0);
    }

    mShadow.Construct(pPlacement, unused, handle, sShadowName, 0, 0, 1, 0, 0);
    mShadow.RegistAnim(handle, RPGrpModelAnm::Anm_Clr, sShadowName, true);
    mShadow.GetModel()->SetOptionFlag(RPGrpModel::OptionFlag_10);

    mMaxFrame =
        mpModel->GetModelAnm()->GetNumFrame(RPGrpModelAnm::Anm_Clr, 0) - 1.0f;
}

/**
 * @brief Tests whether a ground attribute is the green or the hole
 */
static inline BOOL IsGreenAttr(u16 attr) {
    return attr == RPGolKColManager::EAttribute_Green ||
           attr == RPGolKColManager::EAttribute_CupSide ||
           attr == RPGolKColManager::EAttribute_Cup;
}

/**
 * @brief Tests whether two points are close to each other on the ground
 */
static inline BOOL IsNearXZ(const RPGolVec3& rA, const RPGolVec3& rB,
                            f32 dist) {
    return RPGolVec2(rA.x - rB.x, rA.z - rB.z).LenSq() < dist * dist;
}

/**
 * @brief Starts to hide the pin when the ball is near it
 *
 * This is only for a shot from the green. The pin does not come back when the
 * ball moves away: SetupShot shows it again.
 */
inline void RPGolPin::UpdateVisible() {
    if (IsGreenAttr(RPGolPlayerManager::GetInstance()
                        ->GetCurrentPlayer()
                        ->mGroundAttr) &&
        IsNearXZ(*mpPos,
                 RPGolBallManager::GetInstance()->GetCurrentBall()->GetPos(),
                 HIDE_DISTANCE)) {
        if (mIsVisible) {
            mIsVisible = false;
        }
        SetZUpdate(false);
    }
}

/**
 * @brief Moves the flag, fades the pin out and sets its size
 *
 * The pin has its normal size up to GROW_DEPTH_MIN from the camera. From
 * GROW_DEPTH_MAX on it is twice as large.
 */
void RPGolPin::Calc() {
    UpdateFlag();

    UpdateVisible();
    if (!mIsVisible) {
        mAlpha = mAlpha - FADE_SPEED < 0.0f ? 0.0f : mAlpha - FADE_SPEED;
    }

    UpdateFrame();

    f32 depth = RPGolTreeClamp(
        RPGolCameraManager::GetInstance()->GetCurrent()->GetDepth(*mpPos),
        GROW_DEPTH_MIN, GROW_DEPTH_MAX);
    f32 size =
        RPGolUtlInline::Map(1.0f, 2.0f, GROW_DEPTH_MIN, GROW_DEPTH_MAX, depth);
    SetScale(size);
    mShadow.SetScale(size);
}

/**
 * @brief Shows the pin, or hides it at once when the ball is near it
 */
void RPGolPin::SetupShot() {
    mIsVisible = true;
    UpdateVisible();
    mAlpha = mIsVisible ? 1.0f : 0.0f;
    SetZUpdate(true);
    mShake = 0.0f;
}

/**
 * @brief Shows the pin, or hides it at once when the ball is near it
 */
void RPGolPin::Reset() {
    mIsVisible = true;
    UpdateVisible();
    mAlpha = mIsVisible ? 1.0f : 0.0f;
    SetZUpdate(true);
    mShake = 0.0f;
}

/**
 * @brief Calculates the models of the pin and its shadow for drawing
 */
void RPGolPin::CalcModel() {
    mpModel->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_Clr, 0,
                                     (1.0f - mAlpha) * mMaxFrame);
    UpdateMtx();

    RPGolFieldManager::AddShadowModel(RPGolFieldManager::EShadow_Pin, mpModel,
                                      FALSE);
    RPGolFieldManager::SetShadowAlpha(RPGolFieldManager::EShadow_Pin,
                                      1.375f * mAlpha);

    RPGolModel::Calc();
    mpModel->SetCallbackJointIndex(mFlagJoint1);

    mShadow.GetModel()->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_Clr, 0,
                                                (1.0f - mAlpha) * mMaxFrame);
    mShadow.UpdateMtx();
    mShadow.Calc();
}

/**
 * @brief Draws the pole as an orange line, so that it shows from far away
 */
void RPGolPin::DrawLine() {
    RPGolVec3 points[2];
    points[0] = *mpPos;
    points[1] = *mpPos;
    points[1].y += POLE_HEIGHT * mScale.y;

    EGG::DrawGX::BeginDrawLine(EGG::DrawGX::COLORCHAN_COLOR,
                               EGG::DrawGX::ZMODE_XLU);

    GXColor color = {255, 120, 10, 255};
    color.a = 255.0f * mAlpha;
    EGG::DrawGX::DrawLine(points, ARRAY_SIZE(points), color, 6);
}

//! See RPGolCollision::TestCylinder for the parameters
BOOL RPGolPin::TestHitPole(const RPGolVec3& rPos, RPGolVec3* pNormal,
                           f32* pDepth, f32 radius) {
    return RPGolCollision::TestCylinder(rPos, *mpPos, radius, POLE_RADIUS,
                                        POLE_HEIGHT, pNormal, pDepth);
}

/**
 * @brief Bends one joint of the flag down after a hit
 *
 * CalcModel asks for the first flag joint. This function then asks for the
 * second one.
 */
void RPGolPin::EditJointLocalMtx(RPGrpModel* pModel, u16,
                                 nw4r::math::MTX34* pMtx, nw4r::math::VEC3*) {
    Frame frame;
    frame.FromMtx(*pMtx);

    frame.dir.x.y += -2.0f * mShake;
    frame.dir.z.y += -1.0f * mShake;
    RPGolUtlVec::Normalize(frame.dir.x, &frame.dir.x);
    RPGolUtlVec::Normalize(frame.dir.z, &frame.dir.z);
    frame.dir.z.y += 0.3f * mShake;

    frame.ToMtx(pMtx);

    pModel->SetCallbackJointIndex(mFlagJoint2);
}

/**
 * @brief Sets the wind that moves the flag, and turns the flag to the side
 * where the wind blows
 *
 * @param speed Wind speed (0-15)
 * @param angle Wind direction, in radians
 */
void RPGolPin::SetWind(int speed, f32 angle) {
    RPGrpModelAnm* pAnm = mpModel->GetModelAnm();
    f32 blend = sWindBlend[speed];
    f32 rate = sWindRate[speed];

    // Mix two neighbors of the weak, medium and strong animation
    f32 weights[ARRAY_SIZE(sAnimNames)];
    if (blend < 1.0f) {
        weights[0] = 1.0f - blend;
        weights[1] = blend;
        weights[2] = 0.0f;
    } else {
        weights[0] = 0.0f;
        weights[1] = 2.0f - blend;
        weights[2] = blend - 1.0f;
    }

    for (u32 i = 0; i < ARRAY_SIZE(sAnimNames); i++) {
        if (weights[static_cast<u8>(i)] <= 0.0f) {
            pAnm->RemoveBlendAnm(RPGrpModelAnm::Anm_Chr, static_cast<u8>(i), 0);
        } else {
            pAnm->SetBlendAnm(RPGrpModelAnm::Anm_Chr, static_cast<u8>(i),
                              static_cast<u8>(i));
            pAnm->SetBlendWeight(RPGrpModelAnm::Anm_Chr, static_cast<u8>(i),
                                 weights[static_cast<u8>(i)], 0);
        }
        pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Chr, static_cast<u8>(i), rate);
    }
    pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Shp, 0, sWindRate[speed]);

    RPGolUtlMtx::FromRotY(mpDir, angle);
    mWind = speed / 15.0f;
}

/**
 * @brief Computes a * x + b
 */
static inline f32 MulAdd(f32 x, f32 a, f32 b) {
    return x * a + b;
}

/**
 * @brief Moves a point along a direction
 */
static inline void AddScaled(RPGolVec3* pOut, const RPGolVec3& rVec, f32 t) {
    pOut->x += rVec.x * t;
    pOut->y += rVec.y * t;
    pOut->z += rVec.z * t;
}

/**
 * @brief Sets the speed of the three blended flag animations
 */
void RPGolPin::SetFlagRate(f32 rate) {
    RPGrpModelAnm* pAnm = mpModel->GetModelAnm();
    for (u32 i = 0; i < ARRAY_SIZE(sAnimNames); i++) {
        pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Chr, static_cast<u8>(i), rate);
    }
}

/**
 * @brief Lets the shaking fade and moves the plate that the balls hit
 *
 * The flag animations run slower while the flag is bent.
 */
void RPGolPin::UpdateFlag() {
    mShake *= 0.94f;
    SetFlagRate(1.0f - 0.7f * mShake);

    // The plate leans with the flag. It hangs down more in a weak wind.
    mFlag.dir = mDir;
    mFlag.pos = mPos;
    mFlag.dir.z.y -= 0.55f;
    f32 scale = MulAdd(mWind, 0.5f, 0.5f);
    mFlag.dir.z.x *= scale;
    mFlag.dir.z.z *= scale;
    mFlag.pos.y += 26.0f;
    AddScaled(&mFlag.pos, mFlag.dir.z, 3.6f);
}

/**
 * @brief Tests whether a point is close to the flag
 *
 * @param rPos Position of the ball
 * @param[out] pNormal Direction from the flag to the side of the ball. Unset
 * without a hit.
 * @param[out] pDepth Distance to the plate, minus one unit. Negative when the
 * ball is closer than that. Unset without a hit.
 */
BOOL RPGolPin::TestHitFlag(const RPGolVec3& rPos, RPGolVec3* pNormal,
                           f32* pDepth) {
    nw4r::math::MTX34 mtx;
    mFlag.ToMtx(&mtx);
    nw4r::math::MTX34 inv;
    PSMTXInverse(mtx, inv);
    RPGolVec3 local;
    PSMTXMultVec(inv, rPos, local);

    if (local.z * local.z > FLAG_HALF_SIZE * FLAG_HALF_SIZE) {
        return FALSE;
    }
    if (local.y * local.y > FLAG_HALF_SIZE * FLAG_HALF_SIZE) {
        return FALSE;
    }
    if (local.x * local.x > FLAG_HALF_THICKNESS * FLAG_HALF_THICKNESS) {
        return FALSE;
    }

    if (local.x > 0.0f) {
        pNormal->x = mFlag.dir.x.x;
        pNormal->y = mFlag.dir.x.y;
        pNormal->z = mFlag.dir.x.z;
        *pDepth = local.x - 1.0f;
    } else {
        pNormal->x = -mFlag.dir.x.x;
        pNormal->y = -mFlag.dir.x.y;
        pNormal->z = -mFlag.dir.x.z;
        *pDepth = -local.x - 1.0f;
    }
    return TRUE;
}

/**
 * @brief Bends the flag down after a hit
 *
 * @param shake Amount to add. The sum stays at 1 or below.
 */
void RPGolPin::AddShake(f32 shake) {
    mShake = mShake + shake > 1.0f ? 1.0f : mShake + shake;
}
