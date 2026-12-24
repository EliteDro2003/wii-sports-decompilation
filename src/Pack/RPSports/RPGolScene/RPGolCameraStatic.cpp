#include <Pack/RPSports/RPGolScene/RPGolCameraStatic.h>

RPGolCameraStatic::~RPGolCameraStatic() {}

/**
 * @brief Sets the view once
 * @details RPGolCameraManager does not call Calc or Apply for this camera.
 */
RPGolCameraStatic::RPGolCameraStatic() {
    mType = EType_Static;

    RPGolDir& rDir = *mpDir;
    rDir.x.x = 1.0f;
    rDir.x.y = 0.0f;
    rDir.x.z = 0.0f;
    rDir.y.x = 0.0f;
    rDir.y.y = 1.0f;
    rDir.y.z = 0.0f;
    rDir.z.x = 0.0f;
    rDir.z.y = 0.0f;
    rDir.z.z = 1.0f;
    mpPos->Set(0.0f, 0.0f, 100.0f);

    Apply();
}

void RPGolCameraStatic::Calc() {}
