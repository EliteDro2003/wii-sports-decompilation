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
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

#include <nw4r/math.h>

// TODO: The vtables come out in another order than in the original (manager,
// collider, states of the ball, states of the manager). Declaring the ball and
// the collider inside the manager class, after its states, may fix that.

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
    u16 restFrame;   // at 0x8
    u16 score;       // at 0xA, score that ends the level
    f32 pairChance;  // at 0xC
    int patterns[2]; // at 0x10
};

static const BallParam BALL_PARAMS[RPBoxBall::EType_Max] = {
    {1.0f, 0.9f, 0.999f, 0.995f, 0.1f, 1.0f, 4.0f, 0.5f, 1.0f, 0.5f, 0.1f},
    {1.0f, 1.0f, 0.999f, 0.995f, 0.0f, 1.0f, 2.0f, 0.5f, 1.2f, 0.6f, 0.1f},
    {1.0f, 0.5f, 0.999f, 0.995f, 0.2f, 1.0f, 0.0f, 0.6f, 1.0f, 0.5f, 0.1f},
    {1.0f, 2.0f, 0.999f, 0.995f, 0.0f, 1.0f, 0.0f, 0.01f, 2.5f, 0.0f, 0.0f},
    {1.0f, 0.25f, 0.999f, 0.995f, 0.5f, 1.0f, 0.0f, 0.5f, 0.01f, 0.0f, 0.0f},
    {1.0f, 0.75f, 0.999f, 0.995f, 0.0f, 1.0f, 0.0f, 0.03f, 1.0f, 0.0f, 0.0f}};
static const Vec THROW_POS = {0.0f, 9.0f, 0.0f};
static const Vec THROW_FORCE = {0.0f, 2.0f, 32.0f};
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

//! Column of a hand that has not thrown yet
static const int NO_COLUMNS[RPBoxBallManager::HAND_MAX] = {-1, -1};
//! Pair to throw at each column, see sPairColumns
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

//! Columns of two balls thrown together
static u8 sPairColumns[][2] = {{3, 2}, {2, 1}};

inline void SetModelMtx(RPGrpModel* pModel, const nw4r::math::MTX34& rMtx) {
    if (pModel->GetScnObj() != NULL) {
        pModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &rMtx);
    }
}

RPBoxBallCollider::RPBoxBallCollider(RPBoxBall* pBall) : mpBall(pBall) {
    RPBoxColliderInfo* pInfo = new RPBoxColliderInfo;
    pInfo->kind = RPBoxColliderInfo::EKind_Ball;
    pInfo->no = mpBall->mNo;
    pInfo->side = 0;
    pInfo->part = 0;
    pInfo->pOwner = mpBall;
    mpUserData = pInfo;
}

// TODO: The registers and order of the vector scaling differ, as in
// RPBoxSandbagCollider::OnHit. 10 forms tried.
void RPBoxBallCollider::OnHit(RPUtlCollider* pOther,
                              const RPUtlColliderHit* pHit, f32 step) {
    const RPBoxColliderInfo* pInfo =
        static_cast<RPBoxColliderInfo*>(pOther->GetUserData());
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3 push;
    nw4r::math::VEC3Add(&pos, &mPos, pHit->pPush);
    nw4r::math::VEC3Scale(&push, &pHit->normal, step);

    switch (pInfo->kind) {
    case RPBoxColliderInfo::EKind_Arm: {
        f32 speed = nw4r::math::VEC3Len(&mpBall->mpRigid->mVel);

        if (speed > 0.0f) {
            nw4r::math::VEC3 dir = mpBall->mpRigid->mVel * (1.0f / speed);
            nw4r::math::VEC3 normal = pHit->normal * step;
            f32 length = nw4r::math::VEC3Len(&normal);

            if (length > 0.0f) {
                normal *= 1.0f / length;
                mpBall->mPunchRatio =
                    1.0f - RPBoxGetRatio(nw4r::math::VEC3Dot(&dir, &normal),
                                         -1.0f, -0.1f);

                if (mpBall->mPunchRatio > 0.0f) {
                    mpBall->mHitFlags |= RPBoxBall::EHitFlag_Punch;
                    static_cast<RPBoxArm*>(pInfo->pOwner)->mFlags |=
                        RPBoxBodyPart::EFlag_HitBall;
                }
            }
        }
        break;
    }

    case RPBoxColliderInfo::EKind_Body: {
        mpBall->mHitFlags |= RPBoxBall::EHitFlag_Body;
        break;
    }
    }

    const BallParam& rParam = BALL_PARAMS[mpBall->mType];
    mpBall->mpRigid->collide(push, pos, rParam.restitution, rParam.linFriction,
                             rParam.angFriction, rParam.spinLinRate,
                             rParam.spinAngRate);
}

