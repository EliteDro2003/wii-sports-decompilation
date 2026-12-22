#include <Pack/RPSports/RPBowScene/RPBowChallengeDataManager.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneChallenge.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneCollision.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>
#include <Pack/RPSports/RPBowScene/RPBowPinsetter.h>

#include <cmath>
#include <cstring>

// NOTE: No official symbols exist for this unit. These are virtuals and
// helpers of a lane context variant. Names are guesses.

extern "C" void fn_803256C4(void* pLane, BowlingPhysicsData* pData);
extern "C" void fn_80340304(RPBowChallengeDataManager* pMgr);

// Builds a body's pose as a matrix
static inline nw4r::math::MTX34 GetBodyMtx(const PhysicsBody& rBody) {
    const PhysicsBodyState& st = rBody.state;
    return nw4r::math::MTX34(st.basisX.x, st.basisY.x, st.basisZ.x, st.position.x,
                             st.basisX.y, st.basisY.y, st.basisZ.y, st.position.y,
                             st.basisX.z, st.basisY.z, st.basisZ.z, st.position.z);
}

extern "C" void fn_8032A7E4(PinPhysicsBody* pBody, const nw4r::math::VEC3* pPos,
                            f32 param168, f32 param16C, void* p258, void* p260,
                            void* p254, f32 param294, void* p25C);
extern "C" void fn_8032A0BC(PinPhysicsBody* pBody, f32 step);
extern "C" void fn_80328C00(PhysicsBody* pBody);
extern "C" void fn_80340C48(RPBowChallengeDataManager* pMgr);
extern "C" void fn_80340FEC(RPBowChallengeDataManager* pMgr);

static inline void SetupPreviewPin(PinPhysicsBody* pBody, BowlingPhysicsData* pData) {
    nw4r::math::VEC3 zero(0.0f, 0.0f, 0.0f);
    fn_8032A7E4(pBody, &zero, pData->field_8C, pData->field_90, &pData->field_184,
                &pData->field_1C4, &pData->field_158, pData->field_94, &pData->field_1A4);
}

/**
 * @brief Sets up the pin setter and the lane's tuning values
 */
extern "C" void fn_80342D60(RPBowLaneChallenge* pLane, RPBowPinsetter* pPinSetter) {
    pLane->fn_80327858(2, 10, 0.0f, pPinSetter);

    pLane->field_0x2080 = 0.05f;
    pLane->field_0x2084 = 1.0f;
    pLane->field_0x2088 = 0.9f;
    pLane->field_0x208C = 0.9f;
    pLane->field_0x2090 = 8.0f;
    pLane->field_0x2094 = 0.5f;
    pLane->field_0x20B0 = 1.0f;
    pLane->field_0x20A8 = 0.05f;
    pLane->field_0x20B4 = 5.0f;
    pLane->field_0x20AC = 0.1f;
    pLane->field_0x2098 = 1.0f;
    pLane->field_0x20A0 = 0.8f;
    pLane->field_0x209C = 5.0f;
    pLane->field_0x20A4 = 0.2f;
    pLane->field_0x20B8 = 0.2f;
    pLane->field_0x20BC = 0.5f;
    pLane->field_0x20C0 = 0.6f;
    pLane->field_0x20C4 = 1.0f;
}

/**
 * @brief Saves the obstacles with a replay frame
 */
void RPBowLaneChallenge::VF_0x44() {
    fn_80340FEC(mpObstacleMgr);
}

/**
 * @brief Restores the obstacles of a replay frame
 */
void RPBowLaneChallenge::VF_0x48() {
    fn_80340C48(mpObstacleMgr);
}

/**
 * @brief Resets the lane, then clears the obstacle hit flags
 */
void RPBowLaneChallenge::VF_0x1C() {
    RPBowLane::VF_0x1C();
    field_0x20D0 = false;
    std::memset(mIsObstacleHit, 0, sizeof(mIsObstacleHit));
}

/**
 * @brief Runs the lane update with the global physics data
 */
extern "C" void fn_80342D00(void* pLane) {
    fn_803256C4(pLane, &gBowlingPhysicsData);
}

static const int OBSTACLE_MAX = 48;

static inline ObstacleInstance* GetObstacle(RPBowChallengeDataManager* pMgr,
                                            int i) {
    return &pMgr->obstacles[i];
}

static inline CollisionTriangleState* GetTriangles(ObstacleInstance* pObstacle) {
    return pObstacle->triangles;
}

static inline nw4r::math::VEC3 ScaleVec(const nw4r::math::VEC3* pVec,
                                        f32 scale) {
    nw4r::math::VEC3 out;
    nw4r::math::VEC3Scale(&out, pVec, scale);
    return out;
}

