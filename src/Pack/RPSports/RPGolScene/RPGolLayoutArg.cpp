#include <Pack/RPSports/RPGolScene/RPGolLayoutArg.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsScore.h>
#include <Pack/RPSystem.h>

static inline f32 Scale(f32 x, f32 s) {
    return s * x;
}

/**
 * @brief Gets the wind speed to show
 * @details The US version shows twice the value. That fits miles per hour for a
 * speed in meters per second.
 */
f32 RPGolLayoutArg::GetWindSpeed() const {
    switch (RP_GET_INSTANCE(RPSysProjectLocal)->getRegion()) {
    case RPSysProjectLocal::ERegion_NTSC_J:
        return mWindSpeed;
    case RPSysProjectLocal::ERegion_NTSC_U:
        return static_cast<int>(mWindSpeed) * 2;
    case RPSysProjectLocal::ERegion_PAL:
        return mWindSpeed;
    default:
        return 0.0f;
    }
}

/**
 * @brief Gets the distance from the ball to the pin, in the unit to show
 *
 * @return Yards, or with mIsFeet set: feet in the US version, meters elsewhere
 */
f32 RPGolLayoutArg::GetPinDistance() const {
    if (!mIsFeet) {
        return Scale(mPinDistance, 0.1093613f);
    }

    switch (RP_GET_INSTANCE(RPSysProjectLocal)->getRegion()) {
    case RPSysProjectLocal::ERegion_NTSC_J:
        return Scale(mPinDistance, 0.1f);
    case RPSysProjectLocal::ERegion_NTSC_U:
        return RPSportsScore::ConvertDistance(Scale(mPinDistance, 0.1f));
    case RPSysProjectLocal::ERegion_PAL:
        return Scale(mPinDistance, 0.1f);
    default:
        return 0.0f;
    }
}

/**
 * @brief Gets the total distance of all shots in Nearpin, in the unit to show
 *
 * @return Feet in the US version, meters elsewhere
 */
f32 RPGolLayoutArg::GetTrainingTotal() const {
    switch (RP_GET_INSTANCE(RPSysProjectLocal)->getRegion()) {
    case RPSysProjectLocal::ERegion_NTSC_J:
        return mTrainingTotal;
    case RPSysProjectLocal::ERegion_NTSC_U:
        return RPSportsScore::ConvertDistance(mTrainingTotal);
    case RPSysProjectLocal::ERegion_PAL:
        return mTrainingTotal;
    default:
        return 0.0f;
    }
}

/**
 * @brief Sets the distance from the ball to the pin
 *
 * @param dist Distance in units of the course (ten per meter)
 * @return Tenths of a foot, rounded, in the US version. -9999 elsewhere
 */
int RPGolLayoutArg::SetPinDistance(f32 dist) {
    mPinDistance = dist;

    if (RP_GET_INSTANCE(RPSysProjectLocal)->getRegion() ==
        RPSysProjectLocal::ERegion_NTSC_U) {
        f32 feet = RPSportsScore::ConvertDistance(Scale(mPinDistance, 0.1f));
        return 10.0f * (0.05f + feet);
    }

    return -9999;
}
