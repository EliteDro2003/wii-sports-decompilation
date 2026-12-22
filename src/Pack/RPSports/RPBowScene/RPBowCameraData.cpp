#include <Pack/RPSports/RPBowScene/RPBowCameraData.h>
#include <Pack/RPSports/RPBowScene/RPBowCamera.h>

#include <cmath>
#include <cstdio>
#include <cstring>

extern "C" void fn_801C38B8(char* pBuffer, int a, int b, float x, float y,
                            float scale);
extern "C" void StartFade__18RPSportsWipeText3DFUciRC8_GXColor(void* pFader, int a, int b, const GXColor* pColor);

struct UnkSceneObj {
    u8 _00[0x6C];
    void* pFader; // at 0x6C
};
extern "C" UnkSceneObj* lbl_804BF730;

/**
 * @brief Blends the position and angles of two nodes into a third
 */
static inline void interpolateNode(CameraAnimNode* pNode,
                                   const CameraAnimNode* pFirst,
                                   const CameraAnimNode* pLast, f32 t) {
    pNode->startPosX = pFirst->startPosX + t * (pLast->startPosX - pFirst->startPosX);
    pNode->startPosY = pFirst->startPosY + t * (pLast->startPosY - pFirst->startPosY);
    pNode->startPosZ = pFirst->startPosZ + t * (pLast->startPosZ - pFirst->startPosZ);
    pNode->endPosX = pFirst->endPosX + t * (pLast->endPosX - pFirst->endPosX);
    pNode->endPosY = pFirst->endPosY + t * (pLast->endPosY - pFirst->endPosY);
    pNode->endPosZ = pFirst->endPosZ + t * (pLast->endPosZ - pFirst->endPosZ);
    pNode->startPitch = pFirst->startPitch + t * (pLast->startPitch - pFirst->startPitch);
    pNode->startYaw = pFirst->startYaw + t * (pLast->startYaw - pFirst->startYaw);
    pNode->endPitch = pFirst->endPitch + t * (pLast->endPitch - pFirst->endPitch);
    pNode->endYaw = pFirst->endYaw + t * (pLast->endYaw - pFirst->endYaw);
}

/**
 * @brief Fills the table of camera animations
 */
