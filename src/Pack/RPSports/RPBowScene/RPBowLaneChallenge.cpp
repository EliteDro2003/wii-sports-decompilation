#include <Pack/RPSports/RPBowScene/RPBowChallengeDataManager.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneChallenge.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneCollision.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>
#include <Pack/RPSports/RPBowScene/RPBowPinsetter.h>

#include <Pack/RPAudio/archive/rp_Bow_sound.h>

#include <cmath>
#include <cstring>

// NOTE: No official symbols exist for this unit. Names are guesses.

static const int OBSTACLE_MAX = 48;
static const int HIT_MAX = 64;

extern "C" void RPBowLaneCalcFrame(void* pLane, BowlingPhysicsData* pData);
extern "C" void fn_80340304(RPBowChallengeDataManager* pMgr); // empty

// Builds a body's pose as a matrix
static inline nw4r::math::MTX34 GetBodyMtx(const PhysicsBody& rBody) {
    const PhysicsBodyState& st = rBody.state;
    return nw4r::math::MTX34(
        st.basisX.x, st.basisY.x, st.basisZ.x, st.position.x,
        st.basisX.y, st.basisY.y, st.basisZ.y, st.position.y,
        st.basisX.z, st.basisY.z, st.basisZ.z, st.position.z);
}

extern "C" void RPBowPinSetup(PinPhysicsBody* pBody,
                              const nw4r::math::VEC3* pPos, f32 param168,
                              f32 param16C, void* p258, void* p260, void* p254,
                              f32 param294, void* p25C);
extern "C" void RPBowPinStep(PinPhysicsBody* pBody, f32 step);
extern "C" void RPBowRigidApplyDeltas(PhysicsBody* pBody);
extern "C" void
RPBowChallengeDataManagerRestoreObstacles(RPBowChallengeDataManager* pMgr);
extern "C" void
RPBowChallengeDataManagerSaveObstacles(RPBowChallengeDataManager* pMgr);

static inline void ConstructPin(PinPhysicsBody* pPin,
                                BowlingPhysicsData* pData) {
    nw4r::math::VEC3 zero(0.0f, 0.0f, 0.0f);
    RPBowPinSetup(pPin, &zero, pData->pinHeight, pData->pinCenterHeight,
                  &pData->sphereRadius0, &pData->sphereSpacing0,
                  &pData->outlineRadius0, pData->pinSpinLimit,
                  &pData->wideSphereRadius0);
}

/**
 * @brief Builds the lane, and sets the tuning of its obstacles
 */
extern "C" void RPBowLaneChallengeInit(RPBowLaneChallenge* pLane,
                                       RPBowPinsetter* pPinSetter) {
    pLane->Init(RPBowLane::EType_SpinControl, 10, 0.0f, pPinSetter);

    pLane->obstacleFriction = 0.05f;
    pLane->obstacleSpinFriction = 1.0f;
    pLane->obstacleLinearDamping = 0.9f;
    pLane->obstacleAngularDamping = 0.9f;
    pLane->obstacleInteractionRadius = 8.0f;
    pLane->obstacleAngularResponse = 0.5f;
    pLane->bounceWidthMin = 1.0f;
    pLane->bounceNarrow = 0.05f;
    pLane->bounceWidthMax = 5.0f;
    pLane->bounceWide = 0.1f;
    pLane->pushWidthMin = 1.0f;
    pLane->pushRateNarrow = 0.8f;
    pLane->pushWidthMax = 5.0f;
    pLane->pushRateWide = 0.2f;
    pLane->effectVolumeMin = 0.2f;
    pLane->effectScaleMin = 0.5f;
    pLane->effectVolumeMax = 0.6f;
    pLane->effectScaleMax = 1.0f;
}

/**
 * @brief Saves the obstacles with a replay frame
 */
void RPBowLaneChallenge::SaveReplayExtra() {
    RPBowChallengeDataManagerSaveObstacles(mpObstacleMgr);
}

