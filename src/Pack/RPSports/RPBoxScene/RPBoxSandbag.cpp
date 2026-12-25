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
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

#include <nw4r/math.h>

// NOTE: The names of the types, variables and inline functions in this file
// are guesses.

//! Set by RPBoxObjManager
extern f32 gRPBoxGravity;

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
    f32 range;     // at 0x0, how far from the center, 1 is 6 units
    u16 waitFrame; // at 0x4, see RPBoxSandbag::Bag::Arg
    u16 waitRand;  // at 0x6, random part of waitFrame
    u16 downFrame; // at 0x8, see RPBoxSandbag::Bag::Arg
    u16 downRand;  // at 0xA, random part of downFrame
};

//! Height of the anchor when the bag is down
static const f32 ANCHOR_HEIGHT = 28.5f;
//! Height of the anchor above the center of a bag that hangs still
static const f32 BAG_TOP = 18.75f;
//! Length of one part of the chain
static const f32 CHAIN_LENGTH = 3.75f;
//! Time that the life ring stays after a hit (in frames)
static const u16 LIFE_RING_FRAMES = 120;
//! Flag of RPBoxBodyPart::SetHitFlag, nothing reads it
static const u32 HIT_SANDBAG = 1 << 10;

static const f32 BAG_X[] = {-10.0f, 0.0f, 10.0f}; // Not used
//! Box that turns like a bag, with a mass of 1
static const f32 BAG_SIZE[] = {2.0f, 3.0f, 2.0f};
//! Life by type
static const f32 LIFE_MAX[] = {12.0f, 30.0f, 50.0f};
//! How far a punch pushes a bag to the side, by type
static const f32 PUSH_RATES[] = {3.0f, 2.0f, 1.0f};
static const f32 UNUSED_RATES[] = {16.0f, 8.0f, 2.0f, 0.0f};
static const LevelParam LEVELS[] = {{0.1f, 4, 0, 1000, 200},
                                    {0.3f, 4, 0, 600, 200},
                                    {0.45f, 4, 0, 400, 100},
                                    {0.6f, 4, 0, 200, 100}};
static const CollideParam COLLIDE_PARAM = {0.0f, 0.1f, 0.1f, 1.0f, 0.1f};
static const f32 UNUSED_SIGNS[] = {-1.0f, 1.0f, 0.0f};
//! Entries of BAG_TYPES until they start over, the last two are never used
static const int BAG_TYPE_NUM = 44;
//! Type of each bag, in order
static const int BAG_TYPES[] = {2, 1, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
                                1, 0, 2, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0,
                                0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
//! Joint of each sphere (index into JOINT_NAMES), the first one is not used
static const int BAG_JOINTS[] = {2, 3, 4, 5};
//! Restitution and friction of the push of all hits together
static const f32 PUSH_PARAM[] = {0.3f, 0.8f};

static const char* MODEL_NAMES[RPBoxSandbagBag::EModel_Max]
                              [RPBoxSandbagBag::TYPE_MAX] = {
                                  {"box_sandbagC", "box_sandbagB",
                                   "box_sandbagA"},
                                  {"box_sandbagC_a", "box_sandbagB_a",
                                   "box_sandbagA_a"}};

static const char* JOINT_NAMES[] = {"sandbag_root", "chain1", "chain2",
                                    "joint1",       "joint2", "joint3"};

//! Joints of all models, in the order of JOINT_NAMES
static u16 sJointIds[LENGTHOF(JOINT_NAMES)];

u16 RPBoxSandbagBag::sHitSphere;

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
 * @brief Bounces the bag off the gym and other bags
 * @details An arm does not move the bag here, its punch calls Hit. The sphere
 * on the chain does nothing.
 */
void RPBoxSandbag::Bag::Collider::OnHit(RPUtlCollider* pOther,
                                 const RPUtlColliderHit* pHit, f32 step) {
    const RPBoxColliderInfo* pInfo =
        static_cast<RPBoxColliderInfo*>(pOther->GetUserData());
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3 push;
    nw4r::math::VEC3Add(&pos, &mPos, pHit->pContactPos);
    nw4r::math::VEC3Scale(&push, &pHit->normal, step);

    switch (pInfo->kind) {
    case RPBoxColliderInfo::EKind_Boxer: {
        break;
    }

    case RPBoxColliderInfo::EKind_Field:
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
            if (pInfo->partKind == 0) {
                RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(
                    RPBoxSound::EGroupSe_SandbagFloor, -1);
            } else {
                RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(
                    RPBoxSound::EGroupSe_SandbagWall, -1);
            }
        }
        break;
    }
    }
}