void RPBowCameraData::setupCameraNodes() {
    std::memset(nodes, 0, sizeof(nodes));

    CameraAnimNode* pNode = &nodes[0];
    std::strcpy(pNode->name, "IDLE");
    pNode->fov = 45.0f;
    pNode->easeStart = 0.0f;
    pNode->easeEnd = 1.0f;
    pNode->durationFrames = 60.0f;

    pNode = &nodes[1];
    *pNode = nodes[0];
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

    pNode = &nodes[2];
    *pNode = nodes[0];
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

    pNode = &nodes[3];
    *pNode = nodes[0];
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

    pNode = &nodes[4];
    *pNode = nodes[0];
    std::strcpy(pNode->name, "THROWSTART");
    pNode->fov = 39.0f;
    pNode->flags = 1;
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

    pNode = &nodes[5];
    *pNode = nodes[0];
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

    pNode = &nodes[6];
    *pNode = nodes[5];
    std::strcpy(pNode->name, "TRIAL_NEXTSTAGEINFO");
    pNode->nextNodeIdx = 5;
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

    pNode = &nodes[7];
    *pNode = nodes[0];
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

    pNode = &nodes[8];
    *pNode = nodes[7];
    std::strcpy(pNode->name, "GATE_NEXTSTATEINFO");
    pNode->nextNodeIdx = 7;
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

    pNode = &nodes[9];
    *pNode = nodes[0];
    std::strcpy(pNode->name, "RESULT");
    pNode->nextNodeIdx = 10;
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

    pNode = &nodes[10];
    *pNode = nodes[0];
    std::strcpy(pNode->name, "RESULT_1");
    pNode->nextNodeIdx = 11;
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

    pNode = &nodes[11];
    *pNode = nodes[0];
    std::strcpy(pNode->name, "RESULT_2");
    pNode->nextNodeIdx = 9;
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

    pNode = &nodes[12];
    *pNode = nodes[0];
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

    pNode = &nodes[21];
    *pNode = nodes[0];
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

    for (int i = 1; i < 9; i++) {
        pNode = &nodes[i + 12];
        f32 t = i / 9.0f;
        *pNode = nodes[12];
        std::sprintf(pNode->name, "100PIN_STAGEINFO[%d]", i);
        interpolateNode(pNode, &nodes[12], &nodes[21], t);
    }


    pNode = &nodes[22];
    *pNode = nodes[0];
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

    pNode = &nodes[31];
    *pNode = nodes[0];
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

    for (int i = 1; i < 9; i++) {
        pNode = &nodes[i + 22];
        f32 t = i / 9.0f;
        *pNode = nodes[22];
        std::sprintf(pNode->name, "100PIN_REPLAY1[%d]", i);
        interpolateNode(pNode, &nodes[22], &nodes[31], t);
    }


    pNode = &nodes[32];
    *pNode = nodes[0];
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

    pNode = &nodes[41];
    *pNode = nodes[0];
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

    for (int i = 1; i < 9; i++) {
        pNode = &nodes[i + 32];
        f32 t = i / 9.0f;
        *pNode = nodes[32];
        std::sprintf(pNode->name, "100PIN_REPLAY2[%d]", i);
        interpolateNode(pNode, &nodes[32], &nodes[41], t);
    }

    // Move the views closer for each later stage
    for (int i = 10; i < 22; i++) {
        pNode = &nodes[i];
        int n = (i - 12) % 10;
        pNode->startPosZ += 3.0f * -n - 3.12f;
        pNode->endPosZ += 3.0f * -n - 3.12f;
    }

    for (int i = 0; i < 10; i++) {
        nodes[i + 42] = nodes[i + 12];
        std::sprintf(nodes[i + 42].name, "100PIN_REPLAY3[%d]", i);
    }

    nodes[42].startPosX = 0.0f;
    nodes[42].startPosY = 10.0f;
    nodes[42].startPosZ = -173.0f;
    nodes[42].startPitch = -32.0f;
    nodes[42].startYaw = 0.0f;

    nodes[51].startPosX = 0.0f;
    nodes[51].startPosY = 32.0f;
    nodes[51].startPosZ = -160.0f;
    nodes[51].startPitch = -40.0f;
    nodes[51].startYaw = 0.0f;

    for (int i = 0; i < 10; i++) {
        pNode = &nodes[i + 42];
        pNode->endPosX = pNode->startPosX;
        pNode->endPosY = pNode->startPosY;
        pNode->endPosZ = pNode->startPosZ;
        pNode->endPitch = pNode->startPitch;
        pNode->endYaw = pNode->startYaw;
    }

    for (int i = 1; i < 9; i++) {
        pNode = &nodes[i + 42];
        f32 t = i / 9.0f;
        *pNode = nodes[42];
        interpolateNode(pNode, &nodes[42], &nodes[51], t);
    }
}

/**
 * @brief Computes each animation's easing normalization factor
 */
void RPBowCameraData::initCameraAnimations() {
    CameraAnimNode* pNode = nodes;

    for (int i = 0; i < 52; i++, pNode++) {
        f32 sum = 0.0f;

        for (f32 t = sum; t <= 1.0f; t += 0.01f) {
            f32 ease = pNode->easeStart + t * (pNode->easeEnd - pNode->easeStart);
            f32 rate = (f32)std::sin(3.14159f * ease) *
                       (f32)std::sin(3.14159f * ease);
            rate = 0.01f * rate;
            sum += rate;
        }

        pNode->normalizationFactor = 1.0f / sum;
    }
}

/**
 * @brief Starts a camera animation
 */
void RPBowCameraData::setCameraAnimationNode(s32 nodeIndex) {
    std::memset(&timeState, 0, sizeof(CameraTimeState));
    currentNodeIdx = nodeIndex;
}

/**
 * @brief Resets the controller to the first animation
 */
