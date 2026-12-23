#include <Pack/RPGraphics.h>
#include <Pack/RPKernel.h>
#include <Pack/RPUtility.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxField.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLifeRing.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPunchHit.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSandbag.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSound.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSpring.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlRigidCollider.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

#include <nw4r/math.h>

// TODO: The vtables come out in another order than in the original, and the
// constant 10.0f comes too late. Reversing the functions and building with
// -inline deferred changed none of this, and no function got better.

// NOTE: The names of the types, variables and inline functions in this file
// are guesses.

//! Scale of the models, see RPBoxObjManager
extern f32 gRPBoxScale;

/**
 * @brief Settings of RPUtlRigid::collide
 */
struct CollideParam {
    f32 restitution;
    f32 linFriction;
    f32 angFriction;
    f32 spinLinRate;
    f32 spinAngRate;
};

/**
 * @brief How the bags appear, which depends on the score
 */
struct LevelParam {
    f32 range;     // at 0x0
    u16 waitFrame; // at 0x4
    u16 waitRand;  // at 0x6
    u16 downFrame; // at 0x8
    u16 downRand;  // at 0xA
};

static const f32 BAG_X[] = {-10.0f, 0.0f, 10.0f};
static const f32 BAG_SIZE[] = {2.0f, 3.0f, 2.0f};
static const f32 LIFE_MAX[] = {12.0f, 30.0f, 50.0f};
static const f32 PUSH_RATES[] = {3.0f, 2.0f, 1.0f};
static const f32 UNK_RATES[] = {16.0f, 8.0f, 2.0f, 0.0f};
static const LevelParam LEVELS[] = {{0.1f, 4, 0, 1000, 200},
                                    {0.3f, 4, 0, 600, 200},
                                    {0.45f, 4, 0, 400, 100},
                                    {0.6f, 4, 0, 200, 100}};
static const CollideParam COLLIDE_PARAM = {0.0f, 0.1f, 0.1f, 1.0f, 0.1f};
static const f32 UNK_SIGNS[] = {-1.0f, 1.0f, 0.0f};
// NOTE: The last two entries are never used
static const int BAG_TYPES[] = {2, 1, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
                                1, 0, 2, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0,
                                0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
static const int BAG_JOINTS[] = {2, 3, 4, 5};
static const f32 PUSH_PARAM[] = {0.3f, 0.8f};

static const char* MODEL_NAMES[RPBoxSandbagBag::EModel_Max]
                              [RPBoxSandbagBag::TYPE_MAX] = {
                                  {"box_sandbagC", "box_sandbagB",
                                   "box_sandbagA"},
                                  {"box_sandbagC_a", "box_sandbagB_a",
                                   "box_sandbagA_a"}};

static const char* JOINT_NAMES[] = {"sandbag_root", "chain1", "chain2",
                                    "joint1",       "joint2", "joint3"};

static u16 sJointIds[LENGTHOF(JOINT_NAMES)];

inline f32 GetSign(int i) {
    return i == 0 ? 1.0f : -1.0f;
}

inline f32 GetPow4(f32 x) {
    return x * (x * (x * x));
}

inline void SetModelMtx(RPGrpModel* pModel, const nw4r::math::MTX34& rMtx) {
    if (pModel->GetScnObj() != NULL) {
        pModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &rMtx);
    }
}

/**
 * @brief Sets the axes of a matrix, skipping the ones that are not given
 */
inline void SetAxes(nw4r::math::MTX34* pMtx, const nw4r::math::VEC3* pX,
                    const nw4r::math::VEC3* pY) {
    if (pX != NULL) {
        pMtx->_00 = pX->x;
        pMtx->_10 = pX->y;
        pMtx->_20 = pX->z;
    }
    if (pY != NULL) {
        pMtx->_01 = pY->x;
        pMtx->_11 = pY->y;
        pMtx->_21 = pY->z;
    }
}

/**
 * @brief Members of RPBoxSandbagCollider
 * @details The original sets the members before the virtual table, so they are
 * in a base class. Its own table is not in the game.
 */
class RPBoxSandbagColliderBase : public RPUtlCollider {
public:
    RPBoxSandbagColliderBase(RPUtlRigidCollider* pRigid, RPBoxSandbagBag* pBag,
                             u8 no)
        : mpRigid(pRigid), mpBag(pBag), mNo(no) {}

protected:
    RPUtlRigidCollider* mpRigid; // at 0x60
    RPBoxSandbagBag* mpBag;      // at 0x64
    u8 mNo;                      // at 0x68
};

/**
 * @brief Collision sphere of a sandbag
 */
