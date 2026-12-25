#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>

#include <Pack/RPAudio/archive/rp_Bsb_sound.h>
#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpShadowTexture.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBatter.h>
#include <Pack/RPSports/RPBsbScene/RPBsbField.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSound3DActor.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSoundActor.h>
#include <Pack/RPUtility/RPUtlMath.h>
#include <Pack/RPUtility/RPUtlShadowDrawer.h>
#include <egg/gfxe.h>
#include <float.h>

// NOTE: The names of the static variables are guesses.

static const char* sFileName = "model/G3D/bbl_Ball.brres";
static const char* sModelName = "bbl_Ball";

static GXColor sUnusedColor0 = {0, 0, 180, 0};

//! A spin below this makes the air drag of a batted ball stronger
static f32 sDragSpin = 10.0f;
//! Air drag, as a part of the velocity
static f32 sDrag = 0.0005f;
//! How much the spin bends the flight of a pitch and of a batted ball, to the
//! side (XZ) and up or down (Y)
static f32 sPitchCurveXZ = 0.008f;
static f32 sFlyCurveXZ = 0.002f;
static f32 sPitchCurveY = 0.0021f;
static f32 sFlyCurveY = 0.002f;
//! Rotation of the model per frame for a spin of 1 (radians)
static f32 sRotateScale = 0.5f;
//! Height from which a high ball makes a sound
static f32 sHighBall = 130.0f;

//! Rotation and size of the cylinder that draws the shadow
static EGG::Matrix34f sShadowMtx;
static GXColor sUnusedColor1 = sUnusedColor0;
static RPBsbBallPhysics sUnusedPhysics;

static inline f32 Clamp(f32 x, f32 min, f32 max) {
    if (x > max) {
        x = max;
    } else if (x < min) {
        x = min;
    }
    return x;
}

static inline void SetVec(nw4r::math::VEC3* pVec, f32 x, f32 y, f32 z) {
    pVec->x = x;
    pVec->y = y;
    pVec->z = z;
}

static inline void ScaleVec(nw4r::math::VEC3* pVec, f32 x, f32 y, f32 z) {
    pVec->x *= x;
    pVec->y *= y;
    pVec->z *= z;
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
    return rVec.x * rVec.x + rVec.y * rVec.y + rVec.z * rVec.z <= FLT_EPSILON;
}

/**
 * @brief Stops the ball at the origin and clears its state
 * @details mHeldRotMtx keeps its value.
 */
void RPBsbBallPhysics::Init() {
    static f32 sGravity = -0.01f;

    RPUtlMath::Identity(&mMtx);
    SetVec(&mAccel, 0.0f, sGravity, 0.0f);
    mVel.x = mVel.y = mVel.z = 0.0f;
    mSpin.x = mSpin.y = mSpin.z = 0.0f;
    mSpinAcc.x = mSpinAcc.y = mSpinAcc.z = 0.0f;
    mAddVel.x = mAddVel.y = mAddVel.z = 0.0f;
    mNextSpinAcc.x = mNextSpinAcc.y = mNextSpinAcc.z = 0.0f;
    mIsTouching = false;
    mIsLanded = false;
    mIsJustHit = false;
    mIsFlying = false;
    mIsHeld = false;
    mIsCaught = false;
    mTime = 0.0f;
    mAddTimer = -1.0f;
    mSlowTimer = 0.0f;
    mSlowRate = 0.0f;
    mOwner = -1;
}

/**
 * @brief Tests whether a player holds the ball
 *
 * @param owner RPBsbAvatar::mPlayerNo
 */
bool RPBsbBallPhysics::IsHeldBy(int owner) const {
    if (owner == mOwner) {
        return mIsHeld;
    }
    return false;
}

void RPBsbBallPhysics::SetPos(const nw4r::math::VEC3& rPos) {
    SetColumn(&mMtx, 3, rPos);
}

RPUtlVec3 RPBsbBallPhysics::GetPos() {
    RPUtlVec3 pos;
    CopyColumn(mMtx, 3, &pos);
    return pos;
}

