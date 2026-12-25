#include <Pack/RPGraphics.h>
#include <Pack/RPKernel.h>
#include <Pack/RPUtility.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBallManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxField.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPunchHit.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSound.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlRigidCollider.h>
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

#include <nw4r/math.h>

// NOTE: The names of the types, variables and inline functions in this file
// are guesses.

/**
 * @brief Settings of a ball type
 */
struct BallParam {
    f32 mass;            // at 0x0
    f32 radius;          // at 0x4
    f32 linDamp;         // at 0x8
    f32 angDamp;         // at 0xC
    f32 pushRestitution; // at 0x10
    f32 pushFriction;    // at 0x14
    f32 restitution;     // at 0x18
    f32 linFriction;     // at 0x1C
    f32 angFriction;     // at 0x20
    f32 spinLinRate;     // at 0x24
    f32 spinAngRate;     // at 0x28
};

/**
 * @brief How the balls are thrown, which depends on the score
 */
struct LevelParam {
    f32 speedRate;   // at 0x0
    f32 power;       // at 0x4
    u16 restFrame;   // at 0x8, added to the pause after a throw
    u16 score;       // at 0xA, a higher score ends the level
    f32 pairChance;  // at 0xC, chance of pattern 4 or 5
    int patterns[2]; // at 0x10, usual pattern and rare one, see SelectPattern
};

//! Balls with Arg::canHide = false bounce back here, in world space
static const f32 BACK_Z = -14.0f;
//! Frames of a motion until the next throw
static const int THROW_CYCLE = 56;
//! The same, when the last throw had the same motion
static const int THROW_CYCLE_SAME = 66;

static const BallParam BALL_PARAMS[RPBoxBall::EType_Max] = {
    {1.0f, 0.9f, 0.999f, 0.995f, 0.1f, 1.0f, 4.0f, 0.5f, 1.0f, 0.5f, 0.1f},
    {1.0f, 1.0f, 0.999f, 0.995f, 0.0f, 1.0f, 2.0f, 0.5f, 1.2f, 0.6f, 0.1f},
    {1.0f, 0.5f, 0.999f, 0.995f, 0.2f, 1.0f, 0.0f, 0.6f, 1.0f, 0.5f, 0.1f},
    {1.0f, 2.0f, 0.999f, 0.995f, 0.0f, 1.0f, 0.0f, 0.01f, 2.5f, 0.0f, 0.0f},
    {1.0f, 0.25f, 0.999f, 0.995f, 0.5f, 1.0f, 0.0f, 0.5f, 0.01f, 0.0f, 0.0f},
    {1.0f, 0.75f, 0.999f, 0.995f, 0.0f, 1.0f, 0.0f, 0.03f, 1.0f, 0.0f, 0.0f}};
//! Middle of the grid (5 columns, 1 row), in the space of the trainer
static const Vec THROW_POS = {0.0f, 9.0f, 0.0f};
static const Vec THROW_FORCE = {0.0f, 2.0f, 32.0f};
//! Largest random spin
static const Vec THROW_TORQUE = {0.3f, 0.1f, 0.01f};
static const LevelParam LEVELS[] = {
    {0.8f, 0.1f, 20, 3, 0.0f, 1, 1},   {1.0f, 0.1f, 16, 6, 0.0f, 1, 1},
    {1.1f, 0.5f, 4, 10, 0.1f, 2, 1},   {1.1f, 0.6f, 8, 15, 0.4f, 3, 1},
    {1.3f, 1.0f, 2, 25, 0.6f, 3, 3},   {2.0f, 0.3f, 3, 35, 0.1f, 1, 3},
    {0.7f, 1.5f, 3, 40, 0.1f, 3, 1},   {2.0f, 0.3f, 5, 50, 0.5f, 3, 1},
    {1.5f, 0.0f, 10, 55, 0.0f, 3, 2},  {2.0f, 1.0f, 5, 1000, 0.25f, 1, 1}};
//! Frame of each motion that throws the ball
static const u16 THROW_FRAMES[] = {0, 36, 36, 36, 36, 36, 36, 36};
//! Frame of each motion that shows the ball
static const u16 SHOW_FRAMES[] = {0, 1, 1, 1, 1, 1, 1, 1};

//! Column of a hand that had no ball in the last throw
static const int NO_COLUMNS[RPBoxBallManager::HAND_MAX] = {-1, -1};
//! Pair to throw at each column, see SelectThrow
static const u8 PAIRS[] = {1, 1, 0, 0, 0};

