#include <Pack/RPSports/RPBowScene/RPBowCamera.h>
#include <Pack/RPSports/RPBowScene/RPBowCameraData.h>
#include <Pack/RPSports/RPBowScene/RPBowResourceManager.h>

#include <cmath>
#include <cstring>
#include <egg/gfxe/eggFrustum.h>

// TODO: fn_8031A0E0 is not matched yet. The rest matches.

extern "C" {
void fn_80319C98(RPBowCamera* pCamera, int preset);
void fn_80319E94(RPBowCamera* pCamera);
void fn_8031A0E0(RPBowCamera* pCamera, int mode);
}

// The curves in the Bowling Excel file that move the camera
struct RPBowCameraCurves {
    struct Swing {
        f32 unk_0x0;
        f32 unk_0x4;
        f32 unk_0x8;
        f32 unk_0xC;
    };
    struct Zoom {
        f32 unk_0x0;
        f32 unk_0x4;
        f32 unk_0x8;
        f32 unk_0xC;
    };

    u8 _0000[0x2C4];
    f32 distanceA[300];          // at 0x2C4
    f32 distanceB[300];          // at 0x774
    nw4r::math::VEC3 fail[60];   // at 0xC24
    Swing swing[30];             // at 0xEF4
    Zoom zoom[60];               // at 0x10D4
    f32 replayFov[200];          // at 0x1494
    u8 _17B4[0x1C6C - 0x17B4];
    f32 followX[300];            // at 0x1C6C
    nw4r::math::VEC3 shake[30];  // at 0x211C
    f32 followFov[300];          // at 0x2284
    f32 followY[300];            // at 0x2734
};

#define CURVES                                                                 \
    static_cast<RPBowCameraCurves*>(RPBowResourceManager::sInstance->pGlobalFile)

// The number of points on each curve. These are read from memory, not folded.

// The number of points on each curve. They are arrays of one because the
// original reads them from memory: MWCC folds a plain constant.
extern const s32 lbl_804C5B80[] = {30};

/**
 * @brief Steps the camera animation and copies its pose to the camera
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
    ctSub.unk_0xD8 = !(pData->state.target.z > pData->state.pos.z);
}

/**
 * @brief Steps the camera shake, which follows a curve in the Bowling Excel
 * file
 */
nw4r::math::VEC3 RPBowCamera::calcShake() {
    nw4r::math::VEC3 shake(0.0f, 0.0f, 0.0f);

    if (ctSub.curveInterpolationFrame != 0) {
        f32 pos = params.unk_0x30C *
                  (ctSub.curveInterpolationFrame - params.unk_0x314);
        int i = pos;
        f32 t = pos - i;

        if (i >= 0 && i < lbl_804C5B80[0] - 1) {
            shake.x = t * (CURVES->shake[i + 1].x - CURVES->shake[i].x) +
                      CURVES->shake[i].x;
            shake.y = t * (CURVES->shake[i + 1].y - CURVES->shake[i].y) +
                      CURVES->shake[i].y;
            shake.z = t * (CURVES->shake[i + 1].z - CURVES->shake[i].z) +
                      CURVES->shake[i].z;
            shake *= params.unk_0x310;
        }

        ctSub.curveInterpolationFrame++;
    }

    return shake;
}

/**
 * @brief Moves the camera to one of three preset views of the lane and sets a
 * 45-degree field of view
 */