class RPBoxSandbagCollider : public RPBoxSandbagColliderBase {
public:
    RPBoxSandbagCollider(RPUtlRigidCollider* pRigid, RPBoxSandbagBag* pBag,
                         u8 no)
        : RPBoxSandbagColliderBase(pRigid, pBag, no) {}

    virtual void VF_0xC();
    virtual void OnHit(RPUtlCollider* pOther, const RPUtlColliderHit* pHit,
                       f32 step);
};

void RPBoxSandbagCollider::OnHit(RPUtlCollider* pOther,
                                 const RPUtlColliderHit* pHit, f32 step) {
    const RPBoxColliderInfo* pInfo =
        static_cast<RPBoxColliderInfo*>(pOther->GetUserData());
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3 push;
    nw4r::math::VEC3Add(&pos, &mPos, pHit->pPush);
    nw4r::math::VEC3Scale(&push, &pHit->normal, step);

    switch (pInfo->kind) {
    case RPBoxColliderInfo::EKind_Arm: {
        break;
    }

    case RPBoxColliderInfo::EKind_Body:
    case RPBoxColliderInfo::EKind_Sandbag: {
        if (mNo == 0) {
            break;
        }

        mpBag->mpRigid->collide(
            push, pos, COLLIDE_PARAM.restitution, COLLIDE_PARAM.linFriction,
            COLLIDE_PARAM.angFriction, COLLIDE_PARAM.spinLinRate,
            COLLIDE_PARAM.spinAngRate);
        mpBag->mpRigid->applyForceAt(pos, 0.0f, 5.0f, push);

        if (nw4r::math::VEC3Len(&push) >= 0.1f) {
            if (pInfo->side == 0) {
                RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(12, -1);
            } else {
                RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(13, -1);
            }
        }
        break;
    }
    }
}

void RPBoxSandbagCollider::VF_0xC() {
    RPBoxColliderInfo* pInfo = new RPBoxColliderInfo;
    pInfo->kind = RPBoxColliderInfo::EKind_Sandbag;
    pInfo->no = mpBag->mNo;
    pInfo->part = mNo;
    pInfo->pOwner = mpBag;
    mpUserData = pInfo;
}

void RPBoxSandbagBag::GetTopPos(nw4r::math::VEC3* pPos) const {
    nw4r::math::MTX34 mtx;
    mpRigid->getMatrix(&mtx);

    nw4r::math::VEC3 top(0.0f, 18.75f, 0.0f);
    PSMTXMultVec(mtx, top, *pPos);
}

void RPBoxSandbagBag::GetTarget(nw4r::math::VEC3* pOffset,
                                const nw4r::math::VEC3& rPos,
                                const nw4r::math::VEC3& rDir) {
    // The distance starts at zero, so no sphere is ever nearer
    f32 min = 0.0f;
    f32 base = min;
    nw4r::math::VEC3 best;

    for (int i = 1; i < SPHERE_MAX; i++) {
        nw4r::math::VEC3 diff = mpRigid->GetSpherePos(i) - rPos;
        f32 depth = nw4r::math::VEC3Dot(&rDir, &diff) - base;
        nw4r::math::VEC3 side;
        side.x = diff.x - depth * rDir.x;
        side.y = diff.y - depth * rDir.y;
        side.z = diff.z - depth * rDir.z;
        f32 length = nw4r::math::VEC3Len(&side);

        if (length < min) {
            min = length;
            best.x = diff.x;
            best.y = diff.y;
            best.z = diff.z;
        }
    }

    pOffset->x = best.x;
    pOffset->y = best.y;
    pOffset->z = best.z;
}

// TODO: 23 instructions differ, only float registers and their load order. About
// 30 forms tried.
BOOL RPBoxSandbagBag::Hit(const RPBoxPunchHit* pPunch, f32 linRate,
                          f32 angRate) {
    if (mpParent->IsFinish()) {
        return FALSE;
    }

    f32 angScale = 1.0f;
    f32 linScale = 1.0f;
    f32 unkScale = 1.0f; // Unused, but its 10.0f is in the original

    if (mLife > 0.0f) {
        f32 damage = mDamageRate * pPunch->GetDamage();
        mLife -= damage;

        if (mLife <= 0.0f) {
            if (damage > 2.0f) {
                f32 ratio =
                    1.0f - RPBoxGetRatio(mStateMgr.GetFrame(), 60.0f, 300.0f);
                mLife = 0.0f;
                mStateMgr.ChangeState(EState_Break);
                mpParent->unk8++;
                mpParent->mBreakNum++;
                mpParent->UpdateScore();
                linScale *= RPBoxLerp(ratio, 6.0f, 12.0f);
                angScale *= RPBoxLerp(ratio, 6.0f, 16.0f);
                unkScale *= RPBoxLerp(ratio, 6.0f, 10.0f);
                mStateMgr.ChangeState(EState_Break);
            } else {
                mLife = 0.01f;
            }
        }
    }

    mDamageRate += 0.1f * pPunch->GetDamage();
    if (mDamageRate >= 1.0f) {
        mDamageRate = 1.0f;
    }

    nw4r::math::VEC3 force = pPunch->mForce;

    if (mLife > 0.0f) {
        f32 power = pPunch->mPower;
        f32 rest = 1.0f - GetPow4(power);
        force.x = force.x * rest * PUSH_RATES[mArg.type];
        force.z *= RPBoxLerp(rest, 0.5f, 1.0f);
    }

    mpRigid->applyForceAt(pPunch->mPos, 0.0f, angScale * angRate, force);

    f32 scale = linScale * linRate;
    mpRigid->mForce.x += force.x * scale;
    mpRigid->mForce.y += force.y * scale;
    mpRigid->mForce.z += force.z * scale;

    return 0.0f == mLife;
}

