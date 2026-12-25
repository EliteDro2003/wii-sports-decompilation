#include <Pack/RPGraphics/IRPGrpDrawObject.h>
#include <Pack/RPUtility/RPSportsUtlModelRigid.h>

#include <egg/math.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

inline RPSportsUtlModel::~RPSportsUtlModel() {}

inline RPSportsUtlModelRigidParam::RPSportsUtlModelRigidParam() {
    unk10 = FLT_EPSILON;
    restSpeed = FLT_EPSILON;
    drag = 0.0f;
    unk1C = 0.0f;
}

inline RPSportsUtlModelRigidVecPair::RPSportsUtlModelRigidVecPair()
    : min(EGG::Vector3f::zero), max(EGG::Vector3f::zero) {}

namespace {
/**
 * @brief Makes a rotation matrix from three axes
 */
inline void SetAxes(nw4r::math::MTX34* pMtx, const nw4r::math::VEC3& rX,
                    const nw4r::math::VEC3& rY, const nw4r::math::VEC3& rZ) {
    pMtx->_00 = rX.x;
    pMtx->_10 = rX.y;
    pMtx->_20 = rX.z;
    pMtx->_01 = rY.x;
    pMtx->_11 = rY.y;
    pMtx->_21 = rY.z;
    pMtx->_02 = rZ.x;
    pMtx->_12 = rZ.y;
    pMtx->_22 = rZ.z;
    pMtx->_03 = EGG::Vector3f::zero.x;
    pMtx->_13 = EGG::Vector3f::zero.y;
    pMtx->_23 = EGG::Vector3f::zero.z;
}

/**
 * @brief Makes a matrix from single values: X, Y and Z axis, translation
 */
inline void SetMtx12(nw4r::math::MTX34* pMtx, f32 xx, f32 xy, f32 xz, f32 yx,
                     f32 yy, f32 yz, f32 zx, f32 zy, f32 zz, f32 tx, f32 ty,
                     f32 tz) {
    pMtx->_00 = xx;
    pMtx->_10 = xy;
    pMtx->_20 = xz;
    pMtx->_01 = yx;
    pMtx->_11 = yy;
    pMtx->_21 = yz;
    pMtx->_02 = zx;
    pMtx->_12 = zy;
    pMtx->_22 = zz;
    pMtx->_03 = tx;
    pMtx->_13 = ty;
    pMtx->_23 = tz;
}

// MATCH: These take the values in reverse, which changes the order in which
// they load.
inline void SetMtx12R(nw4r::math::MTX34* pMtx, f32 tz, f32 ty, f32 tx, f32 zz,
                      f32 zy, f32 zx, f32 yz, f32 yy, f32 yx, f32 xz, f32 xy,
                      f32 xx) {
    SetMtx12(pMtx, xx, xy, xz, yx, yy, yz, zx, zy, zz, tx, ty, tz);
}

inline void SetMtx9R(nw4r::math::MTX34* pMtx, const nw4r::math::VEC3& rT,
                     f32 zz, f32 zy, f32 zx, f32 yz, f32 yy, f32 yx, f32 xz,
                     f32 xy, f32 xx) {
    SetMtx12(pMtx, xx, xy, xz, yx, yy, yz, zx, zy, zz, rT.x, rT.y, rT.z);
}

inline void SetMtx9RT(nw4r::math::MTX34* pMtx, f32 zz, f32 zy, f32 zx, f32 yz,
                      f32 yy, f32 yx, f32 xz, f32 xy, f32 xx,
                      const nw4r::math::VEC3& rT) {
    SetMtx12(pMtx, xx, xy, xz, yx, yy, yz, zx, zy, zz, rT.x, rT.y, rT.z);
}

/**
 * @brief Whether a vector is about zero
 */
inline bool IsZeroSq(const EGG::Vector3f& rVec) {
    return rVec.squaredLength() <= FLT_EPSILON;
}

/**
 * @brief Inverts a rotation matrix, the result has no translation
 */
inline void Transpose(nw4r::math::MTX34* pDst, const nw4r::math::MTX34* pSrc) {
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            pDst->m[i][j] = pSrc->m[j][i];
        }
    }
    pDst->_03 = EGG::Vector3f::zero.x;
    pDst->_13 = EGG::Vector3f::zero.y;
    pDst->_23 = EGG::Vector3f::zero.z;
}

