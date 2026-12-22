#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>

#include <cmath>
#include <cstring>

// NOTE: No official symbols exist for this unit. Names are guesses.
// TODO: Only the two bounds helpers are decompiled. The owning object is
// not identified, so a local struct models the two boxes.

struct RPBowBoundsPair {
    u8 _00[0x28];
    nw4r::math::VEC3 innerMin; // at 0x28
    nw4r::math::VEC3 innerMax; // at 0x34
    nw4r::math::VEC3 outerMin; // at 0x40
    nw4r::math::VEC3 outerMax; // at 0x4C
};

extern "C" {

/**
 * @brief Grows the inner box to include a point
 */
void fn_80328918(RPBowBoundsPair* pBounds, const nw4r::math::VEC3* pPoint) {
    if (pPoint->x < pBounds->innerMin.x) {
        pBounds->innerMin.x = pPoint->x;
    } else if (pPoint->x > pBounds->innerMax.x) {
        pBounds->innerMax.x = pPoint->x;
    }

    if (pPoint->y < pBounds->innerMin.y) {
        pBounds->innerMin.y = pPoint->y;
    } else if (pPoint->y > pBounds->innerMax.y) {
        pBounds->innerMax.y = pPoint->y;
    }

    if (pPoint->z < pBounds->innerMin.z) {
        pBounds->innerMin.z = pPoint->z;
    } else if (pPoint->z > pBounds->innerMax.z) {
        pBounds->innerMax.z = pPoint->z;
    }
}

/**
 * @brief Grows the outer box to include a point
 */
void fn_8032889C(RPBowBoundsPair* pBounds, const nw4r::math::VEC3* pPoint) {
    if (pPoint->x < pBounds->outerMin.x) {
        pBounds->outerMin.x = pPoint->x;
    } else if (pPoint->x > pBounds->outerMax.x) {
        pBounds->outerMax.x = pPoint->x;
    }

    if (pPoint->y < pBounds->outerMin.y) {
        pBounds->outerMin.y = pPoint->y;
    } else if (pPoint->y > pBounds->outerMax.y) {
        pBounds->outerMax.y = pPoint->y;
    }

    if (pPoint->z < pBounds->outerMin.z) {
        pBounds->outerMin.z = pPoint->z;
    } else if (pPoint->z > pBounds->outerMax.z) {
        pBounds->outerMax.z = pPoint->z;
    }
}

} // extern "C"

/**
 * @brief Clears the body's state and sets its size and damping
 */