void RPBoxSandbagBag::Start(const Arg& rArg) {
    mArg.waitFrame = rArg.waitFrame;
    mArg.downFrame = rArg.downFrame;
    mArg.x = rArg.x;
    mArg.type = rArg.type;
    mModel = EModel_Opaque;
    mStateMgr.ChangeState(EState_Wait);
    mDamageRate = 1.0f;
    mHeight = 0.05f;
    mLife = mLastLife = LIFE_MAX[mArg.type];
    mAlpha = 1.0f;

    mpRigid->init();
    mpRigid->setMass(4.0f);
    mpRigid->setBoxInertia(BAG_SIZE[0], BAG_SIZE[1], BAG_SIZE[2], 1.0f);

    mpAnchor->init();
    mpAnchor->setMass(0.05f);

    for (int i = 0; i < CHAIN_MAX; i++) {
        mChains[i].pos = RPUtlDohMath::VEC3_ZERO;
        mChains[i].vel = RPUtlDohMath::VEC3_ZERO;
        mChains[i].length = 0.0f;
    }

    f32 y = 5.0f;

    for (int i = 0; i < SPHERE_MAX; i++) {
        nw4r::math::VEC3 pos(0.0f, 0.0f, 0.0f);

        if (i != 0) {
            pos.y = y;
            y -= 5.0f;
        } else {
            pos.y = 10.0f;
        }

        mpRigid->SetSphere(static_cast<u8>(i), pos, i == 0 ? 0.0001f : 4.2f);
    }

    mpRigid->mpSpheres[0].pushScale = 0.0f;

    for (int i = 0; i < SPRING_MAX; i++) {
        nw4r::math::VEC3 offset0(0.0f, 7.5f, 0.0f);
        offset0.z = 4.2f * GetSign(i);
        nw4r::math::VEC3 offset1(0.0f, 0.0f, 0.0f);
        offset1.z = GetSign(i);

        mpSprings[i]->Reset();
        mpSprings[i]->SetRate(0, 1.0f);
        mpSprings[i]->SetRate(1, 1.0f);
        mpSprings[i]->SetOffset(0, offset0);
        mpSprings[i]->SetOffset(1, offset1);
        mpSprings[i]->Calc(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        mpSprings[i]->SetRestLength(10.5f);
    }

    mpAnchor->mPos.x = mArg.x;
    mpAnchor->mPos.y = 28.5f;
    mpAnchor->mPos.z = -20.0f;

    nw4r::math::MTX34 rot;
    nw4r::math::MTX34 bagMtx;
    nw4r::math::MTX34 mtx;
    nw4r::math::VEC3 up;
    PSMTXRotRad(rot, 'x', NW4R_MATH_DEG_TO_RAD(18.0f));
    C_QUATMtx(mpRigid->mRot, rot);

    mpRigid->getMatrix(&mtx);
    nw4r::math::VEC3 top(0.0f, 18.75f, 0.0f);
    nw4r::math::VEC3 diff;
    PSMTXMultVec(mtx, top, diff);
    nw4r::math::VEC3Sub(&diff, &mpAnchor->mPos, &diff);
    mpRigid->mPos += diff;

    mpRigid->getMatrix(&bagMtx);
    mpRigid->UpdateSpheres(bagMtx);

    up.x = bagMtx._01;
    up.y = bagMtx._11;
    up.z = bagMtx._21;

    mChains[0].pos = mpAnchor->mPos;
    mChains[0].length = 3.75f;
    mChains[1].length = 3.75f;
    mChains[2].length = 3.75f;
    f32 length = -mChains[0].length;
    mChains[1].pos.x = mChains[0].pos.x + up.x * length;
    mChains[1].pos.y = mChains[0].pos.y + up.y * length;
    mChains[1].pos.z = mChains[0].pos.z + up.z * length;
    mChains[2].pos.x = mChains[1].pos.x + up.x * length;
    mChains[2].pos.y = mChains[1].pos.y + up.y * length;
    mChains[2].pos.z = mChains[1].pos.z + up.z * length;
}

void RPBoxSandbagBag::DrawShadow() {
    nw4r::math::MTX34 mtx;
    f32 size = 80.0f;
    PSMTXScale(mtx, size, 1.0f, size);
    PSMTXTransApply(mtx, mtx, mpRigid->mPos.x, 0.1f, mpRigid->mPos.z);

    f32 ratio = mAlpha * (1.0f - mHeight);
    GXColor color;
    color.r = RPBoxLerp(ratio, 255.0f, mpParent->mShadowColor.r);
    color.g = RPBoxLerp(ratio, 255.0f, mpParent->mShadowColor.g);
    color.b = RPBoxLerp(ratio, 255.0f, mpParent->mShadowColor.b);
    color.a = mpParent->mShadowColor.a;
    mpShadow->DrawQuad(mtx, color);
}

/**
 * @brief Adds a vector with a scale (guess)
 * @details The scale is a parameter because the original also multiplies by one.
 */
static inline void AddScaled(nw4r::math::VEC3* pOut,
                             const nw4r::math::VEC3* pAdd, f32 scale) {
    pOut->x += pAdd->x * scale;
    pOut->y += pAdd->y * scale;
    pOut->z += pAdd->z * scale;
}

void RPBoxSandbagBag::CalcCollision() {
    mpRigid->mForce.y += 0.1f * (-gRPBoxScale * mpRigid->mMass);

    if (IsHang()) {
        mpAnchor->mPos.y = 45.0f * mHeight + 28.5f;
    }

    for (int i = 0; i < SPRING_MAX; i++) {
        if (IsHang()) {
            mpSprings[i]->Calc(1.0f, 4.0f, 1.0f, 4.0f, 1.0f, 0.2f);
        }
    }

    mpRigid->mVel *= 0.992f;
    mpRigid->mAngMomentum *= 0.94f;
    mpRigid->integrateImpulse(RP_DEBUG_STUB_7::GetStep());

    nw4r::math::MTX34 mtx;
    mpRigid->getMatrix(&mtx);
    mpRigid->UpdateSpheres(mtx);
    mpRigid->ClearHits();

    if (IsHang()) {
        // Never read, but the original stores it
        nw4r::math::VEC3 axis;
        axis.x = mtx._01;
        axis.y = mtx._11;
        axis.z = mtx._21;
        mpAnchor->GetPos(&mChains[0].pos);
        const nw4r::math::VEC3& rTop = mpRigid->GetSpherePos(0);
        mChains[2].pos.x = rTop.x;
        mChains[2].pos.y = rTop.y;
        mChains[2].pos.z = rTop.z;
        nw4r::math::VEC3Add(&mChains[1].pos, &mChains[0].pos, &mChains[2].pos);
        nw4r::math::VEC3Scale(&mChains[1].pos, &mChains[1].pos, 0.5f);
        return;
    }

    for (int i = 0; i < 20; i++) {
        nw4r::math::VEC3 acc[CHAIN_MAX];

        for (int j = 0; j < CHAIN_MAX; j++) {
            acc[j].x = RPUtlDohMath::VEC3_ZERO.x;
            acc[j].y = RPUtlDohMath::VEC3_ZERO.y;
            acc[j].z = RPUtlDohMath::VEC3_ZERO.z;
            acc[j].y += -0.001f;
            nw4r::math::VEC3Scale(&mChains[j].vel, &mChains[j].vel, 0.99f);

            if (j == CHAIN_MAX - 1) {
                mChains[j].pos = mpRigid->GetSpherePos(0);
                mChains[j].vel = RPUtlDohMath::VEC3_ZERO;
            }
        }

        for (int j = 0; j < CHAIN_MAX - 1; j++) {
            const nw4r::math::VEC3& rPos = mChains[j].pos;
            nw4r::math::VEC3 next;

            if (j == CHAIN_MAX - 1) {
                next = mpRigid->GetSpherePos(1);
            } else {
                next = mChains[j + 1].pos;
            }

            nw4r::math::VEC3 dir;
            nw4r::math::VEC3Sub(&dir, &rPos, &next);
            f32 length = nw4r::math::VEC3Len(&dir);

            if (length > 0.0f) {
                f32 inv = 1.0f / length;
                f32 pull = -0.01f * (length - 3.75f);
                dir.x *= inv;
                dir.y *= inv;
                dir.z *= inv;

                for (int k = 0; k < 2; k++) {
                    if (j + k >= CHAIN_MAX) {
                        continue;
                    }

                    acc[j + k].x += dir.x * (pull * GetSign(k));
                    acc[j + k].y += dir.y * (pull * GetSign(k));
                    acc[j + k].z += dir.z * (pull * GetSign(k));

                    f32 speed =
                        nw4r::math::VEC3Dot(&dir, &mChains[j + k].vel);
                    nw4r::math::VEC3 damp;
                    damp.x = speed * dir.x;
                    damp.y = speed * dir.y;
                    damp.z = speed * dir.z;
                    AddScaled(&acc[j + k], &damp, -0.01f);
                }
            }
        }

        for (int j = 0; j < CHAIN_MAX - 1; j++) {
            AddScaled(&mChains[j].vel, &acc[j], 1.0f);
            AddScaled(&mChains[j].pos, &mChains[j].vel, 1.0f);

            if (mChains[j].pos.y <= 1.0f) {
                mChains[j].pos.y = 1.0f;
                mChains[j].vel.y *= 0.0f;
                mChains[j].vel.x *= 0.999f;
                mChains[j].vel.z *= 0.999f;
            }
        }
    }
}

void RPBoxSandbagBag::EditWorldMtx(RPGrpModel* pModel) {
    if ((mModel == EModel_Opaque &&
         pModel == mpModels[mArg.type][EModel_Opaque]) ||
        mModel == EModel_Alpha) {
        const nw4r::math::MTX34* pRoot =
            pModel->GetScnObj()->GetMtxPtr(nw4r::g3d::ScnObj::MTX_LOCAL);
        nw4r::math::VEC3 axisX;
        axisX.x = pRoot->_00;
        axisX.y = pRoot->_10;
        axisX.z = pRoot->_20;

        for (int i = 0; i < CHAIN_MAX - 1; i++) {
            nw4r::math::MTX34* pMtx = pModel->ReferWorldMtx(sJointIds[i]);
            const nw4r::math::VEC3& rPos = mChains[i].pos;
            pMtx->_03 = rPos.x;
            pMtx->_13 = rPos.y;
            pMtx->_23 = rPos.z;

            nw4r::math::VEC3 axisY;
            nw4r::math::VEC3 next = i == CHAIN_MAX - 1 ? mpRigid->GetSpherePos(1)
                                    : mChains[i + 1].pos;
            nw4r::math::VEC3Sub(&axisY, &rPos, &next);
            PSVECNormalize(axisY, axisY);
            SetAxes(pMtx, &axisX, &axisY);
            RPUtlDohMath::MTX34Normalize(pMtx, pMtx,
                                         RPUtlDohMath::AxisOrder_YX);
        }

        for (int i = 1; i < SPHERE_MAX; i++) {
            nw4r::math::MTX34* pMtx =
                pModel->ReferWorldMtx(sJointIds[BAG_JOINTS[i]]);
            const nw4r::math::VEC3& rPos = mpRigid->GetSpherePos(i);
            pMtx->_03 = rPos.x;
            pMtx->_13 = rPos.y;
            pMtx->_23 = rPos.z;

            nw4r::math::VEC3 axisY = mpRigid->GetSpherePos(i - 1) - rPos;
            PSVECNormalize(axisY, axisY);
            SetAxes(pMtx, &axisX, &axisY);
            RPUtlDohMath::MTX34Normalize(pMtx, pMtx,
                                         RPUtlDohMath::AxisOrder_YX);
        }
    } else {
        for (int i = 0; i < static_cast<int>(LENGTHOF(sJointIds)); i++) {
            nw4r::math::MTX34Copy(
                pModel->ReferWorldMtx(sJointIds[i]),
                mpModels[mArg.type][EModel_Opaque]->GetWorldMtxPtr(sJointIds[i]));
        }
    }
}

void RPBoxSandbagBag::Entry() {
    nw4r::math::MTX34 mtx;
    mpRigid->getMatrix(&mtx);
    mpRigid->UpdateSpheres(mtx);

    SetModelMtx(mpModels[mArg.type][EModel_Opaque], mtx);
    SetModelMtx(mpModels[mArg.type][EModel_Alpha], mtx);

    if (mModel == EModel_Opaque) {
        mpModels[mArg.type][EModel_Opaque]->Calc();
        mpModels[mArg.type][EModel_Alpha]->Calc();
    } else {
        RPGrpModel* pModel = mpModels[mArg.type][EModel_Alpha];

        for (int i = 0; i < pModel->GetMaterialNum(); i++) {
            pModel->GetMaterial(i)->GetMatTevColor()->SetTevColorAlpha(
                RPGrpModelMaterial::ETevColor_Reg0, 255.0f * mAlpha);
            pModel->GetMaterial(i)->SetSyncFlags(
                RPGrpModelMaterial::ESyncFlag_ResMatTev);
            pModel->Calc();
        }
    }

    RP_DEBUG_STUB_7::GetInstance()->EntryModel(mpModels[mArg.type][mModel]);
    mpShadow->ResetList();
    mpShadow->AddModel(mpModels[mArg.type][mModel], 1.0f);
}

void RPBoxSandbagBag::Calc() {
    mStateMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());
    f32 frame = mStateMgr.GetFrame();

    switch (mStateMgr.GetState()) {
    case EState_Hide: {
        if (0.0f == frame) {
            mpShadow->SHORT_0x70 &= ~0x10;
        }
        break;
    }

    case EState_Wait: {
        if (0.0f != frame && frame >= mArg.waitFrame) {
            RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(10, -1);
            mStateMgr.ChangeState(EState_Hang);
        }
        break;
    }

    case EState_Hang: {
        if (0.0f == frame) {
            mpShadow->SHORT_0x70 |= 0x10;
        } else if (frame <= mArg.downFrame) {
            mHeight -= 0.02f * RP_DEBUG_STUB_7::GetFrameStep();
            if (mHeight < 0.0f) {
                mHeight = 0.0f;
            }
            if (mDamageRate < 0.0f) {
                mDamageRate = 0.0f;
            }
        }
        break;
    }

    case EState_Break: {
        if (frame >= 8.0f) {
            mStateMgr.ChangeState(EState_Vanish);
        }
        break;
    }

    case EState_Vanish: {
        if (0.0f == frame) {
            mModel = EModel_Alpha;
        }

        mAlpha = 1.0f - RPBoxGetRatio(frame, 0.0f, 120.0f);
        if (mAlpha <= 0.0f) {
            mStateMgr.ChangeState(EState_Hide);
        }
        break;
    }
    }

    mLastLife = mLife;
}

