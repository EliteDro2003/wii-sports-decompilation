#include <Pack/RPGraphics.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPTnsScene/RPTnsAvatarBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallPredict.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDrawManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsReplay.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSound.h>
#include <Pack/RPUtility.h>

#include <cmath>
#include <cstring>
#include <nw4r/math.h>

static const char* sBallModelPath = "G3D/tns_ball_a.brres";
static const char* sBallShadowPath = "bti/shadow.bti";

//! TEV colors of a dead ball that is completely dark
static const GXColor sColor0 = {0x64, 0x80, 0x80, 0x00};
static const GXColor sColor1 = {0x34, 0x4C, 0x4C, 0x00};

//! Speed (per step) from which RPTnsBall::mSpeedRate is 1
static const f32 SPEED_MAX = 1.4f;
//! Largest angle that the model turns in a frame (radians, 45 degrees)
static const f32 TURN_MAX = 0.785f;

// Lines of the court, from its center
static const f32 COURT_WIDTH = 54.9f;    //!< Side line of the doubles court
static const f32 COURT_LENGTH = 118.9f;  //!< Baseline
static const f32 SERVICE_WIDTH = 41.25f; //!< Side line of the singles court
static const f32 SERVICE_LENGTH = 64.6f; //!< Service line

/**
 * @brief Updates mSpeedRate from the velocity
 */
inline void RPTnsBall::CalcSpeedRate() {
    mSpeedRate = nw4r::math::VEC3Len(&mVelocity) / SPEED_MAX;
    if (mSpeedRate > 1.0f) {
        mSpeedRate = 1.0f;
    } else if (mSpeedRate < 0.0f) {
        mSpeedRate = 0.0f;
    }
}

/**
 * @brief Sets the whole trail to the position of the ball
 */
inline void RPTnsBall::ClearTrail() {
    int i = cTrailNum - 1;
    do {
        mTrail[i].x = mPos.x;
        mTrail[i].y = mPos.y;
        mTrail[i].z = mPos.z;
    } while (--i >= 0);
    mpTrail = &mTrail[0];
}

/**
 * @brief Destructor
 */
RPTnsBall::~RPTnsBall() {}

/**
 * @brief Constructor
 */
RPTnsBall::RPTnsBall() : unk264(0.0f, 0.0f) {
    mpSoundObject = new RPTnsSound();
    mpSave = new u8[cSaveNum * sizeof(RPTnsBall)];
    mpPredictSave = new u8[cSaveNum * sizeof(RPTnsBall)];
    mpShadow = new RPUtlSimpleShadow();
    mpPredict = new RPTnsBallPredict();
    mpRecorder = new RPTnsBallRecorder(
        RPTnsMain::GetInstance()->GetReplay()->GetFrameNum());
}

/**
 * @brief Creates the model and loads the texture of the shadow
 * @details The first ball also creates the motion record that all balls share.
 */
void RPTnsBall::LoadResource() {
    RPUtlGameResourceMgr* pGameResMgr = RPUtlGameResourceMgr::instance();

    void* pFile = pGameResMgr->GetFile(
        sBallModelPath, RPUtlGameResourceMgr::EArchive_GameCommon);
    u16 handle = RPGrpModelResManager::GetCurrent()->CreateData(
        RPGrpModelResManager::Type_ResFile, pFile);
    Construct(handle, "tns_ball_a", 2, -1, 0, 0x108);

    if (mpManager->mpRecord == NULL) {
        mpManager->CreateRecord(
            RPTnsMain::GetInstance()->GetReplay()->GetFrameNum(), mpModel);
    }
    mpModel->SetRecord(mpManager->mpRecord);

    mpShadow->SetTexture(static_cast<EGG::ResTIMG*>(pGameResMgr->GetFile(
        sBallShadowPath, RPUtlGameResourceMgr::EArchive_GameCommon)));
}

/**
 * @brief Clears the state of the ball. The position stays
 */