/**
 * @brief Restores the obstacles of a replay frame
 */
void RPBowLaneChallenge::RestoreReplayExtra() {
    RPBowChallengeDataManagerRestoreObstacles(mpObstacleMgr);
}

/**
 * @brief Puts the pins into their rack, and forgets the obstacle hits
 */
void RPBowLaneChallenge::SetupPinRack() {
    RPBowLane::SetupPinRack();
    isObstacleTouched = false;
    std::memset(mIsObstacleHit, 0, sizeof(mIsObstacleHit));
}

/**
 * @brief Runs one frame of the lane. The pin setter does not update here
 */
extern "C" void RPBowLaneChallengeUpdate(void* pLane) {
    RPBowLaneCalcFrame(pLane, &gBowlingPhysicsData);
}

static inline ObstacleInstance* GetObstacle(RPBowChallengeDataManager* pMgr,
                                            int i) {
    return &pMgr->obstacles[i];
}

static inline bool IsActive(const ObstacleInstance* pObstacle) {
    return pObstacle->active;
}

static inline nw4r::math::VEC3 ScaleVec(const nw4r::math::VEC3* pVec,
                                        f32 scale) {
    nw4r::math::VEC3 out;
    nw4r::math::VEC3Scale(&out, pVec, scale);
    return out;
}

/**
 * @brief Moves the obstacles, collides the ball with them and with the lane,
 * and plays the sounds and effects
 *
 * It follows RPBowLane::CollideBall. The obstacles are new.
 *
 * @param active Whether the back wall counts
 */
