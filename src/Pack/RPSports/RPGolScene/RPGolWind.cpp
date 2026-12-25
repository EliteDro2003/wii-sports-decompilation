#include <Pack/RPSports/RPGolScene/RPGolWind.h>

#include <Pack/RPAudio/archive/rp_Gol_sound.h>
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

// Limits a value to a range. Defined in RPGolTree.cpp.
extern "C" f32 RPGolTreeClamp(f32 x, f32 min, f32 max);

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

/**
 * @brief Sets the wind, also for the flags
 *
 * @param dir Direction that it blows to, in steps of 45 degrees (0-7)
 * @param speed Speed (0-15)
 */
void RPGolWind::Set(int dir, int speed) {
    f32 angle = 2.0f * NW4R_MATH_PI * dir / 8.0f;
    mSpeedF = speed;
    mSpeed = mSpeedF;
    mAngle = mBaseAngle = angle;
    RPGolFieldManager::GetInstance()->SetPinWind(mSpeed, mAngle);
}

/**
 * @brief Loads the arrow and its base for the small view
 */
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
 * @brief Updates the arrow, the effect and the sound
 */
void RPGolWind::Calc() {
    // The color and the rate of the arrow show the speed
    mArrow.GetModel()->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_Clr, 0,
                                               mSpeed * 2);
    mArrow.GetModel()->GetModelAnm()->SetUpdateRate(
        RPGrpModelAnm::Anm_TexSrt, 0,
        RPGolUtlInline::Clamp(
            RPGolUtlInline::Map(0.7f, 2.0f, 0.0f, 15.0f, mSpeed), 0.7f, 2.0f));
    mArrow.UpdateFrame();

    // The arrow shows the direction from the view of the shot
    RPGolDir dir;
    f32 shotAngle =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mShotAngle;
    RPGolUtlMtx::FromRotY(&dir, NW4R_MATH_PI + (mAngle - shotAngle));
    mArrow.GetDir() = dir;

    // Effect, 20 meters in front of the camera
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
        f32 ratio = RPGolUtlInline::Map(0.5f, 2.0f, 1.0f, 15.0f, speed);
        mpEffect->setEmitRatio(ratio);
        mpEffect->update();
    } else {
        mpEffect->forceKill();
    }

    // Sound, with the direction from the view of the camera
    if (mSpeedF > 0.0f) {
        RPGolVec2 dirXZ;
        RPGolCameraManager::GetInstance()->GetCurrent()->GetDirXZ(&dirXZ);
        f32 angle = mAngle - RPGolMath::ToAngle(dirXZ);
        int dir8 = 8.5f * angle / (2.0f * NW4R_MATH_PI);

        mpSound->mRemoteFlag =
            1
            << RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mChannel;
        mpSound->HoldWind(static_cast<s8>(mSpeed), dir8 & 7);
    }
}

/**
 * @brief Updates the arrow and its base for drawing
 * @details Without wind only the base is visible, on the green nothing.
 */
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

/**
 * @brief Gets the velocity of the wind at a height
 * @details The wind has 10% of its strength at the height where the shot
 * started, and all of it from 30 meters above. On the green it is zero.
 *
 * @param[out] pOut Velocity
 * @param height Height in the world
 */
void RPGolWind::GetVelocity(RPGolVec3* pOut, f32 height) {
    f32 speed = RPGolUtlInline::MapBias(0.6f, 0.0f, 15.0f, 0.0f, 15.0f, mSpeed);

    height -= RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mBallPos.y;
    speed *= RPGolTreeClamp(
        RPGolUtlInline::Map(0.1f, 1.0f, 0.0f, 300.0f, height), 0.1f, 1.0f);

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

/**
 * @brief Holds the sound of the wind display in target practice for one frame
 */
void RPGolWind::PlaySound() {
    mpSound->mRemoteFlag =
        1 << RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mChannel;
    mpSound->holdSound(static_cast<u32>(SE_TR_Training_Target_WindDisp));
}

/**
 * @brief Gets a part of the wind speed
 *
 * MATCH: Not in the final game. PlaySound only matches with another function
 * after it. The name and the body are guesses.
 */
f32 RPGolWindStripped(f32 speed, f32 rate) {
    return speed * rate;
}
