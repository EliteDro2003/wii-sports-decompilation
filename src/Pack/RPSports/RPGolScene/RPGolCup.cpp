#include <Pack/RPSports/RPGolScene/RPGolCup.h>

#include <Pack/RPSports/RPGolScene/RPGolBall.h>
#include <Pack/RPSports/RPGolScene/RPGolGlobal.h>
#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlMtx.h>

// MATCH: The functions are written in reverse address order (-inline deferred).

//! Radius and depth of the hole in the collision
#define CUP_RADIUS 1.5f
#define CUP_DEPTH 3.0f

static const char* sResourceName = "G3D/glf_cup.brres";
static const char* sModelName = "glf_cup";
static const char* sSideModelName = "glf_cup_side";

/**
 * @brief Loads the models of the cup and of its inside
 */
void RPGolCup::LoadResource() {
    RPGrpHandle handle = RPGolResourceManager::createModel(
        sResourceName, RPGolResourceManager::EArchive_GameCommon);

    Construct(handle, sModelName, 0, 0, 1, 0, 0, 1);
    mSide.Construct(handle, sSideModelName, 0, 0, 1, 0, 0, 1);
}

/**
 * @brief Updates the models for this frame
 */
void RPGolCup::CalcModel() {
    UpdateMtx();
    Calc();
    mSide.UpdateMtx();
    mSide.Calc();
}

/**
 * @brief Moves the cup, and makes its hole in the green
 */
void RPGolCup::SetPos(const RPGolVec3& rPos) {
    *mpPos = rPos;
    UpdateGround();
}

/**
 * @brief Puts the cup on the green, and makes the hole in the collision
 * @details The hole must fit into one triangle of the green, with room for the
 * ball around it. Without such a triangle there is no hole.
 */
void RPGolCup::UpdateGround() {
    mIsOnGreen = false;

    RPGolKColManager* pKCol = RPGolKColManager::GetInstance();

    RPGolVec2 xz;
    RPGolMath::GetXZ(&xz, *mpPos);

    pKCol->StartColumn(xz, RPGolGlobal::KCOL_DISTANCE);
    while (pKCol->NextColumn()) {
        pKCol->fn_802A4194();

        if (pKCol->GetAttribute() == RPGolKColManager::EAttribute_Green &&
            pKCol->IsInside(CUP_RADIUS + RPGolBall::GetRadius())) {
            mpPos->y = pKCol->GetGroundPos().y;

            // The edge follows the slope of the green, but the walls stay
            // vertical
            RPGolDir dir = mSide.GetDir();
            dir.y = pKCol->GetNormal();
            RPGolUtlMtx::Normalize(&dir);
            dir.y.x = 0.0f;
            dir.y.y = 1.0f;
            dir.y.z = 0.0f;
            mSide.GetDir() = dir;

            mIsOnGreen = true;
            pKCol->SetCup(*mpPos, CUP_RADIUS, CUP_DEPTH);
        }
    }

    if (!mIsOnGreen) {
        pKCol->ClearCup();
    }

    mSide.GetPos() = *mpPos;
}

f32 RPGolCup::GetDrawRadius() {
    return CUP_RADIUS;
}

f32 RPGolCup::GetRadius() {
    return CUP_RADIUS;
}
