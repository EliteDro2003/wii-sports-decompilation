#include <Pack/RPSports/RPGolScene/RPGolLayoutArg.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsScore.h>
#include <Pack/RPSystem.h>

static inline f32 Scale(f32 x, f32 s) {
    return s * x;
}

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

f32 RPGolLayoutArg::GetShotDistance() const {
    if (!mIsFeet) {
        return Scale(mShotDistance, 0.1093613f);
    }

    switch (RP_GET_INSTANCE(RPSysProjectLocal)->getRegion()) {
    case RPSysProjectLocal::ERegion_NTSC_J:
        return Scale(mShotDistance, 0.1f);
    case RPSysProjectLocal::ERegion_NTSC_U:
        return RPSportsScore::ConvertDistance(Scale(mShotDistance, 0.1f));
    case RPSysProjectLocal::ERegion_PAL:
        return Scale(mShotDistance, 0.1f);
    default:
        return 0.0f;
    }
}

f32 RPGolLayoutArg::GetPinDistance() const {
    switch (RP_GET_INSTANCE(RPSysProjectLocal)->getRegion()) {
    case RPSysProjectLocal::ERegion_NTSC_J:
        return mPinDistance;
    case RPSysProjectLocal::ERegion_NTSC_U:
        return RPSportsScore::ConvertDistance(mPinDistance);
    case RPSysProjectLocal::ERegion_PAL:
        return mPinDistance;
    default:
        return 0.0f;
    }
}

int RPGolLayoutArg::SetShotDistance(f32 dist) {
    mShotDistance = dist;

    if (RP_GET_INSTANCE(RPSysProjectLocal)->getRegion() ==
        RPSysProjectLocal::ERegion_NTSC_U) {
        f32 feet = RPSportsScore::ConvertDistance(Scale(mShotDistance, 0.1f));
        return 10.0f * (0.05f + feet);
    }

    return -9999;
}