static const char* MODEL_NAMES[] = {"box_ball_tns", "box_ball_bbl",
                                    "box_ball_glf", "box_ball_bwg",
                                    "box_ball_pin", "box_ball_bad"};
static const char* TAIL_NAMES[] = {
    "Box_tennisball_tail",  "Box_baseball_tail", "Box_golfball_tail",
    "Box_bowlingball_tail", "Box_pingball_tail", "Box_golfball_tail"};
static const char* HIT_NAMES[] = {"Box_hit02_yellow", "Box_hit02_yellow",
                                  "Box_hit01_yellow", "Box_hit03_yellow",
                                  "Box_hit01_yellow", "Box_hit03_yellow"};

/**
 * @brief Places a model
 */
inline void SetModelMtx(RPGrpModel* pModel, const nw4r::math::MTX34& rMtx) {
    if (pModel->GetScnObj() != NULL) {
        pModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &rMtx);
    }
}

RPBoxBallManager::BallCollider::BallCollider(RPBoxBall* pBall) : mpBall(pBall) {
    RPBoxColliderInfo* pInfo = new RPBoxColliderInfo;
    pInfo->kind = RPBoxColliderInfo::EKind_Ball;
    pInfo->no = mpBall->mNo;
    pInfo->partKind = 0;
    pInfo->partNo = 0;
    pInfo->pOwner = mpBall;
    mpUserData = pInfo;
}

/**
 * @brief Notes what the ball touched and bounces it off
 *
 * @param pOther Other collider
 * @param pHit Contact
 * @param step Part of the push for the ball, negative for the other direction
 */
void RPBoxBallManager::BallCollider::OnHit(RPUtlCollider* pOther,
                                           const RPUtlColliderHit* pHit,
                                           f32 step) {
    const RPBoxColliderInfo* pInfo =
        static_cast<RPBoxColliderInfo*>(pOther->GetUserData());
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3 push;
    nw4r::math::VEC3Add(&pos, &mPos, pHit->pContactPos);
    nw4r::math::VEC3Scale(&push, &pHit->normal, step);

    switch (pInfo->kind) {
    // Any part of the player. A ball that only grazes it does not count
    case RPBoxColliderInfo::EKind_Boxer: {
        f32 speed = nw4r::math::VEC3Len(&mpBall->mpRigid->mVel);

        if (speed > 0.0f) {
            nw4r::math::VEC3 dir = mpBall->mpRigid->mVel * (1.0f / speed);
            nw4r::math::VEC3 normal = pHit->normal * step;
            f32 length = nw4r::math::VEC3Len(&normal);

            if (length > 0.0f) {
                nw4r::math::VEC3Scale(&normal, &normal, 1.0f / length);
                mpBall->mHitRatio =
                    1.0f - RPBoxGetRatio(nw4r::math::VEC3Dot(&dir, &normal),
                                         -1.0f, -0.1f);

                if (mpBall->mHitRatio > 0.0f) {
                    mpBall->mHitFlags |= RPBoxBall::EHitFlag_Boxer;
                    static_cast<RPBoxArm*>(pInfo->pOwner)->mFlags |=
                        RPBoxBodyPart::EFlag_HitBall;
                }
            }
        }
        break;
    }

    // RPBoxField
    case RPBoxColliderInfo::EKind_Field: {
        mpBall->mHitFlags |= RPBoxBall::EHitFlag_Gym;
        break;
    }
    }

    const BallParam& rParam = BALL_PARAMS[mpBall->mType];
    mpBall->mpRigid->collide(push, pos, rParam.restitution, rParam.linFriction,
                             rParam.angFriction, rParam.spinLinRate,
                             rParam.spinAngRate);
}

/**
 * @brief Does nothing, the constructor has done everything
 */
void RPBoxBallManager::BallCollider::CreateUserData() {}

/**
 * @brief Puts the ball in a hand of the trainer, still invisible
 */