void RPTnsBall::Reset() {
    mVelocity.x = RPUtlDirMath::VEC3_ZERO.x;
    mVelocity.y = RPUtlDirMath::VEC3_ZERO.y;
    mVelocity.z = RPUtlDirMath::VEC3_ZERO.z;
    mState = EState_None;
    mFlags = 0;
    mBoundNum = 0;
    mSpeedRate = 0.0f;
    mpPlayer = NULL;
    mStep = 0;
    mRotation.x = RPUtlDirMath::VEC3_ZERO.x;
    mRotation.y = RPUtlDirMath::VEC3_ZERO.y;
    mRotation.z = RPUtlDirMath::VEC3_ZERO.z;
    mDir = RPUtlDirMath::DIR_IDENTITY;
    mHitFlags = 0;
    mHitHistory = 0;
    mCurve = 0.0f;
    mSwingType = 0;
    mIsActive = FALSE;
    mBrightness = 1.0f;

    ClearTrail();

    mpPredict->Reset();
}

void RPTnsBall::PreCalc() {}

/**
 * @brief Moves the ball by one step and reports its bounces to the rule
 * @details Only the first two bounces after a hit are reported. A tossed ball
 * that falls to the ground goes back to the pool.
 */
void RPTnsBall::SubCalc() {
    RPTnsRuleBase* pRule =
        RPTnsMain::GetInstance()->GetSequenceManager()->GetRule();

    Step(TRUE);

    // The trail is a ring buffer
    nw4r::math::VEC3& rTrail = *mpTrail;
    rTrail.x = mPos.x;
    rTrail.y = mPos.y;
    rTrail.z = mPos.z;
    if (++mpTrail > &mTrail[cTrailNum - 1]) {
        mpTrail = &mTrail[0];
    }

    CalcSpeedRate();

    if (!(mHitFlags & EHit_Ground)) {
        return;
    }

    if (mState == EState_Toss) {
        // The server did not hit it
        RPTnsMain::GetInstance()
            ->GetSequenceManager()
            ->GetRule()
            ->NotifyBallEvent(this, RPTnsRuleBase::EEvent_TossFall);
        RPTnsMain::GetInstance()->GetBallManager()->ReleaseBall(this);
        return;
    }

    if (mBoundNum == 0) {
        u32 area = GetArea();

        if (area & EArea_Out) {
            if (mState == EState_Serve) {
                pRule->NotifyBallEvent(this, RPTnsRuleBase::EEvent_Fault);
            } else {
                pRule->NotifyBallEvent(this, RPTnsRuleBase::EEvent_Out);
            }
        } else if (mpPlayer != NULL &&
                   ((area & EArea_FarEnd) ^ mpPlayer->GetTeam() ^ 1)) {
            // On the side of the player who hit it
            if (mState == EState_Serve) {
                pRule->NotifyBallEvent(this, RPTnsRuleBase::EEvent_Fault);
            } else {
                pRule->NotifyBallEvent(this, RPTnsRuleBase::EEvent_Net);
            }
        } else if (mState == EState_Serve) {
            // The server stands on the right for 0, and on the left for 1
            if ((pRule->mServeSide == 0 && !(area & EArea_ServiceRight)) ||
                (pRule->mServeSide == 1 && !(area & EArea_ServiceLeft))) {
                pRule->NotifyBallEvent(this, RPTnsRuleBase::EEvent_Fault);
            } else if (mHitFlags & EHit_Net) {
                // This never happens: a served ball flies through RPTnsNet
                pRule->NotifyBallEvent(this, RPTnsRuleBase::EEvent_Let);
            }
        } else {
            pRule->NotifyBallEvent(this, RPTnsRuleBase::EEvent_In);
        }
    }

    if (++mBoundNum == 2) {
        pRule->NotifyBallEvent(this, RPTnsRuleBase::EEvent_TwoBounce);
        mFlags &= ~EFlag_FastServe;
    }
}

/**
 * @brief Turns the model, and makes the smoke of a fast serve, once per frame
 */
