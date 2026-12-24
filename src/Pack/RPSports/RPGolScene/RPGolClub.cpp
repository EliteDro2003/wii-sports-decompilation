#include <Pack/RPSports/RPGolScene/RPGolClub.h>

#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolModel.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>

const f32 RPGolClub::LOW_BIAS = 0.2f;

RPGolClub::RPGolClub(int type) : mType(type) {
    mpLeftModel = new RPGolModel();
    mpRightModel = new RPGolModel();
}

RPGolClub::~RPGolClub() {}

/**
 * @brief Makes the launch velocity and the spin of a shot
 *
 * @param power Shot power after the curve of the club, 0 to 1. Only the putter
 * can pass more than 1
 * @param minSpeed Speed at no power, in units per step
 * @param maxSpeed Speed at full power, in units per step
 * @param angle Launch angle, in degrees
 * @param spin Spin at full power
 * @param rDir Shot direction on the ground
 * @param[out] pVel Launch velocity
 * @param[out] pSpin Spin that lifts the ball
 */
void RPGolClub::CalcShot(f32 power, f32 minSpeed, f32 maxSpeed, f32 angle,
                         f32 spin, const RPGolVec2& rDir, RPGolVec3* pVel,
                         f32* pSpin) {
    f32 rad = NW4R_MATH_PI / 180.0f * angle;
    RPGolMath::MakeDir(rDir, pVel, rad);
    f32 speed = minSpeed + power * (maxSpeed - minSpeed);
    nw4r::math::VEC3Scale(pVel, pVel, speed);
    *pSpin = spin * power;
}

/**
 * @brief Gets the model for the hand of the current player
 */
RPGolModel* RPGolClub::GetModel() const {
    if (RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->unk80) {
        return mpLeftModel;
    }

    return mpRightModel;
}