void RPBoxBallManager::Ball::Start(const Arg& rArg) {
    mArg = rArg;

    mpRigid->init();
    mpRigid->setMass(BALL_PARAMS[mType].mass);
    mpRigid->setSphereInertia(BALL_PARAMS[mType].radius, 1.0f);
    mpCollider->SetRadius(1.1f * BALL_PARAMS[mType].radius);

    mHitFlags = 0;
    mHitRatio = 0.0f;
    mStateMgr.Reset(EState_Wait);
    mResult = EResult_None;
    mIsVisible = false;
    mCanCollide = false;
    mWasHit = false;

    // Random texture of the ball
    int num = 0;
    if (mType == EType_Bowling) {
        num = 4;
    } else if (mType == EType_Basketball) {
        num = 9;
    }

    mAnmFrame = static_cast<int>(num * RPUtlRandom::getF32());

    if (mType == EType_Bowling || mType == EType_Basketball) {
        mpModel->GetModelAnm()->Start(RPGrpModelAnm::Anm_TexPat, 0, mAnmFrame);
    }
}

/**
 * @brief Moves the ball by one simulation step
 */
void RPBoxBallManager::Ball::CalcCollision() {
    if (!IsActive() || !IsFly()) {
        return;
    }

    mpRigid->mVel *= !mWasHit ? 0.99f : BALL_PARAMS[mType].linDamp;
    mpRigid->mAngMomentum *= BALL_PARAMS[mType].angDamp;
    mpRigid->integrateImpulse(RPUtlDohObjMgrBase::GetStep());

    mpCollider->SetPos(mpRigid->mPos);
    mpCollider->ClearHit();

    // Come back from the wall behind the player
    if (!mArg.canHide && mpRigid->mPos.z > BACK_Z) {
        mpRigid->mPos.z = BACK_Z;
        mpRigid->mVel.z *= -RPBoxLerp(RPUtlRandom::getF32(), 0.6f, 1.0f);
        mHitFlags |= EHitFlag_Gym;
    }
}

/**
 * @brief Checks the ball against the arms, the head and the body
 * @details Stops after the frame in which the ball touched something.
 */
void RPBoxBallManager::Ball::CollideBoxer(RPBoxBoxer* pBoxer) {
    if (mCanCollide && !mWasHit) {
        for (int i = 0; i < 2; i++) {
            RPBoxArm* pArm = pBoxer->GetSideArm(i);
            pArm->SetColliderKind(RPBoxArm::EColliderKind_Other);

            if (pArm->IsCollide()) {
                RPUtlCollider::Collide(mpCollider, pArm->mpCollider, 1.0f);
            }
        }

        pBoxer->mpHead->SetColliderKind(RPBoxHead::EColliderKind_Full);
        RPUtlCollider::Collide(mpCollider, pBoxer->mpHead->mpCollider, 1.0f);
        pBoxer->mpBody->mpRigid->Collide(mpCollider, 0.0f);
    }
}

/**
 * @brief Moves the ball out of what it touched in this step
 */
void RPBoxBallManager::Ball::ApplyCollision() {
    const RPUtlCollider* pCollider = mpCollider;

    if (pCollider->mState == RPUtlCollider::EState_Hit) {
        nw4r::math::VEC3 push;
        push.x = pCollider->mPush.x + pCollider->mPushOther.x;
        push.y = pCollider->mPush.y + pCollider->mPushOther.y;
        push.z = pCollider->mPush.z + pCollider->mPushOther.z;
        mpRigid->collideVelocity(push, BALL_PARAMS[mType].pushRestitution,
                                 BALL_PARAMS[mType].pushFriction, 1.0f);
    }
}

/**
 * @brief Handles a hit and draws the ball
 */