/**
 * @brief Changes the pitch into a batted ball
 */
void RPBsbBallPhysics::SetFlying() {
    static f32 sGravity = -0.025f;

    mIsJustHit = true;
    mIsFlying = true;
    SetVec(&mAccel, 0.0f, sGravity, 0.0f);
}

/**
 * @brief Gets the speed from 0 to 1, for the volume of a sound
 */
f32 RPBsbBallPhysics::GetSpeedRatio() const {
    static f32 sSpeedMax = 5.0f;

    return Clamp(PSVECMag(mVel) / sSpeedMax, 0.0f, 1.0f);
}

/**
 * @brief Moves the ball, unless a player holds it, and counts the time
 *
 * @param step Time in frames
 */
void RPBsbBallPhysics::Calc(f32 step) {
    static f32 sTimeMax = 1000000.0f;

    mIsJustHit = false;

    if (mSlowTimer > 0.0f) {
        mSlowTimer -= step;
        step *= mSlowRate;
    }

    if (!mIsHeld) {
        Move(step);
    }

    mTime += step;
    if (mTime > sTimeMax) {
        mTime = sTimeMax;
    }
}

/**
 * @brief Makes the ball roll along a surface
 * @details The spin follows from the part of the velocity along the surface.
 *
 * @param rAxis Normal of the surface
 * @param spin Scale of the spin
 */
void RPBsbBallPhysics::SetSpin(const RPUtlVec3& rAxis, f32 spin) {
    RPUtlVec3 vel;
    vel = mVel;
    RPUtlVec3 side;
    side = RPUtlMath::Project(mVel, rAxis);
    side = vel - side;
    RPUtlVec3 axis;
    axis = rAxis;
    PSVECNormalize(axis, axis);
    PSVECCrossProduct(axis, side, mSpin);
    mSpin *= spin;
}

/**
 * @brief Moves and turns the flying ball
 *
 * @param step Time in frames
 */
void RPBsbBallPhysics::Move(f32 step) {
    RPUtlVec3 accel;
    accel = mAccel;
    RPUtlVec3 vel;
    vel = mVel;
    f32 spin = PSVECMag(mSpin);
    f32 speed = PSVECMag(vel);
    RPUtlVec3 pos;
    f32 x = mMtx._03;
    f32 y = mMtx._13;
    f32 z = mMtx._23;
    SetVec(&pos, x, y, z);

    if (speed > 0.001f) {
        RPUtlVec3 force;

        // Air drag, but not right after a contact with the stadium
        if (mIsFlying && !mIsTouching) {
            f32 scale = sDragSpin - spin;
            if (scale < 0.0f) {
                scale = 0.0f;
            }
            force = vel * -1.0f * sDrag * (1.0f + scale);
            accel += force;
        }

        // The spin bends the path (Magnus effect)
        PSVECNormalize(vel, vel);
        PSVECCrossProduct(mSpin, vel, force);

        if (mIsFlying) {
            f32 y = __fabsf(vel.y);
            RPUtlVec3 flat(vel.x, 0.0f, vel.z);
            // No bend while the ball goes more up or down than forward
            if (y > PSVECMag(flat)) {
                force.x = force.y = force.z = 0.0f;
            } else {
                ScaleVec(&force, sFlyCurveXZ, sFlyCurveY, sFlyCurveXZ);
            }
        } else {
            ScaleVec(&force, sPitchCurveXZ, sPitchCurveY, sPitchCurveXZ);
        }

        accel += force;
    }

    mIsTouching = false;

    // Turn the model. This also turns the position, but SetPos restores it.
    if (spin > 0.0f) {
        static EGG::Matrix34f mtx;
        RPUtlMath::Identity(&mtx);
        RPUtlMath::RotAxisRad(&mtx, &mSpin, step * (spin * sRotateScale));
        PSMTXConcat(mtx, mMtx, mMtx);
    }

    // Break of the pitch
    if (mAddTimer > 0.0f) {
        mAddTimer -= step;
        if (mAddTimer < 0.0f) {
            mVel += mAddVel;
            mSpinAcc = mNextSpinAcc;
        }
    }

    mVel += accel * step;
    pos += mVel * step;
    mSpin += mSpinAcc * step;
    SetPos(pos);
}