void RPBoxSandbagBag::LoadResource() {
    RPGrpHandle handle = RPGrpModelResManager::GetCurrent()->CreateData(
        RPGrpModelResManager::Type_ResFile,
        RPBoxScene::GetStageFile("G3D/box_sandbag.brres"));

    for (int i = 0; i < TYPE_MAX; i++) {
        for (int j = 0; j < EModel_Max; j++) {
            mpModels[i][j] =
                RPGrpModel::Construct(handle, MODEL_NAMES[j][i], 3, 0, 0x100);
            mpModels[i][j]->SetDrawGroup(0);
            mpModels[i][j]->SetCallback(this);
            mpModels[i][j]->CreateBoundingInfo(RPGrpModel::BoundOption_Sphere);
            mpModels[i][j]->SetUnk4(13);

            if (mNo == 0 && j == EModel_Opaque) {
                for (int k = 0; k < static_cast<int>(LENGTHOF(JOINT_NAMES)); k++) {
                    sJointIds[k] = mpModels[i][j]->GetJointIndex(JOINT_NAMES[k]);
                }
            }
        }
    }
}

RPBoxSandbagBag::RPBoxSandbagBag(RPBoxSandbag* pParent, u8 no)
    : mNo(no), mpParent(pParent) {
    mpRigid = new RPUtlRigidCollider(SPHERE_MAX);
    mpRigid->CreateColliders<RPBoxSandbagCollider>(this);
    mpAnchor = new RPUtlRigid();

    for (int i = 0; i < SPRING_MAX; i++) {
        mpSprings[i] = new RPBoxSpring(mpRigid, mpAnchor);
    }

    mpShadow = new RPGrpShadowTexture(64, 1, 4);
    mpShadow->InitList();

    nw4r::math::VEC3 dir(0.0f, -1.0f, 0.0f);
    nw4r::math::VEC3& rDir = mpShadow->VEC_0x78;
    rDir.x = dir.x;
    rDir.y = dir.y;
    rDir.z = dir.z;
    mpShadow->SHORT_0x70 |= 0x2;
    mpShadow->setAdjust(1.2f);

    EGG::ShadowTexture::Blur unkEC = mpShadow->mBlur0;
    EGG::ShadowTexture::Blur unkF4 = mpShadow->mBlur1;
    unkEC.radius = 0.5f;
    EGG::ShadowTexture::Blur& rUnkEC = mpShadow->mBlur0;
    rUnkEC.radius = unkEC.radius;
    rUnkEC.UNK_0x4 = unkEC.UNK_0x4;
    unkF4.radius = 2.0f;
    EGG::ShadowTexture::Blur& rUnkF4 = mpShadow->mBlur1;
    rUnkF4.radius = unkF4.radius;
    rUnkF4.UNK_0x4 = unkF4.UNK_0x4;
}

