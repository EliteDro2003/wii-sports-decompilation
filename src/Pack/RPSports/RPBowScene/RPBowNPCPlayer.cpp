#include <Pack/RPSports/RPBowScene/RPBowNPCPlayer.h>
#include <Pack/RPSports/RPBowScene/RPBowNPCMove.h>

#include <Pack/RPKernel.h>
#include <Pack/RPUtility.h>

#include <cmath>
#include <cstring>

RPBowNPCPlayer::~RPBowNPCPlayer() {}

RPBowNPCMove::~RPBowNPCMove() {}

/**
 * @brief Stores the NPC's two models and creates its movement state
 */
void RPBowNPCPlayer::initNpcInstance(RPSysKokeshi* realKokeshi,
                                     RPSysKokeshi* reflectionKokeshi) {
    mpKokeshi[0] = realKokeshi;
    mpKokeshi[1] = reflectionKokeshi;
    pMove = new RPBowNPCMove();
    field_0x28 = 0.0f;
}

/**
 * @brief Sets the NPC's lane and seat
 */
void RPBowNPCPlayer::initNpcContext(int laneIdx, int npcIdx) {
    pMove->initNpcMovementState(laneIdx, npcIdx);

    flag_51 = false;
    if (laneIdx == 1 && npcIdx == 0) {
        flag_51 = true;
    }

    this->laneIdx = laneIdx;
    this->npcIdx = npcIdx;
}

/**
 * @brief Gets the center of the three seats of the NPC's lane
 *
 * RPBowNPC plays the sounds of the lane from there.
 */
nw4r::math::VEC3 GetNpcSeatCenter(const RPBowNPCPlayer* pContext) {
    return pContext->pMove->calculateLaneSeatCenter();
}

/**
 * @brief Creates the bounding spheres that Draw tests, and sets the shadow
 */
void RPBowNPCPlayer::initNpcBoundingBoxes(void* pShadowModel) {
    for (int i = 0; i < 2; i++) {
        mpKokeshi[i]->GetBodyModel()->CreateBoundingInfo(1);
        mpKokeshi[i]->GetHeadModel()->CreateBoundingInfo(1);
        mpKokeshi[i]->GetLeftHandModel()->CreateBoundingInfo(1);
        mpKokeshi[i]->GetRightHandModel()->CreateBoundingInfo(1);
    }

    mpShadowModel = static_cast<RPGrpModel*>(pShadowModel);
}

/**
 * @brief Turns the NPC off and puts it out of view
 */
void RPBowNPCPlayer::Reset() {
    std::memset(&actionState, 0, sizeof(NpcActionState));
    isActive = 0;
    pos.z = 9999.0f;
}

// Draw the NPCs at the seats. RPBowSequenceStandard turns it on for the views
// that show them.
u8 gBowNpcIdleVisible;

// Draw the reflections of the NPCs behind Z 55, where the two back seats of
// each lane are. RPBowSequenceStandard turns it off on the result screens.
u8 gBowNpcBackReflection;

// These are in RPBowIdleAnm
void RPBowIdleAnmReset(NpcIdleState* pIdleState, int group, int index);
NpcIdleStateSub* RPBowIdleAnmUpdate(NpcIdleState* pIdleState);
extern s32 gRPBowIdleAnmActionCount;

// These two are in RPUtlDraw, which declares them with other types.
extern "C" {
// Tests whether a sphere is in view
BOOL RPUtlDrawIsInView(nw4r::math::MTX34* pViewMtx,
                       const nw4r::math::VEC3* pPos, f32 radius);

// Sets a color of a material
void RPUtlDrawSetMatColor(RPGrpModel* pModel, int material, int color,
                          GXColor* pColor);
}

// Z where a throw starts and ends. The animation covers the way between them,
// so the position jumps when it is over.
#define NPC_THROW_START_Z 24.0f
#define NPC_THROW_END_Z 4.049999f

// Frames of the states in which the NPC turns around and walks away
enum {
    NPC_TURN_END_FRAME = 55,    // The turn is over
    NPC_TURN_WALK_FRAME = 65,   // The walk starts
    NPC_HAPPY_WALK_FRAME = 131, // The same, when the NPC celebrates first
};

/**
 * @brief Turns the NPC on: idle, with a random heading of 160 to 200 degrees
 */
void RPBowNPCPlayer::Activate() {
    std::memset(&actionState, 0, sizeof(NpcActionState));
    rot.x = 0.0f;
    rot.y = 40.0f * RPUtlRandom::getF32() + 180.0f - 20.0f;
    rot.z = 0.0f;
    isActive = 1;
    currentAnm = NPC_ANM_NONE;
    gBowNpcIdleVisible = 0;
    RPBowIdleAnmReset(&idleState, laneIdx + 1, npcIdx);
    gBowNpcBackReflection = 1;
}

