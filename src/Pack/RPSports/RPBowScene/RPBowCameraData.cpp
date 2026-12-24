#include <Pack/RPSports/RPBowScene/RPBowCameraData.h>
#include <Pack/RPSports/RPBowScene/RPBowCamera.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>

#include <cmath>
#include <cstdio>
#include <cstring>

// Draws a line of debug text
extern "C" void fn_801C38B8(f32 x, f32 y, const char* pText, u32 color,
                            BOOL shadow, f32 scale);

/**
 * @brief Blends the positions and angles of two nodes into a third
 *
 * @param t 0 for the first node, 1 for the last
 */
static inline void interpolateNode(CameraAnimNode* pNode,
                                   const CameraAnimNode* pFirst,
                                   const CameraAnimNode* pLast, f32 t) {
    pNode->startPosX =
        pFirst->startPosX + t * (pLast->startPosX - pFirst->startPosX);
    pNode->startPosY =
        pFirst->startPosY + t * (pLast->startPosY - pFirst->startPosY);
    pNode->startPosZ =
        pFirst->startPosZ + t * (pLast->startPosZ - pFirst->startPosZ);
    pNode->endPosX =
        pFirst->endPosX + t * (pLast->endPosX - pFirst->endPosX);
    pNode->endPosY =
        pFirst->endPosY + t * (pLast->endPosY - pFirst->endPosY);
    pNode->endPosZ =
        pFirst->endPosZ + t * (pLast->endPosZ - pFirst->endPosZ);
    pNode->startPitch =
        pFirst->startPitch + t * (pLast->startPitch - pFirst->startPitch);
    pNode->startYaw =
        pFirst->startYaw + t * (pLast->startYaw - pFirst->startYaw);
    pNode->endPitch =
        pFirst->endPitch + t * (pLast->endPitch - pFirst->endPitch);
    pNode->endYaw =
        pFirst->endYaw + t * (pLast->endYaw - pFirst->endYaw);
}

/**
 * @brief Prints the current animation's name and progress to the screen
 *
 * The lines are the camera name, the rate, the final rate and the rate scale.
 */
void RPBowCameraData::debugPrintCameraInfo() {
    char buffer[256];
    CameraAnimNode* pNode = &nodes[currentNodeIdx];

    std::sprintf(buffer, "カメラ名:%s", pNode->name);
    fn_801C38B8(40.0f, 50.0f, buffer, -1, 0, 1.0f);

    std::sprintf(buffer, "レート:%3.2f", timeState.linearTime);
    fn_801C38B8(40.0f, 70.0f, buffer, -1, 0, 1.0f);

    std::sprintf(buffer, "最終レート:%3.2f",
                 timeState.easedTime * pNode->normalizationFactor);
    fn_801C38B8(40.0f, 90.0f, buffer, -1, 0, 1.0f);

    std::sprintf(buffer, "レートスケール:%3.2f",
                 1.0f / pNode->normalizationFactor);
    fn_801C38B8(40.0f, 110.0f, buffer, -1, 0, 0.8f);
}

/**
 * @brief Gets the camera pose at a point of an animation
 *
 * @param progress 0 for the start of the move, 1 for its end
 */
void RPBowCameraData::calculateCameraPose(CameraState* pState,
                                          const CameraAnimNode* pNode,
                                          f32 progress) {
    f32 startPitch = 3.14159f * (pNode->startPitch / 180.0f);
    f32 startYaw = 3.14159f * (pNode->startYaw / 180.0f);
    f32 endPitch = 3.14159f * (pNode->endPitch / 180.0f);
    f32 endYaw = 3.14159f * (pNode->endYaw / 180.0f);

    nw4r::math::VEC3 startPos(pNode->startPosX, pNode->startPosY,
                              pNode->startPosZ);
    nw4r::math::VEC3 endPos(pNode->endPosX, pNode->endPosY, pNode->endPosZ);
    pState->pos = startPos + (endPos - startPos) * progress;

    f32 pitch = progress * (endPitch - startPitch) + startPitch;
    f32 yaw = progress * (endYaw - startYaw) + startYaw;

    // The quarter turn makes a pitch of 0 look straight ahead
    nw4r::math::VEC3 dir(std::sinf(pitch - 1.570795f) * std::sinf(yaw),
                         std::cosf(pitch - 1.570795f),
                         std::sinf(pitch - 1.570795f) * std::cosf(yaw));

    pState->target = pState->pos + dir;
    pState->up = nw4r::math::VEC3(0.0f, 1.0f, 0.0f);
    pState->fov = pNode->fov;
    pState->projType = RPGrpCamera::ECameraType_LookAt;
    pState->pos += pNode->posOffset;
    pState->target += pNode->posOffset;
}