BOOL RPBoxSandbag::IsFinish() {
    return mStateMgr.GetState() == EState_Finish;
}

BOOL RPBoxSandbag::GetBagPos(nw4r::math::VEC3* pPos) const {
    RPBoxSandbagBag* pBag = mpCurrent;

    if (pBag != NULL) {
        const nw4r::math::VEC3& rPos = pBag->mpRigid->mPos;
        pPos->x = rPos.x;
        pPos->y = rPos.y;
        pPos->z = rPos.z;
        return TRUE;
    }

    return FALSE;
}

void RPBoxSandbag::VF_0x24() {}

void RPBoxSandbag::UserDraw() {
    for (int i = 0; i < BAG_MAX; i++) {
        if (mpBags[i]->IsShown()) {
            mpBags[i]->DrawShadow();
        }
    }
}

inline void RPBoxSandbagBag::ApplyCollision() {
    nw4r::math::VEC3 push;

    if (mpRigid->CalcPush(&push)) {
        mpRigid->collideVelocity(push, PUSH_PARAM[0], PUSH_PARAM[1], 1.0f);
    }
}

void RPBoxSandbag::ApplyCollision() {
    for (int i = 0; i < BAG_MAX; i++) {
        if (mpBags[i]->IsShown()) {
            mpBags[i]->ApplyCollision();
        }
    }
}