/**
 * @brief Constructor. Prepares the matrix of the shadow, too.
 */
RPBsbBall::RPBsbBall()
    : mpPhysics(NULL),
      mIsModelVisible(true),
      mIsVisible(false),
      mIsDropped(false),
      mRadius(1.2f),
      mpTailEffect(NULL),
      mpGlowEffect(NULL),
      mpPointEffect(NULL),
      mHitEffectTimer(-1.0f),
      mpHit(NULL),
      mpShadowTexture(NULL),
      mpSound3D(NULL),
      mpSound(NULL),
      mSide(-1),
      mHighBallSound(-1) {
    RPUtlMath::Identity(&sShadowMtx);
    RPUtlMath::RotXYZRad(&sShadowMtx, NW4R_MATH_PI / 2, 0.0f, 0.0f);

    static RPUtlVec3 scale(1.2f, 5.0f, 1.2f);
    EGG::Matrix34f mtx;
    mtx.makeS(reinterpret_cast<const EGG::Vector3f&>(scale));
    PSMTXConcat(mtx, sShadowMtx, sShadowMtx);

    unkF[0] = 240;
    unkF[1] = 240;
    unkF[2] = 240;
    mScale.x = 1.0f;
    mScale.y = 1.0f;
    mScale.z = 1.0f;
    unk24.x = unk24.y = unk24.z = 0.0f;

    mpPhysics = new RPBsbBallPhysics();
    mpHit = new RPBsbKCol::Result();
}

RPBsbBall::~RPBsbBall() {}

/**
 * @brief Creates the effects and the sounds
 */
void RPBsbBall::Create() {
    mpTailEffect = new RPSysEffect("Bsb_ball_tail01", 0, 0);
    mpPointEffect = new RPSysEffect("Bsb_ballpoint01", 0, 0);
    mpGlowEffect = new RPSysEffect("Bsb_ballglow01", 0, 0);
    mpSound3D = new RPBsbSound3DActor();
    mpSound = new RPBsbSoundActor();
}

/**
 * @brief Loads the model
 */
void RPBsbBall::LoadResource() {
    Load(sFileName, sModelName, static_cast<RPUtlResourceManager::EArchive>(0),
         0, 0);
    RPGrpModel* pModel = mpModel;
    pModel->SetPriorityOpa(12);
    pModel->SetPriorityXlu(12);
    CreateBoundingInfo();

    if (mpShadowTexture != NULL) {
        mpShadowTexture->ResetList();
        mpShadowTexture->setAdjust(1.5f);
        mpShadowTexture->AddModel(mpModel, 1.0f);
    }
}

/**
 * @brief Hides the ball and clears its state for the next pitch
 */
void RPBsbBall::Reset() {
    Hide(false);
    mpPhysics->Init();
    SetHitEffect(false);
    mHitEffectTimer = -1.0f;
    mIsModelVisible = true;
    mIsDropped = false;
    mHighBallSound = -1;
}

/**
 * @brief Shows the ball and starts its glow
 */
void RPBsbBall::Show() {
    if (mIsVisible) {
        return;
    }

    mIsVisible = true;
    if (mpGlowEffect != NULL) {
        mpGlowEffect->create();
    }
    if (mpPointEffect != NULL) {
        mpPointEffect->create();
    }
}

/**
 * @brief Hides the ball and stops it
 *
 * @param force Whether the effects end at once, otherwise they fade out
 */
