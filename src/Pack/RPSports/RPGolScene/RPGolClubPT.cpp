#include <Pack/RPSports/RPGolScene/RPGolClubPT.h>

#include <Pack/RPSports/RPGolScene/RPGolMathTrig.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolSwing.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlInline.h>

#include <nw4r/ut.h>

// TODO: These belong to other units that have no header yet.
extern "C" {
void fn_802AA6B0();
f32 fn_8029683C(f32 x, f32 min, f32 max); // clamp
}

f32 RPGolClubPT::sPowerRates[ATTR_NUM];

RPGolClubPT::~RPGolClubPT() {}

RPGolClubPT::RPGolClubPT() : RPGolClub(3) {
    sPowerRates[0] = 1.0f;
    sPowerRates[1] = 1.0f;
    sPowerRates[2] = 1.0f;
    sPowerRates[3] = 1.0f;
    sPowerRates[4] = 1.0f;
    sPowerRates[5] = 1.0f;
    sPowerRates[6] = 1.0f;
    sPowerRates[7] = 1.0f;
    sPowerRates[8] = 1.0f;
    sPowerRates[9] = 1.0f;
    sPowerRates[10] = 1.0f;
    sPowerRates[11] = 1.0f;
    sPowerRates[12] = 1.0f;
    sPowerRates[13] = 1.0f;
    sPowerRates[14] = 1.0f;
    sPowerRates[15] = 1.0f;
    sPowerRates[16] = 1.0f;

    fn_802AA6B0();
}

void RPGolClubPT::Shoot(f32 power, const RPGolVec2& rDir, u16 /* attr */,
                        RPGolVec3* pVel, f32* pSpin) {
    f32 rate = RPGolMathTrig::fn_802A3CF4(0.63f, power);
    CalcShot(rate, 0.004f, 0.41f, 0.0f, 0.0f, rDir, pVel, pSpin);
}

void RPGolClubPT::CalcSideSpin(f32 /* power */, f32* pOut) {
    *pOut = 0.0f;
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

f32 RPGolClubPT::CalcOverPower(f32 /* start */, f32 /* time */,
                               u16 /* attr */) {
    return 0.0f;
}

f32 RPGolClubPT::ToShotPower(f32 power, u16 attr) {
    power *= sPowerRates[attr];

    f32 mid = RPGolUtlInline::MapBias(0.42f, RPGolSwing::MIN_POWER_PT, 1.0f,
                                      RPGolSwing::MIN_POWER_PT, 1.0f, 0.15f);

    f32 shot;
    if (power > 0.15f) {
        shot = RPGolUtlInline::MapBias(0.42f, RPGolSwing::MIN_POWER_PT, 1.0f,
                                       RPGolSwing::MIN_POWER_PT, 1.0f, power);
    } else {
        shot = RPGolUtlInline::MapBias(LOW_BIAS, RPGolSwing::MIN_POWER_PT, mid,
                                       RPGolSwing::MIN_POWER_PT, 0.15f, power);
    }

    if (attr == 2) {
        return fn_8029683C(shot, RPGolSwing::MIN_POWER_PT, 1.0f);
    }

    if (attr == 3) {
        return fn_8029683C(shot, RPGolSwing::MIN_POWER_PT, 1.0f);
    }

    return nw4r::ut::Max(shot, RPGolSwing::MIN_POWER_PT);
}

f32 RPGolClubPT::ToSwingPower(f32 power, u16 attr) {
    f32 mid = RPGolUtlInline::MapBias(0.42f, RPGolSwing::MIN_POWER_PT, 1.0f,
                                      RPGolSwing::MIN_POWER_PT, 1.0f, 0.15f);

    f32 swing;
    if (power > mid) {
        swing =
            RPGolUtlInline::MapBiasInv(0.42f, RPGolSwing::MIN_POWER_PT, 1.0f,
                                       RPGolSwing::MIN_POWER_PT, 1.0f, power);
    } else {
        swing =
            RPGolUtlInline::MapBiasInv(LOW_BIAS, RPGolSwing::MIN_POWER_PT,
                                       0.15f, RPGolSwing::MIN_POWER_PT, mid,
                                       power);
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

f32 RPGolClubPT::GetPowerLimit() const {
    u16 attr =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mGroundAttr;
    if (attr == 2) {
        return 0.01f;
    }

    if (attr == 3) {
        return 0.01f;
    }

    return 1.0f;
}
