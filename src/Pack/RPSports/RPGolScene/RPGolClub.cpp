#include <Pack/RPSports/RPGolScene/RPGolClub.h>

#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolModel.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>

const f32 RPGolClub::UNK_0_2 = 0.2f;

RPGolClub::RPGolClub(int type) : mType(type) {
    mpModel1 = new RPGolModel();
    mpModel2 = new RPGolModel();
}

RPGolClub::~RPGolClub() {}

void RPGolClub::CalcShot(f32 power, f32 minSpeed, f32 maxSpeed, f32 angle,
                         f32 spin, const RPGolVec2& rDir, RPGolVec3* pVel,
                         f32* pSpin) {
    f32 rad = NW4R_MATH_PI / 180.0f * angle;
    RPGolMath::MakeDir(rDir, pVel, rad);
    f32 speed = minSpeed + power * (maxSpeed - minSpeed);
    nw4r::math::VEC3Scale(pVel, pVel, speed);
    *pSpin = spin * power;
}

RPGolModel* RPGolClub::GetModel() const {
    if (RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->unk80) {
        return mpModel1;
    }

    return mpModel2;
}
