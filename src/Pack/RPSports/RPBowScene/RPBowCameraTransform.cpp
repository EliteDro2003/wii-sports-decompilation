#include <Pack/RPSports/RPBowScene/bowling.h>

#include <cstring>

// TODO: Only the small methods are decompiled.

/**
 * @brief Resets the camera to its idle state
 */
void RPBowCameraTransform::ResetCameraTransform() {
    projection->field_0x18 = 1.0f;
    cameraController->ResetCameraController();
    std::memset(&ctSub, 0, sizeof(CameraTransformSub));
    state = BOWLING_CAMERA_STATE_NULL;
    animFinished = false;
}

/**
 * @brief Gets the second blend scale while the player is bowling
 */
float RPBowCameraTransform::fn_8031B3C0() {
    if (state == BOWLING_CAMERA_STATE_ADJUSTING_SHOT ||
        state == BOWLING_CAMERA_STATE_THROWING) {
        return ctSub.unk_0x98 * (-unk_0x290 * ctSub.unk_0x38 + unk_0x290);
    }

    return 1.0f;
}

/**
 * @brief Gets the first blend scale while the player is bowling
 */
float RPBowCameraTransform::fn_8031B388() {
    if (state == BOWLING_CAMERA_STATE_ADJUSTING_SHOT ||
        state == BOWLING_CAMERA_STATE_THROWING) {
        return ctSub.unk_0x98 *
               ((1.0f - unk_0x294) * ctSub.unk_0x38 + unk_0x294);
    }

    return 1.0f;
}
