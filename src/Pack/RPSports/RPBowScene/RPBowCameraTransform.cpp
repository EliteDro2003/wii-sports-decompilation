#include <Pack/RPSports/RPBowScene/bowling.h>

#include <cstring>
#include <egg/gfxe/eggFrustum.h>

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

/**
 * @brief Moves the camera to one of three preset views of the lane and sets a
 * 45-degree field of view
 */
extern "C" void fn_80319C98(RPBowCameraTransform* pCamera, int preset) {
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3 target;

    if (preset == 0) {
        target = nw4r::math::VEC3(-2.27784f, 4.42f, -183.574f);
        pos = nw4r::math::VEC3(-6.03312f, 7.19999f, -179.143f);
    }

    if (preset == 1) {
        target = nw4r::math::VEC3(0.0f, 4.42f, -191.9f);
        pos = nw4r::math::VEC3(0.0f, 8.08f, -197.2f);
    }

    if (preset == 2) {
        target = nw4r::math::VEC3(0.0f, 1.47f, -178.1f);
        pos = nw4r::math::VEC3(0.0f, 1.69f, -174.7f);
    }

    pCamera->SetPosition(
        pos + nw4r::math::VEC3(pCamera->ctSub.offsetX, 0.0f, 0.0f));
    pCamera->SetTarget(
        target + nw4r::math::VEC3(pCamera->ctSub.offsetX, 0.0f, 0.0f));

    pCamera->SetUp(nw4r::math::VEC3(0.0f, 1.0f, 0.0f));

    // The projection is the scene's EGG frustum
    reinterpret_cast<EGG::Frustum*>(pCamera->projection)->SetFovy(45.0f);
}