void RPBoxBallManager::Ball::Entry() {
    if (!IsActive()) {
        return;
    }

    // The ball hit the player, or bounces for the first time after a result
    if (mResult == EResult_None) {
        if (mHitFlags & EHitFlag_Boxer) {
            const int groups[EType_Max] = {
                RPBoxSound::ERateSe_Tennis,   RPBoxSound::ERateSe_Baseball,
                RPBoxSound::ERateSe_Golf,     RPBoxSound::ERateSe_Bowling,
                RPBoxSound::ERateSe_PingPong, RPBoxSound::ERateSe_Bowling};
            RPBoxScene::GetInstance()->GetSound()->PlayRateSe(
                groups[mType], -1, RPBoxLerp(mArg.power, 0.1f, 1.0f));
            RPBoxScene::GetInstance()->GetSound()->PlaySe(
                RPBoxSound::ESe_BallHit);

            RPSysEffect effect(HIT_NAMES[mType], 0, 0);
            effect.create();
            effect.setPos(mpRigid->mPos);
            effect.update();

            mResult = EResult_HitBoxer;

            if (!mpManager->IsFinishState()) {
                mpManager->mPenalty++;
            }
        }
    } else if (mHitFlags & EHitFlag_Gym) {
        if (mResult != EResult_Bounced) {
            mpTail->fade();
            mCanCollide = false;
            mResult = EResult_Bounced;
        }
    }

    if (mHitFlags != 0) {
        mWasHit = true;
    }

    // Models and tail
    if (mIsVisible) {
        nw4r::math::MTX34 mtx;
        nw4r::math::MTX34 shadowMtx;

        mpRigid->getMatrix(&mtx);
        SetModelMtx(mpModel, mtx);

        PSMTXIdentity(shadowMtx);
        shadowMtx._03 = mtx._03;
        shadowMtx._13 = 0.0f;
        shadowMtx._23 = mtx._23;

        mpModel->Calc();
        RPUtlDohObjMgrBase::GetInstance()->EntryModel(mpModel);

        f32 radius = BALL_PARAMS[mType].radius;
        mpShadow->SetBaseScale(radius, 1.0f, radius);
        SetModelMtx(mpShadow, shadowMtx);
        mpShadow->Calc();
        RPUtlDohObjMgrBase::GetInstance()->EntryModel(mpShadow);

        if (mCanCollide) {
            RPSysEffect* pTail = mpTail;
            pTail->create();
            pTail->setPos(mpRigid->mPos);
            pTail->update();
        }
    }
}

/**
 * @brief Counts a dodged ball
 */
inline void RPBoxBallManager::OnPass() {
    if (mStateMgr.GetState() != EState_Finish &&
        mStateMgr.GetNextState() != EState_Finish) {
        if (mPassSeTimer == 0) {
            RPBoxScene::GetInstance()->GetSound()->PlaySe(
                RPBoxSound::ESe_BallDodged);
        }
        mPoints++;
        mPassSeTimer = 2;
    }
}

/**
 * @brief Adds the gravity, which is weak until the ball touches something
 */
void RPBoxBallManager::Ball::AddGravity() {
    if (IsActive()) {
        if (IsFly()) {
            f32 accel = !mWasHit ? 0.08f : 0.3f;
            mpRigid->mForce.y -= accel * mpRigid->getMass();
        }

        mHitFlags = 0;
    }
}

/**
 * @brief Gets the middle of a cell
 *
 * @param half Half the number of cells
 * @param size Size of a cell
 * @param base Middle of the grid
 */
inline f32 GetGridPos(int cell, f32 half, f32 size, const f32& base) {
    return size * (0.5f + (cell - half)) + base;
}

/**
 * @brief Holds the ball in the hand, throws it and finds out when it is dodged
 */
void RPBoxBallManager::Ball::Calc() {
    mStateMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());
    f32 frame = mStateMgr.GetFrame();

    switch (mStateMgr.GetState()) {
    case EState_Hide: {
        if (0.0f == frame) {
            mpTail->forceKill();
        }
        break;
    }

    // Stay next to the hand
    case EState_Wait: {
        f32 offset =
            0.8f * (-gRPBoxSideSigns[mArg.side] * BALL_PARAMS[mType].radius);
        const nw4r::math::VEC3& rPos = mpManager->mHandPos[mArg.side];
        const nw4r::math::VEC3& rDir = mpManager->mHandDir[mArg.side];
        nw4r::math::VEC3 pos;
        pos.x = rDir.x * offset + rPos.x;
        pos.y = rDir.y * offset + rPos.y;
        pos.z = rDir.z * offset + rPos.z;
        mpRigid->mPos = pos;
        mCanCollide = false;
        break;
    }

    case EState_Fly: {
        // The throw starts at the column, not at the hand
        if (0.0f == frame) {
            mpRigid->mPos.x = GetGridPos(mArg.gridX, 2.5f, 5.0f, THROW_POS.x);
            mpRigid->mPos.y = GetGridPos(mArg.gridY, 0.5f, 1.5f, THROW_POS.y);
            mpRigid->mPos.z = THROW_POS.z;
            PSMTXMultVec(
                RPBoxScene::GetInstance()->GetObjManager()->mpBoxers[1]->mMtx,
                mpRigid->mPos, mpRigid->mPos);

            mpRigid->mForce.y = THROW_FORCE.y;
            mpRigid->mForce.z =
                THROW_FORCE.z * RPBoxLerp(mArg.power, 1.0f, 1.35f);
            mpRigid->mTorque.x =
                2.0f * (THROW_TORQUE.x * (RPUtlRandom::getF32() - 0.5f));
            mpRigid->mTorque.y =
                2.0f * (THROW_TORQUE.y * (RPUtlRandom::getF32() - 0.5f));
            mpRigid->mTorque.z =
                2.0f * (THROW_TORQUE.z * (RPUtlRandom::getF32() - 0.5f));

            mStateMgr.ChangeState(EState_Fly);
            mCanCollide = true;
        }

        if (mResult == EResult_None && IsBehindBoxer()) {
            mResult = EResult_Dodged;
            mpManager->OnPass();
        }

        if (mResult != EResult_None && mArg.canHide && frame >= 100.0f) {
            mStateMgr.ChangeState(EState_Hide);
        }
        break;
    }
    }
}