void RPTnsBall::Calc() {
    f32 len = nw4r::math::VEC3Len(&mRotation);
    if (len > 0.0f) {
        f32 inv = 1.0f / len;
        nw4r::math::VEC3 axis;
        axis.x = mRotation.x * inv;
        axis.y = mRotation.y * inv;
        axis.z = mRotation.z * inv;
        // One frame has four steps
        f32 angle = len;
        angle *= 4.0f;
        if (angle > TURN_MAX) {
            angle = TURN_MAX;
        } else if (angle < -TURN_MAX) {
            angle = -TURN_MAX;
        }

        nw4r::math::VEC3 local;
        RPUtlDirMath::WorldToLocal(&local, mDir, axis);
        nw4r::math::MTX34 mtx;
        nw4r::math::MTX34RotAxisRad(&mtx, &local, angle);
        RPUtlDirMath::MultLocal(&mDir, mDir, mtx);
    }

    mpSoundObject->set3DPosition(mPos);
    mScale.x = mScale.y = mScale.z = 0.25f;
    CalcColor();

    RPTnsReplay* pReplay = RPTnsMain::GetInstance()->GetReplay();
    if (pReplay->GetState() != RPUtlMotionRecorder::STATE_PLAY &&
        (mFlags & EFlag_FastServe)) {
        // Every second frame
        if (mFlags & EFlag_Smoke) {
            mFlags &= ~EFlag_Smoke;

            RPSysEffect effect("Tns_ball_rocketserve", 0, 0);
            effect.create();
            effect.setPos(mPos);
            effect.update();

            nw4r::math::MTX34 mtx;
            mtx._03 = mPos.x;
            mtx._13 = mPos.y;
            mtx._23 = mPos.z;
            pReplay->AddKey(RPTnsReplay::EKey_RocketServe, mtx, 0);
        } else {
            mFlags |= EFlag_Smoke;
        }
    }
}

/**
 * @brief Records the ball or plays its record, and updates the model
 * @details This runs for every ball of the pool. Without a visible ball,
 * mViewPos is at the server.
 */
void RPTnsBall::CalcModel() {
    RPTnsReplay* pReplay = RPTnsMain::GetInstance()->GetReplay();
    u16 end = pReplay->GetEnd();
    f32 frame = pReplay->GetFrame();

    switch (pReplay->GetState()) {
    case RPUtlMotionRecorder::STATE_RECORD:
        if (mIsActive) {
            mpModel->GetRecord()->SetRecord(end);
        }
        mRecord.isVisible = mIsActive;
        mpRecorder->Record(end, mRecord);
        break;

    case RPUtlMotionRecorder::STATE_STOP:
        mRecord.isVisible = mIsActive;
        break;

    case RPUtlMotionRecorder::STATE_PLAY:
        mpModel->GetRecord()->SetPlay(frame);
        mpRecorder->Play(frame, mRecord);
        break;
    }

    RPUtlModel::Calc();

    if (mRecord.isVisible) {
        const nw4r::math::MTX34* pMtx = mpModel->GetScnObj()->GetMtxPtr(
            nw4r::g3d::ScnObj::MTX_LOCAL);
        mViewPos.x = pMtx->_03;
        mViewPos.y = pMtx->_13;
        mViewPos.z = pMtx->_23;
    } else {
        int server = RPTnsMain::GetInstance()
                         ->GetSequenceManager()
                         ->GetRule()
                         ->GetServer();
        const nw4r::math::VEC3& rPos = RPTnsMain::GetInstance()
                                           ->GetPlayerManager()
                                           ->GetPlayer(server)
                                           ->mpAvatar->mViewPos;
        mViewPos.x = rPos.x;
        mViewPos.y = rPos.y;
        mViewPos.z = rPos.z;
    }
}

void RPTnsBall::Entry() {
    if (mRecord.isVisible) {
        RPUtlModel::Entry();
    }
}

/**
 * @brief Tosses the ball straight up for a serve
 *
 * @param pPos Start position
 * @param power Strength (0-1)
 * @return Whether the ball was tossed. A ball that is in a toss already is not
 */
BOOL RPTnsBall::Toss(const nw4r::math::VEC3* pPos, f32 power) {
    if (mState == EState_Toss) {
        return FALSE;
    }

    mPos.x = pPos->x;
    mPos.y = pPos->y;
    mPos.z = pPos->z;

    ClearTrail();

    mVelocity.x = 0.0f;
    mVelocity.y = (0.35f - 0.2f) * power + 0.2f;
    mVelocity.z = 0.0f;
    mBoundNum = 0;
    mState = EState_Toss;
    mRotation.x = RPUtlDirMath::VEC3_ZERO.x;
    mRotation.y = RPUtlDirMath::VEC3_ZERO.y;
    mRotation.z = RPUtlDirMath::VEC3_ZERO.z;
    return TRUE;
}

/**
 * @brief Hits the tossed ball
 */
void RPTnsBall::Serve(const nw4r::math::VEC3* pVelocity,
                      RPTnsPlayer* pPlayer) {
    mVelocity.x = pVelocity->x;
    mVelocity.y = pVelocity->y;
    mVelocity.z = pVelocity->z;
    mBoundNum = 0;
    mpPlayer = pPlayer;
    mStep = 0;
    CalcSpeedRate();
    mState = EState_Serve;
}

