#include <Pack/RPSports/RPGolScene/RPGolCameraTilt.h>

#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlMtx.h>

RPGolCameraTilt::~RPGolCameraTilt() {}

RPGolCameraTilt::RPGolCameraTilt() {
    mType = EType_Tilt;
}

void RPGolCameraTilt::Reset() {
    RPGolDrawManager::GetInstance()->GetSmallScreen()->SetOffsetY(-40.0f);

    RPGolUtlMtx::FromRotX(mpDir, -28.0f * (NW4R_MATH_PI / 180.0f));

    RPGolVec3& rPos = *mpPos;
    const RPGolDir& rDir = *mpDir;
    RPGolVec3 base(0.0f, 30.0f, 0.0f);
    rPos.Set(0.0f, 30.0f, 0.0f);
    rPos.x = base.x + rDir.z.x * 120.0f;
    rPos.y = base.y + rDir.z.y * 120.0f;
    rPos.z = base.z + rDir.z.z * 120.0f;
    mView.fovy = 20.0f;

    RPGolDrawManager::GetInstance()->fn_8029484C(this);
    Apply();
}

void RPGolCameraTilt::Calc() {}
