#include <Pack/RPUtility.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

namespace {

/**
 * @brief Projects a point onto a plane
 *
 * @param[out] pOut Projected point
 * @param rNormal Plane normal (unit length)
 * @param offset Plane distance from the origin
 * @param rVec Point to project
 */
inline void ProjectOnPlane(nw4r::math::VEC3* pOut,
                           const nw4r::math::VEC3& rNormal, f32 offset,
                           const nw4r::math::VEC3& rVec) {
    f32 dist = nw4r::math::VEC3Dot(&rNormal, &rVec) - offset;

    pOut->x = rVec.x - dist * rNormal.x;
    pOut->y = rVec.y - dist * rNormal.y;
    pOut->z = rVec.z - dist * rNormal.z;
}

/**
 * @brief Rotates a vector by a quaternion (q * v * q^-1)
 */
inline void RotateVec(nw4r::math::VEC3* pOut, const nw4r::math::QUAT& rQuat,
                      const nw4r::math::VEC3& rVec) {
    nw4r::math::QUAT t;
    t.x = rQuat.y * rVec.z - rQuat.z * rVec.y + rQuat.w * rVec.x;
    t.y = -rQuat.x * rVec.z + rQuat.z * rVec.x + rQuat.w * rVec.y;
    t.z = rQuat.x * rVec.y - rQuat.y * rVec.x + rQuat.w * rVec.z;
    t.w = -rQuat.x * rVec.x - rQuat.y * rVec.y - rQuat.z * rVec.z;

    // Multiply by the conjugate
    pOut->x = t.x * rQuat.w + t.y * -rQuat.z - t.z * -rQuat.y + t.w * -rQuat.x;
    pOut->y = -t.x * -rQuat.z + t.y * rQuat.w + t.z * -rQuat.x + t.w * -rQuat.y;
    pOut->z = t.x * -rQuat.y - t.y * -rQuat.x + t.z * rQuat.w + t.w * -rQuat.z;
}

/**
 * @brief Linearly interpolates between two vectors
 */
inline void LerpVec(nw4r::math::VEC3* pOut, const nw4r::math::VEC3& rFrom,
                    const nw4r::math::VEC3& rTo, f32 t) {
    if (t == 0.0f) {
        *pOut = rFrom;
    } else if (t == 1.0f) {
        *pOut = rTo;
    } else {
        pOut->x = rFrom.x + t * (rTo.x - rFrom.x);
        pOut->y = rFrom.y + t * (rTo.y - rFrom.y);
        pOut->z = rFrom.z + t * (rTo.z - rFrom.z);
    }
}

} // namespace

// The functions are written in reverse address order (-inline deferred).

void RPUtlRigid::init() {
    mMass = mInvMass = 1.0f;
    mPos.x = mPos.y = mPos.z = 0.0f;
    mVel.x = mVel.y = mVel.z = 0.0f;
    mForce.x = mForce.y = mForce.z = 0.0f;

    nw4r::math::MTX34Identity(&mInertia);
    nw4r::math::MTX34Identity(&mInvInertia);
    nw4r::math::MTX33Identity(&mWorldInvInertia);

    mRot.x = mRot.y = mRot.z = 0.0f;
    mRot.w = 1.0f;

    mAngMomentum.x = mAngMomentum.y = mAngMomentum.z = 0.0f;
    mTorque.x = mTorque.y = mTorque.z = 0.0f;
    mCenterOffset.x = mCenterOffset.y = mCenterOffset.z = 0.0f;
}

void RPUtlRigid::integrateImpulse(f32 step) {
    f32 scale = step * mInvMass;
    mVel.x += scale * mForce.x;
    mVel.y += scale * mForce.y;
    mVel.z += scale * mForce.z;

    mPos.x += step * mVel.x;
    mPos.y += step * mVel.y;
    mPos.z += step * mVel.z;

    mAngMomentum.x += mTorque.x;
    mAngMomentum.y += mTorque.y;
    mAngMomentum.z += mTorque.z;

    nw4r::math::MTX34 inertia;
    nw4r::math::MTX34 rot;
    nw4r::math::QUATToMTX34(&rot, &mRot);

    PSMTXTranspose(rot, inertia);
    nw4r::math::MTX34Mult(&inertia, &mInvInertia, &inertia);
    nw4r::math::MTX34Mult(&inertia, &rot, &inertia);
    nw4r::math::MTX34ToMTX33(&mWorldInvInertia, &inertia);

    nw4r::math::QUAT spin;
    getSpinQuat(&spin);
    spin.x *= step;
    spin.y *= step;
    spin.z *= step;

    PSQUATMultiply(spin, mRot, mRot);
    PSQUATNormalize(mRot, mRot);

    mForce.x = mForce.y = mForce.z = 0.0f;
    mTorque.x = mTorque.y = mTorque.z = 0.0f;
}

