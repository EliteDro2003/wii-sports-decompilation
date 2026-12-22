#include <Pack/RPSports/RPBowScene/RPBowDebugRecord.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneCollision.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPKernel.h>
#include <Pack/RPUtility/RPSportsUtlModelRigid.h>
#include <Pack/RPUtility/RPUtlRandom.h>

#include <cmath>

// NOTE: No official symbols exist for this unit. It holds the collision tests
// of the standard Bowling lane. Names are guesses.
// The functions are in reverse order: the compiler emits them last to first.

extern RPBowWallTriangle lbl_804AA0B8[4];

extern "C" {
extern f32 lbl_804BF9C0;
extern f32 lbl_804BF9C4;
void fn_8031630C(void* pSound, int type, f32 strength, f32 pitch);
void fn_80324BA0(RPBowLane* pLane);
void fn_8032725C(RPBowLane* pLane, const nw4r::math::VEC3* pPos);
}

/**
 * @brief Collides the pin's spheres with the lane, and with the walls of an
 * automatic lane
 */
void RPBowLane::VF_0x24(PinPhysicsBody* pPin, BowlingPhysicsData* pData,
                        ThrowContext* pThrow, nw4r::math::MTX34* pMtx,
                        nw4r::math::MTX34* pRestMtx,
                        nw4r::math::MTX34* pInvMtx, bool active) {
    bool isSetterDown = flag_0x2078 && field_0x2028 != 2;

    if (PIN_HIT(pPin)->mode != 0) {
        return;
    }

    if (PIN_HIT(pPin)->isHit == 0) {
        bool isStanding = false;
        nw4r::math::VEC3 move = pPin->field_0xFC - pPin->state.position;
        if (nw4r::math::VEC3Dot(&move, &move) < lbl_804BF9C4 * lbl_804BF9C4 &&
            pMtx->_11 > 0.9f) {
            isStanding = true;
        }

        for (int i = 0; i < 8; i++) {
            nw4r::math::VEC3 pos;
            f32 radius;
            nw4r::math::VEC3 vel;
            fn_8032A3C0(pPin, i, &pos, &radius, &vel);

            if (!isStanding) {
                f32 margin = i == 0 ? 1.0f : 1.3f;
                if (pos.z < pData->field_10 + radius - margin) {
                    PIN_HIT(pPin)->isHit = 1;
                    PIN_HIT(pPin)->hitFrame = 1;
                }

                if (static_cast<f32>(std::fabs(pos.x - laneXOffset)) >
                    0.5f * pData->field_14) {
                    PIN_HIT(pPin)->isHit = 1;
                    PIN_HIT(pPin)->hitFrame = 1;
                }
            }
        }
    }

    for (int i = 0; i < 8; i++) {
        nw4r::math::VEC3 pos;
        f32 radius;
        nw4r::math::VEC3 vel;
        fn_8032A3C0(pPin, i, &pos, &radius, &vel);
        if (i == 7) {
            radius = 0.494f;
        }

        RPBowLaneHit hits[64];
        *reinterpret_cast<f32*>(pLaneBvhData->pObj1->pEntry + 0x10) =
            pData->field_38;
        int num = fn_80329354(pLaneBvhData, hits, 64, &pos, active, FALSE,
                              radius);

        if (!flag_0x2078 || field_0x2028 == 2) {
            for (int j = 0; j < 4; j++) {
                RPBowWallTriangle* pTri = &lbl_804AA0B8[j];
                RPBowWallContact contact;
                if (fn_803349E0(&contact, &pos, &pTri->vertex[0],
                                &pTri->normal, &pTri->edge[0], &pTri->edge[1],
                                &pTri->edge[2], radius, pTri->edgeBias) &&
                    num < 64) {
                    hits[num].normal.x = contact.normal.x;
                    hits[num].normal.y = contact.normal.y;
                    hits[num].normal.z = contact.normal.z;
                    hits[num].depth = contact.depth;
                    hits[num].pos.x = contact.pos.x;
                    hits[num].pos.y = contact.pos.y;
                    hits[num].pos.z = contact.pos.z;
                    hits[num].type = 6;
                    num++;
                }
            }
        }

        for (int j = 0; j < num; j++) {
            RPBowLaneHit* pHit = &hits[j];
            nw4r::math::VEC3 normal = pHit->normal;
            f32 depth = pHit->depth;
            nw4r::math::VEC3 local;
            nw4r::math::VEC3 prev;
            nw4r::math::VEC3 point = pos + -normal * radius;
            nw4r::math::VEC3Transform(&local, pInvMtx, &point);
            nw4r::math::VEC3Transform(&prev, pRestMtx, &local);
            vel = point - prev;
            f32 speed = -nw4r::math::VEC3Dot(&vel, &normal);

            if (PIN_HIT(pPin)->isHit == 0 && pHit->type == 0) {
                continue;
            }

            PIN_HIT(pPin)->isHit = 1;
            f32 power = depth * pData->field_60 + speed * pData->field_64;
            nw4r::math::VEC3 force = normal * power;

            if (PIN_HIT(pPin)->pSound != NULL &&
                !PIN_HIT(pPin)->hasLaneSound && pData->field_246 &&
                (pHit->type != 0 || !PIN_HIT(pPin)->IsJustHit())) {
                f32 volume = (speed - pData->field_22C) /
                             (pData->field_230 - pData->field_22C);
                if (volume > 0.0f) {
                    if (volume > 1.0f) {
                        volume = 1.0f;
                    }
                    if (!active) {
                        volume = 0.5f * RPUtlRandom::getF32() + 0.3f;
                    }
                    fn_80316070(PIN_HIT(pPin)->pSound, flag_0x2078, volume);
                    PIN_HIT(pPin)->hasLaneSound = true;
                }
            }

            if (pHit->type == 2) {
                if (speed > 0.0f) {
                    force += normal * speed * pData->field_E8;
                }
            } else if (pHit->type == 3) {
                if (speed > 0.0f) {
                    force += normal * speed * pData->field_EC;
                }
            } else if (pHit->type == 6) {
                if (speed > 0.0f) {
                    if (pThrow != NULL) {
                        force += normal * speed * pThrow->field_0xF4;
                    } else {
                        force += normal * speed * pData->field_140;
                    }
                }
                PIN_HIT(pPin)->flag_0x29C = true;
            } else if (pHit->type == 0 || pHit->type == 1) {
                if (speed > 0.0f) {
                    force += normal * speed * pData->field_DC;
                }
            } else if (pHit->type == 5) {
                if (speed > 0.0f) {
                    force += normal * speed * pData->field_F0;
                }
            }

            if (pHit->type == 0) {
                fn_803281C4(pPin, point, force,
                            pData->field_FC * (&pData->field_1E4)[i], 1, 1);
            } else if (pHit->type == 2) {
                fn_803281C4(pPin, point, force, pData->field_100, 1, 1);
            } else if (pHit->type == 6) {
                fn_803281C4(pPin, point, force, pData->field_E4, 1, 1);
            } else {
                fn_803281C4(pPin, point, force, -1.0f, 1, 1);
            }

            if (pHit->type == 5 && setterAnimation.animOffsetZ > 0.0f) {
                fn_80328918(PIN_BOUNDS(pPin), nw4r::math::VEC3(0.0f, 0.0f, -0.03f));
            }

            if (pHit->type == 5 && speed > 0.0f && point.z < -195.0f) {
                nw4r::math::VEC3 slide = vel;
                slide.y = 0.0f;
                if (0.0f != slide.x * slide.x + slide.z * slide.z) {
                    nw4r::math::VEC3 friction = -slide;
                    nw4r::math::VEC3Normalize(&friction, &friction);
                    friction *= pData->field_D0;
                    f32 slideLen = nw4r::math::VEC3Len(&slide);
                    if (nw4r::math::VEC3Len(&friction) > slideLen) {
                        fn_803281C4(pPin, point, -slide, -1.0f, 1, 1);
                    } else {
                        fn_803281C4(pPin, point, friction, -1.0f, 1, 1);
                    }
                }
                PIN_HIT(pPin)->flag_0x290 = true;
            }

            if (pHit->type != 5 && speed > 0.0f) {
                nw4r::math::VEC3 slide = vel;
                slide -= normal * nw4r::math::VEC3Dot(&normal, &slide);
                if (0.0f != nw4r::math::VEC3Dot(&slide, &slide)) {
                    nw4r::math::VEC3 friction = -slide;
                    nw4r::math::VEC3Normalize(&friction, &friction);
                    friction *= pData->field_D4 * speed;
                    f32 slideLen = nw4r::math::VEC3Len(&slide);
                    if (nw4r::math::VEC3Len(&friction) > slideLen) {
                        fn_803281C4(pPin, point, -slide, pData->field_D8, 1,
                                    1);
                    } else {
                        fn_803281C4(pPin, point, friction, pData->field_D8,
                                    1, 1);
                    }
                }
            }
        }
    }

    if (isSetterDown) {
        f32 limit = pData->field_48;
        for (int i = 0; i < 8; i++) {
            nw4r::math::VEC3 pos;
            f32 radius;
            nw4r::math::VEC3 vel;
            fn_8032A3C0(pPin, i, &pos, &radius, &vel);

            f32 x = pos.x - laneXOffset;
            if (x < -limit + radius) {
                fn_80328918(PIN_BOUNDS(pPin), nw4r::math::VEC3(-limit + radius - x, 0.0f, 0.0f));
            }
            if (x > limit - radius) {
                fn_80328918(PIN_BOUNDS(pPin), nw4r::math::VEC3(-(x - (limit - radius)), 0.0f, 0.0f));
            }
        }
    }
}