void RPBowLaneChallenge::CollideBall(BowlingPhysicsData* pData,
                                     ThrowContext* pThrow, bool active) {
    // Find the contacts with the lane
    *reinterpret_cast<f32*>(pLaneBvhData->pLaneMesh->pEntry + 0x10) =
        pData->ballMeshThickness;

    RPBowLaneHit hits[HIT_MAX];
    int num = RPBowKColManagerCheckLane(pLaneBvhData, hits, HIT_MAX,
                                        &pBall->GetPos(), active, true,
                                        GetBallRadius(BALL_VIEW));

    // Move the obstacles
    mpObstacleMgr->updateObstacleCollisionBounds();

    for (int i = 0; i < OBSTACLE_MAX; i++) {
        if (mpObstacleMgr->obstacles[i].active) {
            mpObstacleMgr->obstacles[i].body.state.linearDamping =
                obstacleLinearDamping;
            mpObstacleMgr->obstacles[i].body.state.angularDamping =
                obstacleAngularDamping;
            mpObstacleMgr->obstacles[i].body.state.interactionRadius =
                obstacleInteractionRadius;
            mpObstacleMgr->obstacles[i].body.state.angularResponseScale =
                obstacleAngularResponse;
            mpObstacleMgr->obstacles[i].body.Calc();
        }
    }

    // Find the contacts with the obstacles. bounce has one value for each.
    int first = num;
    f32 bounce[OBSTACLE_MAX];

    for (int i = 0; i < OBSTACLE_MAX; i++) {
        ObstacleInstance* pObstacle = GetObstacle(mpObstacleMgr, i);
        if (IsActive(pObstacle)) {
            f32 maxSpeed = 0.0f;
            RPBowPoint effectPos;

            for (int j = 0; j < 12; j++) {
                RPBowWallContact contact;
                if (!RPBowKColTestTriangle(&contact, &pBall->GetPos(),
                                           &pObstacle->triangles[j].vec[0],
                                           &pObstacle->triangles[j].cross[0],
                                           &pObstacle->triangles[j].cross[1],
                                           &pObstacle->triangles[j].cross[2],
                                           &pObstacle->triangles[j].cross[3],
                                           GetBallRadius(BALL_VIEW),
                                           pObstacle->triangles[j].edgeBias)) {
                    continue;
                }

                // The fastest contact decides about the sound and the effect
                f32 speed = -nw4r::math::VEC3Dot(
                    &pObstacle->triangles[j].cross[0], &pBall->GetVec1C());
                f32 absSpeed = static_cast<f32>(std::fabs(speed));
                if (maxSpeed < absSpeed) {
                    maxSpeed = absSpeed;
                    f32 radius = gBowlingPhysicsData.ballRadius;
                    effectPos = GetThrowPos(&throwContext) +
                                -pObstacle->triangles[j].cross[0] *
                                    (radius - contact.depth);
                }

                // Push the obstacle away. A wide one gets less of the push.
                if (speed > 0.0f) {
                    nw4r::math::VEC3 point =
                        GetThrowPos(&throwContext) +
                        ScaleVec(&pObstacle->triangles[j].cross[0],
                                 contact.depth);
                    f32 rate = (pObstacle->baseScale - pushWidthMin) /
                                   (pushWidthMax - pushWidthMin) *
                                   (pushRateWide - pushRateNarrow) +
                               pushRateNarrow;
                    if (pObstacle->baseScale < pushWidthMin) {
                        rate = pushRateNarrow;
                    }
                    if (pObstacle->baseScale > pushWidthMax) {
                        rate = pushRateWide;
                    }
                    nw4r::math::VEC3 force =
                        -pObstacle->triangles[j].cross[0] * speed * rate;
                    point.y = 0.0f;
                    force.y = 0.0f;
                    RPBowRigidPush(&mpObstacleMgr->obstacles[i].body, point,
                                   force, -1.0f, 1, 1);
                }

                f32 bounceRate = (pObstacle->baseScale - bounceWidthMin) /
                                     (bounceWidthMax - bounceWidthMin) *
                                     (bounceWide - bounceNarrow) +
                                 bounceNarrow;
                if (pObstacle->baseScale < bounceWidthMin) {
                    bounceRate = bounceNarrow;
                }
                if (pObstacle->baseScale > bounceWidthMax) {
                    bounceRate = bounceWide;
                }
                bounce[num - first] = bounceRate;

                if (num < HIT_MAX) {
                    hits[num].normal.x = contact.normal.x;
                    hits[num].normal.y = contact.normal.y;
                    hits[num].normal.z = contact.normal.z;
                    hits[num].depth = contact.depth;
                    hits[num].pos.x = contact.pos.x;
                    hits[num].pos.y = contact.pos.y;
                    hits[num].pos.z = contact.pos.z;
                    hits[num].type = RPBowLaneHit::EType_Obstacle;
                    num++;
                }
            }

            // The first hit of an obstacle has a sound and an effect
            if (!mIsObstacleHit[i] && maxSpeed > 0.0f) {
                f32 volume = maxSpeed / pData->rollMaxSpeed;
                RPBowSoundStart(pSoundObject, SE_TR_CrushGate, isSideLane,
                                volume);

                f32 rate = (volume - effectVolumeMin) /
                           (effectVolumeMax - effectVolumeMin);
                if (rate < 0.0f) {
                    rate = 0.0f;
                }
                if (rate > 1.0f) {
                    rate = 1.0f;
                }
                f32 scale =
                    rate * (effectScaleMax - effectScaleMin) + effectScaleMin;

                RPSysEffect effect("Bow_wall_hit", 0, 0);
                effect.create();
                effect.setPos(effectPos);
                effect.setScale(nw4r::math::VEC3(scale, scale, scale));
                effect.update();
                mIsObstacleHit[i] = true;
            }
        }
    }

    // Apply the pushes to the obstacles
    for (int i = 0; i < OBSTACLE_MAX; i++) {
        if (mpObstacleMgr->obstacles[i].active) {
            RPBowRigidApplyDeltas(&mpObstacleMgr->obstacles[i].body);
        }
    }

    // Set up the ball's contacts: field_00 is the bounce, field_04 and field_08
    // are the static and the kinetic friction, field_18 is the depth, and
    // field_1C is the spin around the normal that a step takes away
    ThrowPosState_A contacts[HIT_MAX + 1];
    bool isGutter = false;
    bool isOnBoards = false;
    f32 staticFriction;
    f32 kineticFriction;
    if (pThrow->isDropped) {
        GetFriction(pData, &staticFriction, &kineticFriction, -150.0f);
    } else {
        f32 z = pBall->GetPos().z;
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

        if (isObstacleTouched) {
            contacts[i].field_1C = 0.001f;
        }

        if (hits[i].type == RPBowLaneHit::EType_Gutter) {
            isGutter = true;
        }
        if (hits[i].type == RPBowLaneHit::EType_Boards &&
            hits[i].pos.y < 0.01f) {
            isOnBoards = true;
        }

        if (!pThrow->isBackWallSoundPlayed &&
            hits[i].type == RPBowLaneHit::EType_BackWall) {
            f32 volume = (-pBall->GetVec1C().z - pData->backWallMinSpeed) /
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
        if (pBall->GetPos().x - laneXOffset < -4.25f ||
            pBall->GetPos().x - laneXOffset > 4.25f) {
            reinterpret_cast<f32&>(contacts[i].field_00) = 0.0f;
        }

        if (hits[i].type == RPBowLaneHit::EType_Obstacle) {
            reinterpret_cast<f32&>(contacts[i].field_00) = bounce[i - first];
            contacts[i].field_04 = obstacleFriction;
            contacts[i].field_08 = obstacleFriction;
            contacts[i].field_1C = obstacleSpinFriction;
            isObstacleTouched = true;
        }

        // Behind the pins
        if (pBall->GetPos().z < pData->laneEndZ) {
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

    // Slow down a dropped ball
    if (pThrow->isDropped) {
        nw4r::math::VEC3 vel = pBall->GetVec1C();
        vel.x *= 0.98f;
        vel.z *= 0.98f;
        pBall->SetVec1C(RPBowVector(vel));
    }

    // Move the ball away from the player while the sweeper is out. This never
    // happens here, because the pin setter does not update on this lane.
    if (setterAnimation.sweeperDistance > 0.0f) {
        pBall->SetPos(BALL_POS +
                      RPBowVector(nw4r::math::VEC3(0.0f, 0.0f, -0.03f)));
    }

    // After the back wall, one more contact keeps the ball behind the lane
    if (pThrow->isBackWallHit) {
        f32 z = -pBall->GetPos().z;
        f32 wall = -pData->returnWallZ;
        f32 depth = wall + BALL_VIEW->radius - z;
        if (depth > 0.0f) {
            contacts[num] = pThrow->contact;
            SetContactPlane(&contacts[num], nw4r::math::VEC3(0.0f, 0.0f, -1.0f),
                            depth);
            contacts[num].field_04 = 0.0f;
            contacts[num].field_08 = 0.0f;
            reinterpret_cast<f32&>(contacts[num].field_00) = 0.0f;
            num++;
        }
    }

    if (num != 0) {
        if (pBall->GetPos().z < pData->laneEndZ) {
            BALL_VIEW->spin = BALL_VIEW->spin * 0.95f;
        }

        // Solve the contacts, and add the result to the ball
        ballHistory->addContacts(contacts, num);

        EGG::Vector3f response[3];
        pBall->Collide(
            num, reinterpret_cast<RPSportsUtlModelRigidContact*>(contacts),
            response, NULL, 1);

        f32 volume;
        f32 velY = pBall->GetVec1C().y;
        pBall->SetPos(BALL_POS + response[0]);
        pBall->SetVec1C(BALL_VEL + response[1]);
        BALL_VIEW->spin = BALL_VIEW->spin + response[2];

        // Keep a ball that rolls forward above the minimum speed
        if (RPBowLaneIsMinSpeedZone(this, &pBall->GetPos(), pData) &&
            !pThrow->isDropped && pBall->GetVec1C().z < 0.0f &&
            pThrow->stopTimer == 0) {
            f32 speed = nw4r::math::VEC3Len(&pBall->GetVec1C());
            if (0.0f != speed && speed < pData->ballMinSpeed) {
                nw4r::math::VEC3 dir;
                nw4r::math::VEC3Normalize(&dir, &pBall->GetVec1C());
                pBall->SetVec1C(RPBowVector(dir * pData->ballMinSpeed));
            }
        }

        if (pBall->GetPos().z > pData->laneEndZ) {
            volume = (-velY - pData->ballFallMinSpeed) /
                     (pData->ballFallMaxSpeed - pData->ballFallMinSpeed);
            if (volume > 0.0f) {
                // The ball fell onto something
                if (pBall->GetPos().y > 0.1f + GetBallRadius(BALL_VIEW)) {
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
                                 &pBall->GetPos().x,
                                 0.5f * pData->laneWidth +
                                     0.8f * GetBallRadius(BALL_VIEW)) ||
                             pBall->GetPos().z > 0.0f) &&
                            isOnBoards) {
                            RPSysEffect effect("Bow_lane01", 0, 0);
                            effect.create();
                            effect.setPos(nw4r::math::VEC3(
                                pBall->GetPos().x,
                                pBall->GetPos().y - GetBallRadius(BALL_VIEW),
                                pBall->GetPos().z));
                            effect.update();
                        }
                    }
                }
            } else {
                // The ball rolls. Below this height it is in the gutter.
                volume = nw4r::math::VEC3Len(&pBall->GetVec1C()) /
                         pData->rollMaxSpeed;
                if (pBall->GetPos().y < 0.7f) {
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
 * @brief Does nothing: the sweeper does not push the pins on this lane
 */
void RPBowLaneChallenge::CollidePinWithSweeper(PinPhysicsBody*,
                                               nw4r::math::MTX34*) {}

/**
 * @brief Runs one frame for a pin that is not on the lane's list
 *
 * RPBowSequenceChallenge saves the pins at the end of a throw and lets them
 * move on with this. The pin collides with the lane, but not with other pins.
 * It stops far behind or far below the lane.
 *
 * @param pLane Lane to collide with
 * @param pBody The saved pin. Only its state changes
 * @return Pose of the pin after the frame
 */
extern "C" nw4r::math::MTX34 RPBowLaneChallengeStepPin(RPBowLane* pLane,
                                                       PhysicsBody* pBody) {
    BowlingPhysicsData* pData = &gBowlingPhysicsData;
    PinPhysicsBody pin;

    ConstructPin(&pin, pData);
    pin.PinPhysicsBody::Reset();
    pin.restMtx = GetBodyMtx(*pBody);
    *reinterpret_cast<s32*>(&pin.hasLeftBoards) = 1; // RPBowPinHitState::isHit
    pin.state.linearDamping = pData->pinLinearDamping;
    f32 angular = pData->pinAngularDamping;
    f32 radius = pData->pinInteractionRadius;
    f32 response = pData->pinAngularResponse;
    pin.state.angularDamping = angular;
    pin.state.interactionRadius = radius;
    pin.state.angularResponseScale = response;
    pin.state = pBody->state;

    if (pBody->state.position.z > -210.0f &&
        pBody->state.position.y > -10.0f) {
        for (int i = 0; i < 4; i++) {
            RPBowPinStep(&pin, 1.0f);
            nw4r::math::MTX34 mtx = GetBodyMtx(pin);
            nw4r::math::MTX34 restMtx = pin.restMtx;
            nw4r::math::MTX34 invMtx;
            PSMTXInverse(mtx, invMtx);
            pLane->MovePin(&pin, pData);
            pLane->CollidePinWithLane(&pin, pData, NULL, &mtx, &restMtx,
                                      &invMtx, false);
            RPBowRigidApplyDeltas(&pin);
        }
    }

    pBody->state = pin.state;
    return GetBodyMtx(*pBody);
}

extern "C" void RPBowLaneChallengeDebugDraw(RPBowLaneChallenge* pLane) {
    pLane->DebugDraw();
    fn_80340304(pLane->mpObstacleMgr);
}
