#include <Pack/RPSports/RPBowScene/RPBowCamera.h>
#include <Pack/RPSports/RPBowScene/RPBowCameraData.h>
#include <Pack/RPSports/RPBowScene/RPBowResourceManager.h>

#include <cmath>
#include <cstring>
#include <egg/gfxe/eggFrustum.h>

// NOTE: No official symbols exist for this unit. Names are guesses.

// What RPBowCameraCalcPlay shows
enum {
    PLAY_MODE_AIM,
    PLAY_MODE_THROW,
    PLAY_MODE_FAIL,
    PLAY_MODE_COAST
};

extern "C" {
void RPBowCameraSetReplayView(RPBowCamera* pCamera, int preset);
void RPBowCameraCalcSpinControlReplay(RPBowCamera* pCamera);
void RPBowCameraCalcPlay(RPBowCamera* pCamera, int mode);
}

/**
 * @brief The curves in the Bowling Excel file that move the camera
 * @details Most have one point per frame. The replay and follow curves run
 * along the lane instead, and the behind curve along the way of a ball that
 * rolls backwards.
 */
struct RPBowCameraCurves {
    // The pose that shows a ball behind the bowler
    struct Behind {
        f32 targetY;
        f32 posX; // from the ball, mirrored on one side of the lane
        f32 posY;
        f32 posZ;
    };
    // The change between the normal view and the zoomed view. A blend of less
    // than -0.5 marks the end of a curve.
    struct Zoom {
        f32 alphaOut;
        f32 alphaIn;
        f32 blendOut; // 0: normal view, 1: zoomed view
        f32 blendIn;
    };

    u8 _0000[0x2C4];
    f32 swingDistance[300];     // at 0x2C4
    f32 rollDistance[300];      // at 0x774
    nw4r::math::VEC3 fail[60];  // at 0xC24, x: up, y: back, z: turn to the ball
    Behind behind[30];          // at 0xEF4
    Zoom zoom[60];              // at 0x10D4
    f32 replayFov[200];         // at 0x1494
    u8 _17B4[0x1C6C - 0x17B4];
    f32 followX[300];           // at 0x1C6C
    nw4r::math::VEC3 shake[30]; // at 0x211C
    f32 followFov[300];         // at 0x2284
    f32 followY[300];           // at 0x2734
};

#define CURVES                                                                 \
    static_cast<RPBowCameraCurves*>(                                           \
        RPBowResourceManager::sInstance->pGlobalFile)

// The number of points on each curve.
// MATCH: They are arrays of one because the original reads them from memory.
// MWCC folds a plain constant.
extern const s32 CAMERA_SHAKE_NUM[] = {30};

/**
 * @brief Steps the animation of RPBowCameraData and copies its pose to the
 * camera
 */
void RPBowCamera::applyCameraAnimation() {
    cameraController->updateCameraAnimation();

    RPBowCameraData* pData = cameraController;

    SetCameraType(static_cast<ECameraType>(pData->state.projType));
    SetPosition(pData->state.pos + nw4r::math::VEC3(ctSub.offsetX, 0.0f, 0.0f));
    SetTarget(pData->state.target +
              nw4r::math::VEC3(ctSub.offsetX, 0.0f, 0.0f));
    SetUp(pData->state.up);
    reinterpret_cast<EGG::Frustum*>(projection)->SetFovy(pData->state.fov);

    animFinished = cameraController->isCameraAnimFinished();
    ctSub.isFacingPins = !(pData->state.target.z > pData->state.pos.z);
}

/**
 * @brief Gets the offset of the camera shake and steps it
 * @details A game mode starts the shake with a shakeFrame of 1. The curve
 * begins after shakeDelay frames. Past its end the offset is zero.
 */
nw4r::math::VEC3 RPBowCamera::calcShake() {
    nw4r::math::VEC3 shake(0.0f, 0.0f, 0.0f);

    if (ctSub.shakeFrame != 0) {
        f32 pos = params.shakeSpeed *
                  (ctSub.shakeFrame - params.shakeDelay);
        int i = pos;
        f32 t = pos - i;

        if (i >= 0 && i < CAMERA_SHAKE_NUM[0] - 1) {
            shake.x = t * (CURVES->shake[i + 1].x - CURVES->shake[i].x) +
                      CURVES->shake[i].x;
            shake.y = t * (CURVES->shake[i + 1].y - CURVES->shake[i].y) +
                      CURVES->shake[i].y;
            shake.z = t * (CURVES->shake[i + 1].z - CURVES->shake[i].z) +
                      CURVES->shake[i].z;
            shake *= params.shakeScale;
        }

        ctSub.shakeFrame++;
    }

    return shake;
}