extern "C" void fn_80319C98(RPBowCamera* pCamera, int preset) {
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

extern const s32 lbl_804C5BDC[] = {200};

/**
 * @brief Follows the ball down the lane. The field of view comes from the
 * Excel curve at the ball's progress, scaled between params.fovStart and params.fovEnd.
 */
extern "C" void fn_80319E94(RPBowCamera* pCamera) {
    if (pCamera->counter == 0) {
        pCamera->ctSub.unk_0xD4 = 10.0f;
        pCamera->ctSub.unk_0xC0 =
            pCamera->ctSub.target.z + pCamera->ctSub.unk_0xD4;
    }

    f32 length = 182.6f;
    nw4r::math::VEC3 pos(0.0f, pCamera->params.posY, pCamera->params.posZ);
    nw4r::math::VEC3 target(0.0f, pCamera->params.targetY,
                            pCamera->ctSub.target.z);
    f32 t = -pCamera->ctSub.target.z / length;

    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }

    t *= lbl_804C5BDC[0] - 3;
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

extern const s32 lbl_804C5BE8[] = {60};
extern const s32 lbl_804C5BEC[] = {300};
extern const s32 lbl_804C5BF0[] = {300};
extern const s32 lbl_804C5BF4[] = {60};
extern const s32 lbl_804C5BF8[] = {300};
extern const s32 lbl_804C5BFC[] = {300};
extern const s32 lbl_804C5C00[] = {30};

/**
 * @brief Runs the gameplay camera: aiming (0), throwing (1), the failed throw
 * (2), and the camera's drift after it stops following (3)
 *
 * TODO: With registers masked, one line of the blends at the top is out of
 * place (the fmadds of distance), and the two += steps before the swing curves
 * differ. There the original reads both scaled differences back from the stack
 * and has no ps_mr. The rest is register choice.
 * - Blends: every order that starts with distance, with every useful mix of
 *   locals for the base values, and all orders of the four declarations.
 *   Then every order with a dozen inline lerp helpers: none is better.
 * - The two += steps: 64 mixes of a CameraTransformSub* local, references,
 *   separate locals for the differences, and about 40 inline helpers. "a +=
 *   Scale(b - a, follow)" with an inline Scale fixes some of the registers.
 *   About 1900 mixes of these with other ways to write the step before them,
 *   and both differences computed before both additions, give nothing better.
 */
extern "C" void fn_8031A0E0(RPBowCamera* pCamera, int mode) {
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
    f32 follow;
    lastFov = pCamera->projection->fov;

    if (pCamera->counter == 0) {
        pCamera->ctSub.unk_0x90 = 50;
        pCamera->ctSub.unk_0x94 = 50;
        pCamera->ctSub.unk_0x2C = false;
        pCamera->ctSub.unk_0x98 = 1.0f;
        pCamera->ctSub.curveInterpolationFrame = 0;
    }

    if (pCamera->ctSub.unk_0x2C) {
        pCamera->ctSub.unk_0x94 = 0;
        pCamera->ctSub.unk_0x90++;
    }
    if (!pCamera->ctSub.unk_0x2C) {
        pCamera->ctSub.unk_0x90 = 0;
        pCamera->ctSub.unk_0x94++;
    }

    if (pCamera->ctSub.unk_0x2C) {
        if (CURVES->zoom[pCamera->ctSub.unk_0x90].unk_0xC < -0.5f ||
            pCamera->ctSub.unk_0x90 >= lbl_804C5BE8[0]) {
            pCamera->ctSub.unk_0x90--;
        }

        blend = CURVES->zoom[pCamera->ctSub.unk_0x90].unk_0xC;
        pCamera->ctSub.unk_0x98 = CURVES->zoom[pCamera->ctSub.unk_0x90].unk_0x4;
    } else {
        if (CURVES->zoom[pCamera->ctSub.unk_0x94].unk_0x8 < -0.5f ||
            pCamera->ctSub.unk_0x94 >= lbl_804C5BE8[0]) {
            pCamera->ctSub.unk_0x94--;
        }

        blend = CURVES->zoom[pCamera->ctSub.unk_0x94].unk_0x8;
        pCamera->ctSub.unk_0x98 = CURVES->zoom[pCamera->ctSub.unk_0x94].unk_0x0;
    }

    if (pCamera->ctSub.unk_0x98 > 1.0f) {
        pCamera->ctSub.unk_0x98 = 1.0f;
    }
    if (pCamera->ctSub.unk_0x98 < 0.0f) {
        pCamera->ctSub.unk_0x98 = 0.0f;
    }
    if (blend > 0.99f) {
        blend = 1.0f;
    }
    if (blend < 0.01f) {
        blend = 0.0f;
    }

    distance = blend * (pParams->unk_0x25C - pParams->unk_0x274) + pParams->unk_0x274;
    f32 basePitch = pParams->unk_0x270;
    pitch = blend * (pParams->unk_0x260 - basePitch) + basePitch;
    height = blend * (pParams->unk_0x258 - pParams->unk_0x26C) + pParams->unk_0x26C;
    f32 baseFov = pParams->unk_0x288;
    fov = blend * (pParams->unk_0x264 - baseFov) + baseFov;

    switch (mode) {
    case 0:
        pCamera->ctSub.unk_0x30 = 0;
        pCamera->ctSub.unk_0x34 = 0;
        pCamera->ctSub.unk_0x18 = 0.0f;
        pCamera->ctSub.unk_0x38 = 0.0f;
        pCamera->ctSub.unk_0x3C = 0;
        pCamera->ctSub.unk_0x64 = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        pCamera->ctSub.unk_0x88 = 0.0f;
        pCamera->ctSub.unk_0x8C = 0.0f;
        pCamera->ctSub.unk_0x24 = -1;
        break;

    case 1: {
        f32 a = CURVES->distanceA[pCamera->ctSub.unk_0x30];
        f32 b = CURVES->distanceB[pCamera->ctSub.unk_0x34];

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

        distance = pParams->unk_0x274 - a * pParams->unk_0x280 -
                   b * pParams->unk_0x284;

        if (pCamera->ctSub.unk_0x30 < lbl_804C5BEC[0] - 1) {
            pCamera->ctSub.unk_0x30++;
        }
        if (pCamera->ctSub.unk_0x34 < lbl_804C5BF0[0] - 1 &&
            pCamera->ctSub.unk_0x18) {
            pCamera->ctSub.unk_0x34++;
        }
        break;
    }

    case 2:
        if (pCamera->ctSub.unk_0x3C < lbl_804C5BF4[0] - 1) {
            pCamera->ctSub.unk_0x3C++;
        }
        break;

    case 3:
        break;
    }

    nw4r::math::MTX34 rot;
    nw4r::math::VEC3 eye;
    nw4r::math::VEC3 at;
    nw4r::math::VEC3 offset;
    nw4r::math::VEC3 pivot;

    eye.x = pCamera->ctSub.unk_0x1C + pParams->unk_0x27C;
    eye.y = distance * static_cast<f32>(std::sin(pitch)) + pParams->unk_0x278;
    f32 cosPitch = std::cos(pitch);
    f32 baseZ = pParams->unk_0x268;
    at.x = pCamera->ctSub.unk_0x1C + pParams->unk_0x27C;
    at.y = height;
    at.z = baseZ;
    eye.z = distance * cosPitch + baseZ;

    // Turn the view around a point between the player and the ball
    nw4r::math::MTX34RotXYZRad(&rot, 0.0f, -pCamera->ctSub.unk_0x20, 0.0f);

    pivot.x = pCamera->ctSub.unk_0x1C;
    pivot.y = 0.0f;
    pivot.z = 20.0f;
    pivot += (pCamera->ctSub.vec0 - pivot) * pParams->unk_0x324;

    offset = eye - pivot;
    nw4r::math::VEC3TransformNormal(&offset, &rot, &offset);
    eye = pivot + offset;

    offset = at - pivot;
    nw4r::math::VEC3TransformNormal(&offset, &rot, &offset);
    at = pivot + offset;

    if (mode != 3) {
        if (pCamera->ctSub.unk_0x18) {
            pCamera->ctSub.unk_0x38 += pParams->unk_0x298;
            if (pCamera->ctSub.unk_0x38 > 1.0f) {
                pCamera->ctSub.unk_0x38 = 1.0f;
            }

            if (pCamera->ctSub.unk_0x88 < -pCamera->ctSub.target.z) {
                f32 diff = -pCamera->ctSub.target.z - pCamera->ctSub.unk_0x88;
                pCamera->ctSub.unk_0x88 = -pCamera->ctSub.target.z;
                pCamera->ctSub.unk_0x8C = diff;
            } else {
                pCamera->ctSub.unk_0x88 += pCamera->ctSub.unk_0x8C;
                pCamera->ctSub.unk_0x8C *= pParams->unk_0x2A8;
            }

            f32 length = 182.6f;
            f32 t = pCamera->ctSub.unk_0x88 / length;

            if (t < 0.0f) {
                t = 0.0f;
            }
            if (t > 1.0f) {
                t = 1.0f;
            }

            f32 fovFrame = t * (lbl_804C5BF8[0] - 3);
            f32 frame = t * (lbl_804C5BFC[0] - 3);
            int j = fovFrame;
            f32 fovFrac = fovFrame - j;
            int i = frame;
            f32 frac = frame - i;
            f32 zoom = fovFrac * (CURVES->followFov[j + 1] - CURVES->followFov[j]) +
                CURVES->followFov[j];
            f32 followY = frac * (CURVES->followY[i + 1] - CURVES->followY[i]) +
                CURVES->followY[i];
            f32 followX = frac * (CURVES->followX[i + 1] - CURVES->followX[i]) +
                CURVES->followX[i];
            at.x *= 1.0f - followX;
            at.y *= 1.0f - followY;

            if (pCamera->ctSub.unk_0x24 >= 0) {
                reinterpret_cast<EGG::Frustum*>(pCamera->projection)
                    ->SetFovy(zoom * (pParams->unk_0x2AC[pCamera->ctSub.unk_0x24] -
                                      pParams->unk_0x288) +
                              fov);
            } else {
                reinterpret_cast<EGG::Frustum*>(pCamera->projection)
                    ->SetFovy(zoom * (pParams->unk_0x28C - pParams->unk_0x288) +
                              fov);
            }
        } else {
            reinterpret_cast<EGG::Frustum*>(pCamera->projection)->SetFovy(fov);
        }
    }

    rate = 1.0f;
    pCamera->projection->field_0x18 = rate;

    if (mode == 2) {
        if (pCamera->unk_0x348) {
            pCamera->projection->field_0x18 = 0.5f;

            f32 step = pCamera->ctSub.target.z - pCamera->ctSub.unk_0x58.z;

            if (step < 0.03f && pCamera->ctSub.target.z > 30.0f) {
                step = 0.03f;
            }

            pCamera->ctSub.unk_0x58.x = pCamera->ctSub.target.x;
            pCamera->ctSub.unk_0x58.y = pCamera->ctSub.target.y;
            pCamera->ctSub.unk_0x58.z += step;

            follow = pParams->unk_0x31C;
            pCamera->ctSub.unk_0x40 +=
                (pCamera->ctSub.target - pCamera->ctSub.unk_0x40) *
                follow;
            pCamera->ctSub.unk_0x4C +=
                (pCamera->ctSub.unk_0x58 - pCamera->ctSub.unk_0x4C) *
                follow;

            nw4r::math::VEC3 dir(
                static_cast<f32>(std::sin(pCamera->ctSub.unk_0x20)), 0.0f,
                -static_cast<f32>(std::cos(pCamera->ctSub.unk_0x20)));
            f32 depth = 30.0f;
            f32 slope = dir.x / dir.z;
            BOOL right = slope * depth + pCamera->ctSub.unk_0x1C > 0.0f;

            f32 frameA = 0.6f * pCamera->ctSub.unk_0x40.z;

            if (frameA < 0.0f) {
                frameA = 0.0f;
            }
            if (frameA > lbl_804C5C00[0] - 1) {
                frameA = lbl_804C5C00[0] - 1 - 0.001f;
            }

            int a = frameA;
            f32 fracA = frameA - a;
            f32 frameB = 0.6f * pCamera->ctSub.unk_0x4C.z;

            if (frameB < 0.0f) {
                frameB = 0.0f;
            }
            if (frameB > lbl_804C5C00[0] - 1) {
                frameB = lbl_804C5C00[0] - 1 - 0.001f;
            }

            int b = frameB;
            f32 fracB = frameB - b;

            nw4r::math::VEC3 nextEye;
            nw4r::math::VEC3 nextAt;

            nextEye.x = fracA * (CURVES->swing[a + 1].unk_0x4 -
                                 CURVES->swing[a].unk_0x4) +
                        CURVES->swing[a].unk_0x4;
            if (right) {
                nextEye.x *= -1.0f;
            }
            nextEye.x += pCamera->ctSub.unk_0x40.x;
            nextEye.y = fracB * (CURVES->swing[b + 1].unk_0x8 -
                                 CURVES->swing[b].unk_0x8) +
                        CURVES->swing[b].unk_0x8;
            nextEye.z = fracA * (CURVES->swing[a + 1].unk_0xC -
                                 CURVES->swing[a].unk_0xC) +
                        CURVES->swing[a].unk_0xC;
            nextAt = pCamera->ctSub.unk_0x40;
            nextAt.y = fracB * (CURVES->swing[b + 1].unk_0x0 -
                                 CURVES->swing[b].unk_0x0) +
                        CURVES->swing[b].unk_0x0;

            eye = pCamera->ctSub.unk_0x70 +
                  (nextEye - pCamera->ctSub.unk_0x70) * rate;
            CameraTransformSub* pSub = &pCamera->ctSub;
            at = pSub->unk_0x7C + (nextAt - pSub->unk_0x7C) * rate;

            nw4r::math::VEC3 view = at - eye;
            nw4r::math::VEC3Normalize(&view, &view);

            if (view.z > pParams->unk_0x320) {
                pCamera->ctSub.unk_0xD8 = false;
            } else {
                pCamera->ctSub.unk_0xD8 = true;
            }
        } else {
            eye = pCamera->ctSub.unk_0x70;
            eye.y += pParams->unk_0x29C *
                     CURVES->fail[pCamera->ctSub.unk_0x3C].x;
            eye.z += pParams->unk_0x2A0 *
                     CURVES->fail[pCamera->ctSub.unk_0x3C].y;

            nw4r::math::VEC3 view = at - eye;
            nw4r::math::VEC3 ball = pCamera->ctSub.target - eye;

            ball.x -= pCamera->ctSub.offsetX;
            nw4r::math::VEC3Normalize(&ball, &ball);

            if (ball.z >= pParams->unk_0x2A4) {
                at = pCamera->ctSub.unk_0x64;
            } else {
                nw4r::math::VEC3Normalize(&view, &view);
                at = view + (ball - view) *
                                CURVES->fail[pCamera->ctSub.unk_0x3C].z;
                nw4r::math::VEC3Normalize(&at, &at);
                at += eye;
                pCamera->ctSub.unk_0x64 = at;
            }

            pCamera->ctSub.unk_0x40 = eye;
            pCamera->ctSub.unk_0xD8 = true;
        }
    } else {
        pCamera->ctSub.unk_0x40 = pCamera->ctSub.target;
        pCamera->ctSub.unk_0x4C = pCamera->ctSub.target;
        pCamera->ctSub.unk_0x40.y = CURVES->swing[0].unk_0x0;
        pCamera->ctSub.unk_0x70 = eye;
        pCamera->ctSub.unk_0x7C = at;
        pCamera->ctSub.unk_0x58 = pCamera->ctSub.target;
    }

    if (mode == 3) {
        pCamera->ctSub.unk_0x9C *= pParams->unk_0x308;
        pCamera->ctSub.unk_0xA8 *= pParams->unk_0x308;
        pCamera->ctSub.unk_0xB4 *= pParams->unk_0x308;

        pCamera->SetPosition(pConst->GetPosition() + pCamera->ctSub.unk_0x9C);
        pCamera->SetTarget(pCamera->GetTarget() + pCamera->ctSub.unk_0xA8);
        reinterpret_cast<EGG::Frustum*>(pCamera->projection)
            ->SetFovy(pCamera->ctSub.unk_0xB4 +
                      reinterpret_cast<EGG::Frustum*>(pCamera->projection)
                          ->GetFovy());
    } else {
        pCamera->SetPosition(
            eye + nw4r::math::VEC3(pCamera->ctSub.offsetX, 0.0f, 0.0f));
        pCamera->SetTarget(
            at + nw4r::math::VEC3(pCamera->ctSub.offsetX, 0.0f, 0.0f) +
            pCamera->calcShake());
        pCamera->SetUp(nw4r::math::VEC3(0.0f, 1.0f, 0.0f));

        pCamera->ctSub.unk_0x9C = pConst->GetPosition() - lastPos;
        pCamera->ctSub.unk_0xA8 = pCamera->GetTarget() - lastTarget;
        pCamera->ctSub.unk_0xB4 = pCamera->projection->fov - lastFov;
    }
}

/**
 * @brief Gets the first blend scale while the player is bowling
 */
float RPBowCamera::fn_8031B388() {
    if (state == BOWLING_CAMERA_STATE_ADJUSTING_SHOT ||
        state == BOWLING_CAMERA_STATE_THROWING) {
        return ctSub.unk_0x98 *
               ((1.0f - params.unk_0x294) * ctSub.unk_0x38 + params.unk_0x294);
    }

    return 1.0f;
}

/**
 * @brief Gets the second blend scale while the player is bowling
 */
float RPBowCamera::fn_8031B3C0() {
    if (state == BOWLING_CAMERA_STATE_ADJUSTING_SHOT ||
        state == BOWLING_CAMERA_STATE_THROWING) {
        return ctSub.unk_0x98 *
               (-params.unk_0x290 * ctSub.unk_0x38 + params.unk_0x290);
    }

    return 1.0f;
}

/**
 * @brief Updates the camera for the current state
 */
extern "C" void fn_8031B3F4(RPBowCamera* pCamera) {
    if (pCamera->state < 0) {
        return;
    }

    if (pCamera->counter < 0) {
        pCamera->counter = 0;
    }

    switch (pCamera->state) {
    case BOWLING_CAMERA_STATE_NORMAL_INITIAL_DEMO:
        if (pCamera->counter == 0) {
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

    case BOWLING_CAMERA_STATE_ADJUSTING_SHOT:
        fn_8031A0E0(pCamera, 0);
        break;
    case BOWLING_CAMERA_STATE_THROWING:
        fn_8031A0E0(pCamera, 1);
        break;
    case BOWLING_CAMERA_STATE_FAILED_TO_BOWL_ERROR:
        fn_8031A0E0(pCamera, 2);
        break;
    case BOWLING_CAMERA_STATE_UNKNOWN_6:
        fn_8031A0E0(pCamera, 3);
        break;

    case BOWLING_CAMERA_STATE_LANE_TRANSITION:
        if (pCamera->counter == 0) {
            if (!pCamera->transitionStyle) {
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

    case BOWLING_CAMERA_STATE_NORMAL_REPLAY:
    case BOWLING_CAMERA_STATE_NORMAL_STRIKE_SPLIT_REPLAY_1:
    case BOWLING_CAMERA_STATE_NORMAL_STRIKE_SPLIT_REPLAY_2:
        fn_80319C98(pCamera, pCamera->state - BOWLING_CAMERA_STATE_NORMAL_REPLAY);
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

            pCamera->ctSub.curveInterpolationFrame = 0;
        }

        pCamera->applyCameraAnimation();

        nw4r::math::VEC3 shake = pCamera->calcShake();
        nw4r::math::VEC3 offset = shake * pCamera->params.unk_0x318;
        pCamera->SetTarget(pCamera->GetTarget() + offset);
        break;
    }

    case BOWLING_CAMERA_STATE_SPIN_CONTROL_REPLAY:
        fn_80319E94(pCamera);
        break;
    case BOWLING_CAMERA_STATE_PICKING_UP_SPARES_REPLAY:
        fn_80319C98(pCamera, 2);
        break;
    }

    pCamera->counter++;
    pCamera->CalcMatrix();
}

/**
 * @brief Resets the camera to its idle state
 */
void RPBowCamera::resetCameraTransform() {
    projection->field_0x18 = 1.0f;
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
    params.unk_0x258 = -1.0f;
    params.unk_0x25C = 160.0f;
    params.unk_0x260 = 0.01f;
    params.unk_0x264 = 10.0f;
    params.unk_0x268 = -150.0f;
    params.unk_0x26C = -15.0f;
    params.unk_0x270 = 0.035f;
    params.unk_0x274 = 191.0f;
    params.unk_0x278 = 2.0f;
    params.unk_0x27C = 0.0f;
    params.unk_0x280 = 20.0f;
    params.unk_0x284 = 20.0f;
    params.unk_0x288 = 35.0f;
    params.unk_0x28C = 6.0f;
    params.unk_0x290 = 0.3f;
    params.unk_0x294 = 0.25f;
    params.unk_0x298 = 0.02f;
    params.unk_0x29C = 5.0f;
    params.unk_0x2A0 = 5.0f;
    params.unk_0x2A4 = 3.0f;
    params.unk_0x2A8 = 0.98f;
    params.unk_0x2AC[0] = 6.0f;
    params.unk_0x2AC[1] = 6.0f;
    params.unk_0x2AC[2] = 6.0f;
    params.unk_0x2AC[3] = 6.0f;
    params.unk_0x2AC[4] = 6.0f;
    params.unk_0x2AC[5] = 6.0f;
    params.unk_0x2AC[6] = 7.0f;
    params.unk_0x2AC[7] = 8.0f;
    params.unk_0x2AC[8] = 9.0f;
    params.unk_0x2AC[9] = 10.0f;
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
    params.unk_0x308 = 0.96f;
    params.unk_0x320 = -0.6f;
    params.unk_0x324 = 0.4f;
    params.unk_0x31C = 0.03f;
    params.unk_0x30C = 0.8f;
    params.unk_0x310 = 3.0f;
    params.unk_0x314 = 20;
    params.unk_0x318 = 0.03f;
}