void PhysicsBody::fn_80329088(f32 radius, f32 responseScale,
                              f32 linearDamping, f32 angularDamping) {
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
 * @brief Steps the body: damps its velocities, then applies this frame's
 * position and velocity changes
 */
extern "C" void fn_80328C00(PhysicsBody* pBody) {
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

/**
 * @brief Zeroes the body's position, basis and every velocity and delta
 */
extern "C" void fn_80329184(PhysicsBody* pBody) {
    PhysicsBodyState& rState = pBody->state;

    rState.position = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    rState.linearVelocity = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    rState.basisX = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    rState.basisY = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    rState.basisZ = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    rState.angularVelXY = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    rState.angularVelYZ = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    rState.angularVelZX = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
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
    rState.previousPosition = rState.position;
}

static inline void CopyVec(nw4r::math::VEC3& rOut,
                           const nw4r::math::VEC3& rIn) {
    rOut.x = rIn.x;
    rOut.y = rIn.y;
    rOut.z = rIn.z;
}

static inline nw4r::math::VEC3 CrossVec(const nw4r::math::VEC3& rA,
                                        const nw4r::math::VEC3& rB) {
    f32 fx = rA.y * rB.z - rA.z * rB.y;
    f32 fy = rA.z * rB.x - rA.x * rB.z;
    f32 fz = rA.x * rB.y - rA.y * rB.x;
    return nw4r::math::VEC3(fx, fy, fz);
}

/**
 * @brief Pulls the body's basis back to orthonormal. Each axis is moved
 * halfway towards the cross product of the other two until the three cross
 * products are close to unit length.
 */
extern "C" void fn_80328994(PhysicsBody* pBody) {
    f32 total;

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
        pBody->state.basisX.x = 0.5f * (pBody->state.basisX.x + inv * crossYZ.x);
        pBody->state.basisX.y = 0.5f * (pBody->state.basisX.y + inv * crossYZ.y);
        pBody->state.basisX.z = 0.5f * (pBody->state.basisX.z + inv * crossYZ.z);
        total = len;

        len = std::sqrtf(crossZX.x * crossZX.x + crossZX.y * crossZX.y +
                             crossZX.z * crossZX.z);
        inv = 1.0f / len;
        pBody->state.basisY.x = 0.5f * (pBody->state.basisY.x + inv * crossZX.x);
        pBody->state.basisY.y = 0.5f * (pBody->state.basisY.y + inv * crossZX.y);
        pBody->state.basisY.z = 0.5f * (pBody->state.basisY.z + inv * crossZX.z);
        total += len;

        len = std::sqrtf(crossXY.x * crossXY.x + crossXY.y * crossXY.y +
                             crossXY.z * crossXY.z);
        inv = 1.0f / len;
        pBody->state.basisZ.x = 0.5f * (pBody->state.basisZ.x + inv * crossXY.x);
        pBody->state.basisZ.y = 0.5f * (pBody->state.basisZ.y + inv * crossXY.y);
        pBody->state.basisZ.z = 0.5f * (pBody->state.basisZ.z + inv * crossXY.z);
        total += len;
    } while (total < 2.8f);
}

/**
 * @brief Moves the body by its velocities, turns its basis by its angular
 * velocities, then clears every per-frame delta
 */
extern "C" void fn_80328D98(PhysicsBody* pBody) {
    PhysicsBodyState& rState = pBody->state;

    CopyVec(rState.previousPosition, rState.position);
    rState.position += rState.linearVelocity;

    rState.basisX += rState.basisY * rState.angularVelXY.x +
                     rState.basisZ * rState.angularVelXY.y;
    rState.basisY += rState.basisZ * rState.angularVelYZ.x +
                     rState.basisX * rState.angularVelYZ.y;
    rState.basisZ += rState.basisX * rState.angularVelZX.x +
                     rState.basisY * rState.angularVelZX.y;

    fn_80328994(pBody);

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
 * @brief Builds the rotation that an impulse along rForce causes at the
 * offset rDir
 */
extern "C" void fn_80327F0C(PhysicsBody*, nw4r::math::VEC3* pAxisX,
                            nw4r::math::VEC3* pAxisY, nw4r::math::VEC3* pAxisZ,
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

    nw4r::math::VEC3 axis;
    axis.x = dir.y * force.z - dir.z * force.y;
    axis.y = dir.z * force.x - dir.x * force.z;
    axis.z = dir.x * force.y - dir.y * force.x;
    f32 sumX = dir.x + pForce->x;
    f32 sumY = dir.y + pForce->y;
    f32 sumZ = dir.z + pForce->z;
    f32 invSum = 1.0f / std::sqrtf(sumX * sumX + sumY * sumY + sumZ * sumZ);
    f32 c = invSum * (sumX * dir.x + sumY * dir.y + sumZ * dir.z);
    f32 s = invSum * (sumX * force.x + sumY * force.y + sumZ * force.z);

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

/**
 * @brief Keeps the lowest and highest value seen for one delta component
 */
static inline void GrowRange(f32& rMin, f32& rMax, f32 value) {
    if (value < rMin) {
        rMin = value;
    } else if (value > rMax) {
        rMax = value;
    }
}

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
 * @brief Turns an impulse at an offset into angular velocity deltas
 */
extern "C" void fn_803284C4(PhysicsBody* pBody, const nw4r::math::VEC3* pDir,
                            const nw4r::math::VEC3* pForce) {
    nw4r::math::VEC3 axisX(1.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 axisY(0.0f, 1.0f, 0.0f);
    nw4r::math::VEC3 axisZ(0.0f, 0.0f, 1.0f);
    nw4r::math::VEC3 delta;

    PhysicsBodyState& rState = pBody->state;
    const nw4r::math::VEC3* pX = &rState.basisX;
    const nw4r::math::VEC3* pY = &rState.basisY;
    const nw4r::math::VEC3* pZ = &rState.basisZ;
    fn_80327F0C(pBody, &axisX, &axisY, &axisZ, pDir, pForce);

    f32 scale;

    RotateDelta(delta, axisX, axisY, axisZ, *pX);
    scale = 1.0f / (1.0f + delta.x * pBody->state.basisX.x +
                    delta.y * pBody->state.basisX.y +
                    delta.z * pBody->state.basisX.z);
    GrowRange(pBody->state.minAngularDeltaXY.x, pBody->state.maxAngularDeltaXY.x,
              scale * (delta.x * pY->x + delta.y * pY->y + delta.z * pY->z));
    GrowRange(pBody->state.minAngularDeltaXY.y, pBody->state.maxAngularDeltaXY.y,
              scale * (delta.x * pZ->x + delta.y * pZ->y + delta.z * pZ->z));

    RotateDelta(delta, axisX, axisY, axisZ, *pY);
    scale = 1.0f / (1.0f + delta.x * pBody->state.basisY.x +
                    delta.y * pBody->state.basisY.y +
                    delta.z * pBody->state.basisY.z);
    GrowRange(pBody->state.minAngularDeltaYZ.x, pBody->state.maxAngularDeltaYZ.x,
              scale * (delta.x * pZ->x + delta.y * pZ->y + delta.z * pZ->z));
    GrowRange(pBody->state.minAngularDeltaYZ.y, pBody->state.maxAngularDeltaYZ.y,
              scale * (delta.x * pX->x + delta.y * pX->y + delta.z * pX->z));

    RotateDelta(delta, axisX, axisY, axisZ, *pZ);
    scale = 1.0f / (1.0f + delta.x * pBody->state.basisZ.x +
                    delta.y * pBody->state.basisZ.y +
                    delta.z * pBody->state.basisZ.z);
    GrowRange(pBody->state.minAngularDeltaZX.x, pBody->state.maxAngularDeltaZX.x,
              scale * (delta.x * pX->x + delta.y * pX->y + delta.z * pX->z));
    GrowRange(pBody->state.minAngularDeltaZX.y, pBody->state.maxAngularDeltaZX.y,
              scale * (delta.x * pY->x + delta.y * pY->y + delta.z * pY->z));
}

/**
 * @brief Applies a push at a world position: a linear delta, and a spin from
 * the part of the push that misses the body's centre
 */
extern "C" void fn_803281C4(PhysicsBody* pBody, const nw4r::math::VEC3* pPos,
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

    f32 distSq = nw4r::math::VEC3Dot(&offset, &offset);
    f32 dot = nw4r::math::VEC3Dot(&push, &offset);
    f32 missSq = distSq - dot * dot;
    f32 miss = missSq < 0.000001f ? 0.0f : std::sqrtf(missSq);

    if (0.0f == miss) {
        if (linear) {
            fn_8032889C(reinterpret_cast<RPBowBoundsPair*>(pBody), pPush);
        }
        return;
    }

    f32 rate = 1.0f - miss * invRadius;
    if (rate > 0.0f) {
        if (rate > 1.0f) {
            rate = 1.0f;
        }
        CopyVec(push, *pPush * rate);
        if (linear) {
            fn_8032889C(reinterpret_cast<RPBowBoundsPair*>(pBody), &push);
        }
    }

    if (angular) {
        offset *= 1.0f / std::sqrtf(distSq);
        f32 along = nw4r::math::VEC3Dot(&offset, pPush);
        invRadius *= response;
        CopyVec(push, (*pPush - offset * along) * invRadius * factor);
        fn_803284C4(pBody, &offset, &push);
    }
}