void RPBoxSandbag::CollideBags() {
    for (int i = 0; i < BAG_MAX; i++) {
        if (mpBags[i]->IsShown() && mpBags[i] != mpCurrent) {
            for (int j = i + 1; j < BAG_MAX; j++) {
                if (mpBags[j]->IsShown() && mpBags[j] != mpCurrent) {
                    mpBags[i]->mpRigid->Collide(mpBags[j]->mpRigid, 0.5f);
                }
            }
        }
    }
}

inline void RPBoxSandbagBag::CollideBoxer(RPBoxBoxer* pBoxer) {
    RPBoxArm* pArm;

    for (int i = 0; i < 2; i++) {
        pArm = pBoxer->mpArms[i];
        pArm->SetColliderKind(0);

        if (pArm->IsCollide()) {
            for (int j = 0; j < SPHERE_MAX; j++) {
                if (mpRigid->Collide(pArm->mpCollider, 0.5f)) {
                    pArm->SetHitFlag(0x400);
                }
            }
        }
    }
}

void RPBoxSandbag::CollideBoxer(RPBoxBoxer* pBoxer) {
    for (int i = 0; i < BAG_MAX; i++) {
        if (mpBags[i]->IsShown()) {
            mpBags[i]->CollideBoxer(pBoxer);
        }
    }
}

