#include <Pack/RPSports/RPGolScene/RPGolClubWD.h>

#include <Pack/RPSports/RPGolScene/RPGolGlobal.h>
#include <Pack/RPSports/RPGolScene/RPGolMathTrig.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolSwing.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlInline.h>

#include <nw4r/ut.h>

extern "C" {
void fn_802AA6B0(); // Does nothing
f32 RPGolTreeClamp(f32 x, f32 min, f32 max); // Clamps a value
}

//! Bias of the power curve above LOW_SWING_POWER
#define POWER_BIAS 0.6f
//! Below this swing power, the shot power follows a curve with LOW_BIAS
#define LOW_SWING_POWER 0.2f

f32 RPGolClubWD::sPowerRates[ATTR_NUM];

RPGolClubWD::~RPGolClubWD() {}

/**
 * @brief Creates the wood, type RPGolClubManager::EClub_WD
 */
RPGolClubWD::RPGolClubWD() : RPGolClub(0) {
    sPowerRates[RPGolKColManager::EAttribute_None] = 1.0f;
    sPowerRates[RPGolKColManager::EAttribute_Fairway] = 1.0f;
    sPowerRates[RPGolKColManager::EAttribute_Rough] = 0.6f;
    sPowerRates[RPGolKColManager::EAttribute_Bunker] = 0.4f;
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

void RPGolClubWD::Shoot(f32 power, const RPGolVec2& rDir, u16 /* attr */,
                        RPGolVec3* pVel, f32* pSpin) {
    f32 rate = RPGolMathTrig::Bias(0.7f, power > 1.0f ? 1.0f : power);
    CalcShot(rate, 0.02f, 3.32f, 11.0f, 0.7f, rDir, pVel, pSpin);
}

void RPGolClubWD::CalcSideSpin(f32 over, f32* pSideSpin) {
    *pSideSpin = 0.5f * over;
}

int RPGolClubWD::GetMaxDistance() const {
    return 271;
}

int RPGolClubWD::GetDistance() const {
    return 240;
}

f32 RPGolClubWD::GetStanceDistance() const {
    return 9.1f;
}

f32 RPGolClubWD::GetPostureAngle() const {
    return 2.0f;
}

/**
 * @brief Gets the excess power of a shot
 * @details Any excess counts at least 0.2. A quarter of a full shot above the
 * limit gives 1, and a full shot above it RPGolSwing::sOverMax.
 */
f32 RPGolClubWD::CalcOverPower(f32 limit, f32 power, u16 /* attr */) {
    f32 excess = nw4r::ut::Min(power, RPGolGlobal::MAX_POWER) - limit;
    if (excess <= 0.0f) {
        return 0.0f;
    }

    f32 over;
    if (excess < RPGolGlobal::STEP_TIME) {
        over = RPGolUtlInline::Map(0.2f, 1.0f, 0.0f, RPGolGlobal::STEP_TIME,
                                   excess);
    } else {
        over = RPGolUtlInline::Map(1.0f, RPGolSwing::sOverMax,
                                   RPGolGlobal::STEP_TIME, 1.0f, excess);
    }

    return nw4r::ut::Max(over, 0.2f);
}

/**
 * @brief Converts the swing power to the shot power
 * @details The ground scales the swing power first. Then there are two curves,
 * which meet at LOW_SWING_POWER. The rough and the bunker also limit the
 * result.
 */
f32 RPGolClubWD::ToShotPower(f32 power, u16 attr) {
    power *= sPowerRates[attr];

    f32 mid = RPGolUtlInline::MapBias(POWER_BIAS, RPGolSwing::MIN_POWER, 1.0f,
                                      RPGolSwing::MIN_POWER, 1.0f,
                                      LOW_SWING_POWER);

    f32 shot;
    if (power > LOW_SWING_POWER) {
        shot = RPGolUtlInline::MapBias(POWER_BIAS, RPGolSwing::MIN_POWER, 1.0f,
                                       RPGolSwing::MIN_POWER, 1.0f, power);
    } else {
        shot = RPGolUtlInline::MapBias(LOW_BIAS, RPGolSwing::MIN_POWER, mid,
                                       RPGolSwing::MIN_POWER, LOW_SWING_POWER,
                                       power);
    }

    if (attr == RPGolKColManager::EAttribute_Rough) {
        return RPGolTreeClamp(shot, RPGolSwing::MIN_POWER, 0.75f);
    }

    if (attr == RPGolKColManager::EAttribute_Bunker) {
        return RPGolTreeClamp(shot, RPGolSwing::MIN_POWER, 0.25f);
    }

    return nw4r::ut::Max(shot, RPGolSwing::MIN_POWER);
}

/**
 * @brief Converts the shot power to the swing power
 * @details Undoes the curves and the scale of ToShotPower, but not its limits.
 */
f32 RPGolClubWD::ToSwingPower(f32 power, u16 attr) {
    f32 mid = RPGolUtlInline::MapBias(POWER_BIAS, RPGolSwing::MIN_POWER, 1.0f,
                                      RPGolSwing::MIN_POWER, 1.0f,
                                      LOW_SWING_POWER);

    f32 swing;
    if (power > mid) {
        swing = RPGolUtlInline::MapBiasInv(POWER_BIAS, RPGolSwing::MIN_POWER,
                                           1.0f, RPGolSwing::MIN_POWER, 1.0f,
                                           power);
    } else {
        swing = RPGolUtlInline::MapBiasInv(LOW_BIAS, RPGolSwing::MIN_POWER,
                                           LOW_SWING_POWER,
                                           RPGolSwing::MIN_POWER, mid, power);
    }

    return swing / sPowerRates[attr];
}

f32 RPGolClubWD::GetSpeedScale() const {
    return 0.037f;
}

f32 RPGolClubWD::GetSwingVolume(f32 power, u16 attr) {
    return 1.6f * ToShotPower(power, attr);
}

f32 RPGolClubWD::GetImpactPower(f32 power, u16 attr) {
    return 1.3f * ToShotPower(power, attr);
}

/**
 * @brief Gets the highest shot power without side spin
 * @details The rough allows half a shot. The bunker allows less than the lowest
 * shot power, so each shot from there gets side spin.
 */
f32 RPGolClubWD::GetPowerLimit() const {
    u16 attr =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mGroundAttr;
    if (attr == RPGolKColManager::EAttribute_Rough) {
        return 0.5f;
    }

    if (attr == RPGolKColManager::EAttribute_Bunker) {
        return 0.01f;
    }

    return 1.0f;
}
