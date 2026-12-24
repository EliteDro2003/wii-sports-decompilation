#include <Pack/RPSports/RPGolScene/RPGolClubPT.h>

#include <Pack/RPSports/RPGolScene/RPGolMathTrig.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolSwing.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlInline.h>

#include <nw4r/ut.h>

extern "C" {
void fn_802AA6B0(); // Does nothing
f32 fn_8029683C(f32 x, f32 min, f32 max); // Clamps a value
}

//! Bias of the power curve above LOW_SWING_POWER
#define POWER_BIAS 0.42f
//! Below this swing power, the shot power follows a curve with LOW_BIAS
#define LOW_SWING_POWER 0.15f

f32 RPGolClubPT::sPowerRates[ATTR_NUM];

RPGolClubPT::~RPGolClubPT() {}

/**
 * @brief Creates the putter, type RPGolClubManager::EClub_PT
 */
RPGolClubPT::RPGolClubPT() : RPGolClub(3) {
    sPowerRates[RPGolKColManager::EAttribute_None] = 1.0f;
    sPowerRates[RPGolKColManager::EAttribute_Fairway] = 1.0f;
    sPowerRates[RPGolKColManager::EAttribute_Rough] = 1.0f;
    sPowerRates[RPGolKColManager::EAttribute_Bunker] = 1.0f;
    sPowerRates[RPGolKColManager::EAttribute_OB] = 1.0f;
    sPowerRates[RPGolKColManager::EAttribute_OB2] = 1.0f;
    sPowerRates[RPGolKColManager::EAttribute_Green] = 1.0f;
    sPowerRates[RPGolKColManager::EAttribute_Water] = 1.0f;
    sPowerRates[RPGolKColManager::EAttribute_Forest] = 1.0f;
    sPowerRates[RPGolKColManager::EAttribute_GreenEdge] = 1.0f;
    sPowerRates[RPGolKColManager::EAttribute_CupSide] = 1.0f;
    sPowerRates[RPGolKColManager::EAttribute_Cup] = 1.0f;
    sPowerRates[RPGolKColManager::EAttribute_Cliff] = 1.0f;
    sPowerRates[RPGolKColManager::EAttribute_Valley] = 1.0f;
    sPowerRates[RPGolKColManager::EAttribute_Target] = 1.0f;
    sPowerRates[RPGolKColManager::EAttribute_Tee] = 1.0f;
    sPowerRates[RPGolKColManager::EAttribute_SandOB] = 1.0f;

    fn_802AA6B0();
}

void RPGolClubPT::Shoot(f32 power, const RPGolVec2& rDir, u16 /* attr */,
                        RPGolVec3* pVel, f32* pSpin) {
    f32 rate = RPGolMathTrig::fn_802A3CF4(0.63f, power);
    CalcShot(rate, 0.004f, 0.41f, 0.0f, 0.0f, rDir, pVel, pSpin);
}

void RPGolClubPT::CalcSideSpin(f32 /* over */, f32* pSideSpin) {
    *pSideSpin = 0.0f;
}

int RPGolClubPT::GetMaxDistance() const {
    return 20;
}

int RPGolClubPT::GetDistance() const {
    return 20;
}

f32 RPGolClubPT::GetStanceDistance() const {
    return 5.5f;
}

f32 RPGolClubPT::GetPostureAngle() const {
    return 0.0f;
}

f32 RPGolClubPT::CalcOverPower(f32 /* limit */, f32 /* power */,
                               u16 /* attr */) {
    return 0.0f;
}

/**
 * @brief Converts the swing power to the shot power
 * @details The ground scales the swing power first. Then there are two curves,
 * which meet at LOW_SWING_POWER. In the rough and the bunker the result is at
 * most a full shot.
 */
f32 RPGolClubPT::ToShotPower(f32 power, u16 attr) {
    power *= sPowerRates[attr];

    f32 mid = RPGolUtlInline::MapBias(POWER_BIAS, RPGolSwing::MIN_POWER_PT,
                                      1.0f, RPGolSwing::MIN_POWER_PT, 1.0f,
                                      LOW_SWING_POWER);

    f32 shot;
    if (power > LOW_SWING_POWER) {
        shot = RPGolUtlInline::MapBias(POWER_BIAS, RPGolSwing::MIN_POWER_PT,
                                       1.0f, RPGolSwing::MIN_POWER_PT, 1.0f,
                                       power);
    } else {
        shot = RPGolUtlInline::MapBias(LOW_BIAS, RPGolSwing::MIN_POWER_PT, mid,
                                       RPGolSwing::MIN_POWER_PT,
                                       LOW_SWING_POWER, power);
    }

    if (attr == RPGolKColManager::EAttribute_Rough) {
        return fn_8029683C(shot, RPGolSwing::MIN_POWER_PT, 1.0f);
    }

    if (attr == RPGolKColManager::EAttribute_Bunker) {
        return fn_8029683C(shot, RPGolSwing::MIN_POWER_PT, 1.0f);
    }

    return nw4r::ut::Max(shot, RPGolSwing::MIN_POWER_PT);
}

/**
 * @brief Converts the shot power to the swing power
 * @details Undoes the curves and the scale of ToShotPower, but not its limits.
 */
f32 RPGolClubPT::ToSwingPower(f32 power, u16 attr) {
    f32 mid = RPGolUtlInline::MapBias(POWER_BIAS, RPGolSwing::MIN_POWER_PT,
                                      1.0f, RPGolSwing::MIN_POWER_PT, 1.0f,
                                      LOW_SWING_POWER);

    f32 swing;
    if (power > mid) {
        swing =
            RPGolUtlInline::MapBiasInv(POWER_BIAS, RPGolSwing::MIN_POWER_PT,
                                       1.0f, RPGolSwing::MIN_POWER_PT, 1.0f,
                                       power);
    } else {
        swing =
            RPGolUtlInline::MapBiasInv(LOW_BIAS, RPGolSwing::MIN_POWER_PT,
                                       LOW_SWING_POWER,
                                       RPGolSwing::MIN_POWER_PT, mid, power);
    }

    return swing / sPowerRates[attr];
}

f32 RPGolClubPT::GetSpeedScale() const {
    return 0.15f;
}

f32 RPGolClubPT::GetSwingVolume(f32 power, u16 attr) {
    return 2.0f * ToShotPower(power, attr);
}

f32 RPGolClubPT::GetImpactPower(f32 power, u16 attr) {
    return 1.5f * ToShotPower(power, attr);
}

/**
 * @brief Gets the shot power at which the gauge warns the player
 * @details The putter has no side spin, so the limit only changes the gauge and
 * starts its sound and rumble. The rough and the bunker allow almost nothing.
 */
f32 RPGolClubPT::GetPowerLimit() const {
    u16 attr =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mGroundAttr;
    if (attr == RPGolKColManager::EAttribute_Rough) {
        return 0.01f;
    }

    if (attr == RPGolKColManager::EAttribute_Bunker) {
        return 0.01f;
    }

    return 1.0f;
}