/**
 * @brief Hides the ball
 */
void RPBoxBallManager::Ball::Reset() {
    mpRigid->init();
    mStateMgr.Reset(EState_Hide);
}

/**
 * @brief Loads the models and the tail for the type of the ball
 */
void RPBoxBallManager::Ball::LoadResource() {
    RPGrpHandle handle = RPGrpModelResManager::GetCurrent()->CreateData(
        RPGrpModelResManager::Type_ResFile,
        RPBoxScene::GetStageFile("G3D/box_ball.brres"));

    BOOL hasAnm = mType == EType_Bowling || mType == EType_Basketball;
    mpModel = RPGrpModel::Construct(handle, MODEL_NAMES[mType], 3, 0,
                                    hasAnm ? 3 : 0);
    mpModel->SetDrawGroup(0);

    mpTail = new RPSysEffect(TAIL_NAMES[mType], 0, 0);

    if (mType == EType_Bowling || mType == EType_Basketball) {
        mpModel->GetModelAnm()->CreateBuffer(RPGrpModelAnm::Anm_TexPat, 1);
        mpModel->GetModelAnm()->RegistFromResFile(
            RPGrpModelAnm::Anm_TexPat, 0, handle,
            mType == EType_Bowling ? "box_ball_bwg" : "box_ball_bad");
    }

    mpShadow = RPGrpModel::Construct(handle, "box_ball_shadow", 3, 0, 0);
}

RPBoxBallManager::Ball::Ball(RPBoxBallManager* pManager, u8 no)
    : mNo(no),
      mType(EType_Tennis),
      mpManager(pManager),
      mpModel(NULL),
      mpShadow(NULL) {
    mpCollider = new RPBoxBallCollider(this);
    mpRigid = new RPUtlRigid();
}

/**
 * @brief Tests whether every ball has a result
 * @note Nothing calls it.
 */
BOOL RPBoxBallManager::IsFinish() {
    for (int i = 0; i < BALL_MAX; i++) {
        if (mpBalls[i]->IsActive() &&
            mpBalls[i]->mResult == RPBoxBall::EResult_None) {
            return FALSE;
        }
    }

    return TRUE;
}

/**
 * @brief Readies a ball for each hand that throws
 */
void RPBoxBallManager::StartBalls() {
    for (int i = 0; i < HAND_MAX; i++) {
        if (mArgs[i].type != -1) {
            int no = mNextBall;

            while (mpBalls[no++]->IsActive()) {
                no %= BALL_MAX;
            }

            // Only every second ball comes back from the wall
            mArgs[i].canHide = mCount % 2 != 0;
            mpBalls[no - 1]->Start(mArgs[i]);
            mpHandBalls[mArgs[i].side] = mpBalls[no - 1];
            mNextBall = no % BALL_MAX;
            mCount++;
        }
    }
}

/**
 * @brief Limits a value to a range
 */
inline f32 Clamp(f32 value, f32 min, f32 max) {
    if (value < min) {
        value = min;
    } else if (value > max) {
        value = max;
    }
    return value;
}

/**
 * @brief Selects the next throw of the pattern
 * @details Chooses the columns, the hands and the motion of the trainer.
 *
 * @return FALSE when the pattern is over
 */