/**
 * @brief Collides the ball with the lane and the obstacles, and plays the
 * rolling sounds
 *
 * TODO: Not matching yet, 57 lines differ in registers only. The obstacle
 * pointer is in r21 and not in r29, which moves the triangle pointers by one.
 * Some float registers of the effect position are swapped too.
 */
void RPBowLaneChallenge::VF_0x3C(BowlingPhysicsData* pData, ThrowContext* pThrow,
                                 bool active) {
    *reinterpret_cast<f32*>(pLaneBvhData->pObj1->pEntry + 0x10) =
        pData->field_3C;

    RPBowLaneHit hits[64];
    int num = fn_80329354(pLaneBvhData, hits, 64, &LANE_BALL->GetPos(), active,
                          true, GetBallRadius(BALL_VIEW));

    mpObstacleMgr->updateObstacleCollisionBounds();

    for (int i = 0; i < OBSTACLE_MAX; i++) {
        if (mpObstacleMgr->obstacles[i].active) {
            mpObstacleMgr->obstacles[i].body.state.linearDamping = field_0x2088;
            mpObstacleMgr->obstacles[i].body.state.angularDamping = field_0x208C;
            mpObstacleMgr->obstacles[i].body.state.interactionRadius = field_0x2090;
            mpObstacleMgr->obstacles[i].body.state.angularResponseScale =
                field_0x2094;
            mpObstacleMgr->obstacles[i].body.Calc();
        }
    }

    int first = num;
    f32 bounce[OBSTACLE_MAX];

    for (int i = 0; i < OBSTACLE_MAX; i++) {
        if (mpObstacleMgr->obstacles[i].active) {
        ObstacleInstance* pObstacle = &mpObstacleMgr->obstacles[i];

        f32 maxSpeed = 0.0f;
        RPBowPoint effectPos;

        for (int j = 0; j < 12; j++) {
            RPBowWallContact contact;
            if (!fn_803349E0(&contact, &LANE_BALL->GetPos(), &pObstacle->triangles[j].vec[0],
                             &pObstacle->triangles[j].cross[0],
                             &pObstacle->triangles[j].cross[1],
                             &pObstacle->triangles[j].cross[2],
                             &pObstacle->triangles[j].cross[3], GetBallRadius(BALL_VIEW),
                             pObstacle->triangles[j].edgeBias)) {
                continue;
            }

            f32 speed =
                -nw4r::math::VEC3Dot(&pObstacle->triangles[j].cross[0],
                                      &LANE_BALL->GetVec1C());
            f32 absSpeed = static_cast<f32>(std::fabs(speed));
            if (maxSpeed < absSpeed) {
                maxSpeed = absSpeed;
                f32 radius = gBowlingPhysicsData.field_110;
                effectPos = GetThrowPos(&throwContext) +
                            -pObstacle->triangles[j].cross[0] *
                                (radius - contact.depth);
            }

            if (speed > 0.0f) {
                nw4r::math::VEC3 point =
                    GetThrowPos(&throwContext) +
                    ScaleVec(&pObstacle->triangles[j].cross[0], contact.depth);
                f32 rate = (pObstacle->baseScale - field_0x2098) /
                               (field_0x209C - field_0x2098) *
                               (field_0x20A4 - field_0x20A0) +
                           field_0x20A0;
                if (pObstacle->baseScale < field_0x2098) {
                    rate = field_0x20A0;
                }
                if (pObstacle->baseScale > field_0x209C) {
                    rate = field_0x20A4;
                }
                nw4r::math::VEC3 force = -pObstacle->triangles[j].cross[0] * speed * rate;
                point.y = 0.0f;
                force.y = 0.0f;
                fn_803281C4(&mpObstacleMgr->obstacles[i].body, point, force,
                            -1.0f, 1, 1);
            }

            f32 bounceRate = (pObstacle->baseScale - field_0x20B0) /
                                 (field_0x20B4 - field_0x20B0) *
                                 (field_0x20AC - field_0x20A8) +
                             field_0x20A8;
            if (pObstacle->baseScale < field_0x20B0) {
                bounceRate = field_0x20A8;
            }
            if (pObstacle->baseScale > field_0x20B4) {
                bounceRate = field_0x20AC;
            }
            bounce[num - first] = bounceRate;

            if (num < 64) {
                hits[num].normal.x = contact.normal.x;
                hits[num].normal.y = contact.normal.y;
                hits[num].normal.z = contact.normal.z;
                hits[num].depth = contact.depth;
                hits[num].pos.x = contact.pos.x;
                hits[num].pos.y = contact.pos.y;
                hits[num].pos.z = contact.pos.z;
                hits[num].type = 9;
                num++;
            }
        }

        if (!mIsObstacleHit[i] && maxSpeed > 0.0f) {
            f32 volume = maxSpeed / pData->field_23C;
            fn_80315A88(unkPtr_0x1C, 0x27, flag_0x2078, volume);

            f32 rate =
                (volume - field_0x20B8) / (field_0x20C0 - field_0x20B8);
            if (rate < 0.0f) {
                rate = 0.0f;
            }
            if (rate > 1.0f) {
                rate = 1.0f;
            }
            f32 scale = rate * (field_0x20C4 - field_0x20BC) + field_0x20BC;

            RPSysEffect effect("Bow_wall_hit", 0, 0);
            effect.create();
            effect.setPos(effectPos);
            effect.setScale(nw4r::math::VEC3(scale, scale, scale));
            effect.update();
            mIsObstacleHit[i] = true;
        }
        }
    }

    for (int i = 0; i < OBSTACLE_MAX; i++) {
        if (mpObstacleMgr->obstacles[i].active) {
            fn_80328C00(&mpObstacleMgr->obstacles[i].body);
        }
    }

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

        if (field_0x20D0) {
            contacts[i].field_1C = 0.001f;
        }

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

        if (hits[i].type == 9) {
            reinterpret_cast<f32&>(contacts[i].field_00) = bounce[i - first];
            contacts[i].field_04 = field_0x2080;
            contacts[i].field_08 = field_0x2080;
            contacts[i].field_1C = field_0x2084;
            field_0x20D0 = true;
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
        nw4r::math::VEC3 vel = LANE_BALL->GetVec1C();
        vel.x *= 0.98f;
        vel.z *= 0.98f;
        LANE_BALL->SetVec1C(RPBowVector(vel));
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
            LANE_BALL->GetVec1C().z < 0.0f &&
            *reinterpret_cast<int*>(&pThrow->pad_0xB8[4]) == 0) {
            f32 speed = nw4r::math::VEC3Len(&LANE_BALL->GetVec1C());
            if (0.0f != speed && speed < pData->field_124) {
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

void RPBowLaneChallenge::VF_0x30(PinPhysicsBody*, nw4r::math::MTX34*) {}

/**
 * @brief Steps a copy of the ball against a collider and returns its pose
 *
 * TODO: Not matching yet. f0 and f1 are swapped around the first matrix and
 * the damping loads, and the -210 constant loads later than in the original.
 */
#define PREVIEW_PIN (&pin)

extern "C" nw4r::math::MTX34 fn_803415D8(RPBowLane* pCollider, PhysicsBody* pBall) {
    BowlingPhysicsData* pData = &gBowlingPhysicsData;
    PinPhysicsBody pin;

    SetupPreviewPin(PREVIEW_PIN, pData);
    PREVIEW_PIN->PinPhysicsBody::Reset();
    PREVIEW_PIN->restMtx = GetBodyMtx(*pBall);
    *reinterpret_cast<s32*>(&PREVIEW_PIN->field_0x264) = 1;
    f32 angular = pData->field_78;
    f32 linear = pData->field_74;
    f32 radius = pData->field_7C;
    f32 response = pData->field_80;
    PREVIEW_PIN->state.linearDamping = linear;
    PREVIEW_PIN->state.angularDamping = angular;
    PREVIEW_PIN->state.interactionRadius = radius;
    PREVIEW_PIN->state.angularResponseScale = response;
    PREVIEW_PIN->state = pBall->state;

    if (pBall->state.position.z > -210.0f && pBall->state.position.y > -10.0f) {
        for (int i = 0; i < 4; i++) {
            fn_8032A0BC(PREVIEW_PIN, 1.0f);
            nw4r::math::MTX34 mtx = GetBodyMtx(*PREVIEW_PIN);
            nw4r::math::MTX34 restMtx = PREVIEW_PIN->restMtx;
            nw4r::math::MTX34 invMtx;
            PSMTXInverse(mtx, invMtx);
            pCollider->VF_0x34(PREVIEW_PIN, pData);
            pCollider->VF_0x24(PREVIEW_PIN, pData, NULL, &mtx, &restMtx, &invMtx, false);
            fn_80328C00(PREVIEW_PIN);
        }
    }

    pBall->state = PREVIEW_PIN->state;
    return GetBodyMtx(*pBall);
}

#undef PREVIEW_PIN

/**
 * @brief Runs the base update, then draws the obstacles
 */
extern "C" void fn_803415A4(RPBowLaneChallenge* pLane) {
    pLane->fn_80325154();
    fn_80340304(pLane->mpObstacleMgr);
}