void RPBoxSandbag::CollideField(RPBoxField* pField) {
    for (int i = 0; i < BAG_MAX; i++) {
        if (mpBags[i]->IsShown()) {
            if (mpBags[i]->IsFall()) {
                pField->CollideRigid(mpBags[i]->mpRigid);
            }
        }
    }
}

void RPBoxSandbag::CalcCollision() {
    for (int i = 0; i < BAG_MAX; i++) {
        if (mpBags[i]->IsShown()) {
            mpBags[i]->CalcCollision();
        }
    }
}

void RPBoxSandbag::VF_0x20() {
    for (int i = 0; i < BAG_MAX; i++) {
        if (mpBags[i]->IsShown()) {
            mpBags[i]->Entry();
        }
    }
}

void RPBoxSandbag::VF_0x1C() {}

inline f32 RPBoxSandbagBag::GetLifeRatio() const {
    return mLife / LIFE_MAX[mArg.type];
}

inline f32 RPBoxSandbagBag::GetLastLifeRatio() const {
    return mLastLife / LIFE_MAX[mArg.type];
}

/**
 * @brief Starts a free sandbag, if there is no current one (guess)
 */
static inline void StartFree(RPBoxSandbag* p, int level) {
    if (p->mpCurrent != NULL) {
        return;
    }

    for (int i = 0; i < RPBoxSandbag::BAG_MAX; i++) {
        if (p->mpBags[i]->IsFree()) {
            RPBoxSandbagBag::Arg arg;
            arg.x = LEVELS[level].range *
                    (6.0f * (2.0f * (RPUtlRandom::getF32() - 0.5f)));
            arg.waitFrame = LEVELS[level].waitFrame +
                            LEVELS[level].waitRand * RPUtlRandom::getF32();
            arg.downFrame = LEVELS[level].downFrame +
                            LEVELS[level].downRand * RPUtlRandom::getF32();
            arg.type = BAG_TYPES[p->mBreakNum % 44];
            p->mpBags[i]->Start(arg);
            p->mpCurrent = p->mpBags[i];
            return;
        }
    }
}

/**
 * @brief Gets a frame count of a boxer (guess)
 */
static inline f32 GetWait(const RPBoxBoxer* pBoxer) {
    return pBoxer->unk3DC;
}

