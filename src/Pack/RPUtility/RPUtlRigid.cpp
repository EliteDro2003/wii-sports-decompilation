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

/**
 * @brief Adds a scaled direction to a vector
 */
inline void AddScaled(nw4r::math::VEC3* pVec, const nw4r::math::VEC3& rDir,
                      f32 scale) {
    pVec->x += rDir.x * scale;
    pVec->y += rDir.y * scale;
    pVec->z += rDir.z * scale;
}

} // namespace

// MATCH: The functions are written in reverse address order (-inline deferred).

/**
 * @brief Puts the body to rest at the origin, with the mass 1
 */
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

/**
 * @brief Moves and turns the body by one step
 * @details Unlike integrate, the torque changes the angular momentum by its
 * full value, whatever the length of the step.
 *
 * @param step Length of the step in frames
 */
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

    // Turn the inverse inertia to world space: rot * inertia * rot^-1
    nw4r::math::MTX34 inertia;
    nw4r::math::MTX34 rot;
    nw4r::math::QUATToMTX34(&rot, &mRot);

    PSMTXTranspose(rot, inertia);
    nw4r::math::MTX34Mult(&inertia, &mInvInertia, &inertia);
    nw4r::math::MTX34Mult(&inertia, &rot, &inertia);
    nw4r::math::MTX34ToMTX33(&mWorldInvInertia, &inertia);

    // Turn the body by its angular velocity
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

/**
 * @brief Moves and turns the body by one step
 *
 * @param step Length of the step in frames
 */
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

    // Turn the inverse inertia to world space: rot * inertia * rot^-1
    nw4r::math::MTX34 inertia;
    nw4r::math::MTX34 rot;
    nw4r::math::QUATToMTX34(&rot, &mRot);

    PSMTXTranspose(rot, inertia);
    nw4r::math::MTX34Mult(&inertia, &mInvInertia, &inertia);
    nw4r::math::MTX34Mult(&inertia, &rot, &inertia);
    nw4r::math::MTX34ToMTX33(&mWorldInvInertia, &inertia);

    // Turn the body by its angular velocity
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

/**
 * @brief Gets the rotation of one frame at the current angular velocity
 *
 * @param[out] pSpin Quaternion for a small angle, not normalized
 * @bug In the rows for Y and Z, the first factor should be the X component of
 * the momentum. They use Y and Z instead. So a body whose inertia differs
 * between its axes gets a wrong rotation once it has turned. A sphere does not.
 */
void RPUtlRigid::getSpinQuat(nw4r::math::QUAT* pSpin) const {
    const nw4r::math::MTX33& rI = mWorldInvInertia;

    pSpin->x = 0.5f * (mAngMomentum.x * rI._00 + mAngMomentum.y * rI._01 +
                       mAngMomentum.z * rI._02);
    pSpin->y = 0.5f * (mAngMomentum.y * rI._10 + mAngMomentum.y * rI._11 +
                       mAngMomentum.z * rI._12);
    pSpin->z = 0.5f * (mAngMomentum.z * rI._20 + mAngMomentum.y * rI._21 +
                       mAngMomentum.z * rI._22);
    pSpin->w = 1.0f;
}

/**
 * @brief Gets the place of the origin of the body, not of its center of mass
 */
void RPUtlRigid::getMatrix(nw4r::math::MTX34* pMtx) const {
    nw4r::math::VEC3 offset;
    RotateVec(&offset, mRot, mCenterOffset);
    nw4r::math::QUATToMTX34(pMtx, &mRot);

    pMtx->_03 = mPos.x + offset.x;
    pMtx->_13 = mPos.y + offset.y;
    pMtx->_23 = mPos.z + offset.z;
}

/**
 * @brief Moves the body so that its origin is at a place
 */
void RPUtlRigid::setMatrix(const nw4r::math::MTX34& rMtx) {
    nw4r::math::VEC3 offset;
    nw4r::math::VEC3TransformNormal(&offset, &rMtx, &mCenterOffset);
    nw4r::math::MTX34ToQUAT(&mRot, &rMtx);

    mPos.x = rMtx._03 - offset.x;
    mPos.y = rMtx._13 - offset.y;
    mPos.z = rMtx._23 - offset.z;
}