void RPBoxBallCollider::VF_0xC() {}

void RPBoxBall::Start(const Arg& rArg) {
    mArg = rArg;

    mpRigid->init();
    mpRigid->setMass(BALL_PARAMS[mType].mass);
    mpRigid->setSphereInertia(BALL_PARAMS[mType].radius, 1.0f);
    mpCollider->SetRadius(1.1f * BALL_PARAMS[mType].radius);

    mHitFlags = 0;
    mPunchRatio = 0.0f;
    mStateMgr.Reset(EState_Wait);
    mResult = EResult_None;
    mIsVisible = false;
    mCanCollide = false;
    mWasHit = false;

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

void RPBoxBall::CalcCollision() {
    if (!IsActive() || !IsFly()) {
        return;
    }

    mpRigid->mVel *= !mWasHit ? 0.99f : BALL_PARAMS[mType].linDamp;
    mpRigid->mAngMomentum *= BALL_PARAMS[mType].angDamp;
    mpRigid->integrateImpulse(RP_DEBUG_STUB_7::GetStep());

    mpCollider->SetPos(mpRigid->mPos);
    mpCollider->ClearHit();

    if (!mArg.canHide && mpRigid->mPos.z > -14.0f) {
        mpRigid->mPos.z = -14.0f;
        mpRigid->mVel.z *= -RPBoxLerp(RPUtlRandom::getF32(), 0.6f, 1.0f);
        mHitFlags |= EHitFlag_Body;
    }
}

// TODO: The original steps through the arms from the start of the boxer, which
// swaps two registers in every other form. 14 forms tried.
void RPBoxBall::CollideBoxer(RPBoxBoxer* pBoxer) {
    if (mCanCollide && !mWasHit) {
        RPBoxArm* pArm;
        RPBoxArm** ppArm = pBoxer->mpArms;

        for (int i = 0; i < 2; i++, ppArm++) {
            pArm = *ppArm;
            pArm->SetColliderKind(1);

            if (pArm->IsCollide()) {
                RPUtlCollider::Collide(mpCollider, pArm->mpCollider, 1.0f);
            }
        }

        pBoxer->unkE0->SetColliderKind(0);
        RPUtlCollider::Collide(mpCollider, pBoxer->unkE0->mpCollider, 1.0f);
        pBoxer->unkE4->mpRigid->Collide(mpCollider, 0.0f);
    }
}

void RPBoxBall::ApplyCollision() {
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

void RPBoxBall::Entry() {
    if (!IsActive()) {
        return;
    }

    if (mResult == EResult_None) {
        if (mHitFlags & EHitFlag_Punch) {
            const int groups[EType_Max] = {3, 4, 5, 6, 2, 6};
            RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(
                groups[mType], -1, RPBoxLerp(mArg.power, 0.1f, 1.0f));
            RPBoxScene::GetInstance()->GetSound()->PlaySe(1);

            RPSysEffect effect(HIT_NAMES[mType], 0, 0);
            effect.create();
            effect.setPos(mpRigid->mPos);
            effect.update();

            mResult = EResult_Punched;

            if (!mpManager->IsFinishState()) {
                mpManager->unk6++;
            }
        }
    } else if (mHitFlags & EHitFlag_Body) {
        if (mResult != EResult_HitBody) {
            mpTail->fade();
            mCanCollide = false;
            mResult = EResult_HitBody;
        }
    }

    if (mHitFlags != 0) {
        mWasHit = true;
    }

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
        RP_DEBUG_STUB_7::GetInstance()->EntryModel(mpModel);

        f32 radius = BALL_PARAMS[mType].radius;
        mpShadow->SetBaseScale(radius, 1.0f, radius);
        SetModelMtx(mpShadow, shadowMtx);
        mpShadow->Calc();
        RP_DEBUG_STUB_7::GetInstance()->EntryModel(mpShadow);

        if (mCanCollide) {
            RPSysEffect* pTail = mpTail;
            pTail->create();
            pTail->setPos(mpRigid->mPos);
            pTail->update();
        }
    }
}

inline void RPBoxBallManager::OnPass() {
    if (mStateMgr.GetState() != EState_Finish &&
        mStateMgr.GetNextState() != EState_Finish) {
        if (mPassSeTimer == 0) {
            RPBoxScene::GetInstance()->GetSound()->PlaySe(0);
        }
        unk4++;
        mPassSeTimer = 2;
    }
}

// TODO: The registers of the rate and the mass are swapped. 25 forms tried.
void RPBoxBall::AddGravity() {
    if (IsActive()) {
        if (IsFly()) {
            mpRigid->mForce.y -= (!mWasHit ? 0.08f : 0.3f) * mpRigid->mMass;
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

void RPBoxBall::Calc() {
    mStateMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());
    f32 frame = mStateMgr.GetFrame();

    switch (mStateMgr.GetState()) {
    case EState_Hide: {
        if (0.0f == frame) {
            mpTail->forceKill();
        }
        break;
    }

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
            mResult = EResult_Passed;
            mpManager->OnPass();
        }

        if (mResult != EResult_None && mArg.canHide && frame >= 100.0f) {
            mStateMgr.ChangeState(EState_Hide);
        }
        break;
    }
    }
}

void RPBoxBall::Reset() {
    mpRigid->init();
    mStateMgr.Reset(EState_Hide);
}

void RPBoxBall::LoadResource() {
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

RPBoxBall::RPBoxBall(RPBoxBallManager* pManager, u8 no)
    : mNo(no),
      mType(EType_Tennis),
      mpManager(pManager),
      mpModel(NULL),
      mpShadow(NULL) {
    mpCollider = new RPBoxBallCollider(this);
    mpRigid = new RPUtlRigid();
}

BOOL RPBoxBallManager::IsFinish() {
    for (int i = 0; i < BALL_MAX; i++) {
        if (mpBalls[i]->IsActive() &&
            mpBalls[i]->mResult == RPBoxBall::EResult_None) {
            return FALSE;
        }
    }

    return TRUE;
}

void RPBoxBallManager::StartBalls() {
    for (int i = 0; i < HAND_MAX; i++) {
        if (mArgs[i].type != -1) {
            int no = mNextBall;

            while (mpBalls[no++]->IsActive()) {
                no %= BALL_MAX;
            }

            mArgs[i].canHide = unk8 % 2 != 0;
            mpBalls[no - 1]->Start(mArgs[i]);
            mpHandBalls[mArgs[i].side] = mpBalls[no - 1];
            mNextBall = no % BALL_MAX;
            unk8++;
        }
    }
}

inline f32 Clamp(f32 value, f32 min, f32 max) {
    if (value < min) {
        value = min;
    } else if (value > max) {
        value = max;
    }
    return value;
}

// TODO: Only registers differ, in the loop for two balls. About 40 forms tried.
BOOL RPBoxBallManager::SelectThrow() {
    mIsMotionChange = true;

    if (mThrowNo >= THROW_MAX || mThrows[mThrowNo].kind == 0) {
        mMotion = 0;
        mSpeed = 1.0f;
        return FALSE;
    }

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

    int single = -2;
    int pair = -2;
    f32 speed = 1.0f;

    switch (mThrows[mThrowNo].kind) {
    case 1: {
        f32 x = column;
        if (RPUtlRandom::getF32() >= 0.5f) {
            x += 2.0f * (RPUtlRandom::getF32() - 0.5f) > 0.0f ? 1.0f : -1.0f;
        }
        single = static_cast<s16>(Clamp(x, 0.0f, 4.0f));
        break;
    }

    case 2: {
        f32 x = lastColumns[0] + (3.0f * RPUtlRandom::getF32() - 1.0f);
        single = static_cast<s16>(Clamp(x, 0.0f, 4.0f));
        speed = 1.5f;
        break;
    }

    case 3: {
        single = column;
        break;
    }

    case 4: {
        pair = static_cast<s16>(2.0f * RPUtlRandom::getF32());
        break;
    }

    case 5: {
        if (column == 2) {
            pair = static_cast<s16>(2.0f * RPUtlRandom::getF32());
        } else {
            pair = PAIRS[column];
        }
        break;
    }
    }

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
        for (int i = 0; i < HAND_MAX; i++) {
            mArgs[i].Set(6.0f * RPUtlRandom::getF32(), i,
                         sPairColumns[pair][i], 0, power);
            mMotion = pair + 6;
        }
    }

    int frame = mMotion != lastMotion ? 56 : 66;
    mRestFrame = static_cast<int>((frame - THROW_FRAMES[mMotion]) / mSpeed);
    mSpeed = speed * mThrows[mThrowNo++].speedRate;
    return TRUE;
}

void RPBoxBallManager::SelectPattern() {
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

    for (int i = 0; i < THROW_MAX; i++) {
        mThrows[i].kind = 0;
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
            rThrow.kind = 1;
            next = FALSE;
            break;
        }

        case 2: {
            if (i == 0) {
                rThrow.kind = 1;
            } else if (i == 1) {
                rThrow.kind = 2;
                next = FALSE;
            }
            break;
        }

        case 3: {
            if (i == 0) {
                rThrow.kind = 1;
            } else if (i == 1) {
                rThrow.kind = 3;
                next = FALSE;
            }
            break;
        }

        case 4: {
            rThrow.kind = 4;
            next = FALSE;
            break;
        }

        case 5: {
            rThrow.kind = 5;
            next = FALSE;
            break;
        }
        }
    }

    mThrowNo = 0;
    mSelectFrame = 0;
}