/**
 * @brief Places the camera for a replay near the pins
 *
 * @param preset 0: from the front left, 1: from behind the pins, 2: from the
 * front, close to the lane
 */
extern "C" void RPBowCameraSetReplayView(RPBowCamera* pCamera, int preset) {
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

extern const s32 CAMERA_REPLAY_FOV_NUM[] = {200};

/**
 * @brief Follows the ball down the lane from a fixed place during the Spin
 * Control replay
 * @details The replayFov curve blends the field of view from fovStart to
 * fovEnd by the place of the ball on the lane.
 */
extern "C" void RPBowCameraCalcSpinControlReplay(RPBowCamera* pCamera) {
    if (pCamera->counter == 0) {
        pCamera->ctSub.unk_0xD4 = 10.0f;
        pCamera->ctSub.unk_0xC0 =
            pCamera->ctSub.ballPos.z + pCamera->ctSub.unk_0xD4;
    }

    f32 length = 182.6f;
    nw4r::math::VEC3 pos(0.0f, pCamera->params.posY, pCamera->params.posZ);
    nw4r::math::VEC3 target(0.0f, pCamera->params.targetY,
                            pCamera->ctSub.ballPos.z);
    f32 t = -pCamera->ctSub.ballPos.z / length;

    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }

    // Read the curve at the place of the ball on the lane
    t *= CAMERA_REPLAY_FOV_NUM[0] - 3;
    int i = t;
    f32 frac = t - i;
    f32 curve =
        frac * (CURVES->replayFov[i + 1] - CURVES->replayFov[i]) +
        CURVES->replayFov[i];

    pCamera->SetPosition(
        pos + nw4r::math::VEC3(pCamera->ctSub.offsetX, 0.0f, 0.0f));
    pCamera->SetTarget(
        target + nw4r::math::VEC3(pCamera->ctSub.offsetX, 0.0f, 0.0f));

    pCamera->SetUp(nw4r::math::VEC3(0.0f, 1.0f, 0.0f));

    reinterpret_cast<EGG::Frustum*>(pCamera->projection)->SetFovy(
        curve * (pCamera->params.fovEnd - pCamera->params.fovStart) +
        pCamera->params.fovStart);
}

extern const s32 CAMERA_ZOOM_NUM[] = {60};
extern const s32 CAMERA_SWING_DISTANCE_NUM[] = {300};
extern const s32 CAMERA_ROLL_DISTANCE_NUM[] = {300};
extern const s32 CAMERA_FAIL_NUM[] = {60};
extern const s32 CAMERA_FOLLOW_FOV_NUM[] = {300};
extern const s32 CAMERA_FOLLOW_NUM[] = {300};
extern const s32 CAMERA_BEHIND_NUM[] = {30};

// MATCH: The behind curve is read through a getter with a local and a const
// cast. It needs both to get the original registers. The other curves do not
// match with the getter.
static inline RPBowCameraCurves* GetCurves() {
    RPBowCameraCurves* pCurves = CURVES;
    return pCurves;
}

#define BEHIND(i)                                                              \
    (static_cast<const RPBowCameraCurves*>(GetCurves())->behind[i])

static inline f32 Lerp(f32 from, f32 to, f32 t) {
    return t * (to - from) + from;
}

/**
 * @brief Places the camera while the player bowls
 * @details The normal view looks down the lane from behind the bowler. It
 * moves forward during the swing and the roll, and its target and field of
 * view follow the ball. After a failed throw the camera looks at the ball
 * where it fell, or turns around when the ball went to the players behind.
 *
 * @param mode PLAY_MODE_AIM, PLAY_MODE_THROW, PLAY_MODE_FAIL or
 * PLAY_MODE_COAST
 */