BOOL RPBoxBallManager::SelectThrow() {
    mIsMotionChange = true;

    if (mThrowNo >= THROW_MAX || mThrows[mThrowNo].kind == EThrow_End) {
        mMotion = 0;
        mSpeed = 1.0f;
        return FALSE;
    }

    // Column of the player. The trainer faces it, so +X of the player is -X of
    // the columns
    int column;
    if (mPlayerX < -0.8f) {
        column = 4;
    } else if (mPlayerX < -0.1f) {
        column = 3;
    } else if (mPlayerX < 0.1f) {
        column = 2;
    } else {
        column = mPlayerX < 0.8f ? 1 : 0;
    }

    // Keep the last throw and clear it
    int lastMotion = mMotion;
    int lastColumns[HAND_MAX];
    for (int i = 0; i < HAND_MAX; i++) {
        lastColumns[i] = NO_COLUMNS[i];
        if (mArgs[i].type != -1) {
            lastColumns[i] = mArgs[i].gridX;
        }
        mArgs[i].type = -1;
        mpHandBalls[i] = NULL;
        mArgs[i].gridX = 0;
        mArgs[i].gridY = 0;
        mArgs[i].power = 1.0f;
        mArgs[i].side = 0;
    }

    // Column of one ball, or number of a pair of columns
    int single = -2;
    int pair = -2;
    f32 speed = 1.0f;

    switch (mThrows[mThrowNo].kind) {
    case EThrow_Near: {
        f32 x = column;
        if (RPUtlRandom::getF32() >= 0.5f) {
            x += 2.0f * (RPUtlRandom::getF32() - 0.5f) > 0.0f ? 1.0f : -1.0f;
        }
        single = static_cast<s16>(Clamp(x, 0.0f, 4.0f));
        break;
    }

    case EThrow_Again: {
        f32 x = lastColumns[0] + (3.0f * RPUtlRandom::getF32() - 1.0f);
        single = static_cast<s16>(Clamp(x, 0.0f, 4.0f));
        speed = 1.5f;
        break;
    }

    case EThrow_Player: {
        single = column;
        break;
    }

    case EThrow_Pair: {
        pair = static_cast<s16>(2.0f * RPUtlRandom::getF32());
        break;
    }

    case EThrow_PairPlayer: {
        if (column == 2) {
            pair = static_cast<s16>(2.0f * RPUtlRandom::getF32());
        } else {
            pair = PAIRS[column];
        }
        break;
    }
    }

    // One throw in ten is weak
    f32 power = mThrows[mThrowNo].power;
    if (RPUtlRandom::getF32() <= 0.1f) {
        power = 0.0f;
    }

    if (single >= 0) {
        mArgs[0].side = single < 3;
        mArgs[0].type = 6.0f * RPUtlRandom::getF32();
        mArgs[0].gridX = single;
        mArgs[0].gridY = 0;
        mArgs[0].power = power;
        mMotion = 5 - single;
    }

    if (pair >= 0) {
        // Columns of the two balls.
        // MATCH: Loads of a static of the function can move ahead of stores,
        // those of a static of the file can not
        static u8 sPairColumns[][2] = {{3, 2}, {2, 1}};

        for (int i = 0; i < HAND_MAX; i++) {
            mArgs[i].Set(6.0f * RPUtlRandom::getF32(), i,
                         sPairColumns[pair][i], 0, power);
            mMotion = pair + 6;
        }
    }

    // The pause still uses the speed of the last throw, or 1 for the first
    // throw of a pattern
    int frame = mMotion != lastMotion ? THROW_CYCLE : THROW_CYCLE_SAME;
    mRestFrame = static_cast<int>((frame - THROW_FRAMES[mMotion]) / mSpeed);
    mSpeed = speed * mThrows[mThrowNo].speedRate;
    mThrowNo++;
    return TRUE;
}

/**
 * @brief Fills the list of throws with a pattern of the level
 * @details Patterns: 1 is one throw near the player. 2 and 3 add a second one,
 * near the first one or at the player. 4 and 5 are a pair of balls.
 */