/**
 * @brief Advances the current camera animation by one frame
 *
 * Starts the next animation when this one ends and has a next one. The end
 * demo also fades at each change of view.
 */
void RPBowCameraData::updateCameraAnimation() {
    CameraAnimNode* pNode = &nodes[currentNodeIdx];
    CameraState* pState = &state;
    f32 prevTime = timeState.linearTime;
    f32 step = 1.0f / pNode->durationFrames;

    if (!pNode->isStill && !timeState.isPaused) {
        timeState.linearTime = prevTime + step;
    }

    if (timeState.linearTime > 1.0f) {
        timeState.linearTime = 1.0f;
    }

    // Add this frame's part of the speed curve
    f32 ease = pNode->easeStart +
               timeState.linearTime * (pNode->easeEnd - pNode->easeStart);
    f32 delta = timeState.linearTime - prevTime;

    timeState.easedTime =
        delta * (std::sinf(3.14159f * ease) * std::sinf(3.14159f * ease)) +
        timeState.easedTime;

    if (timeState.easedTime > 1.0f) {
        timeState.easedTime = 1.0f;
    }

    switch (pNode->animType) {
    case 0:
        calculateCameraPose(pState, pNode,
                            timeState.easedTime * pNode->normalizationFactor);
        break;
    }

    if (pNode->nextNodeIdx != 0 && timeState.linearTime + step >= 1.0f) {
        if (pNode->nextNodeIdx - ENode_Result <= ENode_Result2 - ENode_Result) {
            GXColor color = {255, 255, 255, 255};
            RPSportsBaseScene::GetInstance()->GetWipeText3D()->StartFade(
                1, 0, color);
        }

        startNode(pNode->nextNodeIdx);
    }
}

/**
 * @brief Tells whether the current animation has finished
 */
bool RPBowCameraData::isCameraAnimFinished() {
    return timeState.linearTime >= 0.999f;
}

/**
 * @brief Computes the normalization factor of every animation
 *
 * Sums the speed curve in steps of 0.01. The frames of an animation use other
 * steps, so its last pose is close to the end pose, but not exactly there.
 */
void RPBowCameraData::initCameraAnimations() {
    CameraAnimNode* pNode = nodes;

    for (int i = 0; i < ENode_Max; i++, pNode++) {
        f32 step = 0.01f;
        f32 sum = 0.0f;

        for (f32 t = 0.0f; t <= 1.0f; t += step) {
            f32 ease =
                pNode->easeStart + t * (pNode->easeEnd - pNode->easeStart);
            f32 rate = step * (std::sinf(3.14159f * ease) *
                               std::sinf(3.14159f * ease));
            sum += rate;
        }

        pNode->normalizationFactor = 1.0f / sum;
    }
}

/**
 * @brief Starts a camera animation
 */
void RPBowCameraData::setCameraAnimationNode(s32 nodeIndex) {
    startNode(nodeIndex);
}

/**
 * @brief Resets the controller to the first animation
 */
void RPBowCameraData::resetCameraController() {
    startNode(ENode_Idle);
    initCameraAnimations();
}

/**
 * @brief Fills the table of camera animations
 *
 * The other animations start as a copy, most of them of IDLE. The 100PIN
 * animations are set for the first and the last stage of Power Throws. The
 * stages between them are a blend.
 */
