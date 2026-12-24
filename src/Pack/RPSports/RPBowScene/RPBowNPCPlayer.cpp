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
    movementState = new RPBowNPCMove();
    field_0x28 = 0.0f;
}

/**
 * @brief Stores the NPC's lane and seat
 * @details The first NPC on lane 1 starts with flag_51 set.
 */
void RPBowNPCPlayer::initNpcContext(int laneIdx, int npcIdx) {
    movementState->initNpcMovementState(laneIdx, npcIdx);

    flag_51 = false;
    if (laneIdx == 1 && npcIdx == 0) {
        flag_51 = true;
    }

    this->laneIdx = laneIdx;
    this->npcIdx = npcIdx;
}

/**
 * @brief Gets the position of the NPC's seat
 */
nw4r::math::VEC3 updateNpcLane(const RPBowNPCPlayer* pContext) {
    return pContext->movementState->calculateLaneSeatCenter();
}

/**
 * @brief Creates bounding info for both NPC models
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
 * @brief Clears the NPC's action state
 */
void RPBowNPCPlayer::Reset() {
    std::memset(&actionState, 0, sizeof(NpcActionState));
    field_0x44 = 0;
    pos_0x10.z = 9999.0f;
}

// Cleared and set when an NPC state is reset
u8 lbl_804BF9D8;
u8 lbl_804BF9D9;

void RPBowIdleAnmReset(NpcIdleState* pIdleState, int param_2, int param_3);
NpcIdleStateSub* RPBowIdleAnmUpdate(NpcIdleState* pIdleState);
extern s32 gRPBowIdleAnmActionCount;

extern "C" {
BOOL fn_801C3490(nw4r::math::MTX34* pViewMtx, const nw4r::math::VEC3* pPos,
                 f32 radius);
void fn_801C37EC(RPGrpModel* pModel, int unk1, int unk2, GXColor* pColor);
}

/**
 * @brief Resets the NPC's action state and turns it to a random heading
 */
void RPBowNPCPlayer::fn_80334270() {
    std::memset(&actionState, 0, sizeof(NpcActionState));
    rot_0x1C.x = 0.0f;
    rot_0x1C.y = 40.0f * RPUtlRandom::getF32() + 180.0f - 20.0f;
    rot_0x1C.z = 0.0f;
    field_0x44 = 1;
    field_0x4C = -1;
    lbl_804BF9D8 = 0;
    RPBowIdleAnmReset(&subStruct, laneIdx + 1, npcIdx);
    lbl_804BF9D9 = 1;
}

/**
 * @brief Gets the matrix of the ball in the NPC's right hand. While the NPC is
 * idle, the ball is parked far away.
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
 * @brief Runs the NPC's state, then poses and draws its real and mirrored
 * models
 */
