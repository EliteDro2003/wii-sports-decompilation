#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>

#include <cmath>
#include <cstring>

// NOTE: No official symbols exist for this unit. Names are guesses.
// MATCH: the functions are in descending address order.

// The rigid bodies of the pins and of the Spin Control obstacles. In each step,
// the contacts add their pushes to the deltas of the body.
// RPBowRigidApplyDeltas then adds the deltas to the position and the
// velocities, and PhysicsBody::Calc moves the body and clears the deltas.
//
// A delta is a range that starts at 0, with a lowest and a highest value for
// each axis. The body gets the sum of both. So on each axis only the strongest
// push in each direction counts.

extern "C" void RPBowRigidNormalizeBasis(PhysicsBody* pBody);
extern "C" void RPBowRigidMakeRotation(PhysicsBody* /* pBody */,
                                       nw4r::math::VEC3* pAxisX,
                                       nw4r::math::VEC3* pAxisY,
                                       nw4r::math::VEC3* pAxisZ,
                                       const nw4r::math::VEC3* pDir,
                                       const nw4r::math::VEC3* pForce);

static inline void CopyVec(nw4r::math::VEC3& rOut,
                           const nw4r::math::VEC3& rIn) {
    rOut.x = rIn.x;
    rOut.y = rIn.y;
    rOut.z = rIn.z;
}

/**
 * @brief Clears the state of the body and sets its parameters
 *
 * @param radius A push that misses the center by this much no longer moves the
 * body, only turns it
 * @param responseScale How strongly a push turns the body
 * @param linearDamping Part of the velocity that stays after each step
 * @param angularDamping Part of the angular velocity that stays after each step
 */