void RPUtlRigid::integrate(f32 step) {
    f32 scale = step * mInvMass;
    mVel.x += scale * mForce.x;
    mVel.y += scale * mForce.y;
    mVel.z += scale * mForce.z;

    mPos.x += step * mVel.x;
    mPos.y += step * mVel.y;
    mPos.z += step * mVel.z;

    mAngMomentum.x += step * mTorque.x;
    mAngMomentum.y += step * mTorque.y;
    mAngMomentum.z += step * mTorque.z;

    nw4r::math::MTX34 inertia;
    nw4r::math::MTX34 rot;
    nw4r::math::QUATToMTX34(&rot, &mRot);

    PSMTXTranspose(rot, inertia);
    nw4r::math::MTX34Mult(&inertia, &mInvInertia, &inertia);
    nw4r::math::MTX34Mult(&inertia, &rot, &inertia);
    nw4r::math::MTX34ToMTX33(&mWorldInvInertia, &inertia);

    nw4r::math::QUAT spin;
    getSpinQuat(&spin);
    spin.x *= step;
    spin.y *= step;
    spin.z *= step;

    PSQUATMultiply(spin, mRot, mRot);
    PSQUATNormalize(mRot, mRot);

    mForce.x = mForce.y = mForce.z = 0.0f;
    mTorque.x = mTorque.y = mTorque.z = 0.0f;
}

void RPUtlRigid::getSpinQuat(nw4r::math::QUAT* pSpin) const {
    const nw4r::math::MTX33& rI = mWorldInvInertia;

    // Angular velocity
    // @bug The Y and Z rows read the wrong momentum components (should be X)
    pSpin->x = 0.5f * (mAngMomentum.x * rI._00 + mAngMomentum.y * rI._01 +
                       mAngMomentum.z * rI._02);
    pSpin->y = 0.5f * (mAngMomentum.y * rI._10 + mAngMomentum.y * rI._11 +
                       mAngMomentum.z * rI._12);
    pSpin->z = 0.5f * (mAngMomentum.z * rI._20 + mAngMomentum.y * rI._21 +
                       mAngMomentum.z * rI._22);
    pSpin->w = 1.0f;
}

void RPUtlRigid::getMatrix(nw4r::math::MTX34* pMtx) const {
    nw4r::math::VEC3 offset;
    RotateVec(&offset, mRot, mCenterOffset);
    nw4r::math::QUATToMTX34(pMtx, &mRot);

    pMtx->_03 = mPos.x + offset.x;
    pMtx->_13 = mPos.y + offset.y;
    pMtx->_23 = mPos.z + offset.z;
}

void RPUtlRigid::setMatrix(const nw4r::math::MTX34& rMtx) {
    nw4r::math::VEC3 offset;
    nw4r::math::VEC3TransformNormal(&offset, &rMtx, &mCenterOffset);
    nw4r::math::MTX34ToQUAT(&mRot, &rMtx);

    mPos.x = rMtx._03 - offset.x;
    mPos.y = rMtx._13 - offset.y;
    mPos.z = rMtx._23 - offset.z;
}

void RPUtlRigid::blendMatrix(nw4r::math::MTX34* pMtx,
                             const nw4r::math::MTX34& rTarget, f32 t) {
    nw4r::math::VEC3 offset;
    RotateVec(&offset, mRot, mCenterOffset);

    nw4r::math::QUAT target;
    nw4r::math::MTX34ToQUAT(&target, &rTarget);
    nw4r::math::C_QUATSlerp(&mRot, &target, &mRot, t);
    nw4r::math::QUATToMTX34(pMtx, &mRot);

    nw4r::math::VEC3 pos(mPos.x + offset.x, mPos.y + offset.y,
                         mPos.z + offset.z);
    nw4r::math::VEC3 trans;
    trans.x = rTarget._03;
    trans.y = rTarget._13;
    trans.z = rTarget._23;
    LerpVec(&trans, trans, pos, t);

    pMtx->_03 = trans.x;
    pMtx->_13 = trans.y;
    pMtx->_23 = trans.z;

    mPos.x = trans.x - offset.x;
    mPos.y = trans.y - offset.y;
    mPos.z = trans.z - offset.z;
}

void RPUtlRigid::setBoxInertia(f32 x, f32 y, f32 z, f32 mass) {
    f32 scale = mass / 12.0f;
    nw4r::math::VEC3 sq(x * x, y * y, z * z);

    nw4r::math::MTX34Identity(&mInertia);
    mInertia._00 = scale * (sq.y + sq.z);
    mInertia._11 = scale * (sq.x + sq.z);
    mInertia._22 = scale * (sq.x + sq.y);

    setInertia(mInertia);
}

void RPUtlRigid::setSphereInertia(f32 radius, f32 mass) {
    f32 inertia = mass * (2.0f * (radius * radius)) / 5.0f;

    nw4r::math::MTX34Identity(&mInertia);
    mInertia._00 = inertia;
    mInertia._11 = inertia;
    mInertia._22 = inertia;

    setInertia(mInertia);
}