void RPBowCameraData::setupCameraNodes() {
    std::memset(nodes, 0, sizeof(nodes));

    CameraAnimNode* pNode = &nodes[ENode_Idle];
    std::strcpy(pNode->name, "IDLE");
    pNode->fov = 45.0f;
    pNode->easeStart = 0.0f;
    pNode->easeEnd = 1.0f;
    pNode->durationFrames = 60.0f;

    pNode = &nodes[ENode_Opening1];
    *pNode = nodes[ENode_Idle];
    std::strcpy(pNode->name, "OPENING_1");
    pNode->fov = 40.0f;
    pNode->easeStart = 0.5f;
    pNode->easeEnd = 0.5f;
    pNode->durationFrames = 360.0f;
    pNode->startPosX = -5.0f;
    pNode->startPosY = 4.0f;
    pNode->startPosZ = -145.0f;
    pNode->endPosX = 5.0f;
    pNode->endPosY = 4.0f;
    pNode->endPosZ = -145.0f;
    pNode->startPitch = -7.0f;
    pNode->startYaw = -0.0f;
    pNode->endPitch = -7.0f;
    pNode->endYaw = -0.0f;

    pNode = &nodes[ENode_Opening2];
    *pNode = nodes[ENode_Idle];
    std::strcpy(pNode->name, "OPENING_2");
    pNode->fov = 45.0f;
    pNode->easeStart = 0.5f;
    pNode->easeEnd = 0.5f;
    pNode->durationFrames = 360.0f;
    pNode->startPosX = -15.0f;
    pNode->startPosY = 2.0f;
    pNode->startPosZ = -150.0f;
    pNode->endPosX = -15.0f;
    pNode->endPosY = 4.0f;
    pNode->endPosZ = -150.0f;
    pNode->startPitch = -5.0f;
    pNode->startYaw = -27.0f;
    pNode->endPitch = -5.0f;
    pNode->endYaw = -27.0f;

    pNode = &nodes[ENode_Opening3];
    *pNode = nodes[ENode_Idle];
    std::strcpy(pNode->name, "OPENING_3");
    pNode->fov = 40.0f;
    pNode->easeStart = 0.5f;
    pNode->easeEnd = 0.5f;
    pNode->durationFrames = 360.0f;
    pNode->startPosX = -10.0f;
    pNode->startPosY = 26.6f;
    pNode->startPosZ = 93.0f;
    pNode->endPosX = 10.0f;
    pNode->endPosY = 26.0f;
    pNode->endPosZ = 93.0f;
    pNode->startPitch = -30.0f;
    pNode->startYaw = 0.0f;
    pNode->endPitch = -30.0f;
    pNode->endYaw = -0.0f;

    pNode = &nodes[ENode_ThrowStart];
    *pNode = nodes[ENode_Idle];
    std::strcpy(pNode->name, "THROWSTART");
    pNode->fov = 39.0f;
    pNode->isStill = true;
    pNode->startPosX = 5.5f;
    pNode->startPosY = 4.2f;
    pNode->startPosZ = 1.0f;
    pNode->endPosX = 0.0f;
    pNode->endPosY = 0.0f;
    pNode->endPosZ = 0.0f;
    pNode->startPitch = 3.0f;
    pNode->startYaw = 165.0f;
    pNode->endPitch = 0.0f;
    pNode->endYaw = 0.0f;

    pNode = &nodes[ENode_TrialStageInfo];
    *pNode = nodes[ENode_Idle];
    std::strcpy(pNode->name, "TRIAL_STAGEINFO");
    pNode->fov = 40.0f;
    pNode->easeStart = 0.5f;
    pNode->easeEnd = 1.0f;
    pNode->durationFrames = 240.0f;
    pNode->startPosX = 0.0f;
    pNode->startPosY = 2.0f;
    pNode->startPosZ = -173.0f;
    pNode->endPosX = 0.0f;
    pNode->endPosY = 3.0f;
    pNode->endPosZ = -165.0f;
    pNode->startPitch = 3.0f;
    pNode->startYaw = 0.0f;
    pNode->endPitch = 0.0f;
    pNode->endYaw = 0.0f;

    pNode = &nodes[ENode_TrialNextStageInfo];
    *pNode = nodes[ENode_TrialStageInfo];
    std::strcpy(pNode->name, "TRIAL_NEXTSTAGEINFO");
    pNode->nextNodeIdx = ENode_TrialStageInfo;
    pNode->easeStart = 0.5f;
    pNode->easeEnd = 0.9f;
    pNode->durationFrames = 90.0f;
    pNode->startPosX = -18.0f;
    pNode->startPosY = 2.0f;
    pNode->startPosZ = -173.0f;
    pNode->endPosX = 0.37f;
    pNode->endPosY = 2.0f;
    pNode->endPosZ = -173.0f;
    pNode->startPitch = 3.0f;
    pNode->startYaw = 0.0f;
    pNode->endPitch = 3.0f;
    pNode->endYaw = 0.0f;

    pNode = &nodes[ENode_GateStageInfo];
    *pNode = nodes[ENode_Idle];
    std::strcpy(pNode->name, "GATE_STATEINFO");
    pNode->fov = 35.0f;
    pNode->easeStart = 0.5f;
    pNode->easeEnd = 1.0f;
    pNode->durationFrames = 90.0f;
    pNode->startPosX = 0.0f;
    pNode->startPosY = 20.0f;
    pNode->startPosZ = -25.0f;
    pNode->endPosX = 0.0f;
    pNode->endPosY = 20.0f;
    pNode->endPosZ = 32.0f;
    pNode->startPitch = -20.0f;
    pNode->startYaw = 0.0f;
    pNode->endPitch = -20.0f;
    pNode->endYaw = 0.0f;

    pNode = &nodes[ENode_GateNextStageInfo];
    *pNode = nodes[ENode_GateStageInfo];
    std::strcpy(pNode->name, "GATE_NEXTSTATEINFO");
    pNode->nextNodeIdx = ENode_GateStageInfo;
    pNode->easeStart = 0.5f;
    pNode->easeEnd = 0.8f;
    pNode->durationFrames = 80.0f;
    pNode->startPosX = -18.0f;
    pNode->startPosY = 20.0f;
    pNode->startPosZ = -25.0f;
    pNode->endPosX = 0.37f;
    pNode->endPosY = 20.0f;
    pNode->endPosZ = -25.0f;
    pNode->startPitch = -20.0f;
    pNode->startYaw = 0.0f;
    pNode->endPitch = -20.0f;
    pNode->endYaw = 0.0f;

    pNode = &nodes[ENode_Result];
    *pNode = nodes[ENode_Idle];
    std::strcpy(pNode->name, "RESULT");
    pNode->nextNodeIdx = ENode_Result1;
    pNode->fov = 45.0f;
    pNode->easeStart = 0.5f;
    pNode->easeEnd = 0.5f;
    pNode->durationFrames = 400.0f;
    pNode->startPosX = -10.0f;
    pNode->startPosY = 9.0f;
    pNode->startPosZ = -120.0f;
    pNode->endPosX = 10.0f;
    pNode->endPosY = 9.0f;
    pNode->endPosZ = -120.0f;
    pNode->startPitch = -10.0f;
    pNode->startYaw = 28.0f;
    pNode->endPitch = -10.0f;
    pNode->endYaw = 28.0f;

    pNode = &nodes[ENode_Result1];
    *pNode = nodes[ENode_Idle];
    std::strcpy(pNode->name, "RESULT_1");
    pNode->nextNodeIdx = ENode_Result2;
    pNode->fov = 35.0f;
    pNode->easeStart = 0.4f;
    pNode->easeEnd = 0.6f;
    pNode->durationFrames = 600.0f;
    pNode->startPosX = -61.0f;
    pNode->startPosY = 23.0f;
    pNode->startPosZ = 20.0f;
    pNode->endPosX = -30.0f;
    pNode->endPosY = 34.0f;
    pNode->endPosZ = 13.0f;
    pNode->startPitch = -23.0f;
    pNode->startYaw = 225.5f;
    pNode->endPitch = -30.0f;
    pNode->endYaw = 213.0f;

    pNode = &nodes[ENode_Result2];
    *pNode = nodes[ENode_Idle];
    std::strcpy(pNode->name, "RESULT_2");
    pNode->nextNodeIdx = ENode_Result;
    pNode->fov = 47.0f;
    pNode->easeStart = 0.5f;
    pNode->easeEnd = 0.7f;
    pNode->durationFrames = 420.0f;
    pNode->startPosX = 0.0f;
    pNode->startPosY = 3.0f;
    pNode->startPosZ = 10.0f;
    pNode->endPosX = 0.0f;
    pNode->endPosY = 3.0f;
    pNode->endPosZ = -130.0f;
    pNode->startPitch = -9.0f;
    pNode->startYaw = 0.0f;
    pNode->endPitch = -9.0f;
    pNode->endYaw = -0.0f;

    pNode = &nodes[ENode_100PinStageInfo];
    *pNode = nodes[ENode_Idle];
    std::strcpy(pNode->name, "100PIN_STAGEINFO[0]");
    pNode->fov = 35.0f;
    pNode->easeStart = 0.0f;
    pNode->easeEnd = 1.0f;
    pNode->durationFrames = 240.0f;
    pNode->startPosX = 0.0f;
    pNode->startPosY = 8.0f;
    pNode->startPosZ = -178.0f;
    pNode->endPosX = 0.0f;
    pNode->endPosY = 15.0f;
    pNode->endPosZ = -172.0f;
    pNode->startPitch = -45.0f;
    pNode->startYaw = 0.0f;
    pNode->endPitch = -50.0f;
    pNode->endYaw = 0.0f;

    pNode = &nodes[ENode_100PinStageInfo + STAGE_NUM - 1];
    *pNode = nodes[ENode_Idle];
    std::strcpy(pNode->name, "100PIN_STAGEINFO[9]");
    pNode->fov = 35.0f;
    pNode->easeStart = 0.0f;
    pNode->easeEnd = 1.0f;
    pNode->durationFrames = 240.0f;
    pNode->startPosX = 0.0f;
    pNode->startPosY = 8.0f;
    pNode->startPosZ = -170.0f;
    pNode->endPosX = 0.0f;
    pNode->endPosY = 37.0f;
    pNode->endPosZ = -135.0f;
    pNode->startPitch = -45.0f;
    pNode->startYaw = 0.0f;
    pNode->endPitch = -49.0f;
    pNode->endYaw = 0.0f;

    for (int i = 1; i < STAGE_NUM - 1; i++) {
        pNode = &nodes[ENode_100PinStageInfo + i];
        f32 t = i / 9.0f;
        *pNode = nodes[ENode_100PinStageInfo];
        std::sprintf(pNode->name, "100PIN_STAGEINFO[%d]", i);
        interpolateNode(pNode, &nodes[ENode_100PinStageInfo],
                        &nodes[ENode_100PinStageInfo + STAGE_NUM - 1], t);
    }

    pNode = &nodes[ENode_100PinReplay1];
    *pNode = nodes[ENode_Idle];
    std::strcpy(pNode->name, "100PIN_REPLAY1[0]");
    pNode->fov = 40.0f;
    pNode->easeStart = 0.5f;
    pNode->easeEnd = 0.5f;
    pNode->durationFrames = 120.0f;
    pNode->startPosX = -5.5f;
    pNode->startPosY = 14.0f;
    pNode->startPosZ = -172.0f;
    pNode->endPosX = 5.5f;
    pNode->endPosY = 14.0f;
    pNode->endPosZ = -172.0f;
    pNode->startPitch = -40.0f;
    pNode->startYaw = -20.0f;
    pNode->endPitch = -38.0f;
    pNode->endYaw = 20.0f;

    pNode = &nodes[ENode_100PinReplay1 + STAGE_NUM - 1];
    *pNode = nodes[ENode_Idle];
    std::strcpy(pNode->name, "100PIN_REPLAY1[9]");
    pNode->fov = 45.0f;
    pNode->easeStart = 0.5f;
    pNode->easeEnd = 0.5f;
    pNode->durationFrames = 120.0f;
    pNode->startPosX = -10.0f;
    pNode->startPosY = 18.0f;
    pNode->startPosZ = -170.0f;
    pNode->endPosX = 5.0f;
    pNode->endPosY = 18.0f;
    pNode->endPosZ = -180.0f;
    pNode->startPitch = -40.0f;
    pNode->startYaw = -20.0f;
    pNode->endPitch = -40.0f;
    pNode->endYaw = 14.0f;

    for (int i = 1; i < STAGE_NUM - 1; i++) {
        pNode = &nodes[ENode_100PinReplay1 + i];
        f32 t = i / 9.0f;
        *pNode = nodes[ENode_100PinReplay1];
        std::sprintf(pNode->name, "100PIN_REPLAY1[%d]", i);
        interpolateNode(pNode, &nodes[ENode_100PinReplay1],
                        &nodes[ENode_100PinReplay1 + STAGE_NUM - 1], t);
    }

    pNode = &nodes[ENode_100PinReplay2];
    *pNode = nodes[ENode_Idle];
    std::strcpy(pNode->name, "100PIN_REPLAY2[0]");
    pNode->fov = 45.0f;
    pNode->easeStart = 0.5f;
    pNode->easeEnd = 0.5f;
    pNode->durationFrames = 120.0f;
    pNode->startPosX = -7.0f;
    pNode->startPosY = 10.0f;
    pNode->startPosZ = -210.0f;
    pNode->endPosX = 7.0f;
    pNode->endPosY = 10.0f;
    pNode->endPosZ = -210.0f;
    pNode->startPitch = -33.0f;
    pNode->startYaw = 210.0f;
    pNode->endPitch = -33.0f;
    pNode->endYaw = 160.0f;

    pNode = &nodes[ENode_100PinReplay2 + STAGE_NUM - 1];
    *pNode = nodes[ENode_Idle];
    std::strcpy(pNode->name, "100PIN_REPLAY2[9]");
    pNode->fov = 45.0f;
    pNode->easeStart = 0.5f;
    pNode->easeEnd = 0.5f;
    pNode->durationFrames = 120.0f;
    pNode->startPosX = -20.0f;
    pNode->startPosY = 10.0f;
    pNode->startPosZ = -230.0f;
    pNode->endPosX = 12.0f;
    pNode->endPosY = 12.0f;
    pNode->endPosZ = -240.0f;
    pNode->startPitch = -30.0f;
    pNode->startYaw = 221.0f;
    pNode->endPitch = -28.0f;
    pNode->endYaw = 161.33f;

    for (int i = 1; i < STAGE_NUM - 1; i++) {
        pNode = &nodes[ENode_100PinReplay2 + i];
        f32 t = i / 9.0f;
        *pNode = nodes[ENode_100PinReplay2];
        std::sprintf(pNode->name, "100PIN_REPLAY2[%d]", i);
        interpolateNode(pNode, &nodes[ENode_100PinReplay2],
                        &nodes[ENode_100PinReplay2 + STAGE_NUM - 1], t);
    }

    // Move the stage views away from the player, further for each later stage.
    // The loop starts two nodes early, so RESULT_1 and RESULT_2 also move, by
    // 2.88 and -0.12. That looks like a mistake.
    for (int i = ENode_Result1; i < ENode_100PinReplay1; i++) {
        pNode = &nodes[i];
        int n = (i - ENode_100PinStageInfo) % STAGE_NUM;
        pNode->startPosZ += 3.0f * -n - 3.12f;
        pNode->endPosZ += 3.0f * -n - 3.12f;
    }

    // The last replay stands still. It has the length and the field of view of
    // the stage view.
    for (int i = 0; i < STAGE_NUM; i++) {
        nodes[ENode_100PinReplay3 + i] = nodes[ENode_100PinStageInfo + i];
        std::sprintf(nodes[ENode_100PinReplay3 + i].name, "100PIN_REPLAY3[%d]",
                     i);
    }

    nodes[ENode_100PinReplay3].startPosX = 0.0f;
    nodes[ENode_100PinReplay3].startPosY = 10.0f;
    nodes[ENode_100PinReplay3].startPosZ = -173.0f;
    nodes[ENode_100PinReplay3].startPitch = -32.0f;
    nodes[ENode_100PinReplay3].startYaw = 0.0f;

    nodes[ENode_100PinReplay3 + STAGE_NUM - 1].startPosX = 0.0f;
    nodes[ENode_100PinReplay3 + STAGE_NUM - 1].startPosY = 32.0f;
    nodes[ENode_100PinReplay3 + STAGE_NUM - 1].startPosZ = -160.0f;
    nodes[ENode_100PinReplay3 + STAGE_NUM - 1].startPitch = -40.0f;
    nodes[ENode_100PinReplay3 + STAGE_NUM - 1].startYaw = 0.0f;

    for (int i = 0; i < STAGE_NUM; i++) {
        pNode = &nodes[ENode_100PinReplay3 + i];
        pNode->endPosX = pNode->startPosX;
        pNode->endPosY = pNode->startPosY;
        pNode->endPosZ = pNode->startPosZ;
        pNode->endPitch = pNode->startPitch;
        pNode->endYaw = pNode->startYaw;
    }

    for (int i = 1; i < STAGE_NUM - 1; i++) {
        pNode = &nodes[ENode_100PinReplay3 + i];
        f32 t = i / 9.0f;
        *pNode = nodes[ENode_100PinReplay3];
        interpolateNode(pNode, &nodes[ENode_100PinReplay3],
                        &nodes[ENode_100PinReplay3 + STAGE_NUM - 1], t);
    }
}