void RPBsbBall::Hide(bool force) {
    if (!mIsVisible) {
        return;
    }

    mIsVisible = false;
    if (mpGlowEffect != NULL) {
        if (force) {
            mpGlowEffect->forceKill();
        } else {
            mpGlowEffect->fade();
        }
    }
    if (mpPointEffect != NULL) {
        if (force) {
            mpPointEffect->forceKill();
        } else {
            mpPointEffect->fade();
        }
    }
    if (mpTailEffect != NULL) {
        if (force) {
            mpTailEffect->forceKill();
        } else {
            mpTailEffect->fade();
        }
    }
}

/**
 * @brief Sets the velocity and the spin of a pitch
 */
void RPBsbBall::SetPitch(const RPBsbPitch& rPitch) {
    RPBsbBallPhysics* pPhysics = mpPhysics;
    f32 changeTime = rPitch.changeTime;
    pPhysics->mVel = rPitch.vel;
    pPhysics->mSpin = rPitch.spin;
    pPhysics->mSpinAcc = rPitch.spinAcc;
    pPhysics->mAddVel = rPitch.addVel;
    pPhysics->mNextSpinAcc = rPitch.nextSpinAcc;
    pPhysics->mAddTimer = changeTime;
}

/**
 * @brief Turns the ball to a random angle and moves it to the origin
 */
void RPBsbBall::SetRandomRotation() {
    f32 x = RPUtlMath::RandF(100.0f) - 50.0f;
    f32 y = RPUtlMath::RandF(100.0f) - 50.0f;
    f32 z = RPUtlMath::RandF(100.0f) - 50.0f;
    RPUtlVec3 axis(x, y, z);
    PSVECNormalize(axis, axis);
    f32 angle = RPUtlMath::RandF(NW4R_MATH_PI * 2);

    EGG::Matrix34f mtx;
    RPUtlMath::Identity(&mtx);
    RPUtlMath::RotAxisRad(&mtx, &axis, angle);

    RPBsbBallPhysics* pPhysics = mpPhysics;
    pPhysics->mMtx = mtx;
    pPhysics->mHeldRotMtx = mtx;
}

void RPBsbBall::SetSide(int side) {
    mSide = side;
}

/**
 * @brief Copies the flight and the contact of another ball
 * @details The model, the effects and the sounds are not copied.
 */
void RPBsbBall::Copy(RPBsbBall& rOther) {
    *mpPhysics = *rOther.mpPhysics;
    *mpHit = *rOther.mpHit;
    mIsVisible = rOther.mIsVisible;
}

/**
 * @brief Moves the ball and ends the effects of a hit when their time is over
 *
 * @param step Time in frames
 */
void RPBsbBall::Calc(f32 step) {
    if (mIsVisible) {
        mpPhysics->Calc(step);
    }

    if (mHitEffectTimer >= 0.0f) {
        mHitEffectTimer -= step;
        if (mHitEffectTimer < 0.0f) {
            mHitEffectTimer = -1.0f;
            SetHitEffect(false);
            mpGlowEffect->forceKill();
        }
    }
}

/**
 * @brief Draws the ball, moves its effects and plays the sounds of the flight
 */
void RPBsbBall::CalcView() {
    if (!mIsVisible) {
        return;
    }

    if (mIsModelVisible) {
        SetMtx(mScale, mpPhysics->mMtx);
        RPUtlModelDebug::Calc();
        Entry();
    }

    CalcEffectMtx();
    mpTailEffect->setMtx(mTailMtx);
    mpTailEffect->update();
    mpPointEffect->setPos(mEffectPos);
    mpPointEffect->update();
    mpGlowEffect->setPos(mEffectPos);
    mpGlowEffect->update();

    // A ball that touches the stadium and does not jump up is rolling
    if (mpSound3D != NULL && mpPhysics->mIsTouching) {
        f32 velY = mpPhysics->GetVel().y;
        if (velY < 0.05f) {
            f32 volume = mpPhysics->GetSpeedRatio();
            switch (mpHit->attribute) {
            case RPBsbField::EAttribute_Dirt:
            case RPBsbField::EAttribute_FoulDirt: {
                mpSound3D->HoldRoll(SE_LV_BallRollDirt, volume);
                break;
            }

            case RPBsbField::EAttribute_Grass:
            case RPBsbField::EAttribute_FoulGrass: {
                mpSound3D->HoldRoll(SE_LV_BallRollGrass, volume);
                break;
            }
            }
        }
    }

    RPUtlVec3 pos = mpPhysics->GetPos();
    mpSound3D->set3DPosition(pos);

    if (mHighBallSound < 0 && pos.y > sHighBall) {
        mHighBallSound = 0;
        mpSound3D->StartBall(SE_TR_BallFall, mpPhysics->GetSpeedRatio(), 0);
    }
}