void PhysicsBody::Init(f32 radius, f32 responseScale, f32 linearDamping,
                       f32 angularDamping) {
    PhysicsBodyState* pState = &state;
    memset(pState, 0, sizeof(PhysicsBodyState));

    pState->linearDamping = linearDamping;
    pState->angularDamping = angularDamping;
    pState->interactionRadius = radius;
    pState->angularResponseScale = responseScale;

    nw4r::math::VEC3 axisX(1.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 axisY(0.0f, 1.0f, 0.0f);
    nw4r::math::VEC3 axisZ(0.0f, 0.0f, 1.0f);
    pState->basisX = axisX;
    pState->basisY = axisY;
    pState->basisZ = axisZ;
    flags = 0;
}

/**
 * @brief Moves and turns the body by its velocities, and clears the deltas
 * @details Each angular velocity belongs to one axis of the body. Its x and y
 * are the parts of the next two axes (in the order X, Y, Z, X) that are added
 * to that axis. Its z is not used.
 */
void PhysicsBody::Calc() {
    PhysicsBodyState& rState = state;

    CopyVec(rState.previousPosition, rState.position);
    rState.position += rState.linearVelocity;

    rState.basisX += rState.basisY * rState.angularVelXY.x +
                     rState.basisZ * rState.angularVelXY.y;
    rState.basisY += rState.basisZ * rState.angularVelYZ.x +
                     rState.basisX * rState.angularVelYZ.y;
    rState.basisZ += rState.basisX * rState.angularVelZX.x +
                     rState.basisY * rState.angularVelZX.y;

    RPBowRigidNormalizeBasis(this);

    rState.minPositionDelta = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    rState.maxPositionDelta = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    rState.minVelocityDelta = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    rState.maxVelocityDelta = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    rState.minAngularDeltaXY = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    rState.maxAngularDeltaXY = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    rState.minAngularDeltaYZ = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    rState.maxAngularDeltaYZ = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    rState.minAngularDeltaZX = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    rState.maxAngularDeltaZX = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
}

/**
 * @brief Applies the deltas of this step, after damping the velocities
 */
extern "C" void RPBowRigidApplyDeltas(PhysicsBody* pBody) {
    PhysicsBodyState& rState = pBody->state;

    rState.position += rState.minPositionDelta + rState.maxPositionDelta;
    rState.linearVelocity *= rState.linearDamping;
    rState.linearVelocity += rState.minVelocityDelta + rState.maxVelocityDelta;

    rState.angularVelXY *= rState.angularDamping;
    rState.angularVelYZ *= rState.angularDamping;
    rState.angularVelZX *= rState.angularDamping;

    rState.angularVelXY.x +=
        rState.minAngularDeltaXY.x + rState.maxAngularDeltaXY.x;
    rState.angularVelXY.y +=
        rState.minAngularDeltaXY.y + rState.maxAngularDeltaXY.y;
    rState.angularVelYZ.x +=
        rState.minAngularDeltaYZ.x + rState.maxAngularDeltaYZ.x;
    rState.angularVelYZ.y +=
        rState.minAngularDeltaYZ.y + rState.maxAngularDeltaYZ.y;
    rState.angularVelZX.x +=
        rState.minAngularDeltaZX.x + rState.maxAngularDeltaZX.x;
    rState.angularVelZX.y +=
        rState.minAngularDeltaZX.y + rState.maxAngularDeltaZX.y;
}

static inline nw4r::math::VEC3 CrossVec(const nw4r::math::VEC3& rA,
                                        const nw4r::math::VEC3& rB) {
    nw4r::math::VEC3 out;
    out.x = rA.y * rB.z - rA.z * rB.y;
    out.y = rA.z * rB.x - rA.x * rB.z;
    out.z = rA.x * rB.y - rA.y * rB.x;
    return out;
}

/**
 * @brief Makes the axes of the body perpendicular to each other again
 * @details Moves each axis halfway to the cross product of the other two. It
 * repeats this until the lengths of the three cross products add up to nearly
 * 3, the sum for perpendicular axes.
 */
extern "C" void RPBowRigidNormalizeBasis(PhysicsBody* pBody) {
    f32 limit = 2.8f;
    f32 total; // Lengths of the three cross products

    do {
        PSVECNormalize(pBody->state.basisX, pBody->state.basisX);
        PSVECNormalize(pBody->state.basisY, pBody->state.basisY);
        PSVECNormalize(pBody->state.basisZ, pBody->state.basisZ);

        nw4r::math::VEC3 crossYZ =
            CrossVec(pBody->state.basisY, pBody->state.basisZ);
        nw4r::math::VEC3 crossZX =
            CrossVec(pBody->state.basisZ, pBody->state.basisX);
        nw4r::math::VEC3 crossXY =
            CrossVec(pBody->state.basisX, pBody->state.basisY);

        f32 len = std::sqrtf(crossYZ.x * crossYZ.x + crossYZ.y * crossYZ.y +
                             crossYZ.z * crossYZ.z);
        f32 inv = 1.0f / len;
        pBody->state.basisX.x =
            0.5f * (pBody->state.basisX.x + inv * crossYZ.x);
        pBody->state.basisX.y =
            0.5f * (pBody->state.basisX.y + inv * crossYZ.y);
        pBody->state.basisX.z =
            0.5f * (pBody->state.basisX.z + inv * crossYZ.z);
        total = len;

        len = std::sqrtf(crossZX.x * crossZX.x + crossZX.y * crossZX.y +
                         crossZX.z * crossZX.z);
        inv = 1.0f / len;
        pBody->state.basisY.x =
            0.5f * (pBody->state.basisY.x + inv * crossZX.x);
        pBody->state.basisY.y =
            0.5f * (pBody->state.basisY.y + inv * crossZX.y);
        pBody->state.basisY.z =
            0.5f * (pBody->state.basisY.z + inv * crossZX.z);
        total += len;

        len = std::sqrtf(crossXY.x * crossXY.x + crossXY.y * crossXY.y +
                         crossXY.z * crossXY.z);
        inv = 1.0f / len;
        pBody->state.basisZ.x =
            0.5f * (pBody->state.basisZ.x + inv * crossXY.x);
        pBody->state.basisZ.y =
            0.5f * (pBody->state.basisZ.y + inv * crossXY.y);
        pBody->state.basisZ.z =
            0.5f * (pBody->state.basisZ.z + inv * crossXY.z);
        total += len;
    } while (total < limit);
}

/**
 * @brief Adds a move to the position delta of the body
 */
extern "C" void RPBowRigidAddMove(PhysicsBody* pBody,
                                  const nw4r::math::VEC3* pMove) {
    if (pMove->x < pBody->state.minPositionDelta.x) {
        pBody->state.minPositionDelta.x = pMove->x;
    } else if (pMove->x > pBody->state.maxPositionDelta.x) {
        pBody->state.maxPositionDelta.x = pMove->x;
    }

    if (pMove->y < pBody->state.minPositionDelta.y) {
        pBody->state.minPositionDelta.y = pMove->y;
    } else if (pMove->y > pBody->state.maxPositionDelta.y) {
        pBody->state.maxPositionDelta.y = pMove->y;
    }

    if (pMove->z < pBody->state.minPositionDelta.z) {
        pBody->state.minPositionDelta.z = pMove->z;
    } else if (pMove->z > pBody->state.maxPositionDelta.z) {
        pBody->state.maxPositionDelta.z = pMove->z;
    }
}

/**
 * @brief Adds a change of velocity to the velocity delta of the body
 */
extern "C" void RPBowRigidAddVelocity(PhysicsBody* pBody,
                                      const nw4r::math::VEC3* pChange) {
    if (pChange->x < pBody->state.minVelocityDelta.x) {
        pBody->state.minVelocityDelta.x = pChange->x;
    } else if (pChange->x > pBody->state.maxVelocityDelta.x) {
        pBody->state.maxVelocityDelta.x = pChange->x;
    }

    if (pChange->y < pBody->state.minVelocityDelta.y) {
        pBody->state.minVelocityDelta.y = pChange->y;
    } else if (pChange->y > pBody->state.maxVelocityDelta.y) {
        pBody->state.maxVelocityDelta.y = pChange->y;
    }

    if (pChange->z < pBody->state.minVelocityDelta.z) {
        pBody->state.minVelocityDelta.z = pChange->z;
    } else if (pChange->z > pBody->state.maxVelocityDelta.z) {
        pBody->state.maxVelocityDelta.z = pChange->z;
    }
}

/**
 * @brief Extends the range of a delta to include a value
 */
static inline void GrowRange(f32& rMin, f32& rMax, f32 value) {
    if (value < rMin) {
        rMin = value;
    } else if (value > rMax) {
        rMax = value;
    }
}

/**
 * @brief Gets how much a vector changes when it is rotated
 *
 * @param[out] rOut Rotated vector minus the original one
 * @param rX, rY, rZ Images of the three axes under the rotation
 * @param rVec Vector to rotate
 */
static inline void RotateDelta(nw4r::math::VEC3& rOut,
                               const nw4r::math::VEC3& rX,
                               const nw4r::math::VEC3& rY,
                               const nw4r::math::VEC3& rZ,
                               const nw4r::math::VEC3& rVec) {
    f32 fx = rX.x * rVec.x + rY.x * rVec.y + rZ.x * rVec.z;
    f32 fy = rX.y * rVec.x + rY.y * rVec.y + rZ.y * rVec.z;
    f32 fz = rX.z * rVec.x + rY.z * rVec.y + rZ.z * rVec.z;
    rOut.x = fx - rVec.x;
    rOut.y = fy - rVec.y;
    rOut.z = fz - rVec.z;
}

/**
 * @brief Adds a rotation to the angular deltas of the body
 *
 * @param pDir Direction from the center of the body to the push (length 1)
 * @param pForce Push, perpendicular to pDir. The rotation turns pDir to the
 * direction of pDir + pForce
 */
extern "C" void RPBowRigidAddSpin(PhysicsBody* pBody,
                                  const nw4r::math::VEC3* pDir,
                                  const nw4r::math::VEC3* pForce) {
    nw4r::math::VEC3 axisX(1.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 axisY(0.0f, 1.0f, 0.0f);
    nw4r::math::VEC3 axisZ(0.0f, 0.0f, 1.0f);
    nw4r::math::VEC3 delta;

    PhysicsBodyState& rState = pBody->state;
    const nw4r::math::VEC3* pX = &rState.basisX;
    const nw4r::math::VEC3* pY = &rState.basisY;
    const nw4r::math::VEC3* pZ = &rState.basisZ;
    RPBowRigidMakeRotation(pBody, &axisX, &axisY, &axisZ, pDir, pForce);

    f32 scale;

    RotateDelta(delta, axisX, axisY, axisZ, *pX);
    scale = 1.0f / (1.0f + delta.x * pBody->state.basisX.x +
                    delta.y * pBody->state.basisX.y +
                    delta.z * pBody->state.basisX.z);
    GrowRange(pBody->state.minAngularDeltaXY.x,
              pBody->state.maxAngularDeltaXY.x,
              scale * (delta.x * pY->x + delta.y * pY->y + delta.z * pY->z));
    GrowRange(pBody->state.minAngularDeltaXY.y,
              pBody->state.maxAngularDeltaXY.y,
              scale * (delta.x * pZ->x + delta.y * pZ->y + delta.z * pZ->z));

    RotateDelta(delta, axisX, axisY, axisZ, *pY);
    scale = 1.0f / (1.0f + delta.x * pBody->state.basisY.x +
                    delta.y * pBody->state.basisY.y +
                    delta.z * pBody->state.basisY.z);
    GrowRange(pBody->state.minAngularDeltaYZ.x,
              pBody->state.maxAngularDeltaYZ.x,
              scale * (delta.x * pZ->x + delta.y * pZ->y + delta.z * pZ->z));
    GrowRange(pBody->state.minAngularDeltaYZ.y,
              pBody->state.maxAngularDeltaYZ.y,
              scale * (delta.x * pX->x + delta.y * pX->y + delta.z * pX->z));

    RotateDelta(delta, axisX, axisY, axisZ, *pZ);
    scale = 1.0f / (1.0f + delta.x * pBody->state.basisZ.x +
                    delta.y * pBody->state.basisZ.y +
                    delta.z * pBody->state.basisZ.z);
    GrowRange(pBody->state.minAngularDeltaZX.x,
              pBody->state.maxAngularDeltaZX.x,
              scale * (delta.x * pX->x + delta.y * pX->y + delta.z * pX->z));
    GrowRange(pBody->state.minAngularDeltaZX.y,
              pBody->state.maxAngularDeltaZX.y,
              scale * (delta.x * pY->x + delta.y * pY->y + delta.z * pY->z));
}

/**
 * @brief Pushes the body at a point: moves it, and turns it if the push does
 * not go through its center
 *
 * @param pPos Point that is pushed, in the world
 * @param pPush Change of velocity for a push through the center
 * @param linear Whether the push moves the body
 * @param angular Whether the push turns the body
 * @param scale How strongly the push turns the body, or a negative value for
 * the scale of the body itself
 */
extern "C" void RPBowRigidPush(PhysicsBody* pBody, const nw4r::math::VEC3* pPos,
                               const nw4r::math::VEC3* pPush, BOOL linear,
                               BOOL angular, f32 scale) {
    nw4r::math::VEC3 offset;
    nw4r::math::VEC3 push;
    nw4r::math::VEC3 position = pBody->state.position;
    f32 invRadius = 1.0f / pBody->state.interactionRadius;
    f32 response = pBody->state.angularResponseScale;
    f32 factor = 3.17f;
    if (scale >= 0.0f) {
        response = scale;
    }

    f32 len = std::sqrtf(nw4r::math::VEC3Dot(pPush, pPush));
    if (len <= 0.00001f) {
        return;
    }

    f32 inv = 1.0f / len;
    CopyVec(push, *pPush * inv);
    CopyVec(offset, *pPos - position);

    // Distance from the center to the line of the push
    f32 distSq = nw4r::math::VEC3Dot(&offset, &offset);
    f32 dot = nw4r::math::VEC3Dot(&push, &offset);
    f32 missSq = distSq - dot * dot;
    f32 miss = missSq < 0.000001f ? 0.0f : std::sqrtf(missSq);

    if (0.0f == miss) {
        if (linear) {
            RPBowRigidAddVelocity(pBody, pPush);
        }
        return;
    }

    // The further the push misses the center, the less it moves the body
    f32 rate = 1.0f - miss * invRadius;
    if (rate > 0.0f) {
        if (rate > 1.0f) {
            rate = 1.0f;
        }
        CopyVec(push, *pPush * rate);
        if (linear) {
            RPBowRigidAddVelocity(pBody, &push);
        }
    }

    // Only the part across the offset turns the body
    if (angular) {
        offset *= 1.0f / std::sqrtf(distSq);
        f32 along = nw4r::math::VEC3Dot(&offset, pPush);
        invRadius *= response;
        CopyVec(push, (*pPush - offset * along) * invRadius * factor);
        RPBowRigidAddSpin(pBody, &offset, &push);
    }
}

/**
 * @brief Makes the rotation that turns a direction the way a push goes
 *
 * @param[out] pAxisX, pAxisY, pAxisZ Images of the three axes
 * @param pDir Direction to turn (length 1)
 * @param pForce Push, perpendicular to pDir. The rotation turns pDir to the
 * direction of pDir + pForce
 */
extern "C" void RPBowRigidMakeRotation(PhysicsBody* /* pBody */,
                                       nw4r::math::VEC3* pAxisX,
                                       nw4r::math::VEC3* pAxisY,
                                       nw4r::math::VEC3* pAxisZ,
                                       const nw4r::math::VEC3* pDir,
                                       const nw4r::math::VEC3* pForce) {
    nw4r::math::VEC3 dir;
    nw4r::math::VEC3 force;
    CopyVec(dir, *pDir);
    CopyVec(force, *pForce);

    f32 len = std::sqrtf(force.x * force.x + force.y * force.y +
                         force.z * force.z);
    if (0.0f == len) {
        *pAxisX = nw4r::math::VEC3(1.0f, 0.0f, 0.0f);
        *pAxisY = nw4r::math::VEC3(0.0f, 1.0f, 0.0f);
        *pAxisZ = nw4r::math::VEC3(0.0f, 0.0f, 1.0f);
        return;
    }

    f32 inv = 1.0f / len;
    force.x *= inv;
    force.y *= inv;
    force.z *= inv;

    // Rotation axis, and the cosine (c) and the sine (s) of the angle
    nw4r::math::VEC3 axis;
    axis.x = dir.y * force.z - dir.z * force.y;
    axis.y = dir.z * force.x - dir.x * force.z;
    axis.z = dir.x * force.y - dir.y * force.x;
    f32 sumX = dir.x + pForce->x;
    f32 sumY = dir.y + pForce->y;
    f32 sumZ = dir.z + pForce->z;
    f32 s = std::sqrtf(sumX * sumX + sumY * sumY + sumZ * sumZ);
    s = 1.0f / s;
    f32 c = s * (sumX * dir.x + sumY * dir.y + sumZ * dir.z);
    s *= (sumX * force.x + sumY * force.y + sumZ * force.z);

    // Diagonal, then the pairs across it
    pAxisX->x = axis.x * axis.x + c * (dir.x * dir.x + force.x * force.x);
    pAxisY->y = axis.y * axis.y + c * (dir.y * dir.y + force.y * force.y);
    pAxisZ->z = axis.z * axis.z + c * (dir.z * dir.z + force.z * force.z);
    f32 t0;
    f32 t1;
    t0 = axis.x * axis.y + c * (dir.x * dir.y + force.x * force.y);
    t1 = axis.z * s;
    pAxisX->y = t0 + t1;
    pAxisY->x = t0 - t1;
    t0 = axis.y * axis.z + c * (dir.y * dir.z + force.y * force.z);
    t1 = axis.x * s;
    pAxisY->z = t0 + t1;
    pAxisZ->y = t0 - t1;
    t0 = axis.x * axis.z + c * (dir.x * dir.z + force.x * force.z);
    t1 = axis.y * s;
    pAxisZ->x = t0 + t1;
    pAxisX->z = t0 - t1;
}
