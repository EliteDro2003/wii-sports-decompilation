#include <Pack/RPSports/RPBowScene/RPBowDebugRecord.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneCollision.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPAudio/archive/rp_Bow_sound.h>
#include <Pack/RPKernel.h>
#include <Pack/RPUtility/RPSportsUtlModelRigid.h>
#include <Pack/RPUtility/RPUtlRandom.h>

#include <cmath>

// NOTE: No official symbols exist for this unit. It holds the collision tests
// of the standard Bowling lane. Names are guesses.
// The functions are in reverse order: the compiler emits them last to first.
//
// RPBowPinGetSphere gets one collision sphere of a pin. RPBowRigidPush pushes a
// pin at a point, which also turns it. Its fourth argument is how much, and -1
// takes the pin's own value. RPBowRigidAddMove moves a pin without changing its
// speed, and RPBowRigidAddVelocity changes its speed. A pin applies all of this
// at the end of the step.

static const int HIT_MAX = 64;
static const int PIN_SPHERE_NUM = 8;

// A pin's outline: points at equal heights from each other, foot to head
static const int PIN_OUTLINE_NUM = 11;

// PinPhysicsBody::mode, which the pin setter changes
enum {
    PIN_MODE_FREE,
    PIN_MODE_LIFT,
    PIN_MODE_STILL, // no code that sets it is known
    PIN_MODE_LOWER
};

// The slope behind the lane
extern RPBowWallTriangle gBackSlopes[4];

extern "C" {
// Lowest speed that counts when two pins share a push
extern f32 gPinSplitMinSpeed;
// How far a pin may be from its start position and still count as standing
extern f32 gPinStandMoveLimit;
void RPBowSoundStartBallPin(void* pSound, int type, f32 strength, f32 pitch);
void RPBowLaneStartImpact(RPBowLane* pLane);
void RPBowLanePlayPinHitEffect(RPBowLane* pLane, const nw4r::math::VEC3* pPos);
}

/**
 * @brief Collides a pin with the lane and with what is behind the lane
 *
 * Uses the eight collision spheres of the pin. It ignores the boards until the
 * pin goes over their edge or touches something else, which sets isHit. Until
 * then CollidePinWithFloor holds the pin, also when it has fallen over.
 */