/**
 * @brief Hits a ball that is in play
 * @details A dead ball flies too, but stays dead.
 */
void RPTnsBall::Shoot(const nw4r::math::VEC3* pVelocity,
                      RPTnsPlayer* pPlayer) {
    mVelocity.x = pVelocity->x;
    mVelocity.y = pVelocity->y;
    mVelocity.z = pVelocity->z;
    mBoundNum = 0;
    mpPlayer = pPlayer;
    mStep = 0;
    CalcSpeedRate();
    if (mState != EState_Dead) {
        mState = EState_Shot;
    }
    mFlags &= ~EFlag_FastServe;
}

/**
 * @brief Bounces off a surface that does not move
 * @see The other Collide
 */
BOOL RPTnsBall::Collide(const nw4r::math::VEC3* pNormal, f32 depth,
                        f32 friction, f32 bounce) {
    return Collide(&mVelocity, pNormal, depth, friction, bounce);
}

/**
 * @brief Bounces off a surface
 * @details The changes of the position, velocity and rotation go into the
 * ranges of this step. ApplyCollision uses them.
 *
 * @param pVelocity Velocity of the ball, relative to the surface
 * @param pNormal Normal of the surface, which points to the ball
 * @param depth How deep the ball is in the surface
 * @param friction Largest friction, as a part of the speed into the surface
 * @param bounce Part of the speed that comes back
 * @return Whether the ball moved into the surface. Otherwise it is only pushed
 * out
 */
BOOL RPTnsBall::Collide(const nw4r::math::VEC3* pVelocity,
                        const nw4r::math::VEC3* pNormal, f32 depth,
                        f32 friction, f32 bounce) {
    // Push the ball out of the surface
    nw4r::math::VEC3 push;
    push.x = pNormal->x * depth;
    push.y = pNormal->y * depth;
    push.z = pNormal->z * depth;
    mPosRange.Add(push);

    f32 speed = nw4r::math::VEC3Len(&mRotation);
    nw4r::math::VEC3 axis;
    if (speed > 0.0f) {
        f32 inv = 1.0f / speed;
        axis.x = mRotation.x * inv;
        axis.y = mRotation.y * inv;
        axis.z = mRotation.z * inv;
    } else {
        axis.x = RPUtlDirMath::VEC3_ZERO.x;
        axis.y = RPUtlDirMath::VEC3_ZERO.y;
        axis.z = RPUtlDirMath::VEC3_ZERO.z;
    }

    // Velocity that the rotation gives the ball at the contact point. dist is
    // the distance from there to the axis. It is too large when the axis is
    // tilted against the surface.
    f32 dot = pNormal->x * axis.x + pNormal->y * axis.y + pNormal->z * axis.z;
    f32 distSq = mpManager->mSize.radiusSq - dot * dot;
    f32 dist = distSq > 0.0f ? nw4r::math::FSqrt(distSq) : 0.0f;
    f32 surface = speed * dist;
    nw4r::math::VEC3 tangent = RPUtlDirMath::VEC3_ZERO;
    nw4r::math::VEC3Cross(&tangent, pNormal, &axis);
    f32 tangentLen = nw4r::math::VEC3Len(&tangent);
    if (0.0f == tangentLen) {
        tangent.x = RPUtlDirMath::VEC3_ZERO.x;
        tangent.y = RPUtlDirMath::VEC3_ZERO.y;
        tangent.z = RPUtlDirMath::VEC3_ZERO.z;
    } else {
        f32 scale = surface / tangentLen;
        tangent.x *= scale;
        tangent.y *= scale;
        tangent.z *= scale;
    }

    // Split the velocity of that point into the speed into the surface (power)
    // and the velocity along the surface (slip)
    nw4r::math::VEC3 rel;
    rel.x = pVelocity->x + tangent.x;
    rel.y = pVelocity->y + tangent.y;
    rel.z = pVelocity->z + tangent.z;

    f32 power =
        -pNormal->x * rel.x - pNormal->y * rel.y - pNormal->z * rel.z;
    if (power <= 0.0f) {
        return FALSE;
    }

    nw4r::math::VEC3 slip;
    slip.x = pNormal->x * power + rel.x;
    slip.y = pNormal->y * power + rel.y;
    slip.z = pNormal->z * power + rel.z;

    // At the start of a contact, a fast rotation grips more
    if (mFlags & EFlag_InAir) {
        friction *= 0.075f * nw4r::math::FAbs(speed) + 1.0f;
    }

    // Friction can stop the slip only up to this limit
    f32 slipLen = nw4r::math::VEC3Len(&slip);
    f32 limit = power * friction;
    if (slipLen > limit) {
        f32 scale = limit / slipLen;
        slip.x *= scale;
        slip.y *= scale;
        slip.z *= scale;
    }

    // A curving ball also bounces to that side, and loses half of its curve
    nw4r::math::VEC3 side;
    nw4r::math::VEC3Cross(&side, &RPUtlDirMath::VEC3_Y, pVelocity);
    if (RPUtlDirMath::Normalize(&side, side)) {
        f32 spin = 0.1f * mCurve;
        mCurve *= 0.5f;
        slip.x += side.x * spin;
        slip.y += side.y * spin;
        slip.z += side.z * spin;
    }

    power *= 1.0f + bounce;
    push.x = pNormal->x * power - slip.x;
    push.y = pNormal->y * power - slip.y;
    push.z = pNormal->z * power - slip.z;
    mVelocityRange.Add(push);

    // The friction also turns the ball
    nw4r::math::VEC3 force;
    force.x = -slip.x;
    force.y = -slip.y;
    force.z = -slip.z;
    f32 forceLen = nw4r::math::VEC3Len(&force);

    nw4r::math::VEC3 torque;
    nw4r::math::VEC3Cross(&torque, &force, pNormal);
    f32 torqueLen = nw4r::math::VEC3Len(&torque);
    if (0.0f == torqueLen) {
        return TRUE;
    }

    f32 scale = forceLen / torqueLen;
    torque.x *= scale;
    torque.y *= scale;
    torque.z *= scale;
    mRotationRange.Add(torque);
    return TRUE;
}