/**
 * @brief Gets the pose of the ball in the NPC's right hand
 *
 * While the NPC is idle, the ball is far out of view.
 */
void CalculateNpcBallTransform(nw4r::math::MTX34* pOutMtx,
                               const RPBowNPCPlayer* pContext) {
    if (pContext->actionState.npcState == NPC_STATE_IDLE) {
        nw4r::math::MTX34 parked(1.0f, 0.0f, 0.0f, 0.0f,
                                 0.0f, 1.0f, 0.0f, 0.0f,
                                 0.0f, 0.0f, 1.0f, 9999.0f);
        *pOutMtx = parked;
        return;
    }

    EGG::Matrix34f handMtx;
    pContext->mpKokeshi[0]->GetRightHandJointMtx(&handMtx);

    nw4r::math::VEC3 trans(0.0f, -1.2f, 0.6f);
    nw4r::math::VEC3 rot(0.0f, 90.0f, 180.0f);

    nw4r::math::MTX34 rotMtx;
    nw4r::math::MTX34RotXYZDeg(&rotMtx, rot.x, rot.y, rot.z);

    nw4r::math::MTX34 mtx;
    PSMTXIdentity(mtx);
    PSMTXTransApply(mtx, mtx, trans.x, trans.y, trans.z);
    PSMTXConcat(mtx, rotMtx, mtx);
    PSMTXConcat(handMtx, mtx, mtx);
    *pOutMtx = mtx;
}

/**
 * @brief Runs one frame of the NPC's state and draws the NPC
 *
 * Draws the Mii, its reflection in the floor, and a shadow in front of the
 * seats.
 *
 * @param pViewMtx Really the clipper of the camera (see RPUtlDraw), which skips
 * the parts that are not in view
 */
