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