void RPBowLane::CollidePinWithLane(PinPhysicsBody* pPin,
                                   BowlingPhysicsData* pData,
                                   ThrowContext* pThrow,
                                   nw4r::math::MTX34* pMtx,
                                   nw4r::math::MTX34* pRestMtx,
                                   nw4r::math::MTX34* pInvMtx, bool active) {
    bool hasSideLimits = isSideLane && laneType != EType_SpinControl;

    if (PIN_HIT(pPin)->mode != PIN_MODE_FREE) {
        return;
    }

    // Has the pin left the boards: is it over the back end or over a side? The
    // test for a pin at its start position fails for every standing pin: that
    // position is on the floor, and state.position is the center of the pin.
    if (PIN_HIT(pPin)->isHit == 0) {
        bool isStanding = false;
        nw4r::math::VEC3 move = pPin->startPos - pPin->state.position;
        if (nw4r::math::VEC3Dot(&move, &move) <
                gPinStandMoveLimit * gPinStandMoveLimit &&
            pMtx->_11 > 0.9f) {
            isStanding = true;
        }

        for (int i = 0; i < PIN_SPHERE_NUM; i++) {
            nw4r::math::VEC3 pos;
            f32 radius;
            nw4r::math::VEC3 vel;
            RPBowPinGetSphere(pPin, i, &pos, &radius, &vel);

            if (!isStanding) {
                f32 margin = i == 0 ? 1.0f : 1.3f;
                if (pos.z < pData->laneEndZ + radius - margin) {
                    PIN_HIT(pPin)->isHit = 1;
                    PIN_HIT(pPin)->hitSteps = 1;
                }

                if (static_cast<f32>(std::fabs(pos.x - laneXOffset)) >
                    0.5f * pData->laneWidth) {
                    PIN_HIT(pPin)->isHit = 1;
                    PIN_HIT(pPin)->hitSteps = 1;
                }
            }
        }
    }

    for (int i = 0; i < PIN_SPHERE_NUM; i++) {
        nw4r::math::VEC3 pos;
        f32 radius;
        nw4r::math::VEC3 vel;
        RPBowPinGetSphere(pPin, i, &pos, &radius, &vel);
        // The head
        if (i == 7) {
            radius = 0.494f;
        }

        // Find the contacts of this sphere
        RPBowLaneHit hits[HIT_MAX];
        *reinterpret_cast<f32*>(pLaneBvhData->pLaneMesh->pEntry + 0x10) =
            pData->pinMeshThickness;
        int num = RPBowKColManagerCheckLane(pLaneBvhData, hits, HIT_MAX, &pos,
                                            active, FALSE, radius);

        // The normal lanes of the automatic players have no slope
        if (!isSideLane || laneType == EType_SpinControl) {
            for (int j = 0; j < 4; j++) {
                RPBowWallTriangle* pTri = &gBackSlopes[j];
                RPBowWallContact contact;
                if (RPBowKColTestTriangle(&contact, &pos, &pTri->vertex[0],
                                          &pTri->normal, &pTri->edge[0],
                                          &pTri->edge[1], &pTri->edge[2],
                                          radius, pTri->edgeBias) &&
                    num < HIT_MAX) {
                    hits[num].normal.x = contact.normal.x;
                    hits[num].normal.y = contact.normal.y;
                    hits[num].normal.z = contact.normal.z;
                    hits[num].depth = contact.depth;
                    hits[num].pos.x = contact.pos.x;
                    hits[num].pos.y = contact.pos.y;
                    hits[num].pos.z = contact.pos.z;
                    hits[num].type = RPBowLaneHit::EType_BackSlope;
                    num++;
                }
            }
        }

        for (int j = 0; j < num; j++) {
            RPBowLaneHit* pHit = &hits[j];
            nw4r::math::VEC3 normal = pHit->normal;
            f32 depth = pHit->depth;

            // Get the speed of the contact point from where it was in the last
            // step
            nw4r::math::VEC3 local;
            nw4r::math::VEC3 prev;
            nw4r::math::VEC3 point = pos + -normal * radius;
            nw4r::math::VEC3Transform(&local, pInvMtx, &point);
            nw4r::math::VEC3Transform(&prev, pRestMtx, &local);
            vel = point - prev;
            f32 speed = -nw4r::math::VEC3Dot(&vel, &normal);

            if (PIN_HIT(pPin)->isHit == 0 &&
                pHit->type == RPBowLaneHit::EType_Boards) {
                continue;
            }

            PIN_HIT(pPin)->isHit = 1;
            f32 power = depth * pData->lanePushByDepth +
                        speed * pData->lanePushBySpeed;
            nw4r::math::VEC3 force = normal * power;

            // One sound for each pin. The volume is random while the pin setter
            // sweeps the pins away.
            if (PIN_HIT(pPin)->pSound != NULL &&
                !PIN_HIT(pPin)->hasLaneSound && pData->playPinLaneSound &&
                (pHit->type != RPBowLaneHit::EType_Boards ||
                 !PIN_HIT(pPin)->IsJustHit())) {
                f32 volume = (speed - pData->pinLaneMinSpeed) /
                             (pData->pinLaneMaxSpeed - pData->pinLaneMinSpeed);
                if (volume > 0.0f) {
                    if (volume > 1.0f) {
                        volume = 1.0f;
                    }
                    if (!active) {
                        volume = 0.5f * RPUtlRandom::getF32() + 0.3f;
                    }
                    RPBowSoundStartPinFloor(PIN_HIT(pPin)->pSound, isSideLane,
                                            volume);
                    PIN_HIT(pPin)->hasLaneSound = true;
                }
            }

            // Bounce off. Each surface has its own strength.
            if (pHit->type == RPBowLaneHit::EType_Wall) {
                if (speed > 0.0f) {
                    force += normal * speed * pData->wallBounce;
                }
            } else if (pHit->type == RPBowLaneHit::EType_BackWall) {
                if (speed > 0.0f) {
                    force += normal * speed * pData->backWallBounce;
                }
            } else if (pHit->type == RPBowLaneHit::EType_BackSlope) {
                if (speed > 0.0f) {
                    if (pThrow != NULL) {
                        force += normal * speed * pThrow->slopeBounce;
                    } else {
                        force += normal * speed * pData->curveSlopeBounce;
                    }
                }
                PIN_HIT(pPin)->hasHitSlope = true;
            } else if (pHit->type == RPBowLaneHit::EType_Boards ||
                       pHit->type == RPBowLaneHit::EType_Gutter) {
                if (speed > 0.0f) {
                    force += normal * speed * pData->boardsBounce;
                }
            } else if (pHit->type == RPBowLaneHit::EType_PitFloor) {
                if (speed > 0.0f) {
                    force += normal * speed * pData->pitFloorBounce;
                }
            }

            // How much the push turns the pin depends on the surface
            if (pHit->type == RPBowLaneHit::EType_Boards) {
                RPBowRigidPush(pPin, point, force,
                            pData->boardsTurn * (&pData->sphereTurn0)[i], 1,
                            1);
            } else if (pHit->type == RPBowLaneHit::EType_Wall) {
                RPBowRigidPush(pPin, point, force, pData->wallTurn, 1, 1);
            } else if (pHit->type == RPBowLaneHit::EType_BackSlope) {
                RPBowRigidPush(pPin, point, force, pData->slopeTurn, 1, 1);
            } else {
                RPBowRigidPush(pPin, point, force, -1.0f, 1, 1);
            }

            // Move the pins in the pit away while the sweeper is out
            if (pHit->type == RPBowLaneHit::EType_PitFloor &&
                setterAnimation.sweeperDistance > 0.0f) {
                RPBowRigidAddMove(PIN_BOUNDS(pPin),
                                  nw4r::math::VEC3(0.0f, 0.0f, -0.03f));
            }

            // Friction of the pit floor. It does not depend on the hit, and it
            // cannot do more than stop the pin.
            if (pHit->type == RPBowLaneHit::EType_PitFloor && speed > 0.0f &&
                point.z < -195.0f) {
                nw4r::math::VEC3 slide = vel;
                slide.y = 0.0f;
                if (0.0f != slide.x * slide.x + slide.z * slide.z) {
                    nw4r::math::VEC3 friction = -slide;
                    nw4r::math::VEC3Normalize(&friction, &friction);
                    friction *= pData->pitFriction;
                    f32 slideLen = nw4r::math::VEC3Len(&slide);
                    if (nw4r::math::VEC3Len(&friction) > slideLen) {
                        RPBowRigidPush(pPin, point, -slide, -1.0f, 1, 1);
                    } else {
                        RPBowRigidPush(pPin, point, friction, -1.0f, 1, 1);
                    }
                }
                PIN_HIT(pPin)->hasHitPitFloor = true;
            }

            // Friction of the other surfaces. It grows with the speed of the
            // hit.
            if (pHit->type != RPBowLaneHit::EType_PitFloor && speed > 0.0f) {
                nw4r::math::VEC3 slide = vel;
                slide -= normal * nw4r::math::VEC3Dot(&normal, &slide);
                if (0.0f != nw4r::math::VEC3Dot(&slide, &slide)) {
                    nw4r::math::VEC3 friction = -slide;
                    nw4r::math::VEC3Normalize(&friction, &friction);
                    friction *= pData->meshFriction * speed;
                    f32 slideLen = nw4r::math::VEC3Len(&slide);
                    if (nw4r::math::VEC3Len(&friction) > slideLen) {
                        RPBowRigidPush(pPin, point, -slide,
                                    pData->meshFrictionTurn, 1, 1);
                    } else {
                        RPBowRigidPush(pPin, point, friction,
                                    pData->meshFrictionTurn, 1, 1);
                    }
                }
            }
        }
    }

    // Keep the pins of an automatic player's lane from going too far sideways
    if (hasSideLimits) {
        f32 limit = pData->sideLanePinMaxX;
        for (int i = 0; i < PIN_SPHERE_NUM; i++) {
            nw4r::math::VEC3 pos;
            f32 radius;
            nw4r::math::VEC3 vel;
            RPBowPinGetSphere(pPin, i, &pos, &radius, &vel);

            f32 x = pos.x - laneXOffset;
            if (x < -limit + radius) {
                RPBowRigidAddMove(
                    PIN_BOUNDS(pPin),
                    nw4r::math::VEC3(-limit + radius - x, 0.0f, 0.0f));
            }
            if (x > limit - radius) {
                RPBowRigidAddMove(
                    PIN_BOUNDS(pPin),
                    nw4r::math::VEC3(-(x - (limit - radius)), 0.0f, 0.0f));
            }
        }
    }
}

static inline f32 GetRadius(PinPhysicsBody* pPin, int i) {
    return static_cast<f32*>(pPin->pOutlineRadii)[i];
}

/**
 * @brief Collides a pin with the boards, until CollidePinWithLane takes over
 *
 * Tests the outline of the pin against a floor at height 0. Before the impact,
 * only the foot counts. Pins that the pin setter lifts have no floor.
 */