inline EGG::Vector3f& AsVec(nw4r::math::VEC3& rVec) {
    return static_cast<EGG::Vector3f&>(rVec);
}
} // namespace

//! Adds both ends of a range (RPUtlMathLib.cpp)
extern "C" EGG::Vector3f
RPUtlMathLibAddPair(const RPSportsUtlModelRigidVecPair* pBox);

//! Turns a vector by a matrix, without its translation (RPUtlMathLib.cpp)
extern "C" EGG::Vector3f RPUtlMathLibRotate(const nw4r::math::MTX34& rMtx,
                                            const EGG::Vector3f& rVec);

RPSportsUtlModelRigid::~RPSportsUtlModelRigid() {}

/**
 * @brief Creates a body that rests at the origin
 * @details The inertia is that of a solid sphere.
 */
RPSportsUtlModelRigid::RPSportsUtlModelRigid(
    const RPSportsUtlModelRigidParam& rParam) {
    mParam.unk0 = rParam.unk0;
    mParam.mass = rParam.mass;
    mParam.gravity = rParam.gravity;
    mParam.radius = rParam.radius;
    mParam.unk10 = rParam.unk10;
    mParam.restSpeed = rParam.restSpeed;
    mParam.drag = rParam.drag;
    mParam.unk1C = rParam.unk1C;

    mSpin = EGG::Vector3f::zero;
    mInertia = 0.4f * mParam.mass * mParam.radius * mParam.radius;

    mPos = EGG::Vector3f::zero;
    mVelocity = EGG::Vector3f::zero;
    nw4r::math::VEC3 axisX(1.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 axisY(0.0f, 1.0f, 0.0f);
    nw4r::math::VEC3 axisZ(0.0f, 0.0f, 1.0f);

    mAxisX = axisX;
    mAxisY = axisY;
    mAxisZ = axisZ;

    SetAxes(&mMtx, mAxisX, mAxisY, mAxisZ);

    Transpose(&mInvMtx, &mMtx);

    mpPushRange = new RPSportsUtlModelRigidVecPair();
    mpVelocityRange = new RPSportsUtlModelRigidVecPair();
    mpSpinRange = new RPSportsUtlModelRigidVecPair();
}

/**
 * @brief Moves and turns the body by one physics step
 * @details A body that is slow enough stops first. Then the drag slows it,
 * gravity pulls it, and it moves with the new velocity.
 */
void RPSportsUtlModelRigid::Step() {
    mPrevPos = AsVec(mPos);

    // Stop a body that is almost at rest
    bool rest;
    if (AsVec(mVelocity).length() > mParam.restSpeed) {
        rest = false;
    } else {
        rest = !(mSpin.length() > mParam.restSpeed / mParam.mass);
    }

    if (rest) {
        AsVec(mVelocity) = EGG::Vector3f::zero;
        mSpin = EGG::Vector3f::zero;
    }

    AsVec(mVelocity) -= AsVec(mVelocity) * mParam.drag;
    mSpin -= mSpin * mParam.drag;
    mVelocity.y -= mParam.gravity;
    AsVec(mPos) += AsVec(mVelocity);

    // The spin is around the axes of the body: turn it to world space
    EGG::Matrix34f mtx;
    mtx.setBase(0, AsVec(mAxisX));
    mtx.setBase(1, AsVec(mAxisY));
    mtx.setBase(2, AsVec(mAxisZ));

    EGG::Matrix34f rot;
    EGG::Vector3f axis = RPUtlMathLibRotate(mtx, mSpin);
    f32 angle = axis.normalise();
    if (angle > FLT_EPSILON) {
        EGG::Vector3f newX;
        EGG::Vector3f newY;
        EGG::Vector3f newZ;

        rot.setAxisRotation(axis, angle);
        newX = RPUtlMathLibRotate(rot, AsVec(mAxisX));
        newY = RPUtlMathLibRotate(rot, AsVec(mAxisY));
        newZ = RPUtlMathLibRotate(rot, AsVec(mAxisZ));

        // Keep the axes perpendicular. The Z axis has priority.
        newZ.normalise();
        if (IsZeroSq(newZ)) {
            newZ = AsVec(mAxisZ);
        }

        newY.normalise();
        if (IsZeroSq(newY)) {
            newY = AsVec(mAxisY);
        }

        newX = newY.cross(newZ);
        newX.normalise();
        if (IsZeroSq(newX)) {
            // Y and Z are parallel: take any X axis that is level
            newX = EGG::Vector3f(-newZ.z, 0.0f, newZ.x);
            newX.normalise();
            newY = newZ.cross(newX);
            newX = newY.cross(newZ);
            newX.normalise();
        } else {
            newY = newZ.cross(newX);
        }

        AsVec(mAxisX) = newX;
        AsVec(mAxisY) = newY;
        AsVec(mAxisZ) = newZ;
    }

    UpdateMtx();
}

/**
 * @brief Makes the rotation matrix and its inverse from the axes
 */
void RPSportsUtlModelRigid::UpdateMtx() {
    SetAxes(&mMtx, mAxisX, mAxisY, mAxisZ);
    Transpose(&mInvMtx, &mMtx);
}

/**
 * @brief Gets how the body reacts to a set of contact planes
 * @details The body itself does not change, so every contact sees the same
 * velocity. The caller applies the response.
 *
 * @param num Number of contacts
 * @param pContacts Contacts
 * @param[out] pResponse Three vectors: push out of the planes, velocity change
 * and spin change around the axes of the body
 * @param[out] pHits Result of each contact, can be NULL
 * @param noBounce Whether to stop an upward velocity that one step of gravity
 * would end
 */
void RPSportsUtlModelRigid::Collide(
    int num, const RPSportsUtlModelRigidContact* pContacts,
    EGG::Vector3f* pResponse, RPSportsUtlModelRigidHit* pHits, int noBounce) {
    f32 zero = 0.0f;
    mpPushRange->Reset(EGG::Vector3f::zero);
    mpVelocityRange->Reset(EGG::Vector3f::zero);
    mpSpinRange->Reset(EGG::Vector3f::zero);

    const RPSportsUtlModelRigidContact* pContact = pContacts;
    RPSportsUtlModelRigidHit* pHit = pHits;
    for (int i = 0; i < num; i++) {
        mpPushRange->Extend(pContact->normal * pContact->depth);

        // The velocity only changes if the body moves against the plane
        // MATCH: Not AsVec, which makes MWCC test num before it enters the loop
        if (static_cast<EGG::Vector3f&>(mVelocity).dot(pContact->normal) <
            zero) {
            EGG::Vector3f linVel(EGG::Vector3f::zero);
            EGG::Vector3f angVel(EGG::Vector3f::zero);
            EGG::Plane3f plane(pContact->normal, EGG::Vector3f::zero);

            // Velocity of the contact point: the slide and the spin together
            EGG::Vector3f slideVel = plane.project(AsVec(mVelocity));
            int state = GetContactState(pContact->normal, NULL);
            EGG::Vector3f arm = -pContact->normal * mParam.radius;
            EGG::Vector3f spin = RPUtlMathLibRotate(mMtx, mSpin);
            EGG::Vector3f spinVel = spin.cross(arm);
            f32 spinSpeed = spinVel.length();
            EGG::Vector3f vel = slideVel + spinVel;
            f32 speed = vel.length();

            // Impulse along the normal that reverses the velocity (negative)
            EGG::Vector3f normVel =
                pContact->normal * AsVec(mVelocity).dot(pContact->normal);
            EGG::Vector3f bounceVel = -normVel;
            EGG::Vector3f negNormal = -pContact->normal;
            f32 impulse = (1.0f + pContact->restitution) *
                          -bounceVel.length() /
                          (1.0f / mParam.mass + zero);

            f32 friction = pContact->staticFriction;
            if (state == 1) {
                friction = pContact->kineticFriction;
            }

            // Friction acts against the contact point, or against the movement
            // of a body that rolls
            EGG::Vector3f dir(EGG::Vector3f::zero);
            if (state == 2) {
                dir = slideVel;
            } else {
                dir = vel;
            }
            dir.normalise();

            EGG::Vector3f force =
                negNormal * impulse + (dir * friction) * impulse;
            EGG::Vector3f dLin = force / mParam.mass;
            EGG::Vector3f dAng = arm.cross(force) / mInertia;
            EGG::Vector3f dLinPlane = plane.project(dLin);
            f32 slide = dLinPlane.length();
            if (slide <= FLT_EPSILON) {
                slide = FLT_EPSILON;
            }

            // Friction slows the spin of a rolling body together with its
            // movement
            if (state == 2) {
                dAng *= -0.4f;
            }

            EGG::Vector3f dAngLocal = RPUtlMathLibRotate(mInvMtx, dAng);

            // Friction can stop a rolling body, but not send it back
            if (state == 2) {
                EGG::Vector3f next = plane.project(AsVec(mVelocity) + dLin);
                if (slideVel.dot(next) < zero) {
                    dLin = -slideVel +
                           pContact->normal * dLin.dot(pContact->normal);
                    dAngLocal *= plane.project(dLin).length() / slide;
                }
            }

            // Limit the friction of a sliding body: it must not change the
            // contact point by more than its speed
            if (state == 1) {
                EGG::Vector3f next = dLin + dAng.cross(arm);
                next = plane.project(next);
                f32 nextSpeed = next.length();
                if (nextSpeed > speed) {
                    if (nextSpeed <= FLT_EPSILON) {
                        dLin = -slideVel +
                               pContact->normal * dLin.dot(pContact->normal);
                        dAngLocal *= plane.project(dLin).length() / slide;
                    } else {
                        EGG::Vector3f tan = plane.project(dLin);
                        dLin -= tan * (1.0f - speed / nextSpeed);
                        dAngLocal *= plane.project(dLin).length() / slide;
                    }
                }
            }

            // A body at rest keeps only its spin around the normal
            EGG::Vector3f localNormal =
                RPUtlMathLibRotate(mInvMtx, pContact->normal);
            EGG::Vector3f normSpin = localNormal * mSpin.dot(localNormal);
            if (state == 0) {
                dLin +=
                    pContact->normal * AsVec(mVelocity).dot(pContact->normal) -
                    AsVec(mVelocity);
                dAngLocal = normSpin - mSpin;
            }

            // Friction also slows the spin around the normal
            EGG::Vector3f spinDir = normSpin;
            if (spinDir.normalise() <= pContact->spinFriction) {
                angVel -= normSpin;
            } else {
                angVel -= spinDir * pContact->spinFriction;
            }

            linVel += dLin;
            angVel += dAngLocal;
            mpVelocityRange->Extend(linVel);
            mpSpinRange->Extend(angVel);

            if (pHits != NULL) {
                pHit->hit = true;
                pHit->pos = AsVec(mPos) + arm;
                pHit->impulse = mParam.mass * linVel.length();
            }
        } else if (pHits != NULL) {
            pHit->hit = false;
        }
        pContact++;
        pHit++;
    }

    pResponse[0] = RPUtlMathLibAddPair(mpPushRange);
    pResponse[1] = RPUtlMathLibAddPair(mpVelocityRange);
    pResponse[2] = RPUtlMathLibAddPair(mpSpinRange);

    if (noBounce) {
        f32 y = mVelocity.y + pResponse[1].y;
        if (y > 0.0f && y <= mParam.gravity) {
            pResponse[1].y = -mVelocity.y;
        }
    }
}

/**
 * @brief Gets how the body moves against a surface
 *
 * @param rNormal Surface normal
 * @param[out] pVel Velocity of the contact point, can be NULL
 * @return 0 at rest, 1 if it slides, 2 if it rolls without sliding
 */
int RPSportsUtlModelRigid::GetContactState(const EGG::Vector3f& rNormal,
                                           EGG::Vector3f* pVel) {
    EGG::Plane3f plane(rNormal, EGG::Vector3f::zero);
    EGG::Vector3f slideVel = plane.project(AsVec(mVelocity));
    EGG::Vector3f arm = -rNormal * mParam.radius;
    EGG::Vector3f spin = RPUtlMathLibRotate(mMtx, mSpin);
    EGG::Vector3f spinVel = spin.cross(arm);
    EGG::Vector3f vel = slideVel + spinVel;

    if (pVel != NULL) {
        *pVel = vel;
    }

    f32 slideSpeed = slideVel.length();
    f32 spinSpeed = spinVel.length();
    if (slideSpeed <= mParam.restSpeed && spinSpeed <= mParam.restSpeed) {
        return 0;
    }

    f32 speed = vel.length();
    if (slideSpeed > mParam.restSpeed && spinSpeed > mParam.restSpeed &&
        speed <= mParam.restSpeed) {
        return 2;
    }

    return 1;
}

/**
 * @brief Adds the changes of CalcContact to the velocity and the spin
 */
void RPSportsUtlModelRigid::ApplyContact(const EGG::Vector3f& rPoint,
                                         const EGG::Vector3f& rVel,
                                         f32 linRate, f32 angRate,
                                         f32 friction) {
    EGG::Vector3f linVel;
    EGG::Vector3f angVel;
    CalcContact(&linVel, &angVel, rPoint, rVel, linRate, angRate, friction);
    AsVec(mVelocity) += linVel;
    mSpin += angVel;
}

/**
 * @brief Gets the velocity and spin that a push at a point gives the body
 * @details The part of the push along the line from the point to the center
 * moves the body. The rest turns it.
 *
 * @param[out] pLinVel Velocity change, not set if rVel is about zero
 * @param[out] pAngVel Spin change around the axes of the body, also not set
 * then
 * @param rPoint Point of the push
 * @param rVel Push
 * @param linRate Share of the push that moves the body
 * @param angRate Share of the push that turns the body
 * @param friction 0 moves the body along the push, 1 straight away from the
 * point
 */
void RPSportsUtlModelRigid::CalcContact(EGG::Vector3f* pLinVel,
                                        EGG::Vector3f* pAngVel,
                                        const EGG::Vector3f& rPoint,
                                        const EGG::Vector3f& rVel,
                                        f32 linRate, f32 angRate,
                                        f32 friction) {
    EGG::Vector3f arm = AsVec(mPos) - rPoint;
    arm.normalise();
    EGG::Vector3f normal = arm;
    arm *= mParam.radius;

    EGG::Vector3f dir = rVel;
    dir.normalise();
    bool zero = dir.squaredLength() <= FLT_EPSILON;
    if (zero) {
        return;
    }

    EGG::Vector3f normVel = normal * rVel.dot(normal);
    EGG::Vector3f dirVel = dir * normVel.dot(dir);
    dirVel += (normVel - dirVel) * friction;
    *pLinVel = (dirVel * linRate) / mParam.mass;

    EGG::Vector3f tanVel = rVel - normVel;
    tanVel *= angRate;
    nw4r::math::MTX34& rInv = mInvMtx;
    UpdateMtx();
    EGG::Vector3f localVel = RPUtlMathLibRotate(rInv, tanVel);
    EGG::Vector3f localArm = RPUtlMathLibRotate(mInvMtx, -arm);
    *pAngVel = localArm.cross(localVel) / mInertia;
}

/**
 * @brief Gets the velocity that the spin gives a point of the body
 *
 * @param rOffset Offset of the point from the center
 */
EGG::Vector3f
RPSportsUtlModelRigid::GetSpinVelocity(const EGG::Vector3f& rOffset) const {
    nw4r::math::MTX34 mtx;
    const EGG::Vector3f& z0 = EGG::Vector3f::zero;
    SetMtx12R(&mtx, z0.z, z0.y, z0.x, mAxisZ.z, mAxisZ.y, mAxisZ.x, mAxisY.z,
              mAxisY.y, mAxisY.x, mAxisX.z, mAxisX.y, mAxisX.x);
    EGG::Vector3f spin = RPUtlMathLibRotate(mtx, mSpin);
    return spin.cross(rOffset);
}