/**
 * @brief Moves the ball by one step and collides it with the court
 *
 * @param isReal Whether this is not a prediction. A prediction makes no
 * sounds, breaks nothing, and ignores the poles of RPTnsPole
 */
void RPTnsBall::Step(BOOL isReal) {
    mStep++;
    // Duration of a step (0.97)
    f32 time = RPTnsMain::GetInstance()->mStepTime;

    // Drag and gravity
    f32 drag = std::pow(0.9986f, time);
    mVelocity.x *= drag;
    mVelocity.y *= drag;
    mVelocity.z *= drag;
    mRotation.x *= 0.995f;
    mRotation.y *= 0.995f;
    mRotation.z *= 0.995f;
    mVelocity.y += -0.00216f * time;

    // The rotation bends the path (Magnus effect). lift points up for topspin.
    f32 len = nw4r::math::VEC3Len(&mRotation);
    if (len > 0.0f) {
        f32 inv = 1.0f / len;
        nw4r::math::VEC3 axis;
        axis.x = mRotation.x * inv;
        axis.y = mRotation.y * inv;
        axis.z = mRotation.z * inv;

        nw4r::math::VEC3 lift;
        nw4r::math::VEC3 dir;
        if (RPUtlDirMath::Normalize(&dir, mVelocity)) {
            nw4r::math::VEC3Cross(&lift, &dir, &axis);

            if (RPUtlDirMath::Normalize(&lift, lift)) {
                f32 force =
                    5.73f *
                    (len * (time * nw4r::math::VEC3Len(&mVelocity))) / 1000.0f;

                // Weaker on the way to the net: no force behind the baseline,
                // and the full force at the net
                if (mVelocity.z * mPos.z < 0.0f) {
                    f32 ratio = nw4r::math::FAbs(mPos.z) / 125.0f;
                    if (ratio > 1.0f) {
                        ratio = 1.0f;
                    }
                    f32 rest = 1.0f - ratio;
                    force *= rest * rest;
                }

                // Topspin pushes the ball down. Backspin pushes it forward and
                // only a little up.
                f32 angle = lift.y >= 0.0f ? 0.0f : 75.0f;
                f32 up = force * -nw4r::math::CosDeg(angle);
                f32 front = force * nw4r::math::SinDeg(angle);
                mVelocity.x += lift.x * up + dir.x * front;
                mVelocity.y += lift.y * up + dir.y * front;
                mVelocity.z += lift.z * up + dir.z * front;

                // side points to the left of the path
                nw4r::math::VEC3 side;
                nw4r::math::VEC3Cross(&side, &RPUtlDirMath::VEC3_Y, &dir);
                if (RPUtlDirMath::Normalize(&side, side)) {
                    f32 curve = mCurve *
                                (time * -nw4r::math::VEC3Len(&mVelocity)) /
                                1000.0f;
                    mVelocity.x += side.x * curve;
                    mVelocity.y += side.y * curve;
                    mVelocity.z += side.z * curve;
                }
            }
        }
    }

    mPos.x += mVelocity.x * time;
    mPos.y += mVelocity.y * time;
    mPos.z += mVelocity.z * time;

    mHitFlags = 0;
    ClearCollision();
    RPTnsMain::GetInstance()->GetObjManager()->CollideBall(this, isReal);
    ApplyCollision();

    if (mHitFlags & EHit_Stop) {
        mRotation.x = RPUtlDirMath::VEC3_ZERO.x;
        mRotation.y = RPUtlDirMath::VEC3_ZERO.y;
        mRotation.z = RPUtlDirMath::VEC3_ZERO.z;
    }

    if (mHitFlags == 0) {
        mFlags |= EFlag_InAir;
    } else {
        mFlags &= ~EFlag_InAir;
    }
}

