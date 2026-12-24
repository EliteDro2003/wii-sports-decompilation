#include <Pack/RPSports/RPGolScene/RPGolClubWD.h>

#include <Pack/RPSports/RPGolScene/RPGolGlobal.h>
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

f32 RPGolClubWD::sPowerRates[ATTR_NUM];

RPGolClubWD::~RPGolClubWD() {}

RPGolClubWD::RPGolClubWD() : RPGolClub(0) {
    sPowerRates[0] = 1.0f;
    sPowerRates[1] = 1.0f;
    sPowerRates[2] = 0.6f;
    sPowerRates[3] = 0.4f;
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

void RPGolClubWD::Shoot(f32 power, const RPGolVec2& rDir, u16 /* attr */,
                        RPGolVec3* pVel, f32* pSpin) {
    f32 rate = RPGolMathTrig::fn_802A3CF4(0.7f, power > 1.0f ? 1.0f : power);
    CalcShot(rate, 0.02f, 3.32f, 11.0f, 0.7f, rDir, pVel, pSpin);
}

void RPGolClubWD::CalcSideSpin(f32 power, f32* pOut) {
    *pOut = 0.5f * power;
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

f32 RPGolClubWD::CalcOverPower(f32 start, f32 time, u16 /* attr */) {
    f32 t = nw4r::ut::Min(time, RPGolGlobal::MAX_POWER) - start;
    if (t <= 0.0f) {
        return 0.0f;
    }

    f32 speed;
    if (t < RPGolGlobal::STEP_TIME) {
        speed =
            RPGolUtlInline::Map(0.2f, 1.0f, 0.0f, RPGolGlobal::STEP_TIME, t);
    } else {
        speed = RPGolUtlInline::Map(1.0f, RPGolSwing::sOverMax,
                                    RPGolGlobal::STEP_TIME, 1.0f, t);
    }

    return nw4r::ut::Max(speed, 0.2f);
}

f32 RPGolClubWD::ToShotPower(f32 power, u16 attr) {
    power *= sPowerRates[attr];

    f32 mid = RPGolUtlInline::MapBias(0.6f, RPGolSwing::MIN_POWER, 1.0f,
                                      RPGolSwing::MIN_POWER, 1.0f, 0.2f);

    f32 shot;
    if (power > 0.2f) {
        shot = RPGolUtlInline::MapBias(0.6f, RPGolSwing::MIN_POWER, 1.0f,
                                       RPGolSwing::MIN_POWER, 1.0f, power);
    } else {
        shot = RPGolUtlInline::MapBias(LOW_BIAS, RPGolSwing::MIN_POWER, mid,
                                       RPGolSwing::MIN_POWER, 0.2f, power);
    }

    if (attr == 2) {
        return fn_8029683C(shot, RPGolSwing::MIN_POWER, 0.75f);
    }

    if (attr == 3) {
        return fn_8029683C(shot, RPGolSwing::MIN_POWER, 0.25f);
    }

    return nw4r::ut::Max(shot, RPGolSwing::MIN_POWER);
}

f32 RPGolClubWD::ToSwingPower(f32 power, u16 attr) {
    f32 mid = RPGolUtlInline::MapBias(0.6f, RPGolSwing::MIN_POWER, 1.0f,
                                      RPGolSwing::MIN_POWER, 1.0f, 0.2f);

    f32 swing;
    if (power > mid) {
        swing = RPGolUtlInline::MapBiasInv(0.6f, RPGolSwing::MIN_POWER, 1.0f,
                                           RPGolSwing::MIN_POWER, 1.0f, power);
    } else {
        swing = RPGolUtlInline::MapBiasInv(LOW_BIAS, RPGolSwing::MIN_POWER,
                                           0.2f, RPGolSwing::MIN_POWER, mid,
                                           power);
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

f32 RPGolClubWD::GetPowerLimit() const {
    u16 attr =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mGroundAttr;
    if (attr == 2) {
        return 0.5f;
    }

    if (attr == 3) {
        return 0.01f;
    }

    return 1.0f;
}
