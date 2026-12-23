#include <Pack/RPSports/RPGolScene/RPGolCup.h>

#include <Pack/RPSports/RPGolScene/RPGolBall.h>
#include <Pack/RPSports/RPGolScene/RPGolGlobal.h>
#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlMtx.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

static const char* sResourceName = "G3D/glf_cup.brres";
static const char* sModelName = "glf_cup";
static const char* sSideModelName = "glf_cup_side";

void RPGolCup::LoadResource() {
    RPGrpHandle handle = RPGolResourceManager::createModel(
        sResourceName, RPGolResourceManager::EArchive_GameCommon);

    Construct(handle, sModelName, 0, 0, 1, 0, 0, 1);
    mSide.Construct(handle, sSideModelName, 0, 0, 1, 0, 0, 1);
}

void RPGolCup::CalcModel() {
    UpdateMtx();
    Calc();
    mSide.UpdateMtx();
    mSide.Calc();
}

void RPGolCup::SetPos(const RPGolVec3& rPos) {
    *mpPos = rPos;
    UpdateGround();
}

void RPGolCup::UpdateGround() {
    mIsOnGreen = false;

    RPGolKColManager* pKCol = RPGolKColManager::GetInstance();

    RPGolVec2 xz;
    RPGolMath::GetXZ(&xz, *mpPos);

    pKCol->StartColumn(xz, RPGolGlobal::KCOL_DISTANCE);
    while (pKCol->NextColumn()) {
        pKCol->fn_802A4194();

        if (pKCol->GetAttribute() == RPGolKColManager::EAttribute_Green &&
            pKCol->IsInside(1.5f + RPGolBall::fn_8029792C())) {
            mpPos->y = pKCol->GetGroundPos().y;

            RPGolDir dir = mSide.GetDir();
            dir.y = pKCol->GetNormal();
            RPGolUtlMtx::Normalize(&dir);
            dir.y.x = 0.0f;
            dir.y.y = 1.0f;
            dir.y.z = 0.0f;
            mSide.GetDir() = dir;

            mIsOnGreen = true;
            pKCol->SetCup(*mpPos, 1.5f, 3.0f);
        }
    }

    if (!mIsOnGreen) {
        pKCol->ClearCup();
    }

    mSide.GetPos() = *mpPos;
}

f32 RPGolCup::fn_802B7450() {
    return 1.5f;
}

f32 RPGolCup::fn_802B7448() {
    return 1.5f;
}