void RPBoxBallManager::ApplyCollision() {
    for (int i = 0; i < BALL_MAX; i++) {
        if (mpBalls[i]->IsFly()) {
            mpBalls[i]->ApplyCollision();
        }
    }
}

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

void RPBoxBallManager::CollideBoxer(RPBoxBoxer* pBoxer) {
    for (int i = 0; i < BALL_MAX; i++) {
        if (mpBalls[i]->IsFly()) {
            mpBalls[i]->CollideBoxer(pBoxer);
        }
    }
}

void RPBoxBallManager::CollideField(RPBoxField* pField) {
    for (int i = 0; i < BALL_MAX; i++) {
        if (mpBalls[i]->IsFly()) {
            pField->CollideSphere(mpBalls[i]->mpCollider);
        }
    }
}

void RPBoxBallManager::CalcCollision() {
    for (int i = 0; i < BALL_MAX; i++) {
        mpBalls[i]->CalcCollision();
    }
}

void RPBoxBallManager::VF_0x20() {
    for (int i = 0; i < BALL_MAX; i++) {
        mpBalls[i]->Entry();
    }
}

void RPBoxBallManager::VF_0x1C() {
    for (int i = 0; i < BALL_MAX; i++) {
        mpBalls[i]->AddGravity();
    }
}

