#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowSoundObject.h>

#include <Pack/RPKernel/RPSysEffectBase.h>

#include <egg/gfxe/eggDrawGX.h>

#include <nw4r/math.h>

#include <cmath>
#include <cstring>

// NOTE: No official symbols exist for this unit. These functions belong to
// PinPhysicsBody. Names are guesses.

static const int PIN_SPHERE_NUM = 8;

// A pin's outline: points at equal heights from each other, foot to head
static const int PIN_OUTLINE_NUM = 11;

// A standing pin has settled after more than this many frames at rest
static const int PIN_SETTLE_FRAMES = 20;

// Radius of the head sphere while enlargeSteps counts down
#define PIN_BIG_HEAD_RADIUS 2.0f

// The sound object's virtual functions by slot. TRPSndObject puts
// set3DPosition one slot too low, so the position call goes through this.
struct RPBowSoundBase {
    u8 _00[0x78];
};

struct RPBowSoundView : public RPBowSoundBase {
    virtual void VF_0x08();
    virtual void VF_0x0C();
    virtual void VF_0x10();
    virtual void VF_0x14();
    virtual void VF_0x18();
    virtual void VF_0x1C();
    virtual void VF_0x20();
    virtual void VF_0x24();
    virtual void VF_0x28();
    virtual void VF_0x2C();
    virtual void VF_0x30();
    virtual void VF_0x34();
    virtual void VF_0x38();
    virtual void VF_0x3C();
    virtual void VF_0x40();
    virtual void VF_0x44();
    virtual void Set3DPosition(const nw4r::math::VEC3& rPos); // at 0x48
};

static inline void CopyVec(nw4r::math::VEC3& rOut,
                           const nw4r::math::VEC3& rIn) {
    rOut.x = rIn.x;
    rOut.y = rIn.y;
    rOut.z = rIn.z;
}

static inline nw4r::math::MTX34 GetBodyMtx(const PhysicsBody& rBody) {
    const PhysicsBodyState& st = rBody.state;
    return nw4r::math::MTX34(
        st.basisX.x, st.basisY.x, st.basisZ.x, st.position.x,
        st.basisX.y, st.basisY.y, st.basisZ.y, st.position.y,
        st.basisX.z, st.basisY.z, st.basisZ.z, st.position.z);
}

PinPhysicsBody::PinPhysicsBody() {
    pSound = NULL;
    pEffect = NULL;
}

extern "C" {

/**
 * @brief Creates the pin's sound object and its trail effect
 */
void RPBowPinCreate(PinPhysicsBody* pBody) {
    pBody->pSound = new RPBowSoundObject();
    pBody->pEffect = new RPSysEffect("Bow_pinltail", 0, 0);
}

/**
 * @brief Sets the pin's place in the rack and its shape
 *
 * The pin keeps the pointers. PinPhysicsBody::Reset moves it to the place.
 *
 * @param pPos Place of the foot
 * @param height Height of the pin
 * @param centerHeight Height of the center of mass above the foot
 * @param pSphereRadii Radii of the eight collision spheres, from the foot up
 * @param pSphereSpacings Distances between these spheres
 * @param pOutlineRadii Radii of the 11 outline points
 * @param spinLimit Highest spin per step
 * @param pWideSphereRadii Radii of the spheres after a hit by a curved ball
 */
void RPBowPinSetup(PinPhysicsBody* pBody, const nw4r::math::VEC3* pPos,
                   f32 height, f32 centerHeight, f32* pSphereRadii,
                   f32* pSphereSpacings, f32* pOutlineRadii, f32 spinLimit,
                   f32* pWideSphereRadii) {
    pBody->startPos.x = pPos->x;
    pBody->startPos.y = pPos->y;
    pBody->startPos.z = pPos->z;
    pBody->height = height;
    pBody->centerHeight = centerHeight;
    pBody->pOutlineRadii = pOutlineRadii;
    pBody->pSphereRadii = pSphereRadii;
    pBody->pSphereSpacings = pSphereSpacings;
    pBody->spinLimit = spinLimit;
    pBody->pWideSphereRadii = pWideSphereRadii;
}

} // extern "C"

/**
 * @brief Stands the pin at its start position and clears its state
 *
 * The shape, the spin limit, the limits for a standing pin at rest and isActive
 * stay as they are.
 */