/**
 * @brief Turns the tail of the ball to the flight direction
 */
void RPBsbBall::CalcEffectMtx() {
    static RPUtlVec3 front(0.0f, 0.0f, 1.0f);
    static RPUtlVec3 back(0.0f, 0.0f, -1.0f);

    RPUtlVec3 from;
    from = front;
    RPUtlVec3 vel = mpPhysics->GetVel();
    if (IsZero(vel)) {
        vel.x = 0.0f;
        vel.y = 0.0f;
        vel.z = 1.0f;
    }

    RPUtlVec3 side(vel.x, vel.y, 0.0f);
    // From +Z to -Z there is no single shortest rotation
    if (IsZero(side) && vel.z < 0.0f) {
        from = back;
    }

    nw4r::math::QUAT quat;
    RPUtlMath::MakeVectorRotation(&quat, from, vel);
    RPUtlMath::FromQuat(&mTailMtx, quat);
    SetColumn(&mTailMtx, 3, mpPhysics->GetPos());
    mEffectPos = mpPhysics->GetPos();
}

/**
 * @brief Plays the sound of the ball in the mitt of the catcher
 */
void RPBsbBall::PlayMittSound() {
    mpSound3D->StartBall(SE_TR_CatcherCatch, mpPhysics->GetSpeedRatio(), 0);
}

/**
 * @brief Plays the sound of the ball in the glove of a fielder
 */
void RPBsbBall::PlayGloveSound() {
    mpSound3D->StartBall(SE_TR_FieldPlayerCatch, mpPhysics->GetSpeedRatio(), 0);
}

/**
 * @brief Starts the smoke or the grass of a bounce
 *
 * @param attribute RPBsbField::EAttribute of what the ball hits
 */
void RPBsbBall::StartBoundEffect(int attribute) {
    // A ball that only predicts the flight has no effects
    if (mpTailEffect == NULL) {
        return;
    }

    RPUtlVec3 pos = mpPhysics->GetPos();
    pos.y -= mRadius;

    switch (attribute) {
    case RPBsbField::EAttribute_HomeBase:
    case RPBsbField::EAttribute_Base:
    case RPBsbField::EAttribute_Dirt:
    case RPBsbField::EAttribute_FoulDirt: {
        RPSysEffect effect("Bsb_bound_smoke01", 0, 0);
        effect.create();
        effect.setPos(pos);
        effect.update();
        break;
    }

    case RPBsbField::EAttribute_Grass:
    case RPBsbField::EAttribute_FoulGrass: {
        RPSysEffect effect("Bsb_bound_grass01", 0, 0);
        effect.create();
        effect.setPos(pos);
        effect.update();
        break;
    }
    }
}

/**
 * @brief Plays the sound of the last contact
 */
void RPBsbBall::PlayBoundSound() {
    if (mpSound3D != NULL) {
        int attribute = mpHit->attribute;
        mpSound3D->StartBound(attribute, mpPhysics->GetSpeedRatio());
    }
}

/**
 * @brief Turns the tail and the point effect of a batted ball on or off
 */
void RPBsbBall::SetHitEffect(bool on) {
    if (on) {
        if (mpPointEffect != NULL) {
            mpPointEffect->create();
        }
        if (mpTailEffect != NULL) {
            mpTailEffect->create();
        }
    } else {
        if (mpPointEffect != NULL) {
            mpPointEffect->forceKill();
        }
        if (mpTailEffect != NULL) {
            mpTailEffect->forceKill();
        }
    }
}

