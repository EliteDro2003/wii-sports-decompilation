#include <Pack/RPSports/RPBowScene/RPBowCameraData.h>
#include <Pack/RPSports/RPBowScene/RPBowCamera.h>

#include <cmath>
#include <cstdio>
#include <cstring>

// NOTE: This file shares its string pool with RPBow_80348858 (the camera
// animation table setup), so the two are one source file. That function is
// not decompiled yet, so this unit cannot link on its own.

extern "C" void fn_801C38B8(char* pBuffer, int a, int b, float x, float y,
                            float scale);
extern "C" void StartFade__18RPSportsWipeText3DFUciRC8_GXColor(void* pFader, int a, int b, const GXColor* pColor);

struct UnkSceneObj {
    u8 _00[0x6C];
    void* pFader; // at 0x6C
};
extern "C" UnkSceneObj* lbl_804BF730;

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

    nw4r::math::VEC3 startPos(pNode->startPos.x, pNode->startPos.y,
                              pNode->startPos.z);
    nw4r::math::VEC3 endPos(pNode->endPos.x, pNode->endPos.y, pNode->endPos.z);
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