void PinPhysicsBody::Reset() {
    PhysicsBody::Reset();
    std::memset(spheres, 0, sizeof(spheres));

    f32 y;
    f32 z;
    f32 x;
    x = startPos.x;
    y = startPos.y + centerHeight;
    z = startPos.z;
    nw4r::math::VEC3 axisX(1.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 axisY(0.0f, 1.0f, 0.0f);
    nw4r::math::VEC3 axisZ(0.0f, 0.0f, 1.0f);
    nw4r::math::MTX34 mtx(axisX.x, axisY.x, axisZ.x, x,
                          axisX.y, axisY.y, axisZ.y, y,
                          axisX.z, axisY.z, axisZ.z, z);

    state.position.x = x;
    state.position.z = z;
    state.position.y = y;
    state.basisX = axisX;
    state.basisY = axisY;
    state.basisZ = axisZ;
    restMtx = mtx;

    isFallen = false;
    hasLeftBoards = 0;
    flag_0x268 = 0;
    hasBallSound = 0;
    pinSoundFlags[0] = 0;
    pinSoundFlags[1] = 0;
    pinSoundFlags[2] = 0;
    pinSoundFlags[3] = 0;
    hasLaneSound = 0;
    fallenMaxMove = 0.0f;
    fallenMaxSpin = 0.0f;
    hasHitPitFloor = 0;
    mode = 0;
    hasHitSlope = 0;
    settleFrames = 0;
    isSettled = false;
    offBoardsSteps = 0;
    enlargeSteps = 0;
}

extern "C" {

/**
 * @brief Gets one of the pin's eight collision spheres
 *
 * @param idx Index of the sphere, from the foot up
 * @param[out] pPos Center
 * @param[out] pRadius Radius
 * @param[out] pMove Movement of the center since the last step
 */
void RPBowPinGetSphere(PinPhysicsBody* pBody, int idx, nw4r::math::VEC3* pPos,
                       f32* pRadius, nw4r::math::VEC3* pMove) {
    pPos->x = pBody->spheres[idx].pos.x;
    pPos->y = pBody->spheres[idx].pos.y;
    pPos->z = pBody->spheres[idx].pos.z;
    pMove->x = pBody->spheres[idx].move.x;
    pMove->y = pBody->spheres[idx].move.y;
    pMove->z = pBody->spheres[idx].move.z;
    *pRadius = pBody->spheres[idx].radius;
}

// Shortens a spin that is longer than rMax. maxSq is the square of rMax.
static inline void LimitSpin(nw4r::math::VEC3& rSpin, f32 maxSq,
                             const f32& rMax) {
    if (rSpin.x * rSpin.x + rSpin.y * rSpin.y > maxSq) {
        nw4r::math::VEC3Normalize(&rSpin, &rSpin);
        rSpin *= rMax;
    }
}

/**
 * @brief Starts a physics step: moves the pin and its collision spheres
 *
 * @param radiusRate Radius of the spheres, from 0 (normal) to 1 (wide)
 */
void RPBowPinStep(PinPhysicsBody* pBody, f32 radiusRate) {
    pBody->restMtx = GetBodyMtx(*pBody);
    pBody->PhysicsBody::Calc();

    // With its normal radius, the lowest sphere ends at the foot
    f32 y = -pBody->centerHeight + pBody->pSphereRadii[0];

    for (int i = 0; i < PIN_SPHERE_NUM; i++) {
        nw4r::math::VEC3 last = pBody->spheres[i].pos;

        CopyVec(pBody->spheres[i].pos,
                pBody->state.position + pBody->state.basisY * y);

        f32 from = pBody->pSphereRadii[i];
        f32 to = pBody->pWideSphereRadii[i];
        pBody->spheres[i].radius = from + radiusRate * (to - from);

        CopyVec(pBody->spheres[i].move, pBody->spheres[i].pos - last);
        y += pBody->pSphereSpacings[i];
    }

    if (pBody->enlargeSteps != 0) {
        pBody->enlargeSteps--;
        pBody->spheres[PIN_SPHERE_NUM - 1].radius = PIN_BIG_HEAD_RADIUS;
    }

    f32 maxSq = pBody->spinLimit * pBody->spinLimit;
    LimitSpin(pBody->state.angularVelXY, maxSq, pBody->spinLimit);
    LimitSpin(pBody->state.angularVelYZ, maxSq, pBody->spinLimit);
    LimitSpin(pBody->state.angularVelZX, maxSq, pBody->spinLimit);

    if (pBody->offBoardsSteps != 0) {
        pBody->offBoardsSteps++;
    }
}

/**
 * @brief Moves the sound object to the pin
 */
void RPBowPinMoveSound(PinPhysicsBody* pBody) {
    static_cast<RPBowSoundView*>(pBody->pSound)
        ->Set3DPosition(pBody->state.position);
}

/**
 * @brief Updates isSettled: whether the pin has come to rest
 *
 * The lane calls it once per frame near the end of a throw. A pin that sank
 * behind the end of the lane has settled, even if it still moves. A fallen pin
 * has settled as soon as it moves and spins slowly enough, and a standing one
 * only when it stays that slow for more than 20 frames.
 */
void RPBowPinCheckSettled(PinPhysicsBody* pBody) {
    if (pBody->state.position.y < -0.2f && pBody->state.position.z < -193.1f) {
        pBody->isSettled = true;
        return;
    }

    // A fallen pin that leans by more than 60 degrees may move twice as fast
    f32 scale = 1.0f;
    if (pBody->state.basisY.y < 0.5f) {
        scale = 2.0f;
    }

    f32 maxMove;
    f32 maxSpin;
    if (pBody->isFallen) {
        maxMove = 0.7f * (pBody->fallenMaxMove * scale);
        maxSpin = 0.7f * (pBody->fallenMaxSpin * scale);
    } else {
        maxMove = 0.2f * pBody->standingMaxMove;
        maxSpin = 0.15f * pBody->standingMaxSpin;
    }

    nw4r::math::VEC3 move =
        pBody->state.position - pBody->state.previousPosition;
    if (PSVECMag(move) > maxMove) {
        pBody->settleFrames = 0;
        pBody->isSettled = false;
        return;
    }

    if (PSVECMag(pBody->state.angularVelXY) > maxSpin ||
        PSVECMag(pBody->state.angularVelYZ) > maxSpin ||
        PSVECMag(pBody->state.angularVelZX) > maxSpin) {
        pBody->settleFrames = 0;
        pBody->isSettled = false;
        return;
    }

    if (++pBody->settleFrames > PIN_SETTLE_FRAMES || pBody->isFallen) {
        pBody->isSettled = true;
        return;
    }

    pBody->isSettled = false;
}

/**
 * @brief Stands the pin upright on the boards, at the place where it is now
 */
void RPBowPinStandUp(PinPhysicsBody* pBody) {
    nw4r::math::VEC3 axisX(1.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 axisY(0.0f, 1.0f, 0.0f);
    nw4r::math::VEC3 axisZ(0.0f, 0.0f, 1.0f);
    f32 y = pBody->startPos.y + pBody->centerHeight;
    f32 x = pBody->state.position.x;
    f32 z = pBody->state.position.z;
    nw4r::math::MTX34 mtx(axisX.x, axisY.x, axisZ.x, x,
                          axisX.y, axisY.y, axisZ.y, y,
                          axisX.z, axisY.z, axisZ.z, z);

    pBody->state.basisX = axisX;
    pBody->state.basisY = axisY;
    pBody->state.basisZ = axisZ;
    pBody->state.position.y = y;
    pBody->restMtx = mtx;
}

/**
 * @brief Draws the pin's debug shapes
 *
 * @param showSpheres Draw the collision spheres
 * @param showOutline Draw rings of dots along the outline
 * @param showMarkers Draw a yellow sphere over a pin that has left the boards,
 * and a blue one over a pin that has settled
 */
void RPBowPinDebugDraw(PinPhysicsBody* pBody, BOOL showSpheres,
                       BOOL showOutline, BOOL showMarkers) {
    GXColor color;
    nw4r::math::VEC3 line[2];
    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34 bodyMtx = GetBodyMtx(*pBody);
    nw4r::math::MTX34 invMtx;
    nw4r::math::MTX34Inv(&invMtx, &bodyMtx);

    // Markers above the head
    if (showMarkers) {
        EGG::DrawGX::BeginDrawSphere();

        if (pBody->hasLeftBoards != 0) {
            color.r = 255; color.g = 255; color.b = 0; color.a = 96;

            nw4r::math::MTX34Identity(&mtx);
            nw4r::math::VEC3 scale(0.5f, 0.5f, 0.5f);
            nw4r::math::MTX34Scale(&mtx, &scale, &mtx);
            nw4r::math::VEC3 pos =
                pBody->state.position +
                pBody->state.basisY *
                    (0.5f + (pBody->height - pBody->centerHeight)) +
                pBody->state.basisX * -0.5f;
            nw4r::math::MTX34Trans(&mtx, &pos, &mtx);
            EGG::DrawGX::DrawDLWorld(EGG::DrawGX::DL_SPHERE_8X16, mtx, color);
        }

        if (pBody->isSettled) {
            color.r = 0; color.g = 0; color.b = 255; color.a = 96;

            nw4r::math::MTX34Identity(&mtx);
            nw4r::math::VEC3 scale(0.5f, 0.5f, 0.5f);
            nw4r::math::MTX34Scale(&mtx, &scale, &mtx);
            nw4r::math::VEC3 pos =
                pBody->state.position +
                pBody->state.basisY *
                    (0.5f + (pBody->height - pBody->centerHeight)) +
                pBody->state.basisX * 0.5f;
            nw4r::math::MTX34Trans(&mtx, &pos, &mtx);
            EGG::DrawGX::DrawDLWorld(EGG::DrawGX::DL_SPHERE_8X16, mtx, color);
        }
    }

    // Collision spheres
    if (showSpheres) {
        EGG::DrawGX::BeginDrawSphere();

        for (int i = 0; i < PIN_SPHERE_NUM; i++) {
            color.r = 0; color.g = 0; color.b = 255; color.a = 160;

            nw4r::math::VEC3 pos;
            nw4r::math::VEC3 move;
            f32 radius;
            RPBowPinGetSphere(pBody, i, &pos, &radius, &move);

            nw4r::math::MTX34Identity(&mtx);
            nw4r::math::VEC3 scale(radius, radius, radius);
            nw4r::math::MTX34Scale(&mtx, &scale, &mtx);
            nw4r::math::VEC3 trans(pos.x, pos.y, pos.z);
            nw4r::math::MTX34Trans(&mtx, &trans, &mtx);
            EGG::DrawGX::DrawDLWorld(EGG::DrawGX::DL_SPHERE_8X16, mtx, color);
        }
    }

    // Outline: 16 dots around the axis at each of its heights
    if (showOutline) {
        EGG::DrawGX::BeginDrawSphere();

        for (int i = 0; i < PIN_OUTLINE_NUM; i++) {
            for (int j = 0; j < 16; j++) {
                color.r = 255; color.g = 255; color.b = 0; color.a = 255;

                f32 angle = 2.0f * (3.14159f * (j / 16.0f));

                nw4r::math::MTX34Identity(&mtx);
                nw4r::math::VEC3 scale(0.05f, 0.05f, 0.05f);
                nw4r::math::MTX34Scale(&mtx, &scale, &mtx);

                nw4r::math::VEC3 pos(
                    pBody->pOutlineRadii[i] * std::cosf(angle),
                    pBody->height / 10.0f * i - pBody->centerHeight,
                    pBody->pOutlineRadii[i] * std::sinf(angle));
                nw4r::math::MTX34Trans(&mtx, &pos, &mtx);
                nw4r::math::MTX34Mult(&mtx, &bodyMtx, &mtx);

                EGG::DrawGX::DrawDLWorld(EGG::DrawGX::DL_SPHERE_4X8, mtx,
                                         color);
            }
        }
    }

    // Axes: X in red, Z in green
    if (showSpheres || showOutline) {
        CopyVec(line[0], -pBody->state.basisX * 1.6f + pBody->state.position);
        CopyVec(line[1], pBody->state.basisX * 1.6f + pBody->state.position);
        color.r = 255; color.g = 0; color.b = 0; color.a = 255;
        EGG::DrawGX::BeginDrawLine(EGG::DrawGX::COLORCHAN_COLOR,
                                   EGG::DrawGX::ZMODE_OPA);
        EGG::DrawGX::DrawLine(line, 2, color, 8);

        CopyVec(line[0], -pBody->state.basisZ * 1.6f + pBody->state.position);
        CopyVec(line[1], pBody->state.basisZ * 1.6f + pBody->state.position);
        color.r = 0; color.g = 255; color.b = 0; color.a = 255;
        EGG::DrawGX::BeginDrawLine(EGG::DrawGX::COLORCHAN_COLOR,
                                   EGG::DrawGX::ZMODE_OPA);
        EGG::DrawGX::DrawLine(line, 2, color, 8);
    }
}

} // extern "C"