/**
 * @brief Creates the user data
 * @details Does not set partKind. The heap of the scene clears its memory, so
 * it is 0, like the floor. When two sandbags touch, OnHit plays the sound of
 * the floor.
 */
void RPBoxSandbag::Bag::Collider::CreateUserData() {
    RPBoxColliderInfo* pInfo = new RPBoxColliderInfo;
    pInfo->kind = RPBoxColliderInfo::EKind_Sandbag;
    pInfo->no = mpBag->mNo;
    pInfo->partNo = mNo;
    pInfo->pOwner = mpBag;
    mpUserData = pInfo;
}

/**
 * @brief Gets the point that hangs on the chain
 */
void RPBoxSandbag::Bag::GetTopPos(nw4r::math::VEC3* pPos) const {
    nw4r::math::MTX34 mtx;
    mpRigid->getMatrix(&mtx);

    nw4r::math::VEC3 top(0.0f, BAG_TOP, 0.0f);
    PSMTXMultVec(mtx, top, *pPos);
}

/**
 * @brief Gets the offset from a point to the sphere nearest to a line
 * @details Never called: RPBoxArm only asks the other boxer. It would not work,
 * because the distance starts at zero. No sphere is nearer, so the output would
 * be garbage.
 */
void RPBoxSandbag::Bag::GetTarget(nw4r::math::VEC3* pOffset,
                                const nw4r::math::VEC3& rPos,
                                const nw4r::math::VEC3& rDir) {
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

/**
 * @brief Takes a punch, which can break the bag
 * @details A punch with a damage of at most 2 cannot break it. The sooner the
 * bag breaks after it came down, the faster it flies away.
 *
 * @param pPunch Punch
 * @param linRate Scale of the push
 * @param angRate Scale of the turn
 * @return Whether the bag is broken
 */
BOOL RPBoxSandbag::Bag::Hit(const RPBoxPunchHit* pPunch, f32 linRate,
                          f32 angRate) {
    if (mpParent->IsFinish()) {
        return FALSE;
    }

    f32 angScale = 1.0f;
    f32 linScale = 1.0f;
    f32 unusedScale = 1.0f; // MATCH: Its 10.0f is in the original

    if (mLife > 0.0f) {
        // MATCH: RPBoxPunchHit::GetDamage gives other registers here
        f32 power = pPunch->mPower * pPunch->mHitPower;
        f32 damage = mDamageRate *
                     (pPunch->mDamageRate * power + pPunch->mDamageBase);
        mLife -= damage;

        if (mLife <= 0.0f) {
            if (damage > 2.0f) {
                // 1 when the bag has just come down, 0 after 300 frames
                f32 ratio =
                    1.0f - RPBoxGetRatio(mStateMgr.GetFrame(), 60.0f, 300.0f);
                mLife = 0.0f;
                mStateMgr.ChangeState(EState_Break);
                mpParent->mCount++;
                mpParent->mBreakNum++;
                linScale *= RPBoxLerp(ratio, 6.0f, 12.0f);
                angScale *= RPBoxLerp(ratio, 6.0f, 16.0f);
                unusedScale *= RPBoxLerp(ratio, 6.0f, 10.0f);
                mpParent->UpdateScore();
                mStateMgr.ChangeState(EState_Break);
            } else {
                mLife = 0.01f;
            }
        }
    }

    // Has no effect, because the rate starts at its limit
    mDamageRate += 0.1f * pPunch->GetDamage();
    if (mDamageRate >= 1.0f) {
        mDamageRate = 1.0f;
    }

    nw4r::math::VEC3 force = pPunch->mForce;

    if (mLife > 0.0f) {
        // A strong punch pushes a bag that does not break less
        f32 power = pPunch->mHitPower;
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

/**
 * @brief Sets up a new bag, which waits and then comes down
 */
void RPBoxSandbag::Bag::Start(const Arg& rArg) {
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

    // Bodies of the bag and of the anchor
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

    // Three spheres from the top to the bottom of the bag. The first one is
    // only a point on the chain.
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

    // Springs in front of and behind the center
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

    // Hang the bag on the anchor, with a tilt so that it swings
    mpAnchor->mPos.x = mArg.x;
    mpAnchor->mPos.y = ANCHOR_HEIGHT;
    mpAnchor->mPos.z = -20.0f;

    nw4r::math::MTX34 rot;
    nw4r::math::MTX34 bagMtx;
    nw4r::math::MTX34 mtx;
    nw4r::math::VEC3 up;
    PSMTXRotRad(rot, 'x', NW4R_MATH_DEG_TO_RAD(18.0f));
    C_QUATMtx(mpRigid->mRot, rot);

    mpRigid->getMatrix(&mtx);
    nw4r::math::VEC3 top(0.0f, BAG_TOP, 0.0f);
    nw4r::math::VEC3 diff;
    PSMTXMultVec(mtx, top, diff);
    nw4r::math::VEC3Sub(&diff, &mpAnchor->mPos, &diff);
    mpRigid->mPos += diff;

    mpRigid->getMatrix(&bagMtx);
    mpRigid->UpdateSpheres(bagMtx);

    up.x = bagMtx._01;
    up.y = bagMtx._11;
    up.z = bagMtx._21;

    // Chain from the anchor to the bag
    mChains[0].pos = mpAnchor->mPos;
    mChains[0].length = CHAIN_LENGTH;
    mChains[1].length = CHAIN_LENGTH;
    mChains[2].length = CHAIN_LENGTH;
    f32 length = -mChains[0].length;
    mChains[1].pos.x = mChains[0].pos.x + up.x * length;
    mChains[1].pos.y = mChains[0].pos.y + up.y * length;
    mChains[1].pos.z = mChains[0].pos.z + up.z * length;
    mChains[2].pos.x = mChains[1].pos.x + up.x * length;
    mChains[2].pos.y = mChains[1].pos.y + up.y * length;
    mChains[2].pos.z = mChains[1].pos.z + up.z * length;
}

/**
 * @brief Draws the shadow on the floor
 * @details White is no shadow, since it darkens the floor. The shadow is weaker
 * while the bag is up or fades out.
 */
void RPBoxSandbag::Bag::DrawShadow() {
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
 * @brief Adds a scaled vector to another one
 */
static inline void AddScaled(nw4r::math::VEC3* pOut,
                             const nw4r::math::VEC3* pAdd, f32 scale) {
    pOut->x += pAdd->x * scale;
    pOut->y += pAdd->y * scale;
    pOut->z += pAdd->z * scale;
}

/**
 * @brief Moves the bag and its chain by one physics step
 */
void RPBoxSandbag::Bag::CalcCollision() {
    mpRigid->mForce.y += 0.1f * (-gRPBoxGravity * mpRigid->mMass);

    if (IsHang()) {
        mpAnchor->mPos.y = 45.0f * mHeight + ANCHOR_HEIGHT;
    }

    for (int i = 0; i < SPRING_MAX; i++) {
        if (IsHang()) {
            mpSprings[i]->Calc(1.0f, 4.0f, 1.0f, 4.0f, 1.0f, 0.2f);
        }
    }

    mpRigid->mVel *= 0.992f;
    mpRigid->mAngMomentum *= 0.94f;
    mpRigid->integrateImpulse(RPUtlDohObjMgrBase::GetStep());

    nw4r::math::MTX34 mtx;
    mpRigid->getMatrix(&mtx);
    mpRigid->UpdateSpheres(mtx);
    mpRigid->ClearHits();

    if (IsHang()) {
        // MATCH: Never read
        nw4r::math::VEC3 axis;
        axis.x = mtx._01;
        axis.y = mtx._11;
        axis.z = mtx._21;
        // The chain is a line from the anchor to the bag
        mpAnchor->GetPos(&mChains[0].pos);
        const nw4r::math::VEC3& rTop = mpRigid->GetSpherePos(0);
        mChains[2].pos.x = rTop.x;
        mChains[2].pos.y = rTop.y;
        mChains[2].pos.z = rTop.z;
        nw4r::math::VEC3Add(&mChains[1].pos, &mChains[0].pos, &mChains[2].pos);
        nw4r::math::VEC3Scale(&mChains[1].pos, &mChains[1].pos, 0.5f);
        return;
    }

    // The chain of a broken bag falls, with 20 small steps for each step
    for (int i = 0; i < 20; i++) {
        nw4r::math::VEC3 acc[CHAIN_MAX];

        // Gravity and damping. The last point stays on the bag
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

        // Pull each pair of points to its length
        for (int j = 0; j < CHAIN_MAX - 1; j++) {
            const nw4r::math::VEC3& rPos = mChains[j].pos;
            nw4r::math::VEC3 next;

            // Never true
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
                f32 pull = -0.01f * (length - CHAIN_LENGTH);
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

        // Move the points, but not into the floor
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

/**
 * @brief Bends the model along the chain and the spheres
 * @details The hidden alpha model copies the joints of the opaque one, so it
 * has the same pose when it takes over.
 */
void RPBoxSandbag::Bag::EditWorldMtx(RPGrpModel* pModel) {
    if ((mModel == EModel_Opaque &&
         pModel == mpModels[mArg.type][EModel_Opaque]) ||
        mModel == EModel_Alpha) {
        const nw4r::math::MTX34* pRoot =
            pModel->GetScnObj()->GetMtxPtr(nw4r::g3d::ScnObj::MTX_LOCAL);
        nw4r::math::VEC3 axisX;
        axisX.x = pRoot->_00;
        axisX.y = pRoot->_10;
        axisX.z = pRoot->_20;

        // The first two joints are on the chain
        for (int i = 0; i < CHAIN_MAX - 1; i++) {
            nw4r::math::MTX34* pMtx = pModel->ReferWorldMtx(sJointIds[i]);
            const nw4r::math::VEC3& rPos = mChains[i].pos;
            pMtx->_03 = rPos.x;
            pMtx->_13 = rPos.y;
            pMtx->_23 = rPos.z;

            nw4r::math::VEC3 axisY;
            nw4r::math::VEC3 next = i == CHAIN_MAX - 1
                                        ? mpRigid->GetSpherePos(1)
                                        : mChains[i + 1].pos;
            nw4r::math::VEC3Sub(&axisY, &rPos, &next);
            PSVECNormalize(axisY, axisY);
            SetAxes(pMtx, &axisX, &axisY);
            RPUtlDohMath::MTX34Normalize(pMtx, pMtx,
                                         RPUtlDohMath::AxisOrder_YX);
        }

        // The last three joints are on the spheres of the bag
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
                mpModels[mArg.type][EModel_Opaque]->GetWorldMtxPtr(
                    sJointIds[i]));
        }
    }
}

/**
 * @brief Places the models and draws one of them, also into the shadow
 */
void RPBoxSandbag::Bag::Entry() {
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

    RPUtlDohObjMgrBase::GetInstance()->EntryModel(mpModels[mArg.type][mModel]);
    mpShadow->ResetList();
    mpShadow->AddModel(mpModels[mArg.type][mModel], 1.0f);
}

/**
 * @brief Runs the state of the bag
 * @details downFrame stops the way down. The bag is down after 3 frames at
 * normal speed and downFrame is at least 200, so it has no effect.
 */
void RPBoxSandbag::Bag::Calc() {
    mStateMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());
    f32 frame = mStateMgr.GetFrame();

    switch (mStateMgr.GetState()) {
    case EState_Hide: {
        if (0.0f == frame) {
            mpShadow->SHORT_0x70 &= ~EGG::ShadowTexture::cFlag_Enable;
        }
        break;
    }

    case EState_Wait: {
        if (0.0f != frame && frame >= mArg.waitFrame) {
            RPBoxScene::GetInstance()->GetSound()->PlayGroupSe(
                RPBoxSound::EGroupSe_SandbagDown, -1);
            mStateMgr.ChangeState(EState_Hang);
        }
        break;
    }

    case EState_Hang: {
        if (0.0f == frame) {
            mpShadow->SHORT_0x70 |= EGG::ShadowTexture::cFlag_Enable;
        } else if (frame <= mArg.downFrame) {
            mHeight -= 0.02f * RPUtlDohObjMgrBase::GetFrameStep();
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

/**
 * @brief Loads both models of each type
 */
void RPBoxSandbag::Bag::LoadResource() {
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
            mpModels[i][j]->SetPriorityXlu(13);

            if (mNo == 0 && j == EModel_Opaque) {
                for (int k = 0; k < static_cast<int>(LENGTHOF(JOINT_NAMES));
                     k++) {
                    sJointIds[k] =
                        mpModels[i][j]->GetJointIndex(JOINT_NAMES[k]);
                }
            }
        }
    }
}

/**
 * @brief Constructor
 *
 * @param pParent Training that owns the bag
 * @param no Number of the bag
 */
RPBoxSandbag::Bag::Bag(RPBoxSandbag* pParent, u8 no)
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
    mpShadow->SHORT_0x70 |= EGG::ShadowTexture::cFlag_Blur;
    mpShadow->setAdjust(1.2f);

    EGG::ShadowTexture::Blur blur0 = mpShadow->mBlur0;
    EGG::ShadowTexture::Blur blur1 = mpShadow->mBlur1;
    blur0.radius = 0.5f;
    EGG::ShadowTexture::Blur& rBlur0 = mpShadow->mBlur0;
    rBlur0.radius = blur0.radius;
    rBlur0.UNK_0x4 = blur0.UNK_0x4;
    blur1.radius = 2.0f;
    EGG::ShadowTexture::Blur& rBlur1 = mpShadow->mBlur1;
    rBlur1.radius = blur1.radius;
    rBlur1.UNK_0x4 = blur1.UNK_0x4;
}

BOOL RPBoxSandbag::IsFinish() {
    return mStateMgr.GetState() == EState_Finish;
}

/**
 * @brief Gets the position of the current sandbag
 * @details The player looks at it.
 *
 * @param[out] pPos Position, only set when there is a bag
 * @return Whether there is one
 */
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

/**
 * @brief Called when the scene ends, does nothing
 */
void RPBoxSandbag::Exit() {}

/**
 * @brief Draws the shadows
 */
void RPBoxSandbag::UserDraw() {
    for (int i = 0; i < BAG_MAX; i++) {
        if (mpBags[i]->IsShown()) {
            mpBags[i]->DrawShadow();
        }
    }
}

inline void RPBoxSandbag::Bag::ApplyCollision() {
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

/**
 * @brief Collides the sandbags with each other, but not the current one
 */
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

/**
 * @brief Tests the bag against both arms
 * @details The loop does not use its index, so each arm runs the same test four
 * times.
 */
inline void RPBoxSandbag::Bag::CollideBoxer(RPBoxBoxer* pBoxer) {
    RPBoxArm* pArm;

    for (int i = 0; i < 2; i++) {
        pArm = pBoxer->mpArms[i];
        pArm->SetColliderKind(RPBoxArm::EColliderKind_Boxer);

        if (pArm->IsCollide()) {
            for (int j = 0; j < SPHERE_MAX; j++) {
                if (mpRigid->Collide(pArm->mpCollider, 0.5f)) {
                    pArm->SetHitFlag(HIT_SANDBAG);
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

/**
 * @brief Collides the broken sandbags with the gym
 */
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

/**
 * @brief Adds the models of the sandbags to the frame
 */
void RPBoxSandbag::Entry() {
    for (int i = 0; i < BAG_MAX; i++) {
        if (mpBags[i]->IsShown()) {
            mpBags[i]->Entry();
        }
    }
}

/**
 * @brief Called before the physics steps, does nothing
 */
void RPBoxSandbag::CalcPhysics() {}

inline f32 RPBoxSandbag::Bag::GetLifeRatio() const {
    return mLife / LIFE_MAX[mArg.type];
}

inline f32 RPBoxSandbag::Bag::GetLastLifeRatio() const {
    return mLastLife / LIFE_MAX[mArg.type];
}

/**
 * @brief Starts a free sandbag, if there is no current one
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
            arg.type = BAG_TYPES[p->mBreakNum % BAG_TYPE_NUM];
            p->mpBags[i]->Start(arg);
            p->mpCurrent = p->mpBags[i];
            return;
        }
    }
}

// MATCH: The register of the boxer needs a function here
static inline f32 GetNoPunchFrame(const RPBoxBoxer* pBoxer) {
    return pBoxer->mNoPunchFrame;
}

/**
 * @brief Runs the training: the current bag, its life ring and the trainer
 */
void RPBoxSandbag::Calc() {
    mStateMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());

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

            // Show the life that a hit took
            f32 life = mpCurrent->GetLifeRatio();
            f32 lastLife = mpCurrent->GetLastLifeRatio();

            if (lastLife - life > 0.0f) {
                mpLifeRing->Show(lastLife, life);
                mLifeRingTimer = LIFE_RING_FRAMES;
            }

            if (mpCurrent->mStateMgr.GetState() ==
                    RPBoxSandbagBag::EState_Vanish ||
                mpCurrent->IsFree()) {
                mpCurrent = NULL;
                mpLifeRing->Hide(FALSE);
            }
        } else {
            // Start the next bag, with a new level after 5, 10 and 15 bags
            switch (mLevel) {
            case 0: {
                if (mCount > 4) {
                    mLevel = 1;
                }
                break;
            }

            case 1: {
                if (mCount > 9) {
                    mLevel = 2;
                }
                break;
            }

            case 2: {
                if (mCount > 14) {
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

    // The life ring has a fixed place on the screen
    const RPGrpView* pView =
        RPBoxScene::GetInstance()->GetView(RPBoxScene::EView_Main);
    mpLifeRing->SetPos(pView, nw4r::math::VEC2(70.0f, 64.0f), 10.0f);
    mpLifeRing->SetScale(1.0f);
    mpLifeRing->Calc(RPBoxLifeRing::ESound_Center);

    // The trainer reacts to the player
    RPBoxBoxer* pBoxer =
        RPBoxScene::GetInstance()->GetObjManager()->GetBoxer(0);

    if (mTrainerMgr.GetFrame() > 30.0f) {
        if (pBoxer->IsAction(RPBoxBoxer::EBoxerIs_PunchResult)) {
            mTrainerMgr.ChangeState(ETrainer_Nod);
        } else if (GetNoPunchFrame(pBoxer) >= 120.0f) {
            mTrainerMgr.ChangeState(ETrainer_Shadow);
        }
    }

    mTrainerMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());

    switch (mTrainerMgr.GetState()) {
    case ETrainer_Wait: {
        break;
    }

    case ETrainer_Nod: {
        if (mTrainerMgr.GetFrame() >= 120.0f) {
            mTrainerMgr.ChangeState(ETrainer_Wait);
        }
        break;
    }

    case ETrainer_Weave: {
        break;
    }

    case ETrainer_Shadow: {
        if (mTrainerMgr.GetFrame() >= 60.0f &&
            GetNoPunchFrame(pBoxer) <= 60.0f) {
            mTrainerMgr.ChangeState(ETrainer_Weave);
        }
        break;
    }
    }

    for (int i = 0; i < BAG_MAX; i++) {
        mpBags[i]->Calc();
    }
}

/**
 * @brief Hides the bag and registers its shadow
 */
inline void RPBoxSandbag::Bag::Reset() {
    mStateMgr.Reset(EState_Hide);
    mDamageRate = 1.0f;
    mLife = 1.0f;
    mHeight = 1.0f;
    RPGrpModelManager::GetCurrent()
        ->GetDrawPathManager(0)
        ->GetDrawPathShadowTexture()
        ->SetTexture(mpShadow);
}

/**
 * @brief Resets the training. RPBoxMain clears the score.
 */
void RPBoxSandbag::Reset() {
    for (int i = 0; i < BAG_MAX; i++) {
        mpBags[i]->Reset();
    }

    mpCurrent = NULL;
    mStateMgr.Reset(EState_Wait);
    unk7E = 0;
    mLevel = 0;
    mTrainerMgr.Reset(ETrainer_Wait);
    mpLifeRing->Reset();
    mLifeRingTimer = 0;
    mBreakNum = 0;
}

/**
 * @brief Loads the sandbags and the life ring
 */
void RPBoxSandbag::LoadResource() {
    for (int i = 0; i < BAG_MAX; i++) {
        mpBags[i]->LoadResource();
    }

    mpLifeRing = new RPBoxLifeRing();
    mpLifeRing->LoadResource(0, 1);
}

/**
 * @brief Called when the scene is created, does nothing
 */
void RPBoxSandbag::Create() {}

RPBoxSandbag::~RPBoxSandbag() {}

// TODO: The original loads each part of the color right before its store. How
// it does that is unknown.
RPBoxSandbag::RPBoxSandbag()
    : mShadowColor((GXColor){145, 125, 115, 255}) {
    for (int i = 0; i < BAG_MAX; i++) {
        mpBags[i] = new RPBoxSandbagBag(this, i);
    }
}