void RPBowNPCPlayer::Draw(nw4r::math::MTX34* pViewMtx) {
    if (!field_0x44) {
        return;
    }

    actionState.triggerTransition = false;
    if (actionState.stateFrameCounter < 0) {
        actionState.stateFrameCounter = 0;
    }

    nw4r::math::VEC3 oldPos = pos_0x10;
    f32 target = rot_0x1C.y;
    f32 sway = 0.0f;
    f32 speed = 0.1f;
    int isHappy = 0;

    switch (actionState.npcState) {
    case NPC_STATE_IDLE: {
        if (actionState.stateFrameCounter == 0) {
            StartAnm(6, 60.0f, true);
            subStruct.sub.field_0x2C = true;
            subStruct.sub.unk_0x8 = gRPBowIdleAnmActionCount;
        }

        NpcIdleStateSub* pSub = RPBowIdleAnmUpdate(&subStruct);
        pos_0x10 = movementState->CalcWalkOutPos(0.0f, actionState.targetZPos,
                                                 &isHoldingBall, NULL) +
                   pSub->pos;
        target = pSub->targetRotation;
        speed = pSub->rotationSpeed;
        break;
    }

    case NPC_STATE_WALK_TO_APPROACH_AREA: {
        if (actionState.stateFrameCounter == 0) {
            StartAnm(7, 30.0f);
        }

        f32 ratio;
        pos_0x10 = movementState->CalcWalkOutPos(actionState.stateFrameCounter,
                                                 actionState.targetZPos,
                                                 &isHoldingBall, &ratio);
        if (movementState->isMovementComplete) {
            actionState.triggerTransition = true;
            StartAnm(1, 30.0f);
        } else if (isHoldingBall) {
            StartAnm(0, 30.0f);
        }

        sway = 360.0f * std::sinf(3.14159f * (0.5f * ratio));
        if (!isRightHanded) {
            sway *= -1.0f;
        }

        if (actionState.triggerTransition) {
            target = 180.0f;
        } else {
            nw4r::math::VEC3 move = pos_0x10 - oldPos;
            if ((f32)std::fabs(move.x) > 0.0f ||
                (f32)std::fabs(move.z) > 0.0f) {
                target = 180.0f * std::atan2f(move.x, move.z) / 3.14159f;
            }
        }
        break;
    }

    case NPC_STATE_BOWL: {
        if (actionState.stateFrameCounter == 0) {
            StartAnm(2, 10.0f);
            pos_0x10.z = 24.0f;
            actionState.field_0x3A =
                static_cast<u32>(8.0f * RPUtlRandom::getF32()) + 110;
        }
        if (actionState.stateFrameCounter == 210) {
            StartAnm(3, 0.0f);
            pos_0x10.z = 4.049999f;
        }
        if (actionState.stateFrameCounter > 210) {
            actionState.triggerTransition = true;
        }
        if (actionState.stateFrameCounter == actionState.field_0x3A) {
            actionState.triggerThrow = true;
            isHoldingBall = false;
        }
        target = 180.0f;
        break;
    }

    case NPC_STATE_WALK_TO_BALL_RETURN: {
        if (actionState.stateFrameCounter == 0) {
            StartAnm(4, 30.0f);
            movementState->setNpcReturnStartPos(pos_0x10);
        }
        if (actionState.stateFrameCounter == 55) {
            StartAnm(5, 10.0f);
        }

        if (actionState.stateFrameCounter >= 65) {
            if (actionState.stateFrameCounter == 65) {
                for (int i = 0; i < 2; i++) {
                    f32 frame =
                        mpKokeshi[i]->GetBodyModel()->GetModelAnm()->GetFrame(
                            RPGrpModelAnm::Anm_Chr, 5);
                    mpKokeshi[i]->GetBodyModel()->GetModelAnm()->Start(
                        RPGrpModelAnm::Anm_Chr, 7, frame);
                }
                rot_0x1C.y += 180.0f;
            }

            pos_0x10 = movementState->CalcWalkPos(
                actionState.stateFrameCounter - 65, actionState.targetZPos,
                &isHoldingBall);
            if (movementState->isMovementComplete) {
                actionState.triggerTransition = true;
                StartAnm(1, 30.0f);
            } else if (actionState.stateFrameCounter > 185) {
                StartAnm(0, 30.0f);
            }

            if (actionState.triggerTransition) {
                target = 180.0f;
            } else {
                nw4r::math::VEC3 move = pos_0x10 - oldPos;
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
        int walkFrame = 65;
        if (flag_A5) {
            walkFrame = 131;
        }

        if (actionState.stateFrameCounter == 0) {
            StartAnm(4, 30.0f);
            movementState->setNpcReturnStartPos(pos_0x10);
        }
        if (actionState.stateFrameCounter == 55 && flag_A5) {
            StartAnm(8, 30.0f);
        }
        if (flag_A5 && actionState.stateFrameCounter > 55) {
            isHappy = 1;
        }
        if (actionState.stateFrameCounter == walkFrame - 10) {
            StartAnm(5, 10.0f);
        }

        if (actionState.stateFrameCounter >= walkFrame) {
            if (actionState.stateFrameCounter == walkFrame) {
                for (int i = 0; i < 2; i++) {
                    f32 frame =
                        mpKokeshi[i]->GetBodyModel()->GetModelAnm()->GetFrame(
                            RPGrpModelAnm::Anm_Chr, 5);
                    mpKokeshi[i]->GetBodyModel()->GetModelAnm()->Start(
                        RPGrpModelAnm::Anm_Chr, 7, frame);
                }
                rot_0x1C.y -= 180.0f;
            }

            pos_0x10 = movementState->CalcReturnPos(
                actionState.stateFrameCounter - walkFrame);
            if (movementState->isMovementComplete) {
                actionState.triggerTransition = true;
                actionState.npcState = NPC_STATE_IDLE;
                actionState.stateFrameCounter = -1;
            }
            nw4r::math::VEC3 move = pos_0x10 - oldPos;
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

    if ((f32)std::fabs(target - rot_0x1C.y) >
        (f32)std::fabs(360.0f + target - rot_0x1C.y)) {
        target += 360.0f;
    }
    if ((f32)std::fabs(target - rot_0x1C.y) >
        (f32)std::fabs(target - 360.0f - rot_0x1C.y)) {
        target -= 360.0f;
    }
    rot_0x1C.y = speed * (target - rot_0x1C.y) + rot_0x1C.y;

    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34Identity(&mtx);
    nw4r::math::MTX34Trans(&mtx, &pos_0x10, &mtx);

    nw4r::math::MTX34 rotMtx;
    nw4r::math::MTX34RotXYZDeg(&rotMtx, rot_0x1C.x, rot_0x1C.y + sway,
                               rot_0x1C.z);
    nw4r::math::MTX34Mult(&mtx, &mtx, &rotMtx);

    nw4r::math::VEC3 scale(0.7f, 0.7f, 0.7f);
    nw4r::math::MTX34 mirrorMtx = mtx;
    mirrorMtx._10 *= -1.0f;
    mirrorMtx._11 *= -1.0f;
    mirrorMtx._12 *= -1.0f;
    mirrorMtx._13 *= -1.0f;

    RPSysKokeshiManager::ChangeExpression(
        mpKokeshi[0]->GetHeadModel(),
        static_cast<RFLExpression>(isHappy ? 1 : 0));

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

        if (actionState.npcState == NPC_STATE_IDLE && !lbl_804BF9D8) {
            continue;
        }

        mpKokeshi[i]->GetBodyModel()->Calc();

        mpKokeshi[i]->GetHeadJointMtx(
            reinterpret_cast<EGG::Matrix34f*>(&headMtx));
        mpKokeshi[i]->GetLeftHandJointMtx(
            reinterpret_cast<EGG::Matrix34f*>(&leftHandMtx));
        mpKokeshi[i]->GetRightHandJointMtx(
            reinterpret_cast<EGG::Matrix34f*>(&rightHandMtx));

        if (i == 0 && pos_0x10.z < 47.0f) {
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
            f32 fade = 0.6667f * (pos_0x10.z - 45.5f);
            if (fade > 1.0f) {
                fade = 1.0f;
            }
            if (fade < 0.0f) {
                fade = 0.0f;
            }

            color.a = static_cast<s8>(60.0f * (1.0f - fade));
            GXColor modelColor = color;
            fn_801C37EC(mpShadowModel, 0, 0, &modelColor);
        }

        if (!isRightHanded) {
            nw4r::math::MTX34 flipMtx(1.0f, 0.0f, 0.0f, 0.0f,
                                      0.0f, 1.0f, 0.0f, 0.0f,
                                      0.0f, 0.0f, -1.0f, 0.0f);
            nw4r::math::MTX34Mult(&headMtx, &headMtx, &flipMtx);
            nw4r::math::MTX34Mult(&leftHandMtx, &leftHandMtx, &flipMtx);
            nw4r::math::MTX34Mult(&rightHandMtx, &rightHandMtx, &flipMtx);
        }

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

        if (i == 1 && !lbl_804BF9D9 && pos_0x10.z > 55.0f) {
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
            if (field_0x4C == 2 && j == 0) {
                isThrowing = true;
            }
            if (fn_801C3490(pViewMtx, &rSphere.center,
                            rSphere.r * (isThrowing ? 3.0f : 1.0f))) {
                pModel->Entry();
            }
        }
    }
}

/**
 * @brief Shows or hides the NPC's models
 */
void RPBowNPCPlayer::SetVisible(bool visible) {
    mpKokeshi[0]->GetBodyModel()->SetVisible(visible);
    mpKokeshi[0]->GetHeadModel()->SetVisible(visible);
    mpKokeshi[0]->GetLeftHandModel()->SetVisible(visible);
    mpKokeshi[0]->GetRightHandModel()->SetVisible(visible);
}

/**
 * @brief Sets the draw group of the NPC's models
 */
void RPBowNPCPlayer::SetDrawGroup(u8 group) {
    mpKokeshi[0]->GetBodyModel()->SetDrawGroup(group);
    mpKokeshi[0]->GetHeadModel()->SetDrawGroup(group);
    mpKokeshi[0]->GetLeftHandModel()->SetDrawGroup(group);
    mpKokeshi[0]->GetRightHandModel()->SetDrawGroup(group);
}

void RPBowNPCPlayer::Update() {
    movementState->fn_80346568();
}