// TODO: Only registers of the loop in StartFree differ. About 40 forms tried.
void RPBoxSandbag::VF_0x18() {
    mStateMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());

    switch (mStateMgr.GetState()) {
    case EState_Wait:
    case EState_Finish: {
        if (0.0f == mStateMgr.GetFrame()) {
            mpLifeRing->Hide(FALSE);
            mpCurrent = NULL;
        }
        break;
    }

    case EState_Play: {
        if (mpCurrent != NULL) {
            if (mLifeRingTimer != 0) {
                mLifeRingTimer--;
                if (mLifeRingTimer == 0) {
                    mpLifeRing->Hide(FALSE);
                }
            }

            f32 life = mpCurrent->GetLifeRatio();
            f32 lastLife = mpCurrent->GetLastLifeRatio();

            if (lastLife - life > 0.0f) {
                mpLifeRing->Show(lastLife, life);
                mLifeRingTimer = 120;
            }

            if (mpCurrent->mStateMgr.GetState() ==
                    RPBoxSandbagBag::EState_Vanish ||
                mpCurrent->IsFree()) {
                mpCurrent = NULL;
                mpLifeRing->Hide(FALSE);
            }
        } else {
            switch (mLevel) {
            case 0: {
                if (unk8 > 4) {
                    mLevel = 1;
                }
                break;
            }

            case 1: {
                if (unk8 > 9) {
                    mLevel = 2;
                }
                break;
            }

            case 2: {
                if (unk8 > 14) {
                    mLevel = 3;
                }
                break;
            }

            case 3: {
                break;
            }
            }

            StartFree(this, mLevel);
        }
        break;
    }
    }

    const RPGrpView* pView =
        RPBoxScene::GetInstance()->GetView(RPBoxScene::EView_Main);
    mpLifeRing->SetPos(pView, nw4r::math::VEC2(70.0f, 64.0f), 10.0f);
    mpLifeRing->SetScale(1.0f);
    mpLifeRing->Calc(1);

    RPBoxBoxer* pBoxer =
        RPBoxScene::GetInstance()->GetObjManager()->GetBoxer(0);

    if (mGuideMgr.GetFrame() > 30.0f) {
        if (pBoxer->IsAction(17)) {
            mGuideMgr.ChangeState(EGuide_1);
        } else if (GetWait(pBoxer) >= 120.0f) {
            mGuideMgr.ChangeState(EGuide_3);
        }
    }

    mGuideMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());

    switch (mGuideMgr.GetState()) {
    case EGuide_0: {
        break;
    }

    case EGuide_1: {
        if (mGuideMgr.GetFrame() >= 120.0f) {
            mGuideMgr.ChangeState(EGuide_0);
        }
        break;
    }

    case EGuide_2: {
        break;
    }

    case EGuide_3: {
        if (mGuideMgr.GetFrame() >= 60.0f && GetWait(pBoxer) <= 60.0f) {
            mGuideMgr.ChangeState(EGuide_2);
        }
        break;
    }
    }

    for (int i = 0; i < BAG_MAX; i++) {
        mpBags[i]->Calc();
    }
}

inline void RPBoxSandbagBag::Reset() {
    mStateMgr.Reset(EState_Hide);
    mDamageRate = 1.0f;
    mLife = 1.0f;
    mHeight = 1.0f;
    RPGrpModelManager::GetCurrent()
        ->GetDrawPathManager(0)
        ->GetDrawPathShadowTexture()
        ->SetTexture(mpShadow);
}

// TODO: The store of mpCurrent and the load of mpLifeRing are swapped. 32 forms
// tried.
void RPBoxSandbag::VF_0x14() {
    for (int i = 0; i < BAG_MAX; i++) {
        mpBags[i]->Reset();
    }

    mpCurrent = NULL;
    mStateMgr.Reset(EState_Wait);
    unk7E = 0;
    mLevel = 0;
    mGuideMgr.Reset(EGuide_0);
    mpLifeRing->Reset();
    mLifeRingTimer = 0;
    mBreakNum = 0;
}

void RPBoxSandbag::VF_0x10() {
    for (int i = 0; i < BAG_MAX; i++) {
        mpBags[i]->LoadResource();
    }

    mpLifeRing = new RPBoxLifeRing();
    mpLifeRing->LoadResource(0, 1);
}

void RPBoxSandbag::VF_0xC() {}

RPBoxSandbag::~RPBoxSandbag() {}

// TODO: The original loads each part of the color right before its store. Plain
// numbers do that, but then the constants land in .sdata.
RPBoxSandbag::RPBoxSandbag()
    : mShadowColor((GXColor){145, 125, 115, 255}) {
    for (int i = 0; i < BAG_MAX; i++) {
        mpBags[i] = new RPBoxSandbagBag(this, i);
    }
}
