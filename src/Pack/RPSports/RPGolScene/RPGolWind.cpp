#include <Pack/RPSports/RPGolScene/RPGolWind.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraManager.h>
#include <Pack/RPSports/RPGolScene/RPGolEffect.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolSystemSound.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlInline.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlMtx.h>
#include <Pack/RPUtility/RPUtlRandom.h>

#include <nw4r/math.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

// NOTE: See RPGolTree.cpp about this function
extern "C" f32 fn_8029683C(f32 x, f32 min, f32 max);

static const char* sResourceName = "G3D/glf_wind.brres";
static const char* sGroundName = "glf_windGround";
static const char* sArrowName = "glf_windArrow";

RPGolWind::~RPGolWind() {}

RPGolWind::RPGolWind() {
    mpEffect = new RPSysEffect("Gol_wind", 0, 0);
    mBaseAngle = 0.0f;
    mSpeedF = 0.0f;
    mSpeed = 0;
    mAngle = 0.0f;
    mpSound = new RPGolSystemSound();
}

void RPGolWind::Set(int dir, int speed) {
    f32 angle = 2.0f * NW4R_MATH_PI * dir / 8.0f;
    mSpeedF = speed;
    mSpeed = mSpeedF;
    mAngle = mBaseAngle = angle;
    RPGolFieldManager::GetInstance()->SetPinWind(mSpeed, mAngle);
}

void RPGolWind::LoadResource() {
    RPGrpHandle handle = RPGolResourceManager::createModel(
        sResourceName, RPGolResourceManager::EArchive_GameCommon);

    mGround.Construct(handle, sGroundName, 1, 3, 1, 0, 0, 1);
    mArrow.Construct(handle, sArrowName, 1, 3, 1, 0, 0, 1);
    mArrow.RegistAnim(handle, RPGrpModelAnm::Anm_TexSrt, sArrowName, true);
    mArrow.RegistAnim(handle, RPGrpModelAnm::Anm_Clr, sArrowName, false);
}

/**
 * @brief Moves a point along a direction
 */
static inline void AddScaled(RPGolVec3* pOut, const RPGolVec3& rVec, f32 t) {
    pOut->x += rVec.x * t;
    pOut->y += rVec.y * t;
    pOut->z += rVec.z * t;
}

/**
 * @brief Maps a value from one range to another, without a limit
 *
 * NOTE: Same result as RPGolUtlInline::Map, and the same helper as in
 * RPGolClubManager.cpp. Only this order of the assignments gives the registers
 * of the original.
 */
static inline f32 MapRange(f32 x, f32 inMin, f32 inMax, f32 outMin,
                           f32 outMax) {
    f32 range = inMax;
    range -= inMin;
    f32 zero = 0.0f;
    if (zero == range) {
        return outMin;
    }
    return outMin + (outMax - outMin) * (x - inMin) / range;
}

void RPGolWind::Calc() {
    mArrow.GetModel()->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_Clr, 0,
                                               mSpeed * 2);
    mArrow.GetModel()->GetModelAnm()->SetUpdateRate(
        RPGrpModelAnm::Anm_TexSrt, 0,
        RPGolUtlInline::Clamp(
            RPGolUtlInline::Map(mSpeed, 0.0f, 15.0f, 0.7f, 2.0f), 0.7f, 2.0f));
    mArrow.UpdateFrame();

    RPGolDir dir;
    f32 shotAngle =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mShotAngle;
    RPGolUtlMtx::FromRotY(&dir, NW4R_MATH_PI + (mAngle - shotAngle));
    mArrow.GetDir() = dir;

    if (mSpeed > 0 &&
        !RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->IsOnGreen()) {
        mpEffect->create();

        const RPGolCameraBase* pCamera =
            RPGolCameraManager::GetInstance()->GetCurrent();
        RPGolPose pose;
        pose.pos = pCamera->GetView().pos;
        AddScaled(&pose.pos, pCamera->GetView().dir.z, -200.0f);
        RPGolUtlMtx::FromRotY(&pose.dir, NW4R_MATH_PI + mAngle);
        mpEffect->setMtx(pose.ToMtx());

        f32 speed = mSpeedF;
        f32 ratio = MapRange(speed, 1.0f, 15.0f, 0.5f, 2.0f);
        mpEffect->setEmitRatio(ratio);
        mpEffect->update();
    } else {
        mpEffect->forceKill();
    }

    if (mSpeedF > 0.0f) {
        RPGolVec2 dirXZ;
        RPGolCameraManager::GetInstance()->GetCurrent()->GetDirXZ(&dirXZ);
        f32 angle = mAngle - RPGolMath::ToAngle(dirXZ);
        int pan = 8.5f * angle / (2.0f * NW4R_MATH_PI);

        mpSound->mRemoteFlag =
            1 << RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mChannel;
        mpSound->HoldSeq(static_cast<s8>(mSpeed), pan & 7);
    }
}

void RPGolWind::CalcModel() {
    if (RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->IsOnGreen()) {
        return;
    }

    if (mSpeed != 0) {
        mArrow.UpdateMtx();
        mArrow.Calc();
    }
    mGround.UpdateMtx();
    mGround.Calc();
}

void RPGolWind::GetVelocity(RPGolVec3* pOut, f32 height) {
    f32 speed =
        RPGolUtlInline::MapBias(0.6f, mSpeed, 0.0f, 15.0f, 0.0f, 15.0f);

    height -= RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mBallPos.y;
    speed *= fn_8029683C(RPGolUtlInline::Map(height, 0.0f, 300.0f, 0.1f, 1.0f),
                         0.1f, 1.0f);

    if (RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->IsOnGreen()) {
        speed = 0.0f;
    }

    RPGolVec2 vel;
    RPGolMath::FromAngle(&vel, mAngle);
    vel.x *= speed;
    vel.y *= speed;
    pOut->Set(vel.x, 0.0f, vel.y);
}

int RPGolWind::GetRandomLow() {
    return RPUtlRandom::getU32(5) + 1;
}

int RPGolWind::GetRandomMid() {
    return RPUtlRandom::getU32(5) + 6;
}

int RPGolWind::GetRandomHigh() {
    return RPUtlRandom::getU32(5) + 11;
}

// NOTE: Nonmatching. The original loads the player manager into r6, this code
// into r4. About 40 forms were tried (locals for the player, the flag and the
// ID, setters of the sound class, a return value, a const function).
void RPGolWind::PlaySound() {
    mpSound->mRemoteFlag =
        1 << RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mChannel;
    mpSound->holdSound(static_cast<u32>(0x41));
}