void RPTnsBall::Draw() {}

/**
 * @brief Gets the part of the court that the ball is over
 *
 * @return Flags, see EArea
 */
u32 RPTnsBall::GetArea() const {
    u32 area = 0;

    if (mPos.z < 0.0f) {
        area |= EArea_FarEnd;
    }

    f32 width = COURT_WIDTH;
    if (mPos.x > width || mPos.x < -width || mPos.z > COURT_LENGTH ||
        mPos.z < -COURT_LENGTH) {
        area |= EArea_Out;
    } else if (mPos.z <= SERVICE_LENGTH && mPos.z >= -SERVICE_LENGTH &&
               mPos.x <= SERVICE_WIDTH && mPos.x >= -SERVICE_WIDTH) {
        if (mPos.z >= 0.0f) {
            if (mPos.x < 0.0f) {
                area |= EArea_ServiceLeft;
            } else {
                area |= EArea_ServiceRight;
            }
        } else {
            if (mPos.x >= 0.0f) {
                area |= EArea_ServiceLeft;
            } else {
                area |= EArea_ServiceRight;
            }
        }
    }

    return area;
}

/**
 * @brief Finds where the ball will be
 * @details The ball itself is back in its old state at the end.
 *
 * @param step Number of steps
 * @param[out] pPos Position (optional)
 * @param[out] pVelocity Velocity (optional)
 */
void RPTnsBall::Predict(int step, nw4r::math::VEC3* pPos,
                        nw4r::math::VEC3* pVelocity) {
    Save(mpPredictSave);

    while (--step >= 0) {
        Step(FALSE);
    }

    if (pPos != NULL) {
        pPos->x = mPos.x;
        pPos->y = mPos.y;
        pPos->z = mPos.z;
    }
    if (pVelocity != NULL) {
        pVelocity->x = mVelocity.x;
        pVelocity->y = mVelocity.y;
        pVelocity->z = mVelocity.z;
    }

    Load(mpPredictSave);
}

/**
 * @brief Sets the rotation of the ball from its direction
 * @details Topspin makes the ball drop sooner. Backspin also makes it curve to
 * the side: to the right after a swing on the right side of the player, and to
 * the left after any other swing.
 *
 * @param spin Topspin if positive, backspin if negative (-1 to 1)
 */
void RPTnsBall::SetSpin(f32 spin) {
    nw4r::math::VEC3 side;
    nw4r::math::VEC3 dir;
    if (!RPUtlDirMath::Normalize(&dir, mVelocity)) {
        return;
    }
    nw4r::math::VEC3Cross(&dir, &RPUtlDirMath::VEC3_Y, &dir);
    if (!RPUtlDirMath::Normalize(&side, dir)) {
        return;
    }

    f32 scale;
    if (0.0f == spin) {
        mCurve = 0.0f;
        scale = 0.0f;
    } else if (spin > 0.0f) {
        // 10 to 30 degrees per step
        mCurve = 0.0f;
        scale = 0.349f * spin + 0.174f;
    } else {
        // 20 to 30 degrees per step
        scale = 0.174f * spin + -0.349f;
        // 0 is RPTnsSwing::EState_Forehand, the right side
        if (mSwingType == 0) {
            mCurve = -spin;
        } else {
            mCurve = spin;
        }
    }

    nw4r::math::VEC3Scale(&mRotation, &side, scale);
}

