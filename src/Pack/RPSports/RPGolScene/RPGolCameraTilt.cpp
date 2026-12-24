#include <Pack/RPSports/RPGolScene/RPGolCameraTilt.h>

#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlMtx.h>

/**
 * @brief Moves a point along a direction
 */
static inline void Move(RPGolVec3* pOut, const RPGolVec3& rPos,
                        const RPGolVec3& rDir, f32 dist) {
    pOut->x = rPos.x + rDir.x * dist;
    pOut->y = rPos.y + rDir.y * dist;
    pOut->z = rPos.z + rDir.z * dist;
}

RPGolCameraTilt::~RPGolCameraTilt() {}

RPGolCameraTilt::RPGolCameraTilt() {
    mType = EType_Tilt;
}

/**
 * @brief Sets the view, and moves the picture inside its window
 * @details The camera looks down at 28 degrees, at a point that is 120 units
 * away and 30 units above the origin.
 */
void RPGolCameraTilt::Reset() {
    RPGolDrawManager::GetInstance()->GetSmallScreen()->SetOffsetY(-40.0f);

    RPGolUtlMtx::FromRotX(mpDir, -28.0f * (NW4R_MATH_PI / 180.0f));

    RPGolVec3* pPos = mpPos;
    const RPGolVec3& rZ = mpDir->z;
    pPos->Set(0.0f, 30.0f, 0.0f);
    Move(pPos, RPGolVec3(0.0f, 30.0f, 0.0f), rZ, 120.0f);
    mView.fovy = 20.0f;

    RPGolDrawManager::GetInstance()->SetSmallFovy(this);
    Apply();
}

void RPGolCameraTilt::Calc() {}