void RPBoxBallManager::SelectPattern() {
    // Choose the pattern
    int pattern;
    if (RPUtlRandom::getF32() < 0.7f) {
        pattern = LEVELS[mLevel].patterns[0];
    } else {
        pattern = LEVELS[mLevel].patterns[1];
    }

    if (LEVELS[mLevel].pairChance > RPUtlRandom::getF32()) {
        if (RPUtlRandom::getF32() < 0.5f) {
            pattern = 4;
        } else {
            pattern = 5;
        }
    }

    // Fill the list, the throws after the last one stay EThrow_End
    for (int i = 0; i < THROW_MAX; i++) {
        mThrows[i].kind = EThrow_End;
        mThrows[i].speedRate = 1.0f;
        mThrows[i].power = LEVELS[mLevel].power;
    }

    int i = 0;
    BOOL next = TRUE;
    for (; next && i < THROW_MAX; i++) {
        Throw& rThrow = mThrows[i];
        rThrow.speedRate = LEVELS[mLevel].speedRate;

        switch (pattern) {
        case 1: {
            rThrow.kind = EThrow_Near;
            next = FALSE;
            break;
        }

        case 2: {
            if (i == 0) {
                rThrow.kind = EThrow_Near;
            } else if (i == 1) {
                rThrow.kind = EThrow_Again;
                next = FALSE;
            }
            break;
        }

        case 3: {
            if (i == 0) {
                rThrow.kind = EThrow_Near;
            } else if (i == 1) {
                rThrow.kind = EThrow_Player;
                next = FALSE;
            }
            break;
        }

        case 4: {
            rThrow.kind = EThrow_Pair;
            next = FALSE;
            break;
        }

        case 5: {
            rThrow.kind = EThrow_PairPlayer;
            next = FALSE;
            break;
        }
        }
    }

    mThrowNo = 0;
    mSelectFrame = 0;
}

/**
 * @brief Moves the balls out of what they touched in this step
 */
void RPBoxBallManager::ApplyCollision() {
    for (int i = 0; i < BALL_MAX; i++) {
        if (mpBalls[i]->IsFly()) {
            mpBalls[i]->ApplyCollision();
        }
    }
}

/**
 * @brief Checks the balls against each other, in the last step only
 */
void RPBoxBallManager::CollideBalls() {
    for (int i = 0; i < BALL_MAX; i++) {
        if (mpBalls[i]->IsFly()) {
            for (int j = i + 1; j < BALL_MAX; j++) {
                if (mpBalls[j]->IsFly()) {
                    RPUtlCollider::Collide(mpBalls[i]->mpCollider,
                                           mpBalls[j]->mpCollider, 0.5f);
                }
            }
        }
    }
}

/**
 * @brief Checks the balls against a boxer
 */
void RPBoxBallManager::CollideBoxer(RPBoxBoxer* pBoxer) {
    for (int i = 0; i < BALL_MAX; i++) {
        if (mpBalls[i]->IsFly()) {
            mpBalls[i]->CollideBoxer(pBoxer);
        }
    }
}

/**
 * @brief Checks the balls against the gym
 */
void RPBoxBallManager::CollideField(RPBoxField* pField) {
    for (int i = 0; i < BALL_MAX; i++) {
        if (mpBalls[i]->IsFly()) {
            pField->CollideSphere(mpBalls[i]->mpCollider);
        }
    }
}

/**
 * @brief Moves the balls by one simulation step
 */
void RPBoxBallManager::CalcCollision() {
    for (int i = 0; i < BALL_MAX; i++) {
        mpBalls[i]->CalcCollision();
    }
}

/**
 * @brief Handles the hits of this frame and draws the balls
 */
void RPBoxBallManager::Entry() {
    for (int i = 0; i < BALL_MAX; i++) {
        mpBalls[i]->Entry();
    }
}

/**
 * @brief Adds the gravity before the simulation steps
 */
void RPBoxBallManager::CalcPhysics() {
    for (int i = 0; i < BALL_MAX; i++) {
        mpBalls[i]->AddGravity();
    }
}

/**
 * @brief Runs the trainer: pattern, motion, throw and pause
 */