void RPBowNPCPlayer::Draw(nw4r::math::MTX34* pViewMtx) {
    if (!isActive) {
        return;
    }

    actionState.triggerTransition = false;
    if (actionState.stateFrameCounter < 0) {
        actionState.stateFrameCounter = 0;
    }

    nw4r::math::VEC3 oldPos = pos;
    f32 target = rot.y;
    f32 extraTurn = 0.0f;
    f32 speed = 0.1f;
    int isSmiling = 0;

    // Run the state: it sets the position, the heading (target) and how fast
    // the NPC turns to it (speed, the part of the way per frame)
    switch (actionState.npcState) {
    case NPC_STATE_IDLE: {
        if (actionState.stateFrameCounter == 0) {
            StartAnm(NPC_ANM_IDLE, 60.0f, true);

            // Look around first, and do not react to an earlier action
            idleState.sub.isLookRequested = true;
            idleState.sub.lastActionCount = gRPBowIdleAnmActionCount;
        }

        NpcIdleStateSub* pSub = RPBowIdleAnmUpdate(&idleState);
        pos = pMove->CalcWalkOutPos(0.0f, actionState.targetZPos,
                                    &isHoldingBall, NULL) +
              pSub->pos;
        target = pSub->targetRotation;
        speed = pSub->rotationSpeed;
        break;
    }

    case NPC_STATE_WALK_TO_APPROACH_AREA: {
        if (actionState.stateFrameCounter == 0) {
            StartAnm(NPC_ANM_WALK_NO_BALL, 30.0f);
        }

        f32 ratio;
        pos = pMove->CalcWalkOutPos(actionState.stateFrameCounter,
                                    actionState.targetZPos, &isHoldingBall,
                                    &ratio);
        if (pMove->isMovementComplete) {
            actionState.triggerTransition = true;
            StartAnm(NPC_ANM_WAIT, 30.0f);
        } else if (isHoldingBall) {
            StartAnm(NPC_ANM_WALK, 30.0f);
        }

        // Turn all the way around once while taking the ball
        extraTurn = 360.0f * std::sinf(3.14159f * (0.5f * ratio));
        if (!isRightHanded) {
            extraTurn *= -1.0f;
        }

        if (actionState.triggerTransition) {
            target = 180.0f;
        } else {
            nw4r::math::VEC3 move = pos - oldPos;
            if ((f32)std::fabs(move.x) > 0.0f ||
                (f32)std::fabs(move.z) > 0.0f) {
                target = 180.0f * std::atan2f(move.x, move.z) / 3.14159f;
            }
        }
        break;
    }

    case NPC_STATE_BOWL: {
        if (actionState.stateFrameCounter == 0) {
            StartAnm(NPC_ANM_THROW, 10.0f);
            pos.z = NPC_THROW_START_Z;
            actionState.throwFrame =
                static_cast<u32>(8.0f * RPUtlRandom::getF32()) + 110;
        }
        if (actionState.stateFrameCounter == 210) {
            StartAnm(NPC_ANM_WATCH, 0.0f);
            pos.z = NPC_THROW_END_Z;
        }
        if (actionState.stateFrameCounter > 210) {
            actionState.triggerTransition = true;
        }
        if (actionState.stateFrameCounter == actionState.throwFrame) {
            actionState.triggerThrow = true;
            isHoldingBall = false;
        }
        target = 180.0f;
        break;
    }

    case NPC_STATE_WALK_TO_BALL_RETURN: {
        if (actionState.stateFrameCounter == 0) {
            StartAnm(NPC_ANM_TURN, 30.0f);
            pMove->setNpcReturnStartPos(pos);
        }
        if (actionState.stateFrameCounter == NPC_TURN_END_FRAME) {
            StartAnm(NPC_ANM_RETURN, 10.0f);
        }

        if (actionState.stateFrameCounter >= NPC_TURN_WALK_FRAME) {
            // Go on with the normal walk at the same frame. The turn was in the
            // animation until now, so turn the model instead.
            if (actionState.stateFrameCounter == NPC_TURN_WALK_FRAME) {
                for (int i = 0; i < 2; i++) {
                    f32 frame =
                        mpKokeshi[i]->GetBodyModel()->GetModelAnm()->GetFrame(
                            RPGrpModelAnm::Anm_Chr, NPC_ANM_RETURN);
                    mpKokeshi[i]->GetBodyModel()->GetModelAnm()->Start(
                        RPGrpModelAnm::Anm_Chr, NPC_ANM_WALK_NO_BALL, frame);
                }
                rot.y += 180.0f;
            }

            pos = pMove->CalcWalkPos(
                actionState.stateFrameCounter - NPC_TURN_WALK_FRAME,
                actionState.targetZPos, &isHoldingBall);
            if (pMove->isMovementComplete) {
                actionState.triggerTransition = true;
                StartAnm(NPC_ANM_WAIT, 30.0f);
            } else if (actionState.stateFrameCounter > 185) {
                StartAnm(NPC_ANM_WALK, 30.0f);
            }

            if (actionState.triggerTransition) {
                target = 180.0f;
            } else {
                nw4r::math::VEC3 move = pos - oldPos;
                if ((f32)std::fabs(move.x) > 0.0f ||
                    (f32)std::fabs(move.z) > 0.0f) {
                    target = 180.0f * std::atan2f(move.x, move.z) / 3.14159f;
                }
            }
            if (actionState.stateFrameCounter < 185) {
                speed = 0.01f;
            }
        }
        break;
    }

    case NPC_STATE_WALK_BACK_TO_SEAT: {
        // A happy NPC celebrates between the turn and the walk
        int walkFrame = NPC_TURN_WALK_FRAME;
        if (isHappy) {
            walkFrame = NPC_HAPPY_WALK_FRAME;
        }

        if (actionState.stateFrameCounter == 0) {
            StartAnm(NPC_ANM_TURN, 30.0f);
            pMove->setNpcReturnStartPos(pos);
        }
        if (actionState.stateFrameCounter == NPC_TURN_END_FRAME && isHappy) {
            StartAnm(NPC_ANM_HAPPY, 30.0f);
        }
        if (isHappy && actionState.stateFrameCounter > NPC_TURN_END_FRAME) {
            isSmiling = 1;
        }
        if (actionState.stateFrameCounter == walkFrame - 10) {
            StartAnm(NPC_ANM_RETURN, 10.0f);
        }

        if (actionState.stateFrameCounter >= walkFrame) {
            if (actionState.stateFrameCounter == walkFrame) {
                for (int i = 0; i < 2; i++) {
                    f32 frame =
                        mpKokeshi[i]->GetBodyModel()->GetModelAnm()->GetFrame(
                            RPGrpModelAnm::Anm_Chr, NPC_ANM_RETURN);
                    mpKokeshi[i]->GetBodyModel()->GetModelAnm()->Start(
                        RPGrpModelAnm::Anm_Chr, NPC_ANM_WALK_NO_BALL, frame);
                }
                rot.y -= 180.0f;
            }

            pos = pMove->CalcReturnPos(actionState.stateFrameCounter -
                                       walkFrame);
            if (pMove->isMovementComplete) {
                actionState.triggerTransition = true;
                actionState.npcState = NPC_STATE_IDLE;
                actionState.stateFrameCounter = -1;
            }
            nw4r::math::VEC3 move = pos - oldPos;
            if ((f32)std::fabs(move.x) > 0.0f ||
                (f32)std::fabs(move.z) > 0.0f) {
                target = 180.0f * std::atan2f(move.x, move.z) / 3.14159f;
            }
        }
        if (actionState.stateFrameCounter < walkFrame + 120) {
            speed = 0.01f;
        }
        break;
    }
    }

    actionState.stateFrameCounter++;

    // Turn the short way to the new heading
    if ((f32)std::fabs(target - rot.y) >
        (f32)std::fabs(360.0f + target - rot.y)) {
        target += 360.0f;
    }
    if ((f32)std::fabs(target - rot.y) >
        (f32)std::fabs(target - 360.0f - rot.y)) {
        target -= 360.0f;
    }
    rot.y = speed * (target - rot.y) + rot.y;

    // Pose of the body, and the same upside down for the reflection
    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34Identity(&mtx);
    nw4r::math::MTX34Trans(&mtx, &pos, &mtx);

    nw4r::math::MTX34 rotMtx;
    nw4r::math::MTX34RotXYZDeg(&rotMtx, rot.x, rot.y + extraTurn, rot.z);
    nw4r::math::MTX34Mult(&mtx, &mtx, &rotMtx);

    nw4r::math::VEC3 scale(0.7f, 0.7f, 0.7f);
    nw4r::math::MTX34 mirrorMtx = mtx;
    mirrorMtx._10 *= -1.0f;
    mirrorMtx._11 *= -1.0f;
    mirrorMtx._12 *= -1.0f;
    mirrorMtx._13 *= -1.0f;

    RPSysKokeshiManager::ChangeExpression(
        mpKokeshi[0]->GetHeadModel(),
        static_cast<RFLExpression>(isSmiling ? RFLExp_Smile : RFLExp_Normal));

    for (int i = 0; i < 2; i++) {
        nw4r::math::MTX34 leftHandMtx;
        nw4r::math::MTX34 rightHandMtx;
        nw4r::math::MTX34 headMtx;

        if (mpKokeshi[i]->GetBodyModel()->GetScnObj() != NULL) {
            mpKokeshi[i]->GetBodyModel()->GetScnObj()->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL, i == 0 ? &mtx : &mirrorMtx);
        }
        mpKokeshi[i]->GetBodyModel()->SetBaseScale(scale);
        mpKokeshi[i]->GetBodyModel()->UpdateFrame();

        if (actionState.npcState == NPC_STATE_IDLE && !gBowNpcIdleVisible) {
            continue;
        }

        mpKokeshi[i]->GetBodyModel()->Calc();

        mpKokeshi[i]->GetHeadJointMtx(
            reinterpret_cast<EGG::Matrix34f*>(&headMtx));
        mpKokeshi[i]->GetLeftHandJointMtx(
            reinterpret_cast<EGG::Matrix34f*>(&leftHandMtx));
        mpKokeshi[i]->GetRightHandJointMtx(
            reinterpret_cast<EGG::Matrix34f*>(&rightHandMtx));

        // The shadow lies between the head and the hands, and fades out toward
        // the seats
        if (i == 0 && pos.z < 47.0f) {
            nw4r::math::MTX34 shadowMtx = mtx;
            shadowMtx._03 = 0.5f * headMtx._03 + 0.25f * leftHandMtx._03 +
                            0.25f * rightHandMtx._03;
            shadowMtx._13 = 0.01f;
            shadowMtx._23 = 0.5f * headMtx._23 + 0.25f * leftHandMtx._23 +
                            0.25f * rightHandMtx._23;

            if (mpShadowModel->GetScnObj() != NULL) {
                mpShadowModel->GetScnObj()->SetMtx(
                    nw4r::g3d::ScnObj::MTX_LOCAL, &shadowMtx);
            }
            mpShadowModel->SetBaseScale(scale);
            mpShadowModel->UpdateFrame();
            mpShadowModel->Calc();
            mpShadowModel->Entry();

            GXColor color;
            color.r = color.g = color.b = 0;
            f32 fade = 0.6667f * (pos.z - 45.5f);
            if (fade > 1.0f) {
                fade = 1.0f;
            }
            if (fade < 0.0f) {
                fade = 0.0f;
            }

            color.a = static_cast<s8>(60.0f * (1.0f - fade));
            GXColor modelColor = color;
            RPUtlDrawSetMatColor(mpShadowModel, 0, 0, &modelColor);
        }

        // The body of a left-handed Mii is mirrored, so mirror its other parts
        if (!isRightHanded) {
            nw4r::math::MTX34 flipMtx(1.0f, 0.0f, 0.0f, 0.0f,
                                      0.0f, 1.0f, 0.0f, 0.0f,
                                      0.0f, 0.0f, -1.0f, 0.0f);
            nw4r::math::MTX34Mult(&headMtx, &headMtx, &flipMtx);
            nw4r::math::MTX34Mult(&leftHandMtx, &leftHandMtx, &flipMtx);
            nw4r::math::MTX34Mult(&rightHandMtx, &rightHandMtx, &flipMtx);
        }

        // Mirror the head of the reflection
        if (i != 0) {
            nw4r::math::MTX34 flipMtx(-1.0f, 0.0f, 0.0f, 0.0f,
                                      0.0f, 1.0f, 0.0f, 0.0f,
                                      0.0f, 0.0f, 1.0f, 0.0f);
            nw4r::math::MTX34Mult(&headMtx, &headMtx, &flipMtx);
        }

        if (mpKokeshi[i]->GetHeadModel()->GetScnObj() != NULL) {
            mpKokeshi[i]->GetHeadModel()->GetScnObj()->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL, &headMtx);
        }
        mpKokeshi[i]->GetHeadModel()->SetBaseScale(scale);
        mpKokeshi[i]->GetHeadModel()->UpdateFrame();
        mpKokeshi[i]->GetHeadModel()->Calc();

        if (mpKokeshi[i]->GetLeftHandModel()->GetScnObj() != NULL) {
            mpKokeshi[i]->GetLeftHandModel()->GetScnObj()->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL, &leftHandMtx);
        }
        mpKokeshi[i]->GetLeftHandModel()->SetBaseScale(scale);
        mpKokeshi[i]->GetLeftHandModel()->UpdateFrame();
        mpKokeshi[i]->GetLeftHandModel()->Calc();

        if (mpKokeshi[i]->GetRightHandModel()->GetScnObj() != NULL) {
            mpKokeshi[i]->GetRightHandModel()->GetScnObj()->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL, &rightHandMtx);
        }
        mpKokeshi[i]->GetRightHandModel()->SetBaseScale(scale);
        mpKokeshi[i]->GetRightHandModel()->UpdateFrame();
        mpKokeshi[i]->GetRightHandModel()->Calc();

        // Draw the parts that are in view
        if (i == 1 && !gBowNpcBackReflection && pos.z > 55.0f) {
            continue;
        }

        for (int j = 0; j < 4; j++) {
            RPGrpModel* pModel;
            if (j == 0) {
                pModel = mpKokeshi[i]->GetBodyModel();
            }
            if (j == 1) {
                pModel = mpKokeshi[i]->GetHeadModel();
            }
            if (j == 2) {
                pModel = mpKokeshi[i]->GetLeftHandModel();
            }
            if (j == 3) {
                pModel = mpKokeshi[i]->GetRightHandModel();
            }
            const EGG::ModelBoundingInfo::SphereShape& rSphere =
                pModel->GetBoundingInfo()->getShapeSphere();
            // The throw moves the body far out of its sphere
            bool isThrowing = false;
            if (currentAnm == NPC_ANM_THROW && j == 0) {
                isThrowing = true;
            }
            if (RPUtlDrawIsInView(pViewMtx, &rSphere.center,
                                  rSphere.r * (isThrowing ? 3.0f : 1.0f))) {
                pModel->Entry();
            }
        }
    }
}

/**
 * @brief Shows or hides the Mii, but not its reflection
 */
void RPBowNPCPlayer::SetVisible(bool visible) {
    mpKokeshi[0]->GetBodyModel()->SetVisible(visible);
    mpKokeshi[0]->GetHeadModel()->SetVisible(visible);
    mpKokeshi[0]->GetLeftHandModel()->SetVisible(visible);
    mpKokeshi[0]->GetRightHandModel()->SetVisible(visible);
}

/**
 * @brief Sets the draw group of the Mii, but not of its reflection
 */
void RPBowNPCPlayer::SetDrawGroup(u8 group) {
    mpKokeshi[0]->GetBodyModel()->SetDrawGroup(group);
    mpKokeshi[0]->GetHeadModel()->SetDrawGroup(group);
    mpKokeshi[0]->GetLeftHandModel()->SetDrawGroup(group);
    mpKokeshi[0]->GetRightHandModel()->SetDrawGroup(group);
}

void RPBowNPCPlayer::Update() {
    pMove->fn_80346568();
}