void RPBowCameraData::resetCameraController() {
    std::memset(&timeState, 0, sizeof(CameraTimeState));
    currentNodeIdx = 0;
    initCameraAnimations();
}

/**
 * @brief Tells whether the current animation has finished
 */
bool RPBowCameraData::isCameraAnimFinished() {
    return timeState.linearTime >= 0.999f;
}

/**
 * @brief Advances the current camera animation by one frame
 */
void RPBowCameraData::updateCameraAnimation() {
    CameraAnimNode* pNode = &nodes[currentNodeIdx];
    CameraState* pState = &state;
    f32 prevTime = timeState.linearTime;
    f32 step = 1.0f / pNode->durationFrames;

    if (!pNode->flags && !timeState.isPaused) {
        timeState.linearTime = prevTime + step;
    }

    if (timeState.linearTime > 1.0f) {
        timeState.linearTime = 1.0f;
    }

    f32 ease = pNode->easeStart +
               timeState.linearTime * (pNode->easeEnd - pNode->easeStart);
    f32 delta = timeState.linearTime - prevTime;

    timeState.easedTime =
        delta * ((f32)std::sin(3.14159f * ease) *
                 (f32)std::sin(3.14159f * ease)) +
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
        if (pNode->nextNodeIdx - 9 <= 2) {
            GXColor color = {255, 255, 255, 255};
            StartFade__18RPSportsWipeText3DFUciRC8_GXColor(lbl_804BF730->pFader, 1, 0, &color);
        }

        setCameraAnimationNode(pNode->nextNodeIdx);
    }
}

/**
 * @brief Interpolates a node's position and angles into a camera pose
 */
void RPBowCameraData::calculateCameraPose(CameraState* pState,
                                                CameraAnimNode* pNode,
                                                f32 progress) {
    f32 startPitch = 3.14159f * (pNode->startPitch / 180.0f);
    f32 endPitch = 3.14159f * (pNode->endPitch / 180.0f);
    f32 startYaw = 3.14159f * (pNode->startYaw / 180.0f);
    f32 endYaw = 3.14159f * (pNode->endYaw / 180.0f);

    nw4r::math::VEC3 startPos(pNode->startPosX, pNode->startPosY,
                              pNode->startPosZ);
    nw4r::math::VEC3 endPos(pNode->endPosX, pNode->endPosY, pNode->endPosZ);
    pState->pos = startPos + (endPos - startPos) * progress;

    f32 yaw = progress * (endYaw - startYaw) + startYaw;
    f32 pitch = progress * (endPitch - startPitch) + startPitch;

    nw4r::math::VEC3 dir(std::sinf(pitch - 1.570795f) * std::sinf(yaw),
                         std::cosf(pitch - 1.570795f),
                         std::sinf(pitch - 1.570795f) * std::cosf(yaw));

    pState->target = pState->pos + dir;
    pState->target += pNode->posOffset;
    pState->pos += pNode->posOffset;

    pState->up = nw4r::math::VEC3(0.0f, 1.0f, 0.0f);
    pState->fov = pNode->fov;
    pState->projType = 2;
}

/**
 * @brief Prints the current animation's name and progress to the screen
 */
void RPBowCameraData::debugPrintCameraInfo() {
    char buffer[256];
    CameraAnimNode* pNode = &nodes[currentNodeIdx];

    std::sprintf(buffer, "カメラ名:%s", pNode->name);
    fn_801C38B8(buffer, -1, 0, 40.0f, 50.0f, 1.0f);

    std::sprintf(buffer, "レート:%3.2f", timeState.linearTime);
    fn_801C38B8(buffer, -1, 0, 40.0f, 70.0f, 1.0f);

    std::sprintf(buffer, "最終レート:%3.2f",
                 timeState.easedTime * pNode->normalizationFactor);
    fn_801C38B8(buffer, -1, 0, 40.0f, 90.0f, 1.0f);

    std::sprintf(buffer, "レートスケール:%3.2f",
                 1.0f / pNode->normalizationFactor);
    fn_801C38B8(buffer, -1, 0, 40.0f, 110.0f, 0.8f);
}
