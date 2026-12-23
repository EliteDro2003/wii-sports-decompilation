#include <Pack/RPSports/RPGolScene/RPGolClubIR.h>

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

f32 RPGolClubIR::sPowerRates[ATTR_NUM];

RPGolClubIR::~RPGolClubIR() {}

RPGolClubIR::RPGolClubIR() : RPGolClub(1) {
    sPowerRates[0] = 1.0f;
    sPowerRates[1] = 1.0f;
    sPowerRates[2] = 0.8f;
    sPowerRates[3] = 0.6f;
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

void RPGolClubIR::Shoot(f32 power, const RPGolVec2& rDir, u16 /* attr */,
                        RPGolVec3* pVel, f32* pSpin) {
    f32 rate = RPGolMathTrig::fn_802A3CF4(0.656f, power > 1.0f ? 1.0f : power);
    CalcShot(rate, 0.02f, 2.3f, 25.0f, 0.5f, rDir, pVel, pSpin);
}

void RPGolClubIR::VF_0x10(f32 power, f32* pOut) {
    *pOut = 0.6f * power;
}

int RPGolClubIR::GetMaxDistance() const {
    return 160;
}

int RPGolClubIR::GetDistance() const {
    return 146;
}

f32 RPGolClubIR::VF_0x30() const {
    return 8.7f;
}

f32 RPGolClubIR::VF_0x34() const {
    return 3.0f;
}

f32 RPGolClubIR::VF_0x14(f32 start, f32 time, u16 /* attr */) {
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

f32 RPGolClubIR::ToShotPower(f32 power, u16 attr) {
    power *= sPowerRates[attr];

    f32 mid = RPGolUtlInline::MapBias(0.55f, 0.2f, RPGolSwing::MIN_POWER, 1.0f,
                                      RPGolSwing::MIN_POWER, 1.0f);

    f32 shot;
    if (power > 0.2f) {
        shot = RPGolUtlInline::MapBias(0.55f, power, RPGolSwing::MIN_POWER,
                                       1.0f, RPGolSwing::MIN_POWER, 1.0f);
    } else {
        shot = RPGolUtlInline::MapBias(UNK_0_2, power, RPGolSwing::MIN_POWER,
                                       0.2f, RPGolSwing::MIN_POWER, mid);
    }

    if (attr == 2) {
        return fn_8029683C(shot, RPGolSwing::MIN_POWER, 1.0f);
    }

    if (attr == 3) {
        return fn_8029683C(shot, RPGolSwing::MIN_POWER, 0.75f);
    }

    return nw4r::ut::Max(shot, RPGolSwing::MIN_POWER);
}

f32 RPGolClubIR::ToSwingPower(f32 power, u16 attr) {
    f32 mid = RPGolUtlInline::MapBias(0.55f, 0.2f, RPGolSwing::MIN_POWER, 1.0f,
                                      RPGolSwing::MIN_POWER, 1.0f);

    f32 swing;
    if (power > mid) {
        swing = RPGolUtlInline::MapBiasInv(0.55f, power, RPGolSwing::MIN_POWER,
                                           1.0f, RPGolSwing::MIN_POWER, 1.0f);
    } else {
        swing = RPGolUtlInline::MapBiasInv(UNK_0_2, power,
                                           RPGolSwing::MIN_POWER, mid,
                                           RPGolSwing::MIN_POWER, 0.2f);
    }

    return swing / sPowerRates[attr];
}

f32 RPGolClubIR::VF_0x38() const {
    return 0.041f;
}

f32 RPGolClubIR::VF_0x20(f32 power, u16 attr) {
    return 2.3f * ToShotPower(power, attr);
}

f32 RPGolClubIR::VF_0x24(f32 power, u16 attr) {
    return 1.8f * ToShotPower(power, attr);
}

f32 RPGolClubIR::GetPowerLimit() const {
    u16 attr =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mGroundAttr;
    if (attr == 2) {
        return 0.5f;
    }

    if (attr == 3) {
        return 0.25f;
    }

    return 1.0f;
}