/**
 * @brief Copies the whole ball to a buffer
 *
 * @param pBuffer Buffer, or NULL for mpSave
 */
void RPTnsBall::Save(void* pBuffer) {
    if (pBuffer == NULL) {
        pBuffer = mpSave;
    }
    std::memcpy(pBuffer, this, sizeof(RPTnsBall));
}

/**
 * @brief Copies the ball back from a buffer
 *
 * @param pBuffer Buffer, or NULL for mpSave
 */
void RPTnsBall::Load(const void* pBuffer) {
    if (pBuffer == NULL) {
        pBuffer = mpSave;
    }
    std::memcpy(this, pBuffer, sizeof(RPTnsBall));
}

/**
 * @brief Draws the shadow on the ground below the model
 */
void RPTnsBall::DrawShadow() {
    if (!mRecord.isVisible) {
        return;
    }

    const nw4r::math::MTX34* pMtx = mpModel->GetWorldMtxPtr(0);
    nw4r::math::VEC3 pos(pMtx->_03, 0.1f, pMtx->_23);
    RPUtlDir dir;
    dir.x.x = RPUtlDirMath::VEC3_Z.x;
    dir.x.y = RPUtlDirMath::VEC3_Z.y;
    dir.x.z = RPUtlDirMath::VEC3_Z.z;
    dir.y.x = RPUtlDirMath::VEC3_X.x;
    dir.y.y = RPUtlDirMath::VEC3_X.y;
    dir.y.z = RPUtlDirMath::VEC3_X.z;
    dir.z.x = RPUtlDirMath::VEC3_Y.x;
    dir.z.y = RPUtlDirMath::VEC3_Y.y;
    dir.z.z = RPUtlDirMath::VEC3_Y.z;
    mpShadow->Draw(pos, dir, 153.0f, 1.25f * (2.0f * mpManager->mSize.radius));
}

/**
 * @brief Plays a sound at the position of the ball
 * @details A faster ball is louder. The replay makes no sounds.
 *
 * @param id Sound ID
 * @param view View that hears it when the screen is split
 */
void RPTnsBall::PlaySound(u32 id, int view) {
    if (RPTnsMain::GetInstance()->GetReplay()->GetState() ==
        RPUtlMotionRecorder::STATE_PLAY) {
        return;
    }

    RPTnsDrawManager* pDrawManager =
        RPTnsMain::GetInstance()->GetDrawManager();
    if (pDrawManager->mIsSplit) {
        nw4r::math::VEC3 pos;
        pDrawManager->WorldToRatio(view, &mPos, &pos);
        mpSoundObject->PlayBall(id, view, mSpeedRate, pos.x);
    } else {
        nw4r::math::VEC3 pos;
        pDrawManager->WorldToRatio(0, &mPos, &pos);
        mpSoundObject->PlayBall(id, view, mSpeedRate, pos.x);
    }
}

/**
 * @brief Collides with another ball. Both bounce off
 *
 * @return Whether the balls touch
 */
BOOL RPTnsBall::CollideBall(RPTnsBall* pOther) {
    nw4r::math::VEC3 diff;
    diff.x = mPos.x - pOther->mPos.x;
    diff.y = mPos.y - pOther->mPos.y;
    diff.z = mPos.z - pOther->mPos.z;

    const RPTnsBallManager::Size& rSize = mpManager->mSize;
    const f32& rDiameter = rSize.diameter;
    const f32& rDiameterSq = rSize.diameterSq;

    // Quick test with boxes, then the exact test
    if (diff.x >= rDiameter) {
        return FALSE;
    }
    if (diff.x <= -rDiameter) {
        return FALSE;
    }
    if (diff.y >= rDiameter) {
        return FALSE;
    }
    if (diff.y <= -rDiameter) {
        return FALSE;
    }
    if (diff.z >= rDiameter) {
        return FALSE;
    }
    if (diff.z <= -rDiameter) {
        return FALSE;
    }

    f32 lenSq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
    if (lenSq >= rDiameterSq) {
        return FALSE;
    }

    f32 len = nw4r::math::FSqrt(lenSq);
    f32 depth = 0.5f * (rDiameter - len);

    nw4r::math::VEC3 normal;
    if (len > 0.0f) {
        f32 inv = 1.0f / len;
        normal.x = diff.x * inv;
        normal.y = diff.y * inv;
        normal.z = diff.z * inv;
    } else {
        normal.x = RPUtlDirMath::VEC3_Y.x;
        normal.y = RPUtlDirMath::VEC3_Y.y;
        normal.z = RPUtlDirMath::VEC3_Y.z;
    }

    // Each ball sees the other one as a surface, with a part of the relative
    // velocity
    nw4r::math::VEC3 velocity;
    velocity.x = 0.7f * (mVelocity.x - pOther->mVelocity.x);
    velocity.y = 0.7f * (mVelocity.y - pOther->mVelocity.y);
    velocity.z = 0.7f * (mVelocity.z - pOther->mVelocity.z);

    Collide(&velocity, &normal, depth, 0.2f, 0.0f);

    normal.x = -normal.x;
    normal.y = -normal.y;
    normal.z = -normal.z;
    velocity.x = -velocity.x;
    velocity.y = -velocity.y;
    velocity.z = -velocity.z;
    pOther->Collide(&velocity, &normal, depth, 0.2f, 0.0f);
    return TRUE;
}