extern "C" void RPBowCameraCalcPlay(RPBowCamera* pCamera, int mode) {
    const RPBowCamera* pConst = pCamera;
    CameraParams* pParams = &pCamera->params;
    nw4r::math::VEC3 lastPos = pCamera->GetPosition();
    nw4r::math::VEC3 lastTarget = pCamera->GetTarget();
    f32 rate;
    f32 height;
    f32 lastFov;
    f32 pitch;
    f32 fov;
    f32 distance;
    f32 blend;
    lastFov = pCamera->projection->fov;

    // Blend between the normal and the zoomed view
    if (pCamera->counter == 0) {
        pCamera->ctSub.zoomInFrame = 50;
        pCamera->ctSub.zoomOutFrame = 50;
        pCamera->ctSub.isZoomed = false;
        pCamera->ctSub.zoomAlpha = 1.0f;
        pCamera->ctSub.shakeFrame = 0;
    }

    if (pCamera->ctSub.isZoomed) {
        pCamera->ctSub.zoomOutFrame = 0;
        pCamera->ctSub.zoomInFrame++;
    }
    if (!pCamera->ctSub.isZoomed) {
        pCamera->ctSub.zoomInFrame = 0;
        pCamera->ctSub.zoomOutFrame++;
    }

    if (pCamera->ctSub.isZoomed) {
        // At the end of the curve, stay on its last point
        if (CURVES->zoom[pCamera->ctSub.zoomInFrame].blendIn < -0.5f ||
            pCamera->ctSub.zoomInFrame >= CAMERA_ZOOM_NUM[0]) {
            pCamera->ctSub.zoomInFrame--;
        }

        blend = CURVES->zoom[pCamera->ctSub.zoomInFrame].blendIn;
        pCamera->ctSub.zoomAlpha =
            CURVES->zoom[pCamera->ctSub.zoomInFrame].alphaIn;
    } else {
        if (CURVES->zoom[pCamera->ctSub.zoomOutFrame].blendOut < -0.5f ||
            pCamera->ctSub.zoomOutFrame >= CAMERA_ZOOM_NUM[0]) {
            pCamera->ctSub.zoomOutFrame--;
        }

        blend = CURVES->zoom[pCamera->ctSub.zoomOutFrame].blendOut;
        pCamera->ctSub.zoomAlpha =
            CURVES->zoom[pCamera->ctSub.zoomOutFrame].alphaOut;
    }

    if (pCamera->ctSub.zoomAlpha > 1.0f) {
        pCamera->ctSub.zoomAlpha = 1.0f;
    }
    if (pCamera->ctSub.zoomAlpha < 0.0f) {
        pCamera->ctSub.zoomAlpha = 0.0f;
    }
    if (blend > 0.99f) {
        blend = 1.0f;
    }
    if (blend < 0.01f) {
        blend = 0.0f;
    }

    distance = Lerp(pParams->aimDistance, pParams->zoomDistance, blend);
    height = Lerp(pParams->aimTargetY, pParams->zoomTargetY, blend);
    pitch = blend * (pParams->zoomPitch - pParams->aimPitch) +
            pParams->aimPitch;
    fov = blend * (pParams->zoomFov - pParams->aimFov) +
          pParams->aimFov;

    switch (mode) {
    case PLAY_MODE_AIM:
        pCamera->ctSub.swingFrame = 0;
        pCamera->ctSub.rollFrame = 0;
        pCamera->ctSub.thrown = 0.0f;
        pCamera->ctSub.throwFade = 0.0f;
        pCamera->ctSub.failFrame = 0;
        pCamera->ctSub.failTarget = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        pCamera->ctSub.followDistance = 0.0f;
        pCamera->ctSub.followSpeed = 0.0f;
        pCamera->ctSub.followFovStage = -1;
        break;

    case PLAY_MODE_THROW: {
        // Move forward, first with the swing and then with the ball
        f32 a = CURVES->swingDistance[pCamera->ctSub.swingFrame];
        f32 b = CURVES->rollDistance[pCamera->ctSub.rollFrame];

        if (a < 0.0f) {
            a = 0.0f;
        }
        if (b < 0.0f) {
            b = 0.0f;
        }
        if (a > 1.0f) {
            a = 1.0f;
        }
        if (b > 1.0f) {
            b = 1.0f;
        }

        distance = pParams->aimDistance - a * pParams->swingApproach -
                   b * pParams->rollApproach;

        if (pCamera->ctSub.swingFrame < CAMERA_SWING_DISTANCE_NUM[0] - 1) {
            pCamera->ctSub.swingFrame++;
        }
        if (pCamera->ctSub.rollFrame < CAMERA_ROLL_DISTANCE_NUM[0] - 1 &&
            pCamera->ctSub.thrown) {
            pCamera->ctSub.rollFrame++;
        }
        break;
    }

    case PLAY_MODE_FAIL:
        if (pCamera->ctSub.failFrame < CAMERA_FAIL_NUM[0] - 1) {
            pCamera->ctSub.failFrame++;
        }
        break;

    case PLAY_MODE_COAST:
        break;
    }

    nw4r::math::MTX34 rot;
    nw4r::math::VEC3 eye;
    nw4r::math::VEC3 at;
    nw4r::math::VEC3 offset;
    nw4r::math::VEC3 pivot;

    eye.x = pCamera->ctSub.aimPosition + pParams->playOffsetX;
    eye.y = distance * static_cast<f32>(std::sin(pitch)) + pParams->playPosY;
    f32 cosPitch = std::cos(pitch);
    f32 baseZ = pParams->playTargetZ;
    at.x = pCamera->ctSub.aimPosition + pParams->playOffsetX;
    at.y = height;
    at.z = baseZ;
    eye.z = distance * cosPitch + baseZ;

    // Turn the view with the aim, around a point between the bowler and a place
    // 20 behind the foul line
    nw4r::math::MTX34RotXYZRad(&rot, 0.0f, -pCamera->ctSub.aimRotation, 0.0f);

    pivot.x = pCamera->ctSub.aimPosition;
    pivot.y = 0.0f;
    pivot.z = 20.0f;
    pivot += (pCamera->ctSub.playerPos - pivot) * pParams->pivotRate;

    offset = eye - pivot;
    nw4r::math::VEC3TransformNormal(&offset, &rot, &offset);
    eye = pivot + offset;

    offset = at - pivot;
    nw4r::math::VEC3TransformNormal(&offset, &rot, &offset);
    at = pivot + offset;

    if (mode != PLAY_MODE_COAST) {
        if (pCamera->ctSub.thrown) {
            // Follow the ball. When it stops, go on with less and less speed.
            pCamera->ctSub.throwFade += pParams->throwFadeStep;
            if (pCamera->ctSub.throwFade > 1.0f) {
                pCamera->ctSub.throwFade = 1.0f;
            }

            if (pCamera->ctSub.followDistance < -pCamera->ctSub.ballPos.z) {
                f32 diff = -pCamera->ctSub.ballPos.z -
                           pCamera->ctSub.followDistance;
                pCamera->ctSub.followDistance = -pCamera->ctSub.ballPos.z;
                pCamera->ctSub.followSpeed = diff;
            } else {
                pCamera->ctSub.followDistance += pCamera->ctSub.followSpeed;
                pCamera->ctSub.followSpeed *= pParams->followDamping;
            }

            f32 length = 182.6f;
            f32 t = pCamera->ctSub.followDistance / length;

            if (t < 0.0f) {
                t = 0.0f;
            }
            if (t > 1.0f) {
                t = 1.0f;
            }

            f32 fovFrame = t * (CAMERA_FOLLOW_FOV_NUM[0] - 3);
            f32 frame = t * (CAMERA_FOLLOW_NUM[0] - 3);
            int j = fovFrame;
            f32 fovFrac = fovFrame - j;
            int i = frame;
            f32 frac = frame - i;
            f32 zoom = fovFrac * (CURVES->followFov[j + 1] -
                                  CURVES->followFov[j]) +
                       CURVES->followFov[j];
            f32 followY = frac * (CURVES->followY[i + 1] - CURVES->followY[i]) +
                CURVES->followY[i];
            f32 followX = frac * (CURVES->followX[i + 1] - CURVES->followX[i]) +
                CURVES->followX[i];
            at.x *= 1.0f - followX;
            at.y *= 1.0f - followY;

            if (pCamera->ctSub.followFovStage >= 0) {
                reinterpret_cast<EGG::Frustum*>(pCamera->projection)
                    ->SetFovy(zoom * (pParams->stageFollowFov
                                          [pCamera->ctSub.followFovStage] -
                                      pParams->aimFov) +
                              fov);
            } else {
                reinterpret_cast<EGG::Frustum*>(pCamera->projection)
                    ->SetFovy(zoom * (pParams->followFov - pParams->aimFov) +
                              fov);
            }
        } else {
            reinterpret_cast<EGG::Frustum*>(pCamera->projection)->SetFovy(fov);
        }
    }

    rate = 1.0f;
    pCamera->projection->nearZ = rate;

    // A failed throw replaces the view. The other modes keep it.
    if (mode == PLAY_MODE_FAIL) {
        if (pCamera->followBallBehind) {
            // Turn around and look at the ball that rolls to the players
            pCamera->projection->nearZ = 0.5f;

            // The camera goes on even if the ball stops far behind the lane
            f32 step = pCamera->ctSub.ballPos.z - pCamera->ctSub.pacedBallPos.z;

            if (step < 0.03f && pCamera->ctSub.ballPos.z > 30.0f) {
                step = 0.03f;
            }

            pCamera->ctSub.pacedBallPos.x = pCamera->ctSub.ballPos.x;
            pCamera->ctSub.pacedBallPos.y = pCamera->ctSub.ballPos.y;
            pCamera->ctSub.pacedBallPos.z += step;

            pCamera->ctSub.smoothBallPos +=
                (pCamera->ctSub.ballPos - pCamera->ctSub.smoothBallPos) *
                pParams->smoothRate;
            pCamera->ctSub.smoothPacedPos +=
                (pCamera->ctSub.pacedBallPos - pCamera->ctSub.smoothPacedPos) *
                pParams->smoothRate;

            // Mirror the view by the side on which the line of the throw
            // passes a point 30 behind the foul line
            f32 angle = pCamera->ctSub.aimRotation;
            nw4r::math::VEC3 dir(
                static_cast<f32>(std::sin(pCamera->ctSub.aimRotation)), 0.0f,
                -static_cast<f32>(std::cos(angle)));
            f32 depth = 30.0f;
            f32 slope = dir.x / dir.z;
            BOOL right = slope * depth + pCamera->ctSub.aimPosition > 0.0f;

            // Read the curve at the z of the ball, 0.6 points per unit
            f32 frameA = 0.6f * pCamera->ctSub.smoothBallPos.z;

            if (frameA < 0.0f) {
                frameA = 0.0f;
            }
            if (frameA > CAMERA_BEHIND_NUM[0] - 1) {
                frameA = CAMERA_BEHIND_NUM[0] - 1 - 0.001f;
            }

            int a = frameA;
            f32 fracA = frameA - a;
            f32 frameB = 0.6f * pCamera->ctSub.smoothPacedPos.z;

            if (frameB < 0.0f) {
                frameB = 0.0f;
            }
            if (frameB > CAMERA_BEHIND_NUM[0] - 1) {
                frameB = CAMERA_BEHIND_NUM[0] - 1 - 0.001f;
            }

            int b = frameB;
            f32 fracB = frameB - b;

            nw4r::math::VEC3 nextEye;
            nw4r::math::VEC3 nextAt;

            nextEye.x = fracA * (BEHIND(a + 1).posX - BEHIND(a).posX) +
                        BEHIND(a).posX;
            if (right) {
                nextEye.x *= -1.0f;
            }
            nextEye.x += pCamera->ctSub.smoothBallPos.x;
            nextEye.y = fracB * (BEHIND(b + 1).posY - BEHIND(b).posY) +
                        BEHIND(b).posY;
            nextEye.z = fracA * (BEHIND(a + 1).posZ - BEHIND(a).posZ) +
                        BEHIND(a).posZ;
            nextAt = pCamera->ctSub.smoothBallPos;
            nextAt.y = fracB * (BEHIND(b + 1).targetY - BEHIND(b).targetY) +
                       BEHIND(b).targetY;

            // The rate is 1, so the old pose has no effect
            eye = pCamera->ctSub.playPos +
                  (nextEye - pCamera->ctSub.playPos) * rate;
            CameraTransformSub* pSub = &pCamera->ctSub;
            at = pSub->playTarget + (nextAt - pSub->playTarget) * rate;

            nw4r::math::VEC3 view = at - eye;
            nw4r::math::VEC3Normalize(&view, &view);

            if (view.z > pParams->pinViewMaxZ) {
                pCamera->ctSub.isFacingPins = false;
            } else {
                pCamera->ctSub.isFacingPins = true;
            }
        } else {
            // Stay behind the bowler, move up and back, turn to the ball
            eye = pCamera->ctSub.playPos;
            eye.y += pParams->failRise *
                     CURVES->fail[pCamera->ctSub.failFrame].x;
            eye.z += pParams->failBack *
                     CURVES->fail[pCamera->ctSub.failFrame].y;

            nw4r::math::VEC3 view = at - eye;
            nw4r::math::VEC3 ball = pCamera->ctSub.ballPos - eye;

            ball.x -= pCamera->ctSub.offsetX;
            nw4r::math::VEC3Normalize(&ball, &ball);

            // The direction has a length of 1, so its z is never over the
            // default limit of 3 and the target follows the ball
            if (ball.z >= pParams->failMaxBallZ) {
                at = pCamera->ctSub.failTarget;
            } else {
                nw4r::math::VEC3Normalize(&view, &view);
                at = view + (ball - view) *
                                CURVES->fail[pCamera->ctSub.failFrame].z;
                nw4r::math::VEC3Normalize(&at, &at);
                at += eye;
                pCamera->ctSub.failTarget = at;
            }

            pCamera->ctSub.smoothBallPos = eye;
            pCamera->ctSub.isFacingPins = true;
        }
    } else {
        // Keep the pose from which a failed throw starts
        pCamera->ctSub.smoothBallPos = pCamera->ctSub.ballPos;
        pCamera->ctSub.smoothPacedPos = pCamera->ctSub.ballPos;
        pCamera->ctSub.smoothBallPos.y = CURVES->behind[0].targetY;
        pCamera->ctSub.playPos = eye;
        pCamera->ctSub.playTarget = at;
        pCamera->ctSub.pacedBallPos = pCamera->ctSub.ballPos;
    }

    if (mode == PLAY_MODE_COAST) {
        // Repeat the last move, a little smaller each frame
        pCamera->ctSub.lastPosMove *= pParams->coastDamping;
        pCamera->ctSub.lastTargetMove *= pParams->coastDamping;
        pCamera->ctSub.lastFovMove *= pParams->coastDamping;

        pCamera->SetPosition(pConst->GetPosition() +
                             pCamera->ctSub.lastPosMove);
        pCamera->SetTarget(pCamera->GetTarget() +
                           pCamera->ctSub.lastTargetMove);
        reinterpret_cast<EGG::Frustum*>(pCamera->projection)
            ->SetFovy(pCamera->ctSub.lastFovMove +
                      reinterpret_cast<EGG::Frustum*>(pCamera->projection)
                          ->GetFovy());
    } else {
        pCamera->SetPosition(
            eye + nw4r::math::VEC3(pCamera->ctSub.offsetX, 0.0f, 0.0f));
        pCamera->SetTarget(
            at + nw4r::math::VEC3(pCamera->ctSub.offsetX, 0.0f, 0.0f) +
            pCamera->calcShake());
        pCamera->SetUp(nw4r::math::VEC3(0.0f, 1.0f, 0.0f));

        pCamera->ctSub.lastPosMove = pConst->GetPosition() - lastPos;
        pCamera->ctSub.lastTargetMove = pCamera->GetTarget() - lastTarget;
        pCamera->ctSub.lastFovMove = pCamera->projection->fov - lastFov;
    }
}