void RPUtlRigid::applyForce(const nw4r::math::VEC3& rOffset, f32 linRate,
                            f32 angRate, const nw4r::math::VEC3& rForce) {
    nw4r::math::VEC3 dir = -rOffset;
    f32 lenSq = dir.LenSq();

    if (lenSq > 1.0e-22f) {
        f32 invLen = 1.0f / nw4r::math::FSqrt(lenSq);
        dir.x *= invLen;
        dir.y *= invLen;
        dir.z *= invLen;

        f32 dot = dir.x * rForce.x + dir.y * rForce.y + dir.z * rForce.z;
        nw4r::math::VEC3 v;
        v.x = dir.x * dot;
        v.y = dir.y * dot;
        v.z = dir.z * dot;

        if (linRate > 0.0f) {
            mForce.x += linRate * v.x;
            mForce.y += linRate * v.y;
            mForce.z += linRate * v.z;
        }

        if (angRate > 0.0f) {
            v.x = rForce.x - v.x;
            v.y = rForce.y - v.y;
            v.z = rForce.z - v.z;

            mTorque.x += angRate * (v.y * dir.z - v.z * dir.y);
            mTorque.y += angRate * (v.z * dir.x - v.x * dir.z);
            mTorque.z += angRate * (v.x * dir.y - v.y * dir.x);
        }
    } else {
        mForce.x += linRate * rForce.x;
        mForce.y += linRate * rForce.y;
        mForce.z += linRate * rForce.z;
    }
}

// TODO: Registers only (18 instructions). The original has the first dot product
// in the higher registers and friction - 1 below it. Tried: ProjectOnPlane,
// inline functions for the first or the second half or the dot product,
// VEC3Scale, *=, locals or reused parameters for the scale and the dot product.
// Also a plane struct, swapped dot arguments, both dot products first, the
// velocity by reference or pointer, and the body inside the length check.
void RPUtlRigid::collideVelocity(const nw4r::math::VEC3& rNormal,
                                 f32 restitution, f32 friction, f32 depth) {
    mPos.x += rNormal.x * depth;
    mPos.y += rNormal.y * depth;
    mPos.z += rNormal.z * depth;

    f32 len = nw4r::math::VEC3Len(&rNormal);
    if (!(len > 0.0f)) {
        return;
    }

    nw4r::math::VEC3 normal = rNormal * (1.0f / len);

    f32 offset = 0.0f;
    f32 dist = nw4r::math::VEC3Dot(&normal, &mVel) - offset;

    nw4r::math::VEC3 tangent;
    tangent.x = mVel.x - dist * normal.x;
    tangent.y = mVel.y - dist * normal.y;
    tangent.z = mVel.z - dist * normal.z;

    nw4r::math::VEC3 delta = tangent * (friction - 1.0f);

    f32 dot = nw4r::math::VEC3Dot(&normal, &mVel);
    if (dot < 0.0f) {
        // Reuses the parameter as the impulse
        restitution = -dot * (1.0f + restitution);
        delta.x += normal.x * restitution;
        delta.y += normal.y * restitution;
        delta.z += normal.z * restitution;
    }

    nw4r::math::VEC3Add(&mVel, &delta, &mVel);
}

void RPUtlRigid::collide(const nw4r::math::VEC3& rNormal,
                         const nw4r::math::VEC3& rPoint, f32 restitution,
                         f32 linFriction, f32 angFriction, f32 spinLinRate,
                         f32 spinAngRate) {
    f32 len = nw4r::math::VEC3Len(&rNormal);
    if (!(len > 0.0f)) {
        return;
    }

    nw4r::math::VEC3 normal = rNormal * (1.0f / len);

    nw4r::math::VEC3 friction;
    ProjectOnPlane(&friction, normal, 0.0f, mVel);
    friction.x *= -1.0f;
    friction.y *= -1.0f;
    friction.z *= -1.0f;

    mForce.x += friction.x * linFriction;
    mForce.y += friction.y * linFriction;
    mForce.z += friction.z * linFriction;

    f32 speed = -nw4r::math::VEC3Dot(&normal, &mVel);
    if (!(speed > 0.0f)) {
        return;
    }

    // Reuses the parameter as the impulse
    restitution = speed * (1.0f + restitution);
    mForce.x += normal.x * restitution;
    mForce.y += normal.y * restitution;
    mForce.z += normal.z * restitution;

    nw4r::math::VEC3 force;
    force.x = speed * (friction.x * angFriction);
    force.y = speed * (friction.y * angFriction);
    force.z = speed * (friction.z * angFriction);

    nw4r::math::VEC3 spinDir;
    nw4r::math::QUAT spin;
    getSpinQuat(&spin);

    RotateVec(&spinDir, spin, normal);
    ProjectOnPlane(&spinDir, normal, 0.0f, spinDir);

    f32 spinLen = nw4r::math::VEC3Len(&spinDir);
    if (spinLen > 0.0f) {
        // Reuses the parameters as the scales
        spinLinRate = speed * spinLinRate / spinLen;

        mForce.x += spinDir.x * spinLinRate;
        mForce.y += spinDir.y * spinLinRate;
        mForce.z += spinDir.z * spinLinRate;

        spinAngRate = speed * spinAngRate / spinLen;
        force.x += spinDir.x * spinAngRate;
        force.y += spinDir.y * spinAngRate;
        force.z += spinDir.z * spinAngRate;
    }

    applyForceAt(rPoint, 0.0f, 1.0f, force);
}