static inline f32 GetRadius(PinPhysicsBody* pPin, int i) {
    return static_cast<f32*>(pPin->unkPtr_0x254)[i];
}

/**
 * @brief Collides the pin's outline with the floor while it stands
 */
void RPBowLane::VF_0x20(PinPhysicsBody* pPin, BowlingPhysicsData* pData,
                        ThrowContext* pThrow, nw4r::math::MTX34* pMtx,
                        nw4r::math::MTX34* pRestMtx,
                        nw4r::math::MTX34* pInvMtx) {
    if (PIN_HIT(pPin)->isHit != 0) {
        return;
    }
    if (PIN_HIT(pPin)->mode == 1) {
        return;
    }

    nw4r::math::VEC3 up(0.0f, 1.0f, 0.0f);
    nw4r::math::VEC3 floor(0.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 localUp;
    nw4r::math::VEC3TransformNormal(&localUp, pInvMtx, &up);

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

    for (int i = 0; i < 11; i++) {
        if (pThrow->throwState != 2 && i != 0) {
            return;
        }

        for (int j = 0; j < 2; j++) {
            if (j == 0 || i == 0) {
            f32 y = pPin->field_0x168 / 10.0f * i - pPin->field_0x16C;
            f32 r = static_cast<f32*>(pPin->unkPtr_0x254)[i];
            nw4r::math::VEC3 center(0.0f, y, 0.0f);
            nw4r::math::VEC3 local = center + out * r;
            if (j != 0) {
                f32 r2 = static_cast<f32*>(pPin->unkPtr_0x254)[i];
                local = center +
                        -out * r2;
            }

            nw4r::math::VEC3 point;
            nw4r::math::VEC3 prev;
            nw4r::math::VEC3Transform(&point, pMtx, &local);
            nw4r::math::VEC3Transform(&prev, pRestMtx, &local);

            f32 x = point.x - laneXOffset;
            if (x > 0.5f * pData->field_14 || x < 0.5f * -pData->field_14) {
                continue;
            }

            nw4r::math::VEC3 rel = point - floor;
            f32 depth = -nw4r::math::VEC3Dot(&rel, &up);
            if (depth > 0.0f) {
                nw4r::math::VEC3 vel = point - prev;
                f32 speed = -nw4r::math::VEC3Dot(&vel, &up);
                fn_80328918(PIN_BOUNDS(pPin), up * depth * pData->field_154);

                if (speed < 0.0f) {
                    continue;
                }
                {
                    if (speed < depth) {
                        speed = depth;
                    }

                    fn_803281C4(pPin, point, up * (speed * pData->field_9C + pData->field_98), pData->field_F8, 1, 1);

                    if (!PIN_HIT(pPin)->hasLaneSound && pData->field_246 &&
                        i != 0) {
                        f32 volume = (speed - pData->field_22C) /
                                     (pData->field_230 - pData->field_22C);
                        if (volume > 0.0f) {
                            if (volume > 1.0f) {
                                volume = 1.0f;
                            }
                            fn_80316070(PIN_HIT(pPin)->pSound, flag_0x2078,
                                        volume);
                            PIN_HIT(pPin)->hasLaneSound = true;
                        }
                    }

                    nw4r::math::VEC3 slide = vel;
                    slide.y = 0.0f;
                    if (0.0f != slide.x * slide.x + slide.z * slide.z) {
                        nw4r::math::VEC3 friction = -slide;
                        nw4r::math::VEC3Normalize(&friction, &friction);
                        friction *= pData->field_A0 * speed;
                        if (nw4r::math::VEC3Dot(&friction, &friction) >
                            nw4r::math::VEC3Dot(&slide, &slide)) {
                            fn_803281C4(pPin, point, -slide, pData->field_A4,
                                        1, 1);
                        } else {
                            fn_803281C4(pPin, point, friction,
                                        pData->field_A4, 1, 1);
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
 * @brief Applies gravity, or moves the pin with the pin setter
 */
void RPBowLane::VF_0x34(PinPhysicsBody* pPin, BowlingPhysicsData* pData) {
    f32 gravity;
    if ((flag_0x2078 && field_0x2028 == 0) || pPin->unkFlag_0x250) {
        gravity = -0.004f;
    } else if ((pinStatus.pinBits[0] & 0x3FF) == 0x240) {
        gravity = -0.004f;
    } else {
        gravity = pData->field_70;
    }

    switch (pPin->mode_0x28C) {
    case 0: {
        fn_8032889C(PIN_BOUNDS(pPin), nw4r::math::VEC3(0.0f, gravity, 0.0f));
        break;
    }

    case 1: {
        fn_80328918(PIN_BOUNDS(pPin), nw4r::math::VEC3(0.0f, 0.05f, 0.0f));

        if (pPin->state.position.y > 8.0f) {
            SetBodyPosition(pPin, nw4r::math::VEC3(pPin->field_0xFC.x, 8.0f,
                                                   pPin->field_0xFC.z));
            ResetBodyBasis(pPin);
        }
        break;
    }

    case 2: {
        break;
    }

    case 3: {
        f32 y = pData->field_90 - pPin->state.position.y;
        if (y < -0.05f) {
            y = -0.05f;
        }

        fn_80328918(PIN_BOUNDS(pPin), nw4r::math::VEC3(0.0f, y, 0.0f));
        break;
    }
    }
}

/**
 * @brief Collides a pin with the sweeper and the back wall
 */
void RPBowLane::VF_0x30(PinPhysicsBody* pPin, nw4r::math::MTX34* pMtx) {
    if (setterAnimation.animOffsetZ > 0.0f) {
        f32 limit = setterAnimation.animRotationY - setterAnimation.animOffsetZ;
        if (pPin->mode_0x28C == 0) {
            for (int i = 0; i < 8; i++) {
                nw4r::math::VEC3 pos;
                f32 radius;
                nw4r::math::VEC3 vel;
                fn_8032A3C0(pPin, i, &pos, &radius, &vel);

                if (pos.z + radius > limit) {
                    f32 depth = pos.z + radius - limit;
                    f32 z = 0.1f * depth + 0.3f * vel.z;
                    fn_803281C4(pPin, pos + nw4r::math::VEC3(0.0f, 0.0f, radius), nw4r::math::VEC3(
                        0.0f, 0.0f, -z), -1.0f, 1, 1);

                    if (pMtx->_11 > 0.98f &&
                        RPUtlRandom::getU32() % 500 == 0) {
                        fn_803281C4(pPin, pPin->state.position +
                            nw4r::math::VEC3(0.0f, 1.0f, 0.0f), nw4r::math::VEC3(0.0f, 0.0f, -0.6f), -1.0f, 1, 1);
                    }
                }
            }
        }
    }

    for (int i = 0; i < 8; i++) {
        nw4r::math::VEC3 pos;
        f32 radius;
        nw4r::math::VEC3 vel;
        fn_8032A3C0(pPin, i, &pos, &radius, &vel);

        if (pos.z + radius > setterAnimation.animRotationY) {
            f32 depth = pos.z + radius - setterAnimation.animRotationY;
            f32 z = 0.1f * depth + 0.3f * vel.z;
            fn_803281C4(pPin, pos + nw4r::math::VEC3(0.0f, 0.0f, radius), nw4r::math::VEC3(0.0f, 0.0f,
                                   -z), -1.0f, 1, 1);
        }
    }
}

/**
 * @brief Builds a body's pose from its axes and position
 */
static inline f32 GetVecRadius(const PinSubVecs* pVecs, int i) {
    return pVecs[i].field_0x18;
}

static inline nw4r::math::MTX34 GetBodyPose(const PinPhysicsBody* pPin) {
    return nw4r::math::MTX34(
        pPin->state.basisX.x, pPin->state.basisY.x, pPin->state.basisZ.x,
        pPin->state.position.x, pPin->state.basisX.y, pPin->state.basisY.y,
        pPin->state.basisZ.y, pPin->state.position.y, pPin->state.basisX.z,
        pPin->state.basisY.z, pPin->state.basisZ.z, pPin->state.position.z);
}

/**
 * @brief Collides the pins with each other
 */
void RPBowLane::VF_0x38(BowlingPhysicsData* pData, ThrowContext*) {
#define PIN(i) pPinManager->pPinBodies[i]
    for (int i = 0; i < pinCount - 1; i++) {
        if (!PIN(i)->isActive) {
            continue;
        }

        for (int j = i + 1; j < pinCount; j++) {
            if (!PIN(j)->isActive) {
                continue;
            }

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

            PinSubVecs* pVecsA = GetPinVecs(PIN(i));
            PinSubVecs* pVecsB = GetPinVecs(PIN(j));
            bool isNearA[16];
            bool isNearB[16];
            nw4r::math::VEC3 diff;
            for (int k = 0; k < 8; k++) {
                diff = pVecsA[k].vec1 - PIN(j)->state.position;
                if (nw4r::math::VEC3Dot(&diff, &diff) < (2.5f + GetVecRadius(pVecsA, k)) * (2.5f + GetVecRadius(pVecsA, k))) {
                    isNearA[k] = true;
                } else {
                    isNearA[k] = false;
                }
                diff = pVecsB[k].vec1 - PIN(i)->state.position;
                if (nw4r::math::VEC3Dot(&diff, &diff) < (2.5f + GetVecRadius(pVecsB, k)) * (2.5f + GetVecRadius(pVecsB, k))) {
                    isNearB[k] = true;
                } else {
                    isNearB[k] = false;
                }
            }

            for (int k = 0; k < 8; k++) {
                if (!isNearA[k]) {
                    continue;
                }

                nw4r::math::VEC3 posA = pVecsA[k].vec1;
                nw4r::math::VEC3 velA = pVecsA[k].vec2;
                f32 radiusA = pVecsA[k].field_0x18;

                for (int l = 0; l < 8; l++) {
                    if (!isNearB[l]) {
                        continue;
                    }

                    nw4r::math::VEC3 posB = pVecsB[l].vec1;
                    nw4r::math::VEC3 velB = pVecsB[l].vec2;
                    f32 radiusB = pVecsB[l].field_0x18;

                    f32 reach = radiusA + radiusB;
                    nw4r::math::VEC3 delta = posA - posB;
                    f32 distSq = nw4r::math::VEC3Dot(&delta, &delta);
                    if (distSq < reach * reach) {
                        f32 dist = std::sqrt(distSq);
                        nw4r::math::VEC3 normal;
                        nw4r::math::VEC3Scale(&normal, &delta, 1.0f / dist);
                        f32 depth = 0.5f * (radiusA + radiusB - dist);

                        nw4r::math::MTX34 invA;
                        nw4r::math::MTX34 invB;
                        nw4r::math::MTX34 poseA = GetBodyPose(PIN(i));
                        nw4r::math::MTX34 poseB = GetBodyPose(PIN(j));
                        invA = *reinterpret_cast<nw4r::math::MTX34*>(
                            &PIN(i)->unkVec_0x138);
                        invB = *reinterpret_cast<nw4r::math::MTX34*>(
                            &PIN(j)->unkVec_0x138);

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
                        if (speedA < lbl_804BF9C0) {
                            speedA = lbl_804BF9C0;
                        }
                        if (speedB < lbl_804BF9C0) {
                            speedB = lbl_804BF9C0;
                        }

                        f32 power =
                            depth * pData->field_68 + speed * pData->field_6C;
                        nw4r::math::VEC3 forceA = normal * power * (speedB / (speedA + speedB));
                        nw4r::math::VEC3 forceB = -normal * power * (speedA / (speedA + speedB));
                        if (speed > 0.0f) {
                            forceA += normal * pData->field_C0 * speed;
                            forceB += -normal * pData->field_C0 * speed;
                        }

                        fn_803281C4(PIN(i), posA - normal * radiusA, forceA,
                                    pData->field_C4, 1, 1);
                        fn_803281C4(PIN(j), posB + normal * radiusB, forceB,
                                    pData->field_C4, 1, 1);

                        if (!(PIN_HIT(PIN(i))->pinSoundFlags[j / 30] &
                              1 << j % 30) &&
                            pData->field_245) {
                            f32 volume = (speed - pData->field_224) /
                                         (pData->field_228 - pData->field_224);
                            if (volume > 0.0f) {
                                if (volume > 1.0f) {
                                    volume = 1.0f;
                                }
                                fn_8031617C(PIN_HIT(PIN(i))->pSound,
                                            flag_0x2078, volume, volume);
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
    return gBowlingPhysicsData.field_110;
}

// Two points of a test line
struct RPBowLine {
    RPBowPoint start; // at 0x0
    RPBowPoint end;   // at 0xC
};

static inline void ExtendMin(nw4r::math::VEC3* pMin, const nw4r::math::_VEC3& rVec) {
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

static inline void ExtendMax(nw4r::math::VEC3* pMax, const nw4r::math::_VEC3& rVec) {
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

// The debug record only reads the vectors
static inline void RecordVectors(RPBowDebugRecord* pRecord,
                                 const nw4r::math::VEC3& rPos,
                                 const nw4r::math::VEC3& rVel,
                                 const nw4r::math::VEC3& rSpin) {
    pRecord->setVectors(const_cast<nw4r::math::VEC3*>(&rPos),
                        const_cast<nw4r::math::VEC3*>(&rVel),
                        const_cast<nw4r::math::VEC3*>(&rSpin));
}

/**
 * @brief Collides the pin's outline with the ball
 *
 * Tests each edge of the outline that faces the ball. If the ball crosses none
 * of them, the closest outline point takes the hit.
 */
void RPBowLane::VF_0x28(PinPhysicsBody* pPin, BowlingPhysicsData* pData,
                        ThrowContext* pThrow, nw4r::math::MTX34* pMtx,
                        nw4r::math::MTX34* pRestMtx,
                        nw4r::math::MTX34* pInvMtx, f32 power) {
    nw4r::math::VEC3 rel = pPin->state.position - GetThrowPos(&throwContext);
    f32 reach = pData->field_8C - pData->field_90 + GetBallSize();
    if (nw4r::math::VEC3Dot(&rel, &rel) > reach * reach) {
        return;
    }

    nw4r::math::VEC3 velMin(0.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 velMax(0.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 posMin(0.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 posMax(0.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 spinMin(0.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 spinMax(0.0f, 0.0f, 0.0f);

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
    for (int i = 0; i < 10; i++) {
        RPBowLine hitLine;
        RPBowLine tangentLine;
        RPBowLine normalLine;
        RPBowLine edge;
        edge.start = nw4r::math::VEC3(0.0f, pPin->field_0x168 / 10.0f * i - pPin->field_0x16C, 0.0f) +
                     out * GetRadius(pPin, i);
        edge.end = nw4r::math::VEC3(0.0f, pPin->field_0x168 / 10.0f * (i + 1) - pPin->field_0x16C, 0.0f) +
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

        nw4r::math::VEC3 offset = GetThrowPos(&throwContext) - edge.start;
        f32 dist = nw4r::math::VEC3Dot(&offset, &normal);
        if (dist < GetBallSize() && dist > 0.0f) {
            nw4r::math::VEC3 center = GetThrowPos(&throwContext);
            nw4r::math::VEC3 tip = GetThrowPos(&throwContext) - normal * GetBallSize();
            nw4r::math::VEC3 edgeStart = edge.start;
            nw4r::math::VEC3 edgeEnd = edge.end;
            nw4r::math::VEC3 toStart = edgeStart - center;
            nw4r::math::VEC3 toEnd = edgeEnd - center;
            nw4r::math::VEC3 toTip = tip - center;
            nw4r::math::VEC3 crossStart;
            nw4r::math::VEC3 crossEnd;
            nw4r::math::VEC3Cross(&crossStart, &toStart, &toTip);
            nw4r::math::VEC3Cross(&crossEnd, &toEnd, &toTip);
            if (nw4r::math::VEC3Dot(&tangent, &crossStart) * nw4r::math::VEC3Dot(&tangent, &crossEnd) <= 0.0f) {
                nw4r::math::VEC3 toCenter = center - edgeStart;
                nw4r::math::VEC3 tipOffset = tip - edgeStart;
                nw4r::math::VEC3 along = edgeEnd - edgeStart;
                nw4r::math::VEC3 crossCenter;
                nw4r::math::VEC3 crossTip;
                nw4r::math::VEC3Cross(&crossCenter, &toCenter, &along);
                nw4r::math::VEC3Cross(&crossTip, &tipOffset, &along);
                if (nw4r::math::VEC3Dot(&tangent, &crossCenter) * nw4r::math::VEC3Dot(&tangent, &crossTip) <= 0.0f) {
                    if (pThrow->throwState != 2) {
                        fn_80324BA0(this);
                    }
                    pThrow->flag_0xF9 = true;
                    isHit = true;

                    hitLine.start = GetThrowPos(&throwContext) - normal * dist;
                    hitLine.end = hitLine.start + -normal * (GetBallSize() - dist);
                    fn_80328918(PIN_BOUNDS(pPin), -normal * (GetBallSize() - dist) * pData->field_154 * 0.5f);
                    nw4r::math::VEC3 push = normal * (GetBallSize() - dist) * pData->field_154 * 0.5f;
                    ExtendMin(&posMin, push);
                    ExtendMax(&posMax, push);

                    nw4r::math::VEC3 local;
                    nw4r::math::VEC3 prev;
                    nw4r::math::VEC3Transform(&local, pInvMtx, &hitLine.start);
                    nw4r::math::VEC3Transform(&prev, pRestMtx, &local);

                    nw4r::math::VEC3 spinVel = LANE_BALL->GetSpinVelocity(RPBowVector(hitLine.start));
                    nw4r::math::VEC3 pinVel = hitLine.start - prev;
                    nw4r::math::VEC3 ballVel = static_cast<nw4r::math::VEC3&>(pThrow->vecs_0x34[0]);
                    nw4r::math::VEC3 relVel = ballVel - pinVel;
                    f32 speed = -nw4r::math::VEC3Dot(&relVel, &normal);

                    f32 pinRate = LANE_BALL->GetPos().z < pData->field_10 ? pData->field_B0
                                                                          : pData->field_A8;
                    f32 ballRate = LANE_BALL->GetPos().z < pData->field_10 ? pData->field_B4
                                                                           : pData->field_AC;
                    f32 force = speed * pinRate;
                    normal = -normal;
                    if (force < 0.0f) {
                        force = 0.0f;
                    }
                    fn_803281C4(pPin, hitLine.start, normal * force, pThrow->field_0xF0, 1, 1);

                    if (speed > 0.0f) {
                        EGG::Vector3f linVel;
                        EGG::Vector3f angVel;
                        LANE_BALL->CalcContact(&linVel, &angVel, RPBowVector(hitLine.start),
                                               RPBowVector(normal * (speed * ballRate)), 1.0f,
                                               pData->field_84, 0.0f);
                        ExtendMin(&velMin, linVel);
                        ExtendMax(&velMax, linVel);
                        ExtendMin(&spinMin, angVel);
                        ExtendMax(&spinMax, angVel);
                    }

                    nw4r::math::VEC3 spinForce = spinVel * power;
                    pThrow->flag_0xA0 = true;
                    if (nw4r::math::VEC3Dot(&normal, &spinForce) + force > 0.0f) {
                        fn_803281C4(pPin, hitLine.start, spinForce, -1.0f, 1, 1);
                    }

                    if (!PIN_HIT(pPin)->hasBallSound && pData->field_244) {
                        f32 volume = (speed - pData->field_21C) /
                                     (pData->field_220 - pData->field_21C);
                        if (volume > 0.0f) {
                            if (volume > 1.0f) {
                                volume = 1.0f;
                            }
                            fn_8031630C(unkPtr_0x1C, flag_0x2078, volume, volume);
                            PIN_HIT(pPin)->hasBallSound = true;
                        }
                        if (speed > pData->field_268 && flag_0x2071 &&
                            GetThrowPos(&throwContext).z > pData->field_10) {
                            fn_8032725C(this, &hitLine.start);
                        }
                    }
                }
            }
        }
    }

    if (!isHit) {
        f32 best = 100000000.0f;
        RPBowLine hitLine;
        RPBowPoint point;
        RPBowPoint normal;
        for (int i = 0; i < 11; i++) {
            nw4r::math::VEC3 pos = nw4r::math::VEC3(0.0f, pPin->field_0x168 / 10.0f * i - pPin->field_0x16C, 0.0f) +
                                   out * GetRadius(pPin, i);
            nw4r::math::VEC3Transform(&pos, pMtx, &pos);
            nw4r::math::VEC3 diff = pos - GetThrowPos(&throwContext);
            f32 dist = nw4r::math::VEC3Len(&diff);
            if (dist < GetBallSize() && dist < best) {
                best = dist;
                nw4r::math::VEC3Scale(&diff, &diff, 1.0f / dist);
                point = pos;
                hitLine.start = GetThrowPos(&throwContext) + diff * dist;
                hitLine.end = hitLine.start + diff * (GetBallSize() - dist);
                normal = diff;
            }
        }

        if (best < 1000.0f) {
            fn_80328918(PIN_BOUNDS(pPin), (hitLine.end - hitLine.start) * pData->field_154 * 0.5f);
            nw4r::math::VEC3 push = -(hitLine.end - hitLine.start) * pData->field_154 * 0.5f;
            ExtendMin(&posMin, push);
            ExtendMax(&posMax, push);

            if (pThrow->throwState != 2) {
                fn_80324BA0(this);
            }
            pThrow->flag_0xF9 = true;

            nw4r::math::VEC3 local;
            nw4r::math::VEC3 prev;
            nw4r::math::VEC3Transform(&local, pInvMtx, &point);
            nw4r::math::VEC3Transform(&prev, pRestMtx, &local);

            nw4r::math::VEC3 spinVel = LANE_BALL->GetSpinVelocity(RPBowVector(point));
            nw4r::math::VEC3 pinVel = point - prev;
            nw4r::math::VEC3 ballVel = static_cast<nw4r::math::VEC3&>(pThrow->vecs_0x34[0]);
            nw4r::math::VEC3 relVel = ballVel - pinVel;
            f32 speed = nw4r::math::VEC3Dot(&relVel, &normal);

            f32 pinRate = LANE_BALL->GetPos().z < pData->field_10 ? pData->field_B0
                                                                  : pData->field_A8;
            f32 ballRate = LANE_BALL->GetPos().z < pData->field_10 ? pData->field_B4
                                                                   : pData->field_AC;
            f32 force = speed * pinRate;
            if (force < 0.0f) {
                force = 0.0f;
            }
            fn_803281C4(pPin, point, normal * force, pThrow->field_0xF0, 1, 1);

            if (speed > 0.0f) {
                EGG::Vector3f linVel;
                EGG::Vector3f angVel;
                LANE_BALL->CalcContact(&linVel, &angVel, RPBowVector(point),
                                       RPBowVector(-normal * (speed * ballRate)), 1.0f,
                                       pData->field_84, 0.0f);
                ExtendMin(&velMin, linVel);
                ExtendMax(&velMax, linVel);
                ExtendMin(&spinMin, angVel);
                ExtendMax(&spinMax, angVel);
            }

            nw4r::math::VEC3 spinForce = spinVel * power;
            pThrow->flag_0xA0 = true;
            if (nw4r::math::VEC3Dot(&normal, &spinForce) + force > 0.0f) {
                fn_803281C4(pPin, point, spinForce, -1.0f, 1, 1);
            }

            if (!PIN_HIT(pPin)->hasBallSound && pData->field_244) {
                f32 volume = (speed - pData->field_21C) /
                             (pData->field_220 - pData->field_21C);
                if (volume > 0.0f) {
                    if (volume > 1.0f) {
                        volume = 1.0f;
                    }
                    fn_8031630C(unkPtr_0x1C, flag_0x2078, volume, volume);
                    PIN_HIT(pPin)->hasBallSound = true;
                }
                if (speed > pData->field_268 && flag_0x2071 &&
                    GetThrowPos(&throwContext).z > pData->field_10) {
                    fn_8032725C(this, &point);
                }
            }
        }
    }

    LANE_BALL->SetPos(BALL_POS + RPBowVector(posMin) + RPBowVector(posMax));
    LANE_BALL->SetVec1C(BALL_VEL + RPBowVector(velMin) + RPBowVector(velMax));
    BALL_VIEW->spin = BALL_VIEW->spin + RPBowVector(spinMin) + RPBowVector(spinMax);

    RecordVectors(ballHistory, posMin + posMax, velMin + velMax, spinMin + spinMax);
}

/**
 * @brief Collides the ball with the lane, and plays its rolling sounds
 */
void RPBowLane::VF_0x3C(BowlingPhysicsData* pData, ThrowContext* pThrow,
                        bool active) {
    *reinterpret_cast<f32*>(pLaneBvhData->pObj1->pEntry + 0x10) =
        pData->field_3C;

    RPBowLaneHit hits[64];
    int num = fn_80329354(pLaneBvhData, hits, 64, &LANE_BALL->GetPos(), active,
                          !flag_0x2078, GetBallRadius(BALL_VIEW));

    ThrowPosState_A contacts[65];
    bool isGutter = false;
    bool isOnBoards = false;
    f32 staticFriction;
    f32 kineticFriction;
    if (pThrow->flag_0xB4) {
        fn_80323D0C(pData, &staticFriction, &kineticFriction, -150.0f);
    } else {
        f32 z = LANE_BALL->GetPos().z;
        fn_80323D0C(pData, &staticFriction, &kineticFriction, z);
    }

    for (int i = 0; i < num; i++) {
        contacts[i] = *reinterpret_cast<ThrowPosState_A*>(&pThrow->field_0x60);
        contacts[i].field_0C = hits[i].normal.x;
        contacts[i].field_10 = hits[i].normal.y;
        contacts[i].field_14 = hits[i].normal.z;
        contacts[i].field_18 = hits[i].depth;
        contacts[i].field_04 = staticFriction;
        contacts[i].field_08 = kineticFriction;

        if (hits[i].type == 1) {
            isGutter = true;
        }
        if (hits[i].type == 0 && hits[i].pos.y < 0.01f) {
            isOnBoards = true;
        }

        if (!pThrow->flag_0xA9 && hits[i].type == 3) {
            f32 volume = (-LANE_BALL->GetVec1C().z - pData->field_234) /
                         (pData->field_238 - pData->field_234);
            if (volume > 0.0f) {
                void* pSound = unkPtr_0x1C;
                if (volume > 1.0f) {
                    volume = 1.0f;
                }
                fn_80315F14(pSound, flag_0x2078, volume);
                pThrow->flag_0xA9 = true;
            }
        }

        if (LANE_BALL->GetPos().x - laneXOffset < -4.25f ||
            LANE_BALL->GetPos().x - laneXOffset > 4.25f) {
            reinterpret_cast<f32&>(contacts[i].field_00) = 0.0f;
        }

        if (LANE_BALL->GetPos().z < pData->field_10) {
            contacts[i].field_04 = 0.05f;
            contacts[i].field_08 = 0.05f;
            if (hits[i].type == 3) {
                reinterpret_cast<f32&>(contacts[i].field_00) =
                    pData->field_120;
                pThrow->pad_0xFC[4] = true;
            } else {
                reinterpret_cast<f32&>(contacts[i].field_00) = 0.0f;
            }
            contacts[i].field_1C = 2.0f;
        }
    }

    if (pThrow->flag_0xB4) {
        f32 limit = 30.0f;
        if (throwContext.vec_0xD4.z < 2.4f) {
            limit = 35.0f;
        }
        if (throwContext.vec_0xD4.z < 3.0f) {
            limit = 34.0f;
        }

        bool isFast = throwContext.vec_0xD4.z > 1.7f;
        if (!isFast || GetThrowPos(&throwContext).z > limit) {
            nw4r::math::VEC3 vel = LANE_BALL->GetVec1C();
            vel.x *= 0.98f;
            vel.z *= 0.98f;
            LANE_BALL->SetVec1C(RPBowVector(vel));
        }
    }

    if (setterAnimation.animOffsetZ > 0.0f) {
        LANE_BALL->SetPos(
            BALL_POS + RPBowVector(nw4r::math::VEC3(0.0f, 0.0f, -0.03f)));
    }

    if (pThrow->pad_0xFC[4]) {
        f32 z = -LANE_BALL->GetPos().z;
        f32 wall = -pData->field_5C;
        f32 depth = wall + BALL_VIEW->radius - z;
        if (depth > 0.0f) {
            contacts[num] =
                *reinterpret_cast<ThrowPosState_A*>(&pThrow->field_0x60);
            SetContactPlane(&contacts[num],
                            nw4r::math::VEC3(0.0f, 0.0f, -1.0f), depth);
            contacts[num].field_04 = 0.0f;
            contacts[num].field_08 = 0.0f;
            reinterpret_cast<f32&>(contacts[num].field_00) = 0.0f;
            num++;
        }
    }

    if (num != 0) {
        if (LANE_BALL->GetPos().z < pData->field_10) {
            BALL_VIEW->spin = BALL_VIEW->spin * 0.95f;
        }

        ballHistory->addThrowPosStateA(contacts, num);

        EGG::Vector3f response[3];
        LANE_BALL->Collide(
            num, reinterpret_cast<RPSportsUtlModelRigidContact*>(contacts),
            response, NULL, 1);

        f32 volume;
        f32 velY = LANE_BALL->GetVec1C().y;
        LANE_BALL->SetPos(BALL_POS + response[0]);
        LANE_BALL->SetVec1C(BALL_VEL + response[1]);
        BALL_VIEW->spin = BALL_VIEW->spin + response[2];

        if (fn_80323734(this, &LANE_BALL->GetPos(), pData) && !pThrow->flag_0xB4 &&
            LANE_BALL->GetVec1C().z < 0.0f) {
            f32 speed = nw4r::math::VEC3Len(&LANE_BALL->GetVec1C());
            if (0.0f == speed) {
                LANE_BALL->SetVec1C(RPBowVector(nw4r::math::VEC3(0.0f, 0.0f, -pData->field_124)));
            } else if (speed < pData->field_124) {
                nw4r::math::VEC3 dir;
                nw4r::math::VEC3Normalize(&dir, &LANE_BALL->GetVec1C());
                LANE_BALL->SetVec1C(RPBowVector(dir * pData->field_124));
            }
        }

        if (LANE_BALL->GetPos().z > pData->field_10) {
            volume = (-velY - pData->field_214) /
                         (pData->field_218 - pData->field_214);
            if (volume > 0.0f) {
                if (LANE_BALL->GetPos().y > 0.1f + GetBallRadius(BALL_VIEW)) {
                    if (!pThrow->flag_0xAB) {
                        fn_80315A88(unkPtr_0x1C, 0x28, flag_0x2078, volume);
                        pThrow->flag_0xAB = true;
                    }
                } else {
                    bool isPlaying = true;
                    if (isGutter) {
                        if (pThrow->flag_0xFA) {
                            isPlaying = false;
                        }
                        pThrow->flag_0xFA = true;
                    }

                    if (isPlaying) {
                        if (!flag_0x2078) {
                            fn_80315998(unkPtr_0x1C, 1, pThrow->field_0xCC / 4,
                                        volume);
                        }
                        fn_80315A88(unkPtr_0x1C, 2, flag_0x2078, volume);
                    }

                    if (flag_0x2071 && volume > 0.1f) {
                        if ((CheckBallLaneIntersection(
                                 &LANE_BALL->GetPos().x,
                                 0.5f * pData->field_14 +
                                     0.8f * GetBallRadius(BALL_VIEW)) ||
                             LANE_BALL->GetPos().z > 0.0f) &&
                            isOnBoards) {
                            RPSysEffect effect("Bow_lane01", 0, 0);
                            effect.create();
                            effect.setPos(nw4r::math::VEC3(
                                LANE_BALL->GetPos().x,
                                LANE_BALL->GetPos().y - GetBallRadius(BALL_VIEW),
                                LANE_BALL->GetPos().z));
                            effect.update();
                        }
                    }
                }
            } else {
                volume = nw4r::math::VEC3Len(&LANE_BALL->GetVec1C()) /
                           pData->field_23C;
                if (LANE_BALL->GetPos().y < 0.7f) {
                    if (!pThrow->isGutterBall) {
                        fn_80315A88(unkPtr_0x1C, 0x22, flag_0x2078, volume);
                        pThrow->isGutterBall = true;
                    }
                    fn_80315C58(unkPtr_0x1C, 0x13, flag_0x2078, volume);
                } else {
                    fn_80315C58(unkPtr_0x1C, 0x11, flag_0x2078, volume);
                }
            }
        }
    }
}

/**
 * @brief Tells whether a pin has fallen: it leans over, left the lane or sank
 */
bool RPBowLane::VF_0x40(PinPhysicsBody* pPin, BowlingPhysicsData* pData,
                        const nw4r::math::MTX34& rMtx) {
    nw4r::math::VEC3 move = pPin->state.position - pPin->field_0xFC;
    move.y = 0.0f;

    if (rMtx._11 < 0.5f ||
        static_cast<f32>(std::fabs(pPin->state.position.x - laneXOffset)) >
            0.5f * pData->field_14) {
        return true;
    }

    return pPin->state.position.y - (pData->field_90 + pPin->field_0xFC.y) <
           -0.5f;
}

/**
 * @brief Collides the pin's spheres with the ball
 */
void RPBowLane::VF_0x2C(PinPhysicsBody* pPin, BowlingPhysicsData* pData,
                        ThrowContext*, nw4r::math::MTX34*,
                        nw4r::math::MTX34*, nw4r::math::MTX34*) {
    for (int i = 0; i < 8; i++) {
        nw4r::math::VEC3 pos;
        nw4r::math::VEC3 vel;
        f32 radius;
        fn_8032A3C0(pPin, i, &pos, &radius, &vel);

        nw4r::math::VEC3 diff = pos - LANE_BALL->GetPos();
        f32 dist = nw4r::math::VEC3Len(&diff);
        if (dist < radius + GetBallSize()) {
            f32 depth = radius + GetBallSize() - dist;
            nw4r::math::VEC3 normal;
            nw4r::math::VEC3Scale(&normal, &diff, 1.0f / dist);
            fn_803281C4(pPin, pos - normal * radius, normal * depth * pData->field_104, -1.0f, 1, 1);
        }
    }
}