/**
 * @brief Gets the opacity of the ball. It is translucent before the throw and
 * turns solid after it. The zoom fades it too.
 */
float RPBowCamera::GetBallAlpha() {
    if (state == BOWLING_CAMERA_STATE_ADJUSTING_SHOT ||
        state == BOWLING_CAMERA_STATE_THROWING) {
        return ctSub.zoomAlpha *
               ((1.0f - params.ballAlpha) * ctSub.throwFade + params.ballAlpha);
    }

    return 1.0f;
}

/**
 * @brief Gets the opacity of the bowler, who is translucent before the throw
 * and fades out after it. The zoom fades the bowler too.
 */
float RPBowCamera::GetPlayerAlpha() {
    if (state == BOWLING_CAMERA_STATE_ADJUSTING_SHOT ||
        state == BOWLING_CAMERA_STATE_THROWING) {
        return ctSub.zoomAlpha *
               (-params.playerAlpha * ctSub.throwFade + params.playerAlpha);
    }

    return 1.0f;
}

/**
 * @brief Moves the camera for its current state. The game modes call it every
 * frame.
 */
extern "C" void RPBowCameraUpdate(RPBowCamera* pCamera) {
    if (pCamera->state < 0) {
        return;
    }

    if (pCamera->counter < 0) {
        pCamera->counter = 0;
    }

    switch (pCamera->state) {
    // The demos and stage views play an animation (see
    // RPBowCameraData::setupCameraNodes)
    case BOWLING_CAMERA_STATE_NORMAL_INITIAL_DEMO:
        if (pCamera->counter == 0) {
            // One of the three openings
            RPBowCameraData* pData = pCamera->cameraController;
            int node;

            if (pCamera->initialDemoType == 0) {
                node = 1;
            } else {
                node = 3;
                if (pCamera->initialDemoType == 1) {
                    node = 2;
                }
            }

            pData->setCameraAnimationNode(node);
        }

        pCamera->applyCameraAnimation();
        break;

    case BOWLING_CAMERA_STATE_NORMAL_PLAYER_SCORES:
        if (pCamera->counter == 0) {
            pCamera->cameraController->setCameraAnimationNode(4);
        }

        pCamera->applyCameraAnimation();
        break;

    case BOWLING_CAMERA_STATE_TRAINING_RECORD: {
        nw4r::math::VEC3 up;
        nw4r::math::VEC3 target;
        nw4r::math::VEC3 pos;

        pos.x = 6.42504f;
        pos.y = 4.29835f;
        pos.z = -2.00618f;
        target.x = 5.24153f;
        target.y = 4.25234f;
        target.z = 1.9646f;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;

        pCamera->SetPosition(pos);
        pCamera->SetTarget(target);
        pCamera->SetUp(up);
        reinterpret_cast<EGG::Frustum*>(pCamera->projection)->SetFovy(39.0f);
        break;
    }

    // The player bowls
    case BOWLING_CAMERA_STATE_ADJUSTING_SHOT:
        RPBowCameraCalcPlay(pCamera, PLAY_MODE_AIM);
        break;
    case BOWLING_CAMERA_STATE_THROWING:
        RPBowCameraCalcPlay(pCamera, PLAY_MODE_THROW);
        break;
    case BOWLING_CAMERA_STATE_FAILED_TO_BOWL_ERROR:
        RPBowCameraCalcPlay(pCamera, PLAY_MODE_FAIL);
        break;
    case BOWLING_CAMERA_STATE_COASTING:
        RPBowCameraCalcPlay(pCamera, PLAY_MODE_COAST);
        break;

    case BOWLING_CAMERA_STATE_LANE_TRANSITION:
        if (pCamera->counter == 0) {
            // The later stages move in from the side
            if (!pCamera->isSpinControl) {
                pCamera->cameraController->setCameraAnimationNode(
                    (pCamera->trainingLaneIndex != 0) + 5);
            } else {
                pCamera->cameraController->setCameraAnimationNode(
                    (pCamera->trainingLaneIndex != 0) + 7);
            }
        }

        pCamera->applyCameraAnimation();
        break;

    case BOWLING_CAMERA_STATE_POWER_THROWS_PIN_TRANSITION:
        if (pCamera->counter == 0) {
            pCamera->cameraController->setCameraAnimationNode(
                pCamera->powerThrowStage + 12);
        }

        pCamera->applyCameraAnimation();
        break;

    case BOWLING_CAMERA_STATE_NORMAL_FINAL_DEMO:
        if (pCamera->counter == 0) {
            pCamera->cameraController->setCameraAnimationNode(9);
        }

        pCamera->applyCameraAnimation();
        break;

    // The replays
    case BOWLING_CAMERA_STATE_NORMAL_REPLAY:
    case BOWLING_CAMERA_STATE_NORMAL_STRIKE_SPLIT_REPLAY_1:
    case BOWLING_CAMERA_STATE_NORMAL_STRIKE_SPLIT_REPLAY_2:
        RPBowCameraSetReplayView(
            pCamera, pCamera->state - BOWLING_CAMERA_STATE_NORMAL_REPLAY);
        break;

    case BOWLING_CAMERA_STATE_POWER_THROWS_REPLAY:
    case BOWLING_CAMERA_STATE_POWER_THROWS_STRIKE_REPLAY_1:
    case BOWLING_CAMERA_STATE_POWER_THROWS_STRIKE_REPLAY_2: {
        int type = pCamera->state - BOWLING_CAMERA_STATE_POWER_THROWS_REPLAY;

        if (pCamera->counter == 0) {
            if (type == 0) {
                pCamera->cameraController->setCameraAnimationNode(
                    pCamera->powerThrowStage + 42);
            } else if (type == 1) {
                pCamera->cameraController->setCameraAnimationNode(
                    pCamera->powerThrowStage + 22);
            } else {
                pCamera->cameraController->setCameraAnimationNode(
                    pCamera->powerThrowStage + 32);
            }

            pCamera->ctSub.shakeFrame = 0;
        }

        pCamera->applyCameraAnimation();

        nw4r::math::VEC3 shake = pCamera->calcShake();
        nw4r::math::VEC3 offset = shake * pCamera->params.replayShakeScale;
        pCamera->SetTarget(pCamera->GetTarget() + offset);
        break;
    }

    case BOWLING_CAMERA_STATE_SPIN_CONTROL_REPLAY:
        RPBowCameraCalcSpinControlReplay(pCamera);
        break;
    case BOWLING_CAMERA_STATE_PICKING_UP_SPARES_REPLAY:
        RPBowCameraSetReplayView(pCamera, 2);
        break;
    }

    pCamera->counter++;
    pCamera->CalcMatrix();
}