void RPBoxBallManager::Calc() {
    mIsMotionChange = false;
    BOOL isHold = FALSE;

    mStateMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());
    f32 frame = mStateMgr.GetFrame();

    switch (mStateMgr.GetState()) {
    case EState_Wait: {
        if (0.0f == frame) {
            ResetMotion();
        }
        break;
    }

    case EState_Start: {
        mStateMgr.ChangeState(EState_Select);
        break;
    }

    // Rise by one level at most, then choose a pattern of it
    case EState_Select: {
        if (0.0f == frame) {
            int score = static_cast<int>(mScore);
            if (score > LEVELS[mLevel].score &&
                mLevel < static_cast<int>(LENGTHOF(LEVELS)) - 1) {
                mLevel++;
            }
            SelectPattern();
        } else if (frame >= mSelectFrame) {
            mStateMgr.ChangeState(EState_Throw);
        }
        break;
    }

    // Start the motion, show the ball, and let it go. All frames are divided by
    // the speed, because the motion runs that much faster
    case EState_Throw: {
        if (0.0f == frame) {
            if (SelectThrow()) {
                StartBalls();
            } else {
                mStateMgr.ChangeState(EState_Select);
            }
            mFlags &= ~EFlag_Voice;
        } else if (frame >= THROW_FRAMES[mMotion] / mSpeed) {
            for (int i = 0; i < HAND_MAX; i++) {
                if (mpHandBalls[i] != NULL) {
                    mpHandBalls[i]->Throw();
                }
            }

            RPBoxScene::GetInstance()->GetSound()->PlayRateSe(
                RPBoxSound::ERateSe_BallThrow, -1,
                RPBoxLerp(RPBoxGetRatio(mSpeed, 1.0f, 2.0f), 0.1f, 1.0f));
            mStateMgr.ChangeState(EState_Rest);
        } else {
            f32 showFrame = SHOW_FRAMES[mMotion] / mSpeed;

            if (frame - RPUtlDohObjMgrBase::GetFrameStep() <= showFrame &&
                showFrame < frame) {
                for (int i = 0; i < HAND_MAX; i++) {
                    if (mpHandBalls[i] != NULL) {
                        mpHandBalls[i]->mIsVisible = true;
                    }
                }
            }
            isHold = TRUE;
        }

        if (!(mFlags & EFlag_Voice) && frame >= 34.0f / mSpeed) {
            mFlags |= EFlag_Voice;
            RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(
                RPBoxSound::EGroupSe_TrainerThrow, -1);
        }
        break;
    }

    case EState_Rest: {
        if (frame >= mRestFrame + LEVELS[mLevel].restFrame) {
            mStateMgr.ChangeState(EState_Throw);
        }
        break;
    }

    case EState_Finish: {
        if (0.0f == frame) {
            ResetMotion();
        }
        isHold = TRUE;
        break;
    }
    }

    // Keep the balls in the hands
    if (isHold) {
        for (int i = 0; i < HAND_MAX; i++) {
            if (mpHandBalls[i] != NULL) {
                nw4r::math::VEC3 pos;
                nw4r::math::VEC3 dir;
                pos.x = mHandMtx[i]._03;
                pos.y = mHandMtx[i]._13;
                pos.z = mHandMtx[i]._23;
                dir.x = mHandMtx[i]._02;
                dir.y = mHandMtx[i]._12;
                dir.z = mHandMtx[i]._22;
                if (i == 0) {
                    dir *= -1.0f;
                }
                mHandPos[i] = pos;
                mHandDir[i] = dir;
            }
        }
    }

    // Balls and score
    if (mPassSeTimer != 0) {
        mPassSeTimer--;
    }

    for (int i = 0; i < BALL_MAX; i++) {
        mpBalls[i]->Calc();
    }

    mScore = mPoints - mPenalty;
    if (mScore < 0.0f) {
        mScore = 0.0f;
    }
}

/**
 * @brief Hides all balls and starts over at the first level
 */
void RPBoxBallManager::Reset() {
    for (int i = 0; i < BALL_MAX; i++) {
        mpBalls[i]->Reset();
    }

    mStateMgr.Reset(EState_Wait);
    mMotion = 0;
    mSpeed = 1.0f;
    mIsMotionChange = false;
    mSelectFrame = 10;
    mRestFrame = 0;

    for (int i = 0; i < HAND_MAX; i++) {
        PSMTXIdentity(mHandMtx[i]);
        mpHandBalls[i] = NULL;
        mHandPos[i] = RPUtlDohMath::VEC3_ZERO;
        mHandDir[i] = RPUtlDohMath::AXIS_ZP;
    }

    for (int i = 0; i < THROW_MAX; i++) {
        mThrows[i].kind = EThrow_End;
        mThrows[i].speedRate = 0.0f;
    }

    mThrowNo = 0;
    mLevel = 0;
    mPlayerX = 0.0f;
    mNextBall = 0;
    mPassSeTimer = 0;
    SelectPattern();
}

/**
 * @brief Loads the models of the balls
 */
void RPBoxBallManager::LoadResource() {
    for (int i = 0; i < BALL_MAX; i++) {
        mpBalls[i]->LoadResource();
    }
}

/**
 * @brief Does nothing, the constructor creates the balls
 */
void RPBoxBallManager::Create() {}

RPBoxBallManager::~RPBoxBallManager() {}

RPBoxBallManager::RPBoxBallManager() {
    for (int i = 0; i < BALL_MAX; i++) {
        mpBalls[i] = new RPBoxBall(this, i);
    }
}