/**
 * @brief Pulls the body toward a target place
 *
 * @param[out] pMtx New place of the body
 * @param rTarget Target place
 * @param t 0 to move to the target, 1 to stay
 */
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

/**
 * @brief Sets the inertia of a solid box
 *
 * @param x Size along X
 * @param y Size along Y
 * @param z Size along Z
 * @param mass Mass for the inertia, the mass of the body does not change
 */
void RPUtlRigid::setBoxInertia(f32 x, f32 y, f32 z, f32 mass) {
    f32 scale = mass / 12.0f;
    nw4r::math::VEC3 sq(x * x, y * y, z * z);

    nw4r::math::MTX34Identity(&mInertia);
    mInertia._00 = scale * (sq.y + sq.z);
    mInertia._11 = scale * (sq.x + sq.z);
    mInertia._22 = scale * (sq.x + sq.y);

    setInertia(mInertia);
}

/**
 * @brief Sets the inertia of a solid sphere
 *
 * @param radius Radius
 * @param mass Mass for the inertia, the mass of the body does not change
 */
void RPUtlRigid::setSphereInertia(f32 radius, f32 mass) {
    f32 inertia = mass * (2.0f * (radius * radius)) / 5.0f;

    nw4r::math::MTX34Identity(&mInertia);
    mInertia._00 = inertia;
    mInertia._11 = inertia;
    mInertia._22 = inertia;

    setInertia(mInertia);
}

/**
 * @brief Adds a force at a point of the body for the next step
 * @details The part of the force toward the center moves the body, the rest
 * turns it. The distance of the point does not matter: the arm of the torque
 * always has the length 1. At the center itself, the whole force moves the
 * body.
 *
 * @param rOffset Offset of the point from the center of mass
 * @param linRate Factor for the part that moves the body
 * @param angRate Factor for the part that turns the body
 * @param rForce Force
 */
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

/**
 * @brief Pushes the body out of a contact and changes its velocity at once
 *
 * @param rNormal Normal, its length is how deep the body is inside
 * @param restitution 0 to stop at the surface, 1 to bounce back at full speed
 * @param friction Share of the velocity along the surface that remains
 * @param depth Share of the depth to push out
 */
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

    nw4r::math::VEC3 tangent;
    ProjectOnPlane(&tangent, normal, 0.0f, mVel);

    nw4r::math::VEC3 delta;
    nw4r::math::VEC3Scale(&delta, &tangent, friction - 1.0f);

    f32 dot = nw4r::math::VEC3Dot(&normal, &mVel);
    if (dot < 0.0f) {
        // MATCH: The parameter holds the change of the speed
        restitution = -dot * (1.0f + restitution);
        AddScaled(&delta, normal, restitution);
    }

    nw4r::math::VEC3Add(&mVel, &delta, &mVel);
}

/**
 * @brief Adds the forces of a contact to the next step
 * @details It does not move the body out of the contact.
 *
 * @param rNormal Normal, only its direction matters
 * @param rPoint Contact point in world space
 * @param restitution The force is the speed toward the surface times 1 plus
 * this. Only with the mass 1 and a step of a whole frame, 0 stops the body and
 * 1 sends it back at full speed. Boxing has 8 steps per frame.
 * @param linFriction Friction that slows the movement
 * @param angFriction Friction that turns the body
 * @param spinLinRate How much the spin moves the body along the surface
 * @param spinAngRate How much the spin changes at the surface
 */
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

    // MATCH: The parameter holds the force
    restitution = speed * (1.0f + restitution);
    mForce.x += normal.x * restitution;
    mForce.y += normal.y * restitution;
    mForce.z += normal.z * restitution;

    // Force at the contact point, which only turns the body
    nw4r::math::VEC3 force;
    force.x = speed * (friction.x * angFriction);
    force.y = speed * (friction.y * angFriction);
    force.z = speed * (friction.z * angFriction);

    // Where the spin moves the tip of the normal
    nw4r::math::VEC3 spinDir;
    nw4r::math::QUAT spin;
    getSpinQuat(&spin);

    RotateVec(&spinDir, spin, normal);
    ProjectOnPlane(&spinDir, normal, 0.0f, spinDir);

    f32 spinLen = nw4r::math::VEC3Len(&spinDir);
    if (spinLen > 0.0f) {
        // MATCH: The parameters hold the scales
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