/**
 * @brief Clears the state and the values of the last game
 */
void RPBowCamera::resetCameraTransform() {
    projection->nearZ = 1.0f;
    cameraController->resetCameraController();
    std::memset(&ctSub, 0, sizeof(CameraTransformSub));
    state = BOWLING_CAMERA_STATE_NULL;
    animFinished = false;
}

/**
 * @brief Sets the camera's tuning constants and links its projection and
 * controller
 */
void RPBowCamera::initCameraTransformConstants(
    CameraProjection* proj, RPBowCameraData* ctrl) {
    projection = proj;
    cameraController = ctrl;
    params.zoomTargetY = -1.0f;
    params.zoomDistance = 160.0f;
    params.zoomPitch = 0.01f;
    params.zoomFov = 10.0f;
    params.playTargetZ = -150.0f;
    params.aimTargetY = -15.0f;
    params.aimPitch = 0.035f;
    params.aimDistance = 191.0f;
    params.playPosY = 2.0f;
    params.playOffsetX = 0.0f;
    params.swingApproach = 20.0f;
    params.rollApproach = 20.0f;
    params.aimFov = 35.0f;
    params.followFov = 6.0f;
    params.playerAlpha = 0.3f;
    params.ballAlpha = 0.25f;
    params.throwFadeStep = 0.02f;
    params.failRise = 5.0f;
    params.failBack = 5.0f;
    params.failMaxBallZ = 3.0f;
    params.followDamping = 0.98f;
    params.stageFollowFov[0] = 6.0f;
    params.stageFollowFov[1] = 6.0f;
    params.stageFollowFov[2] = 6.0f;
    params.stageFollowFov[3] = 6.0f;
    params.stageFollowFov[4] = 6.0f;
    params.stageFollowFov[5] = 6.0f;
    params.stageFollowFov[6] = 7.0f;
    params.stageFollowFov[7] = 8.0f;
    params.stageFollowFov[8] = 9.0f;
    params.stageFollowFov[9] = 10.0f;
    params.fovStart = 20.0f;
    params.unk_0x2E0 = 0.5f;
    params.unk_0x2D8 = -170.0f;
    params.unk_0x2E4 = 1.5f;
    params.unk_0x2DC = -150.0f;
    params.unk_0x2E8 = 0.95f;
    params.targetY = 2.0f;
    params.unk_0x2F0 = 0.02f;
    params.unk_0x2F4 = 0.04f;
    params.posY = 15.0f;
    params.unk_0x2FC = 10.0f;
    params.posZ = 40.0f;
    params.fovEnd = 4.0f;
    params.coastDamping = 0.96f;
    params.pinViewMaxZ = -0.6f;
    params.pivotRate = 0.4f;
    params.smoothRate = 0.03f;
    params.shakeSpeed = 0.8f;
    params.shakeScale = 3.0f;
    params.shakeDelay = 20;
    params.replayShakeScale = 0.03f;
}
