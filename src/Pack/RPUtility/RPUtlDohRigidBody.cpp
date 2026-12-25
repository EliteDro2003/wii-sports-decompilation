#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlRigidCollider.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

RPUtlRigidCollider::~RPUtlRigidCollider() {}

RPUtlRigidCollider::Sphere::Sphere() {}

RPUtlRigidCollider::RPUtlRigidCollider(int sphereNum)
    : mSphereNum(sphereNum), mpSpheres(NULL) {
    mPushMin.x = mPushMin.y = mPushMin.z = mPushMax.x = mPushMax.y =
        mPushMax.z = 0.0f;

    mpSpheres = new Sphere[sphereNum];

    for (int i = 0; i < mSphereNum; i++) {
        mpSpheres[i].pCollider = NULL;
    }
}

void RPUtlRigidCollider::init() {
    RPUtlRigid::init();
}

static inline void CopyVec(nw4r::math::VEC3& rDst,
                           const nw4r::math::VEC3& rSrc) {
    rDst.x = rSrc.x;
    rDst.y = rSrc.y;
    rDst.z = rSrc.z;
}

void RPUtlRigidCollider::SetSphere(int idx, const nw4r::math::VEC3& rPos,
                                   f32 radius) {
    CopyVec(mpSpheres[idx].localPos, rPos);

    mpSpheres[idx].pCollider->SetPos(rPos);
    mpSpheres[idx].pCollider->SetRadius(radius);

    CopyVec(mpSpheres[idx].push, RPUtlDohMath::VEC3_ZERO);
    mpSpheres[idx].pushLen = 0.0f;
    mpSpheres[idx].pushScale = 1.0f;
    CopyVec(mpSpheres[idx].delta, RPUtlDohMath::VEC3_ZERO);

    CopyVec(mpSpheres[idx].basePos, rPos);
}

/**
 * @brief Moves the spheres with the body and stores how far each one moved
 *
 * @param rMtx Body matrix
 */
void RPUtlRigidCollider::UpdateSpheres(const nw4r::math::MTX34& rMtx) {
    for (int i = 0; i < mSphereNum; i++) {
        Sphere& rSphere = mpSpheres[i];

        nw4r::math::VEC3 pos;
        PSMTXMultVec(rMtx, rSphere.localPos, pos);

        RPUtlCollider* pCollider = rSphere.pCollider;
        nw4r::math::VEC3Sub(&rSphere.delta, &pos, &pCollider->mPos);

        pCollider->mPos.x = pos.x;
        pCollider->mPos.y = pos.y;
        pCollider->mPos.z = pos.z;
    }
}

void RPUtlCollider::ClearHit() {
    mState = EState_None;
    mPush.x = mPush.y = mPush.z = mPushOther.x = mPushOther.y = mPushOther.z =
        0.0f;
}

void RPUtlRigidCollider::ClearHits() {
    for (int i = 0; i < mSphereNum; i++) {
        Sphere& rSphere = mpSpheres[i];
        rSphere.pCollider->ClearHit();
        rSphere.push.x = rSphere.push.y = rSphere.push.z = 0.0f;
    }

    mIsHit = false;
    mPushMin.x = mPushMin.y = mPushMin.z = mPushMax.x = mPushMax.y =
        mPushMax.z = 0.0f;
}

bool RPUtlRigidCollider::Collide(RPUtlCollider* pCollider, f32 step) {
    bool hit = false;

    for (int i = 0; i < mSphereNum; i++) {
        hit |= RPUtlCollider::Collide(mpSpheres[i].pCollider, pCollider,
                                      step) == 1;
    }

    return hit;
}

bool RPUtlRigidCollider::Collide(RPUtlRigidCollider* pOther, f32 step) {
    bool hit = false;

    for (int i = 0; i < pOther->mSphereNum; i++) {
        hit |= Collide(pOther->mpSpheres[i].pCollider, step);
    }

    return hit;
}

/**
 * @brief Combines the pushes that the spheres got since the last ClearHits
 * @details Per axis it adds the strongest push in both directions, not all of
 * them. A sphere with a push scale of 0 does not count.
 *
 * @param[out] pPush Combined push
 * @return Whether the body was hit
 */
bool RPUtlRigidCollider::CalcPush(nw4r::math::VEC3* pPush) {
    for (int i = 0; i < mSphereNum; i++) {
        Sphere& rSphere = mpSpheres[i];
        RPUtlCollider* pCollider = rSphere.pCollider;

        if (pCollider->mState != RPUtlCollider::EState_Hit) {
            continue;
        }

        nw4r::math::VEC3* pSpherePush = &rSphere.push;
        pSpherePush->x = pCollider->mPush.x + pCollider->mPushOther.x;
        pSpherePush->y = pCollider->mPush.y + pCollider->mPushOther.y;
        pSpherePush->z = pCollider->mPush.z + pCollider->mPushOther.z;

        rSphere.pushLen = PSVECMag(*pSpherePush);
        mIsHit = true;

        if (rSphere.pushLen > 0.0f && rSphere.pushScale > 0.0f) {
            f32 x = rSphere.pushScale * pSpherePush->x;
            f32 z = rSphere.pushScale * pSpherePush->z;
            f32 y = rSphere.pushScale * pSpherePush->y;

            if (x < mPushMin.x) {
                mPushMin.x = x;
            } else if (x > mPushMax.x) {
                mPushMax.x = x;
            }

            if (y < mPushMin.y) {
                mPushMin.y = y;
            } else if (y > mPushMax.y) {
                mPushMax.y = y;
            }

            if (z < mPushMin.z) {
                mPushMin.z = z;
            } else if (z > mPushMax.z) {
                mPushMax.z = z;
            }
        }
    }

    pPush->x = mPushMin.x + mPushMax.x;
    pPush->y = mPushMin.y + mPushMax.y;
    pPush->z = mPushMin.z + mPushMax.z;

    return mIsHit;
}

// Not in the final game (stripped by the linker), but needed to order the
// float constants. The name and body are guesses.
void RPUtlRigidCollider::ResetPushScale(int idx) {
    mpSpheres[idx].pushScale = 1.0f;
}