void RPBoxBallManager::VF_0x18() {
    mIsMotionChange = false;
    BOOL isHold = FALSE;

    mStateMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());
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

    case EState_Throw: {
        if (0.0f == frame) {
            if (SelectThrow()) {
                StartBalls();
            } else {
                mStateMgr.ChangeState(EState_Select);
            }
            mFlags &= ~1;
        } else if (frame >= THROW_FRAMES[mMotion] / mSpeed) {
            for (int i = 0; i < HAND_MAX; i++) {
                if (mpHandBalls[i] != NULL) {
                    mpHandBalls[i]->Throw();
                }
            }

            RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(
                1, -1,
                RPBoxLerp(RPBoxGetRatio(mSpeed, 1.0f, 2.0f), 0.1f, 1.0f));
            mStateMgr.ChangeState(EState_Rest);
        } else {
            f32 showFrame = SHOW_FRAMES[mMotion] / mSpeed;

            if (frame - RP_DEBUG_STUB_7::GetFrameStep() <= showFrame &&
                showFrame < frame) {
                for (int i = 0; i < HAND_MAX; i++) {
                    if (mpHandBalls[i] != NULL) {
                        mpHandBalls[i]->mIsVisible = true;
                    }
                }
            }
            isHold = TRUE;
        }

        if (!(mFlags & 1) && frame >= 34.0f / mSpeed) {
            mFlags |= 1;
            RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(9, -1);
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

    if (mPassSeTimer != 0) {
        mPassSeTimer--;
    }

    for (int i = 0; i < BALL_MAX; i++) {
        mpBalls[i]->Calc();
    }

    mScore = unk4 - unk6;
    if (mScore < 0.0f) {
        mScore = 0.0f;
    }
}

void RPBoxBallManager::VF_0x14() {
    for (int i = 0; i < BALL_MAX; i++) {
        mpBalls[i]->Reset();
    }

    mStateMgr.Stop();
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
        mThrows[i].kind = 0;
        mThrows[i].speedRate = 0.0f;
    }

    mThrowNo = 0;
    mLevel = 0;
    mPlayerX = 0.0f;
    mNextBall = 0;
    mPassSeTimer = 0;
    SelectPattern();
}

void RPBoxBallManager::VF_0x10() {
    for (int i = 0; i < BALL_MAX; i++) {
        mpBalls[i]->LoadResource();
    }
}

void RPBoxBallManager::VF_0xC() {}

RPBoxBallManager::~RPBoxBallManager() {}

RPBoxBallManager::RPBoxBallManager() {
    for (int i = 0; i < BALL_MAX; i++) {
        mpBalls[i] = new RPBoxBall(this, i);
    }
}