/**
 * @brief Forgets the collisions of the last step
 */
void RPTnsBall::ClearCollision() {
    mPosRange.Clear();
    mVelocityRange.Clear();
    mRotationRange.Clear();
}

/**
 * @brief Applies the collisions of this step
 */
void RPTnsBall::ApplyCollision() {
    mPos.x += mPosRange.min.x + mPosRange.max.x;
    mPos.y += mPosRange.min.y + mPosRange.max.y;
    mPos.z += mPosRange.min.z + mPosRange.max.z;
    mVelocity.x += mVelocityRange.min.x + mVelocityRange.max.x;
    mVelocity.y += mVelocityRange.min.y + mVelocityRange.max.y;
    mVelocity.z += mVelocityRange.min.z + mVelocityRange.max.z;
    mRotation.x += mRotationRange.min.x + mRotationRange.max.x;
    mRotation.y += mRotationRange.min.y + mRotationRange.max.y;
    mRotation.z += mRotationRange.min.z + mRotationRange.max.z;
}

/**
 * @brief Sets the colors of a material of the ball
 *
 * @param pMaterial Material
 * @param rBrightness Brightness (0-1)
 */
static inline void SetColor(RPGrpModelMaterial* pMaterial,
                            const f32& rBrightness) {
    RPGrpModelMaterial::MatTevColor* pColor = pMaterial->GetMatTevColor();

    pColor->colors[0].r =
        static_cast<u8>((255 - sColor0.r) * rBrightness + sColor0.r);
    pColor->colors[0].g =
        static_cast<u8>((255 - sColor0.g) * rBrightness + sColor0.g);
    pColor->colors[0].b =
        static_cast<u8>((255 - sColor0.b) * rBrightness + sColor0.b);
    pColor->colors[0].a = 0;

    pColor->colors[1].r = static_cast<u8>(sColor1.r * (1.0f - rBrightness));
    pColor->colors[1].g = static_cast<u8>(sColor1.g * (1.0f - rBrightness));
    pColor->colors[1].b = static_cast<u8>(sColor1.b * (1.0f - rBrightness));
    pColor->colors[1].a = 0;

    pMaterial->SetSyncFlags(RPGrpModelMaterial::ESyncFlag_ResMatTev);
}

/**
 * @brief Updates the color of the model. A dead ball gets dark in 100 frames
 */
void RPTnsBall::CalcColor() {
    if (mState == EState_Dead) {
        mBrightness -= 0.01f;
        if (mBrightness < 0.0f) {
            mBrightness = 0.0f;
        }
    }

    int i = mpModel->GetMaterialNum() - 1;
    do {
        SetColor(mpModel->GetMaterials()[i], mBrightness);
    } while (--i >= 0);
}

/**
 * @brief Clears the velocity and the rotation
 */
void RPTnsBall::Stop() {
    mRotation.x = RPUtlDirMath::VEC3_ZERO.x;
    mRotation.y = RPUtlDirMath::VEC3_ZERO.y;
    mRotation.z = RPUtlDirMath::VEC3_ZERO.z;
    mVelocity.x = RPUtlDirMath::VEC3_ZERO.x;
    mVelocity.y = RPUtlDirMath::VEC3_ZERO.y;
    mVelocity.z = RPUtlDirMath::VEC3_ZERO.z;
}