void RPBowLane::CollidePinWithFloor(PinPhysicsBody* pPin,
                                    BowlingPhysicsData* pData,
                                    ThrowContext* pThrow,
                                    nw4r::math::MTX34* pMtx,
                                    nw4r::math::MTX34* pRestMtx,
                                    nw4r::math::MTX34* pInvMtx) {
    if (PIN_HIT(pPin)->isHit != 0) {
        return;
    }
    if (PIN_HIT(pPin)->mode == PIN_MODE_LIFT) {
        return;
    }

    nw4r::math::VEC3 up(0.0f, 1.0f, 0.0f);
    nw4r::math::VEC3 floor(0.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 localUp;
    nw4r::math::VEC3TransformNormal(&localUp, pInvMtx, &up);

    // Find the side of the pin that is the lowest: out points to it
    nw4r::math::VEC3 out;
    nw4r::math::VEC3 side;
    nw4r::math::VEC3 axis(0.0f, 1.0f, 0.0f);
    if (nw4r::math::VEC3Dot(&axis, &localUp) >= 0.999999f) {
        side = nw4r::math::VEC3(1.0f, 0.0f, 0.0f);
    } else {
        nw4r::math::VEC3Cross(&side, &axis, &localUp);
        nw4r::math::VEC3Normalize(&side, &side);
    }
    nw4r::math::VEC3Cross(&out, &axis, &side);
    nw4r::math::VEC3Normalize(&out, &out);

    for (int i = 0; i < PIN_OUTLINE_NUM; i++) {
        if (pThrow->throwState != ThrowContext::EState_Impact && i != 0) {
            return;
        }

        // The foot also has a point on the opposite side
        for (int j = 0; j < 2; j++) {
            if (j == 0 || i == 0) {
            f32 y = pPin->height / 10.0f * i - pPin->centerHeight;
            f32 r = static_cast<f32*>(pPin->pOutlineRadii)[i];
            nw4r::math::VEC3 center(0.0f, y, 0.0f);
            nw4r::math::VEC3 local = center + out * r;
            if (j != 0) {
                f32 r2 = static_cast<f32*>(pPin->pOutlineRadii)[i];
                local = center +
                        -out * r2;
            }

            nw4r::math::VEC3 point;
            nw4r::math::VEC3 prev;
            nw4r::math::VEC3Transform(&point, pMtx, &local);
            nw4r::math::VEC3Transform(&prev, pRestMtx, &local);

            // Not over the lane
            f32 x = point.x - laneXOffset;
            if (x > 0.5f * pData->laneWidth || x < 0.5f * -pData->laneWidth) {
                continue;
            }

            nw4r::math::VEC3 rel = point - floor;
            f32 depth = -nw4r::math::VEC3Dot(&rel, &up);
            if (depth > 0.0f) {
                // Move the pin out of the floor, then push it up at this point
                nw4r::math::VEC3 vel = point - prev;
                f32 speed = -nw4r::math::VEC3Dot(&vel, &up);
                RPBowRigidAddMove(PIN_BOUNDS(pPin),
                            up * depth * pData->overlapFixRate);

                if (speed < 0.0f) {
                    continue;
                }
                {
                    if (speed < depth) {
                        speed = depth;
                    }

                    RPBowRigidPush(
                        pPin, point,
                        up * (speed * pData->floorPushBySpeed +
                              pData->floorPush),
                        pData->floorTurn, 1, 1);

                    // One sound for each pin, but not for the foot
                    if (!PIN_HIT(pPin)->hasLaneSound &&
                        pData->playPinLaneSound && i != 0) {
                        f32 volume =
                            (speed - pData->pinLaneMinSpeed) /
                            (pData->pinLaneMaxSpeed - pData->pinLaneMinSpeed);
                        if (volume > 0.0f) {
                            if (volume > 1.0f) {
                                volume = 1.0f;
                            }
                            RPBowSoundStartPinFloor(PIN_HIT(pPin)->pSound,
                                                    isSideLane, volume);
                            PIN_HIT(pPin)->hasLaneSound = true;
                        }
                    }

                    // Friction: it cannot do more than stop the point
                    nw4r::math::VEC3 slide = vel;
                    slide.y = 0.0f;
                    if (0.0f != slide.x * slide.x + slide.z * slide.z) {
                        nw4r::math::VEC3 friction = -slide;
                        nw4r::math::VEC3Normalize(&friction, &friction);
                        friction *= pData->floorFriction * speed;
                        if (nw4r::math::VEC3Dot(&friction, &friction) >
                            nw4r::math::VEC3Dot(&slide, &slide)) {
                            RPBowRigidPush(pPin, point, -slide,
                                        pData->floorFrictionTurn, 1, 1);
                        } else {
                            RPBowRigidPush(pPin, point, friction,
                                        pData->floorFrictionTurn, 1, 1);
                        }
                    }
                }
            }
            }
        }
    }
}

static inline void SetBodyPosition(PinPhysicsBody* pPin,
                                   nw4r::math::VEC3 pos) {
    pPin->state.position.x = pos.x;
    pPin->state.position.y = pos.y;
    pPin->state.position.z = pos.z;
}

static inline void ResetBodyBasis(PinPhysicsBody* pPin) {
    pPin->state.basisX = nw4r::math::VEC3(1.0f, 0.0f, 0.0f);
    pPin->state.basisY = nw4r::math::VEC3(0.0f, 1.0f, 0.0f);
    pPin->state.basisZ = nw4r::math::VEC3(0.0f, 0.0f, 1.0f);
}

/**
 * @brief Applies gravity to a pin, or moves it up or down with the pin setter
 *
 * Gravity is weaker for fallen pins, for the lanes of the automatic players in
 * the normal game, and when only the two outer pins of the last row were left
 * before the throw.
 */
void RPBowLane::MovePin(PinPhysicsBody* pPin, BowlingPhysicsData* pData) {
    f32 gravity;
    if ((isSideLane && laneType == EType_Standard) || pPin->isFallen) {
        gravity = -0.004f;
    } else if ((pinStatus.pinBits[0] & 0x3FF) == 0x240) {
        gravity = -0.004f;
    } else {
        gravity = pData->pinGravity;
    }

    switch (pPin->mode) {
    case PIN_MODE_FREE: {
        RPBowRigidAddVelocity(PIN_BOUNDS(pPin),
                              nw4r::math::VEC3(0.0f, gravity, 0.0f));
        break;
    }

    case PIN_MODE_LIFT: {
        RPBowRigidAddMove(PIN_BOUNDS(pPin),
                          nw4r::math::VEC3(0.0f, 0.05f, 0.0f));

        // Hold it upright above its start position
        if (pPin->state.position.y > 8.0f) {
            SetBodyPosition(pPin, nw4r::math::VEC3(pPin->startPos.x, 8.0f,
                                                   pPin->startPos.z));
            ResetBodyBasis(pPin);
        }
        break;
    }

    case PIN_MODE_STILL: {
        break;
    }

    case PIN_MODE_LOWER: {
        f32 y = pData->pinCenterHeight - pPin->state.position.y;
        if (y < -0.05f) {
            y = -0.05f;
        }

        RPBowRigidAddMove(PIN_BOUNDS(pPin), nw4r::math::VEC3(0.0f, y, 0.0f));
        break;
    }
    }
}

/**
 * @brief Collides a pin with the sweeper of the pin setter
 *
 * There is also a wall at the start position of the sweeper. It keeps the pins
 * from moving back toward the player, even when the sweeper is not out.
 */
void RPBowLane::CollidePinWithSweeper(PinPhysicsBody* pPin,
                                      nw4r::math::MTX34* pMtx) {
    if (setterAnimation.sweeperDistance > 0.0f) {
        f32 limit =
            setterAnimation.sweeperStartZ - setterAnimation.sweeperDistance;
        if (pPin->mode == PIN_MODE_FREE) {
            for (int i = 0; i < PIN_SPHERE_NUM; i++) {
                nw4r::math::VEC3 pos;
                f32 radius;
                nw4r::math::VEC3 vel;
                RPBowPinGetSphere(pPin, i, &pos, &radius, &vel);

                if (pos.z + radius > limit) {
                    f32 depth = pos.z + radius - limit;
                    f32 z = 0.1f * depth + 0.3f * vel.z;
                    RPBowRigidPush(
                        pPin, pos + nw4r::math::VEC3(0.0f, 0.0f, radius),
                        nw4r::math::VEC3(0.0f, 0.0f, -z), -1.0f, 1, 1);

                    // Now and then, push over a pin that slides upright
                    if (pMtx->_11 > 0.98f &&
                        RPUtlRandom::getU32() % 500 == 0) {
                        RPBowRigidPush(pPin,
                                       pPin->state.position +
                                           nw4r::math::VEC3(0.0f, 1.0f, 0.0f),
                                       nw4r::math::VEC3(0.0f, 0.0f, -0.6f),
                                       -1.0f, 1, 1);
                    }
                }
            }
        }
    }

    for (int i = 0; i < PIN_SPHERE_NUM; i++) {
        nw4r::math::VEC3 pos;
        f32 radius;
        nw4r::math::VEC3 vel;
        RPBowPinGetSphere(pPin, i, &pos, &radius, &vel);

        if (pos.z + radius > setterAnimation.sweeperStartZ) {
            f32 depth = pos.z + radius - setterAnimation.sweeperStartZ;
            f32 z = 0.1f * depth + 0.3f * vel.z;
            RPBowRigidPush(pPin, pos + nw4r::math::VEC3(0.0f, 0.0f, radius),
                           nw4r::math::VEC3(0.0f, 0.0f, -z), -1.0f, 1, 1);
        }
    }
}

static inline f32 GetVecRadius(const PinSphere* pVecs, int i) {
    return pVecs[i].radius;
}

/**
 * @brief Builds a body's pose from its axes and position
 */
static inline nw4r::math::MTX34 GetBodyPose(const PinPhysicsBody* pPin) {
    return nw4r::math::MTX34(
        pPin->state.basisX.x, pPin->state.basisY.x, pPin->state.basisZ.x,
        pPin->state.position.x, pPin->state.basisX.y, pPin->state.basisY.y,
        pPin->state.basisZ.y, pPin->state.position.y, pPin->state.basisX.z,
        pPin->state.basisY.z, pPin->state.basisZ.z, pPin->state.position.z);
}

/**
 * @brief Collides the pins with each other
 *
 * Tests every pair once. Each sphere of one pin can hit each sphere of the
 * other.
 */
void RPBowLane::CollidePins(BowlingPhysicsData* pData, ThrowContext*) {
#define PIN(i) pPinManager->pPinBodies[i]
    for (int i = 0; i < pinCount - 1; i++) {
        if (!PIN(i)->isActive) {
            continue;
        }

        for (int j = i + 1; j < pinCount; j++) {
            if (!PIN(j)->isActive) {
                continue;
            }

            // Skip pins that are far apart
            f32 x = PIN(i)->state.position.x - PIN(j)->state.position.x;
            if (x < -5.0f || x > 5.0f) {
                continue;
            }
            f32 z = PIN(i)->state.position.z - PIN(j)->state.position.z;
            if (z < -5.0f || z > 5.0f) {
                continue;
            }
            if (x * x + z * z > 25.0f) {
                continue;
            }

            // Find the spheres of each pin that are close to the other pin
            PinSphere* pVecsA = GetPinVecs(PIN(i));
            PinSphere* pVecsB = GetPinVecs(PIN(j));
            bool isNearA[16];
            bool isNearB[16];
            nw4r::math::VEC3 diff;
            for (int k = 0; k < PIN_SPHERE_NUM; k++) {
                diff = pVecsA[k].pos - PIN(j)->state.position;
                if (nw4r::math::VEC3Dot(&diff, &diff) <
                    (2.5f + GetVecRadius(pVecsA, k)) *
                        (2.5f + GetVecRadius(pVecsA, k))) {
                    isNearA[k] = true;
                } else {
                    isNearA[k] = false;
                }
                diff = pVecsB[k].pos - PIN(i)->state.position;
                if (nw4r::math::VEC3Dot(&diff, &diff) <
                    (2.5f + GetVecRadius(pVecsB, k)) *
                        (2.5f + GetVecRadius(pVecsB, k))) {
                    isNearB[k] = true;
                } else {
                    isNearB[k] = false;
                }
            }

            for (int k = 0; k < PIN_SPHERE_NUM; k++) {
                if (!isNearA[k]) {
                    continue;
                }

                nw4r::math::VEC3 posA = pVecsA[k].pos;
                nw4r::math::VEC3 velA = pVecsA[k].move;
                f32 radiusA = pVecsA[k].radius;

                for (int l = 0; l < PIN_SPHERE_NUM; l++) {
                    if (!isNearB[l]) {
                        continue;
                    }

                    nw4r::math::VEC3 posB = pVecsB[l].pos;
                    nw4r::math::VEC3 velB = pVecsB[l].move;
                    f32 radiusB = pVecsB[l].radius;

                    f32 reach = radiusA + radiusB;
                    nw4r::math::VEC3 delta = posA - posB;
                    f32 distSq = nw4r::math::VEC3Dot(&delta, &delta);
                    if (distSq < reach * reach) {
                        f32 dist = std::sqrt(distSq);
                        nw4r::math::VEC3 normal;
                        nw4r::math::VEC3Scale(&normal, &delta, 1.0f / dist);
                        f32 depth = 0.5f * (radiusA + radiusB - dist);

                        // Get the speeds of the contact points from where they
                        // were in the last step
                        nw4r::math::MTX34 invA;
                        nw4r::math::MTX34 invB;
                        nw4r::math::MTX34 poseA = GetBodyPose(PIN(i));
                        nw4r::math::MTX34 poseB = GetBodyPose(PIN(j));
                        invA = *reinterpret_cast<nw4r::math::MTX34*>(
                            &PIN(i)->invMtx);
                        invB = *reinterpret_cast<nw4r::math::MTX34*>(
                            &PIN(j)->invMtx);

                        nw4r::math::VEC3 pointA;
                        nw4r::math::VEC3 pointB;
                        nw4r::math::VEC3 localA;
                        nw4r::math::VEC3 localB;
                        nw4r::math::VEC3 prevA;
                        nw4r::math::VEC3 prevB;
                        pointA = posA - normal * radiusA;
                        pointB = posB + normal * radiusB;
                        nw4r::math::VEC3Transform(&localA, &invA, &pointA);
                        nw4r::math::VEC3Transform(&localB, &invB, &pointB);
                        nw4r::math::VEC3Transform(&prevA, &PIN(i)->restMtx,
                                                  &localA);
                        nw4r::math::VEC3Transform(&prevB, &PIN(j)->restMtx,
                                                  &localB);
                        velA = pointA - prevA;
                        velB = pointB - prevB;

                        nw4r::math::VEC3 relVel = velB - velA;
                        f32 speed =
                            0.5f * nw4r::math::VEC3Dot(&normal, &relVel);
                        f32 speedA =
                            static_cast<f32>(std::fabs(
                                nw4r::math::VEC3Dot(&normal, &velA)));
                        f32 speedB =
                            static_cast<f32>(std::fabs(
                                nw4r::math::VEC3Dot(&normal, &velB)));
                        if (speedA < gPinSplitMinSpeed) {
                            speedA = gPinSplitMinSpeed;
                        }
                        if (speedB < gPinSplitMinSpeed) {
                            speedB = gPinSplitMinSpeed;
                        }

                        // Push both pins apart. The faster one gets the smaller
                        // part of this push.
                        f32 power = depth * pData->pinPushByDepth +
                                    speed * pData->pinPushBySpeed;
                        nw4r::math::VEC3 forceA =
                            normal * power * (speedB / (speedA + speedB));
                        nw4r::math::VEC3 forceB =
                            -normal * power * (speedA / (speedA + speedB));
                        if (speed > 0.0f) {
                            forceA += normal * pData->pinBounce * speed;
                            forceB += -normal * pData->pinBounce * speed;
                        }

                        RPBowRigidPush(PIN(i), posA - normal * radiusA, forceA,
                                    pData->pinHitTurn, 1, 1);
                        RPBowRigidPush(PIN(j), posB + normal * radiusB, forceB,
                                    pData->pinHitTurn, 1, 1);

                        // One sound for each pair of pins
                        if (!(PIN_HIT(PIN(i))->pinSoundFlags[j / 30] &
                              1 << j % 30) &&
                            pData->playPinPinSound) {
                            f32 volume = (speed - pData->pinPinMinSpeed) /
                                         (pData->pinPinMaxSpeed -
                                          pData->pinPinMinSpeed);
                            if (volume > 0.0f) {
                                if (volume > 1.0f) {
                                    volume = 1.0f;
                                }
                                RPBowSoundStartPinPin(PIN_HIT(PIN(i))->pSound,
                                                      isSideLane, volume,
                                                      volume);
                                PIN_HIT(PIN(i))->pinSoundFlags[j / 30] |=
                                    1 << j % 30;
                                PIN_HIT(PIN(j))->pinSoundFlags[i / 30] |=
                                    1 << i % 30;
                            }
                        }
                    }
                }
            }
        }
    }
#undef PIN
}

static inline f32 GetBallSize() {
    return gBowlingPhysicsData.ballRadius;
}

// Two points of a test line
struct RPBowLine {
    RPBowPoint start; // at 0x0
    RPBowPoint end;   // at 0xC
};

/**
 * @brief Lowers each component of a minimum to the one of a vector
 */
static inline void ExtendMin(nw4r::math::VEC3* pMin,
                             const nw4r::math::_VEC3& rVec) {
    if (pMin->x > rVec.x) {
        pMin->x = rVec.x;
    }
    if (pMin->y > rVec.y) {
        pMin->y = rVec.y;
    }
    if (pMin->z > rVec.z) {
        pMin->z = rVec.z;
    }
}

/**
 * @brief Raises each component of a maximum to the one of a vector
 */
static inline void ExtendMax(nw4r::math::VEC3* pMax,
                             const nw4r::math::_VEC3& rVec) {
    if (pMax->x < rVec.x) {
        pMax->x = rVec.x;
    }
    if (pMax->y < rVec.y) {
        pMax->y = rVec.y;
    }
    if (pMax->z < rVec.z) {
        pMax->z = rVec.z;
    }
}

// The debug record takes plain pointers but only reads the vectors
static inline nw4r::math::VEC3* GetPtr(const nw4r::math::VEC3& rVec) {
    return const_cast<nw4r::math::VEC3*>(&rVec);
}

/**
 * @brief Collides a pin with the ball
 *
 * Tests the edges of the pin's outline on the side of the ball. If the ball
 * crosses none of them, the closest point of the outline takes the hit. The
 * first hit of a throw starts the impact.
 *
 * @param power How much the spin of the ball pushes the pin
 *
 * @bug GetSpinVelocity takes an offset from the center of the ball, but it gets
 * a position in the scene. So the push from the spin depends on where the ball
 * is.
 */
void RPBowLane::CollidePinWithBall(PinPhysicsBody* pPin,
                                   BowlingPhysicsData* pData,
                                   ThrowContext* pThrow,
                                   nw4r::math::MTX34* pMtx,
                                   nw4r::math::MTX34* pRestMtx,
                                   nw4r::math::MTX34* pInvMtx, f32 power) {
    nw4r::math::VEC3 rel = pPin->state.position - GetThrowPos(&throwContext);
    f32 reach = pData->pinHeight - pData->pinCenterHeight + GetBallSize();
    if (nw4r::math::VEC3Dot(&rel, &rel) > reach * reach) {
        return;
    }

    // The changes of the ball. Of several hits, only the largest change in each
    // direction counts.
    nw4r::math::VEC3 velMin(0.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 velMax(0.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 posMin(0.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 posMax(0.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 spinMin(0.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 spinMax(0.0f, 0.0f, 0.0f);

    // out points from the pin's axis to the ball, in the space of the pin
    nw4r::math::VEC3 dir = pPin->state.position - GetThrowPos(&throwContext);
    nw4r::math::VEC3Normalize(&dir, &dir);
    nw4r::math::VEC3 localDir;
    nw4r::math::VEC3TransformNormal(&localDir, pInvMtx, &dir);

    nw4r::math::VEC3 out;
    nw4r::math::VEC3 side;
    nw4r::math::VEC3 axis(0.0f, 1.0f, 0.0f);
    nw4r::math::VEC3Cross(&side, &axis, &localDir);
    nw4r::math::VEC3Normalize(&side, &side);
    nw4r::math::VEC3Cross(&out, &axis, &side);
    nw4r::math::VEC3Normalize(&out, &out);

    bool isHit = false;
    for (int i = 0; i < PIN_OUTLINE_NUM - 1; i++) {
        // Get the edge, its normal and its tangent, and place them in the scene
        RPBowLine hitLine;
        RPBowLine tangentLine;
        RPBowLine normalLine;
        RPBowLine edge;
        edge.start =
            nw4r::math::VEC3(
                0.0f, pPin->height / 10.0f * i - pPin->centerHeight, 0.0f) +
            out * GetRadius(pPin, i);
        edge.end =
            nw4r::math::VEC3(
                0.0f, pPin->height / 10.0f * (i + 1) - pPin->centerHeight,
                0.0f) +
            out * GetRadius(pPin, i + 1);

        nw4r::math::VEC3 edgeDir = edge.end - edge.start;
        nw4r::math::VEC3Normalize(&edgeDir, &edgeDir);

        RPBowPoint normal;
        RPBowPoint tangent;
        nw4r::math::VEC3Cross(&normal, &edgeDir, &side);
        normalLine.start = (edge.start + edge.end) * 0.5f;
        normalLine.end = normalLine.start + normal;
        nw4r::math::VEC3Cross(&tangent, &edgeDir, &normal);
        tangentLine.start = normalLine.start;
        tangentLine.end = tangentLine.start + tangent;

        nw4r::math::VEC3Transform(&tangentLine.start, pMtx, &tangentLine.start);
        nw4r::math::VEC3Transform(&tangentLine.end, pMtx, &tangentLine.end);
        nw4r::math::VEC3Transform(&edge.start, pMtx, &edge.start);
        nw4r::math::VEC3Transform(&edge.end, pMtx, &edge.end);
        nw4r::math::VEC3Transform(&normalLine.start, pMtx, &normalLine.start);
        nw4r::math::VEC3Transform(&normalLine.end, pMtx, &normalLine.end);
        normal = normalLine.end - normalLine.start;
        tangent = tangentLine.end - tangentLine.start;

        // Does the line from the center of the ball to its surface, against the
        // normal, cross the edge?
        nw4r::math::VEC3 offset = GetThrowPos(&throwContext) - edge.start;
        f32 dist = nw4r::math::VEC3Dot(&offset, &normal);
        if (dist < GetBallSize() && dist > 0.0f) {
            nw4r::math::VEC3 center = GetThrowPos(&throwContext);
            nw4r::math::VEC3 tip =
                GetThrowPos(&throwContext) - normal * GetBallSize();
            nw4r::math::VEC3 edgeStart = edge.start;
            nw4r::math::VEC3 edgeEnd = edge.end;
            nw4r::math::VEC3 toStart = edgeStart - center;
            nw4r::math::VEC3 toEnd = edgeEnd - center;
            nw4r::math::VEC3 toTip = tip - center;
            nw4r::math::VEC3 crossStart;
            nw4r::math::VEC3 crossEnd;
            nw4r::math::VEC3Cross(&crossStart, &toStart, &toTip);
            nw4r::math::VEC3Cross(&crossEnd, &toEnd, &toTip);
            if (nw4r::math::VEC3Dot(&tangent, &crossStart) *
                    nw4r::math::VEC3Dot(&tangent, &crossEnd) <=
                0.0f) {
                nw4r::math::VEC3 toCenter = center - edgeStart;
                nw4r::math::VEC3 tipOffset = tip - edgeStart;
                nw4r::math::VEC3 along = edgeEnd - edgeStart;
                nw4r::math::VEC3 crossCenter;
                nw4r::math::VEC3 crossTip;
                nw4r::math::VEC3Cross(&crossCenter, &toCenter, &along);
                nw4r::math::VEC3Cross(&crossTip, &tipOffset, &along);
                if (nw4r::math::VEC3Dot(&tangent, &crossCenter) *
                        nw4r::math::VEC3Dot(&tangent, &crossTip) <=
                    0.0f) {
                    if (pThrow->throwState != ThrowContext::EState_Impact) {
                        RPBowLaneStartImpact(this);
                    }
                    pThrow->isPinHit = true;
                    isHit = true;

                    // Move the ball and the pin apart, each by half
                    hitLine.start = GetThrowPos(&throwContext) - normal * dist;
                    hitLine.end =
                        hitLine.start + -normal * (GetBallSize() - dist);
                    RPBowRigidAddMove(PIN_BOUNDS(pPin),
                                -normal * (GetBallSize() - dist) *
                                    pData->overlapFixRate * 0.5f);
                    nw4r::math::VEC3 push = normal * (GetBallSize() - dist) *
                                            pData->overlapFixRate * 0.5f;
                    ExtendMin(&posMin, push);
                    ExtendMax(&posMax, push);

                    // Get the speed of the hit
                    nw4r::math::VEC3 local;
                    nw4r::math::VEC3 prev;
                    nw4r::math::VEC3Transform(&local, pInvMtx, &hitLine.start);
                    nw4r::math::VEC3Transform(&prev, pRestMtx, &local);

                    nw4r::math::VEC3 spinVel =
                        LANE_BALL->GetSpinVelocity(RPBowVector(hitLine.start));
                    nw4r::math::VEC3 pinVel = hitLine.start - prev;
                    nw4r::math::VEC3 ballVel =
                        static_cast<nw4r::math::VEC3&>(pThrow->velocity);
                    nw4r::math::VEC3 relVel = ballVel - pinVel;
                    f32 speed = -nw4r::math::VEC3Dot(&relVel, &normal);

                    // Push the pin and the ball. The rates are lower behind the
                    // end of the lane.
                    f32 pinRate = LANE_BALL->GetPos().z < pData->laneEndZ
                                      ? pData->pinHitRateBehind
                                      : pData->pinHitRate;
                    f32 ballRate = LANE_BALL->GetPos().z < pData->laneEndZ
                                       ? pData->ballHitRateBehind
                                       : pData->ballHitRate;
                    f32 force = speed * pinRate;
                    normal = -normal;
                    if (force < 0.0f) {
                        force = 0.0f;
                    }
                    RPBowRigidPush(pPin, hitLine.start, normal * force,
                                   pThrow->ballHitResponse, 1, 1);

                    if (speed > 0.0f) {
                        EGG::Vector3f linVel;
                        EGG::Vector3f angVel;
                        LANE_BALL->CalcContact(
                            &linVel, &angVel, RPBowVector(hitLine.start),
                            RPBowVector(normal * (speed * ballRate)), 1.0f,
                            pData->ballHitSpinRate, 0.0f);
                        ExtendMin(&velMin, linVel);
                        ExtendMax(&velMax, linVel);
                        ExtendMin(&spinMin, angVel);
                        ExtendMax(&spinMax, angVel);
                    }

                    pThrow->isReplaySaveOff = true;
                    nw4r::math::VEC3 spinForce = spinVel * power;
                    f32 spin = nw4r::math::VEC3Dot(&normal, &spinForce);
                    if (spin + force > 0.0f) {
                        RPBowRigidPush(pPin, hitLine.start, spinForce, -1.0f, 1,
                                       1);
                    }

                    // One sound for each pin. The hits up to that one can also
                    // have an effect.
                    if (!PIN_HIT(pPin)->hasBallSound &&
                        pData->playBallPinSound) {
                        f32 volume =
                            (speed - pData->ballPinMinSpeed) /
                            (pData->ballPinMaxSpeed - pData->ballPinMinSpeed);
                        if (volume > 0.0f) {
                            if (volume > 1.0f) {
                                volume = 1.0f;
                            }
                            RPBowSoundStartBallPin(pSoundObject, isSideLane,
                                                   volume, volume);
                            PIN_HIT(pPin)->hasBallSound = true;
                        }
                        if (speed > pData->hitEffectMinSpeed && showEffects &&
                            GetThrowPos(&throwContext).z > pData->laneEndZ) {
                            RPBowLanePlayPinHitEffect(this, &hitLine.start);
                        }
                    }
                }
            }
        }
    }

    if (!isHit) {
        // Find the closest point of the outline inside the ball
        f32 best = 100000000.0f;
        RPBowLine hitLine;
        RPBowPoint point;
        RPBowPoint normal;
        for (int i = 0; i < PIN_OUTLINE_NUM; i++) {
            nw4r::math::VEC3 pos =
                nw4r::math::VEC3(
                    0.0f, pPin->height / 10.0f * i - pPin->centerHeight,
                    0.0f) +
                out * GetRadius(pPin, i);
            nw4r::math::VEC3Transform(&pos, pMtx, &pos);
            nw4r::math::VEC3 diff = pos - GetThrowPos(&throwContext);
            f32 dist = nw4r::math::VEC3Len(&diff);
            if (dist < GetBallSize() && dist < best) {
                best = dist;
                diff *= 1.0f / dist;
                point = pos;
                normal = diff;
                hitLine.start = GetThrowPos(&throwContext) + diff * dist;
                hitLine.end = hitLine.start + diff * (GetBallSize() - dist);
            }
        }

        // The same hit as above, at that point
        if (best < 1000.0f) {
            RPBowRigidAddMove(PIN_BOUNDS(pPin), (hitLine.end - hitLine.start) *
                                              pData->overlapFixRate * 0.5f);
            nw4r::math::VEC3 push =
                -(hitLine.end - hitLine.start) * pData->overlapFixRate * 0.5f;
            ExtendMin(&posMin, push);
            ExtendMax(&posMax, push);

            if (pThrow->throwState != ThrowContext::EState_Impact) {
                RPBowLaneStartImpact(this);
            }
            pThrow->isPinHit = true;

            nw4r::math::VEC3 local;
            nw4r::math::VEC3 prev;
            nw4r::math::VEC3Transform(&local, pInvMtx, &point);
            nw4r::math::VEC3Transform(&prev, pRestMtx, &local);

            nw4r::math::VEC3 spinVel =
                LANE_BALL->GetSpinVelocity(RPBowVector(point));
            nw4r::math::VEC3 pinVel = point - prev;
            nw4r::math::VEC3 ballVel =
                static_cast<nw4r::math::VEC3&>(pThrow->velocity);
            nw4r::math::VEC3 relVel = ballVel - pinVel;
            f32 speed = nw4r::math::VEC3Dot(&relVel, &normal);

            f32 pinRate = LANE_BALL->GetPos().z < pData->laneEndZ
                              ? pData->pinHitRateBehind
                              : pData->pinHitRate;
            f32 ballRate = LANE_BALL->GetPos().z < pData->laneEndZ
                               ? pData->ballHitRateBehind
                               : pData->ballHitRate;
            f32 force = speed * pinRate;
            if (force < 0.0f) {
                force = 0.0f;
            }
            RPBowRigidPush(pPin, point, normal * force, pThrow->ballHitResponse,
                           1, 1);

            if (speed > 0.0f) {
                EGG::Vector3f linVel;
                EGG::Vector3f angVel;
                LANE_BALL->CalcContact(
                    &linVel, &angVel, RPBowVector(point),
                    RPBowVector(-normal * (speed * ballRate)), 1.0f,
                    pData->ballHitSpinRate, 0.0f);
                ExtendMin(&velMin, linVel);
                ExtendMax(&velMax, linVel);
                ExtendMin(&spinMin, angVel);
                ExtendMax(&spinMax, angVel);
            }

            pThrow->isReplaySaveOff = true;
            nw4r::math::VEC3 spinForce = spinVel * power;
            if (nw4r::math::VEC3Dot(&normal, &spinForce) + force > 0.0f) {
                RPBowRigidPush(pPin, point, spinForce, -1.0f, 1, 1);
            }

            if (!PIN_HIT(pPin)->hasBallSound && pData->playBallPinSound) {
                f32 volume = (speed - pData->ballPinMinSpeed) /
                             (pData->ballPinMaxSpeed - pData->ballPinMinSpeed);
                if (volume > 0.0f) {
                    if (volume > 1.0f) {
                        volume = 1.0f;
                    }
                    RPBowSoundStartBallPin(pSoundObject, isSideLane, volume,
                                           volume);
                    PIN_HIT(pPin)->hasBallSound = true;
                }
                if (speed > pData->hitEffectMinSpeed && showEffects &&
                    GetThrowPos(&throwContext).z > pData->laneEndZ) {
                    RPBowLanePlayPinHitEffect(this, &point);
                }
            }
        }
    }

    LANE_BALL->SetPos(BALL_POS + RPBowVector(posMin) + RPBowVector(posMax));
    LANE_BALL->SetVec1C(BALL_VEL + RPBowVector(velMin) + RPBowVector(velMax));
    BALL_VIEW->spin =
        BALL_VIEW->spin + RPBowVector(spinMin) + RPBowVector(spinMax);

    ballHistory->setPinContact(GetPtr(posMin + posMax), GetPtr(velMin + velMax),
                               GetPtr(spinMin + spinMax));
}

/**
 * @brief Collides the ball with the lane, and plays its sounds and effects
 *
 * @bug The limit of 35 for a dropped ball has no effect. It is for a Z speed
 * below 2.4, but the next test sets 34 for every speed below 3.
 */
void RPBowLane::CollideBall(BowlingPhysicsData* pData, ThrowContext* pThrow,
                            bool active) {
    *reinterpret_cast<f32*>(pLaneBvhData->pLaneMesh->pEntry + 0x10) =
        pData->ballMeshThickness;

    RPBowLaneHit hits[HIT_MAX];
    int num = RPBowKColManagerCheckLane(
        pLaneBvhData, hits, HIT_MAX, &LANE_BALL->GetPos(), active, !isSideLane,
        GetBallRadius(BALL_VIEW));

    // Set up the contacts. ThrowPosState_A has the layout of
    // RPSportsUtlModelRigidContact: field_00 is the bounce, field_04 and
    // field_08 are the static and the kinetic friction, field_18 is the depth
    // and field_1C is the friction of the spin.
    ThrowPosState_A contacts[HIT_MAX + 1];
    bool isGutter = false;
    bool isOnBoards = false;
    f32 staticFriction;
    f32 kineticFriction;
    // A dropped ball gets the friction of the back of the lane
    if (pThrow->isDropped) {
        GetFriction(pData, &staticFriction, &kineticFriction, -150.0f);
    } else {
        f32 z = LANE_BALL->GetPos().z;
        GetFriction(pData, &staticFriction, &kineticFriction, z);
    }

    for (int i = 0; i < num; i++) {
        contacts[i] = pThrow->contact;
        contacts[i].normal.x = hits[i].normal.x;
        contacts[i].normal.y = hits[i].normal.y;
        contacts[i].normal.z = hits[i].normal.z;
        contacts[i].field_18 = hits[i].depth;
        contacts[i].field_04 = staticFriction;
        contacts[i].field_08 = kineticFriction;

        if (hits[i].type == RPBowLaneHit::EType_Gutter) {
            isGutter = true;
        }
        if (hits[i].type == RPBowLaneHit::EType_Boards &&
            hits[i].pos.y < 0.01f) {
            isOnBoards = true;
        }

        if (!pThrow->isBackWallSoundPlayed &&
            hits[i].type == RPBowLaneHit::EType_BackWall) {
            f32 volume = (-LANE_BALL->GetVec1C().z - pData->backWallMinSpeed) /
                         (pData->backWallMaxSpeed - pData->backWallMinSpeed);
            if (volume > 0.0f) {
                void* pSound = pSoundObject;
                if (volume > 1.0f) {
                    volume = 1.0f;
                }
                RPBowSoundStartBallWall(pSound, isSideLane, volume);
                pThrow->isBackWallSoundPlayed = true;
            }
        }

        // No bounce when the ball reaches over the edge of the lane
        if (LANE_BALL->GetPos().x - laneXOffset < -4.25f ||
            LANE_BALL->GetPos().x - laneXOffset > 4.25f) {
            reinterpret_cast<f32&>(contacts[i].field_00) = 0.0f;
        }

        // Behind the end of the lane, only the back wall bounces
        if (LANE_BALL->GetPos().z < pData->laneEndZ) {
            contacts[i].field_04 = 0.05f;
            contacts[i].field_08 = 0.05f;
            if (hits[i].type == RPBowLaneHit::EType_BackWall) {
                reinterpret_cast<f32&>(contacts[i].field_00) =
                    pData->ballBackWallBounce;
                pThrow->isBackWallHit = true;
            } else {
                reinterpret_cast<f32&>(contacts[i].field_00) = 0.0f;
            }
            contacts[i].field_1C = 2.0f;
        }
    }

    // Slow down a dropped ball, but a fast one only when it is far behind the
    // player
    if (pThrow->isDropped) {
        f32 limit = 30.0f;
        if (throwContext.throwVelocity.z < 2.4f) {
            limit = 35.0f;
        }
        if (throwContext.throwVelocity.z < 3.0f) {
            limit = 34.0f;
        }

        bool isFast = throwContext.throwVelocity.z > 1.7f;
        if (!isFast || GetThrowPos(&throwContext).z > limit) {
            nw4r::math::VEC3 vel = LANE_BALL->GetVec1C();
            vel.x *= 0.98f;
            vel.z *= 0.98f;
            LANE_BALL->SetVec1C(RPBowVector(vel));
        }
    }

    // Move the ball away from the player while the sweeper is out
    if (setterAnimation.sweeperDistance > 0.0f) {
        LANE_BALL->SetPos(
            BALL_POS + RPBowVector(nw4r::math::VEC3(0.0f, 0.0f, -0.03f)));
    }

    // Once the ball has hit the back wall, it stays behind the lane
    if (pThrow->isBackWallHit) {
        f32 z = -LANE_BALL->GetPos().z;
        f32 wall = -pData->returnWallZ;
        f32 depth = wall + BALL_VIEW->radius - z;
        if (depth > 0.0f) {
            contacts[num] = pThrow->contact;
            SetContactPlane(&contacts[num],
                            nw4r::math::VEC3(0.0f, 0.0f, -1.0f), depth);
            contacts[num].field_04 = 0.0f;
            contacts[num].field_08 = 0.0f;
            reinterpret_cast<f32&>(contacts[num].field_00) = 0.0f;
            num++;
        }
    }

    if (num != 0) {
        if (LANE_BALL->GetPos().z < pData->laneEndZ) {
            BALL_VIEW->spin = BALL_VIEW->spin * 0.95f;
        }

        // Solve the contacts and change the ball
        ballHistory->addContacts(contacts, num);

        EGG::Vector3f response[3];
        LANE_BALL->Collide(
            num, reinterpret_cast<RPSportsUtlModelRigidContact*>(contacts),
            response, NULL, 1);

        f32 volume;
        f32 velY = LANE_BALL->GetVec1C().y;
        LANE_BALL->SetPos(BALL_POS + response[0]);
        LANE_BALL->SetVec1C(BALL_VEL + response[1]);
        BALL_VIEW->spin = BALL_VIEW->spin + response[2];

        // Keep a ball that rolls to the pins at a minimum speed or more
        if (RPBowLaneIsMinSpeedZone(this, &LANE_BALL->GetPos(), pData) &&
            !pThrow->isDropped && LANE_BALL->GetVec1C().z < 0.0f) {
            f32 speed = nw4r::math::VEC3Len(&LANE_BALL->GetVec1C());
            if (0.0f == speed) {
                LANE_BALL->SetVec1C(RPBowVector(
                    nw4r::math::VEC3(0.0f, 0.0f, -pData->ballMinSpeed)));
            } else if (speed < pData->ballMinSpeed) {
                nw4r::math::VEC3 dir;
                nw4r::math::VEC3Normalize(&dir, &LANE_BALL->GetVec1C());
                LANE_BALL->SetVec1C(RPBowVector(dir * pData->ballMinSpeed));
            }
        }

        if (LANE_BALL->GetPos().z > pData->laneEndZ) {
            volume = (-velY - pData->ballFallMinSpeed) /
                     (pData->ballFallMaxSpeed - pData->ballFallMinSpeed);
            if (volume > 0.0f) {
                // The ball fell on something
                if (LANE_BALL->GetPos().y > 0.1f + GetBallRadius(BALL_VIEW)) {
                    if (!pThrow->isGapSoundPlayed) {
                        RPBowSoundStart(pSoundObject, SE_TR_LaneGapHit,
                                        isSideLane, volume);
                        pThrow->isGapSoundPlayed = true;
                    }
                } else {
                    bool isPlaying = true;
                    if (isGutter) {
                        if (pThrow->isGutterSoundPlayed) {
                            isPlaying = false;
                        }
                        pThrow->isGutterSoundPlayed = true;
                    }

                    if (isPlaying) {
                        if (!isSideLane) {
                            RPBowSoundStartFalloff(pSoundObject, SE_TR_HitFloor,
                                                   pThrow->stepCount / 4,
                                                   volume);
                        }
                        RPBowSoundStart(pSoundObject, SE_TR_HitFloor_TVSP,
                                        isSideLane, volume);
                    }

                    if (showEffects && volume > 0.1f) {
                        if ((CheckBallLaneIntersection(
                                 &LANE_BALL->GetPos().x,
                                 0.5f * pData->laneWidth +
                                     0.8f * GetBallRadius(BALL_VIEW)) ||
                             LANE_BALL->GetPos().z > 0.0f) &&
                            isOnBoards) {
                            RPSysEffect effect("Bow_lane01", 0, 0);
                            effect.create();
                            effect.setPos(nw4r::math::VEC3(
                                LANE_BALL->GetPos().x,
                                LANE_BALL->GetPos().y -
                                    GetBallRadius(BALL_VIEW),
                                LANE_BALL->GetPos().z));
                            effect.update();
                        }
                    }
                }
            } else {
                // The ball rolls. Below this height it is in the gutter.
                volume = nw4r::math::VEC3Len(&LANE_BALL->GetVec1C()) /
                         pData->rollMaxSpeed;
                if (LANE_BALL->GetPos().y < 0.7f) {
                    if (!pThrow->isGutterBall) {
                        RPBowSoundStart(pSoundObject, SE_TR_GutterFall,
                                        isSideLane, volume);
                        pThrow->isGutterBall = true;
                    }
                    RPBowSoundHoldRoll(pSoundObject, SE_LV_BowlRollGutter,
                                       isSideLane, volume);
                } else {
                    RPBowSoundHoldRoll(pSoundObject, SE_LV_BowlRoll, isSideLane,
                                       volume);
                }
            }
        }
    }
}

/**
 * @brief Tells whether a pin has fallen: it leans over, is beside the lane or
 * sank
 */
bool RPBowLane::IsPinFallen(PinPhysicsBody* pPin, BowlingPhysicsData* pData,
                            const nw4r::math::MTX34& rMtx) {
    nw4r::math::VEC3 move = pPin->state.position - pPin->startPos;
    move.y = 0.0f;

    if (rMtx._11 < 0.5f ||
        static_cast<f32>(std::fabs(pPin->state.position.x - laneXOffset)) >
            0.5f * pData->laneWidth) {
        return true;
    }

    return pPin->state.position.y -
               (pData->pinCenterHeight + pPin->startPos.y) <
           -0.5f;
}

/**
 * @brief Pushes a pin that is behind the lane out of the ball
 *
 * The lane uses it instead of CollidePinWithBall for a pin that has touched the
 * pit floor or the slope. The ball gets no push back.
 */
void RPBowLane::CollidePitPinWithBall(PinPhysicsBody* pPin,
                                      BowlingPhysicsData* pData, ThrowContext*,
                                      nw4r::math::MTX34*, nw4r::math::MTX34*,
                                      nw4r::math::MTX34*) {
    for (int i = 0; i < PIN_SPHERE_NUM; i++) {
        nw4r::math::VEC3 pos;
        nw4r::math::VEC3 vel;
        f32 radius;
        RPBowPinGetSphere(pPin, i, &pos, &radius, &vel);

        nw4r::math::VEC3 diff = pos - LANE_BALL->GetPos();
        f32 dist = nw4r::math::VEC3Len(&diff);
        if (dist < radius + GetBallSize()) {
            f32 depth = radius + GetBallSize() - dist;
            nw4r::math::VEC3 normal;
            nw4r::math::VEC3Scale(&normal, &diff, 1.0f / dist);
            RPBowRigidPush(pPin, pos - normal * radius,
                        normal * depth * pData->pitPinPushByDepth, -1.0f, 1,
                        1);
        }
    }
}