/**
 * @brief Draws the shadow on the ground (Y = 0)
 * @details It is a shadow volume. The first pass adds the front of a cylinder,
 * the second one subtracts its back. What remains is the ground inside the
 * cylinder. A held ball has no shadow.
 */
void RPBsbBall::DrawShadow() {
    static GXColor sShadowColor = {255, 255, 255, 255};

    if (mIsVisible && !mpPhysics->mIsHeld) {
        RPUtlShadowDrawer shadow;
        shadow.mLocalMtx = sShadowMtx;
        RPUtlVec3 pos = mpPhysics->GetPos();
        pos.y = 0.0f;
        SetColumn(&shadow.mLocalMtx, 3, pos);
        shadow.mColor = sShadowColor;

        EGG::DrawGX::BeginDrawShadowVolume(0);
        EGG::DrawGX::SetVtxState(EGG::DrawGX::VTXTYPE_CYLINDER);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_NOOP);
        GXSetCullMode(GX_CULL_BACK);
        shadow.drawShadow();
        GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ONE, GX_BL_ONE, GX_LO_NOOP);
        GXSetCullMode(GX_CULL_FRONT);
        shadow.drawShadow();
    }
}

RPUtlVec3 RPBsbBallPhysics::GetVel() {
    RPUtlVec3 vel;
    vel = mVel;
    return vel;
}

/**
 * @brief Bounces two balls off each other
 * @details As if both had the same mass, they swap the parts of their
 * velocities along the line between them.
 *
 * @param pOther Other ball
 */
void RPBsbBall::CollideBall(RPBsbBall* pOther) {
    f32 radius = mRadius;
    f32 otherRadius = pOther->mRadius;
    RPBsbBallPhysics* pPhysics = mpPhysics;
    RPBsbBallPhysics* pOtherPhysics = pOther->mpPhysics;

    if (mIsVisible && pOther->mIsVisible) {
        RPUtlVec3 pos = pPhysics->GetPos();
        RPUtlVec3 otherPos = pOtherPhysics->GetPos();
        RPUtlVec3 vel = pPhysics->GetVel();
        RPUtlVec3 otherVel = pOtherPhysics->GetVel();

        RPUtlVec3 diff = otherPos - pos;
        if (PSVECMag(diff) < radius + otherRadius) {
            // Split each velocity along the line between the balls
            RPUtlVec3 dir = pos - otherPos;
            RPUtlVec3 otherDir = otherPos - pos;

            RPUtlVec3 hit = RPUtlMath::Project(vel, dir);
            RPUtlVec3 rest = vel - hit;
            RPUtlVec3 otherHit = RPUtlMath::Project(otherVel, otherDir);
            RPUtlVec3 otherRest = otherVel - otherHit;

            f32 dot = nw4r::math::VEC3Dot(&vel, &dir);
            f32 otherDot = nw4r::math::VEC3Dot(&otherVel, &otherDir);
            // At least one ball must move toward the other
            if (dot < 0.0f || otherDot < 0.0f) {
                pPhysics->mVel = rest + otherHit;
                pPhysics->SetSpin(dir, 1.0f);
                pOtherPhysics->mVel = otherRest + hit;
                pOtherPhysics->SetSpin(otherDir, 1.0f);
            }
        }
    }
}

/**
 * @brief Stands for a function that the linker stripped from the original
 * @details Only its constants and the size of its static variables are known.
 * The name and the body are guesses.
 */
void RPBsbBallStripped(RPUtlVec3* pVec) {
    static nw4r::math::MTX34 sMtx[2];

    pVec->x = 50.0f;
    pVec->y = 1.0f;
    pVec->z = 0.0f;
    pVec[1].x = -1.0f;
    pVec[1].y = 0.05f;
    PSMTXConcat(sMtx[0], sMtx[1], sMtx[0]);
}
