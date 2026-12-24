#include <Pack/RPSports/RPGolScene/RPGolBalloon.h>

#include <Pack/RPSports/RPGolScene/RPGolBall.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraShot.h>
#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlInline.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

// Limits a value to a range. Defined in RPGolTree.cpp.
extern "C" f32 RPGolTreeClamp(f32 x, f32 min, f32 max);

static const char* sResourceName = "G3D/glf_fukidasi.brres";
static const char* sModelNames[] = {"glf_fukidasi", "glf_fukidasi_A"};

//! Not used
static const char* const sFaceTextureNames[] = {
    "FaceDummy1.bti",
    "FaceDummy2.bti",
    "FaceDummy3.bti",
    "FaceDummy4.bti",
};

//! Color of every player
static const GXColor sColors[] = {
    {0, 100, 255, 0},
    {255, 50, 50, 0},
    {0, 110, 10, 0},
    {255, 200, 0, 0},
};

static inline void Negate(RPGolVec3* pOut, const RPGolVec3& rVec) {
    pOut->x = -rVec.x;
    pOut->y = -rVec.y;
    pOut->z = -rVec.z;
}

/**
 * @brief Loads the balloon with the color and the face of a player
 */
void RPGolBalloon::LoadResource(int player) {
    RPGrpHandle handle = RPGolResourceManager::createModel(
        sResourceName, RPGolResourceManager::EArchive_GameCommon);

    Construct(handle, sModelNames[0], 1, 0, 1, 0x109, 0, 1);

    GXColorS10 color;
    color.r = sColors[player].r;
    color.g = sColors[player].g;
    color.b = sColors[player].b;
    color.a = sColors[player].a;
    SetTevColor(0, color);

    ReplaceTexture(
        "FaceDummy",
        RPGolPlayerManager::GetInstance()->GetPlayer(player).mpFaceImage);

    mpModel->SetCallback(this);
}

/**
 * @brief Draws the balloon above a ball, unless it has faded out
 * @details The scale grows with the depth, so that far balloons stay readable.
 * The balloon is hidden from the address to the end of the shot, except in the
 * cameras that do not follow the ball (see RPGolCameraManager::IsFollowing).
 */
void RPGolBalloon::CalcModel(const RPGolBall* pBall) {
    if (RPGolCameraManager::IsFollowing() &&
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->IsAddress()) {
        return;
    }

    int alpha = static_cast<u8>(
        RPGolUtlInline::Map(255.0f, 0.0f, 0.0f, FADE_FRAME, mFade));

    GXColorS10 front = {0, 0, 0, alpha};
    GXColorS10 back = {0, 0, 0, 0.2f * alpha};
    SetTevColor("fukidasi_A", 1, front);
    SetTevColor("FaceDummy_A", 1, front);
    SetTevColor("fukidasi_B", 1, back);
    SetTevColor("FaceDummy_B", 1, back);

    if (mTimer != TIMER_HIDDEN) {
        mTimer--;
    }

    if (mTimer < 0) {
        if (mFade < FADE_FRAME) {
            mFade++;
        } else {
            return;
        }
    }

    mpModel->SetDrawGroup(2);
    *mpPos = pBall->GetPos();

    f32 depth =
        RPGolCameraManager::GetInstance()->GetCurrent()->GetDepth(*mpPos);
    if (depth < 0.0f) {
        return;
    }

    // Scale 15 at a depth of 150 units, and 180 at 3000. Near the camera it
    // shrinks to almost 0
    f32 scale;
    if (depth < 150.0f) {
        scale =
            RPGolTreeClamp(
                RPGolUtlInline::Map(0.001f, 15.0f, 0.0f, 150.0f, depth),
                           0.001f, 15.0f);
    } else if (depth < 3000.0f) {
        scale = RPGolUtlInline::Map(180.0f, 15.0f, 3000.0f, 150.0f, depth);
    } else {
        scale = RPGolUtlInline::Map(180.0f, 0.001f, 3000.0f, 0.0f, depth);
    }
    mScale.Set(scale, scale, scale);

    const RPGolDir& rDir =
        RPGolCameraManager::GetInstance()->GetCurrent()->GetDir();
    if (mIsFlipped) {
        Negate(&mpDir->x, rDir.x);
        Negate(&mpDir->z, rDir.z);
        mpDir->y = rDir.y;
    } else {
        *mpDir = rDir;
    }

    UpdateMtx();

    // EditJointLocalMtx runs for this joint first, and then for "AvaFaceB"
    RPGrpModel* pModel = mpModel;
    pModel->SetCallbackJointIndex(pModel->GetJointIndex("AvaFaceA"));

    Calc();
}

void RPGolBalloon::SetDrawOrder(int order) {
    mpModel->SetPriorityOpa(RPGolDrawManager::OPA_BALLOON + order);
    mpModel->SetPriorityXlu(RPGolDrawManager::XLU_PIN + order);
}

/**
 * @brief Turns the face of a flipped balloon back to the camera
 */
void RPGolBalloon::EditJointLocalMtx(RPGrpModel* pModel, u16 idx,
                                     nw4r::math::MTX34* pMtx,
                                     nw4r::math::VEC3* pScale) {
#pragma unused(pModel, idx, pScale)

    pMtx->_00 = pMtx->_22 = mIsFlipped ? -1.0f : 1.0f;

    RPGrpModel* pMyModel = mpModel;
    pMyModel->SetCallbackJointIndex(pMyModel->GetJointIndex("AvaFaceB"));
}

/**
 * @brief Shows the balloon until FadeOut
 */
void RPGolBalloon::Show() {
    mTimer = TIMER_VISIBLE;
    mFade = 0;
}

/**
 * @brief Lets the balloon fade out
 * @details After a call with TRUE the balloon stays hidden until Show.
 *
 * @param now Whether to fade out now, or to stay visible for three seconds
 */
void RPGolBalloon::FadeOut(BOOL now) {
    if (now) {
        if (mTimer != TIMER_HIDDEN) {
            mTimer = TIMER_HIDDEN;
            mFade = 0;
        }
    } else {
        if (mTimer != TIMER_HIDDEN) {
            mTimer = 180;
            mFade = 0;
        }
    }
}

// MATCH: Without this helper, the registers of the pin position are swapped.
static inline const RPGolVec3& GetPinPos() {
    return RPGolFieldManager::GetInstance()->GetPinPos();
}

/**
 * @brief Turns the balloon around if the pin is to the right of the ball, as
 * the shot camera sees it
 */
void RPGolBalloon::UpdateSide() {
    const RPGolVec3& rPin = GetPinPos();
    const RPGolVec3& rCamera =
        RPGolCameraManager::GetInstance()->GetShot()->GetPos();

    RPGolVec3 ball = *mpPos - rPin;
    RPGolVec3 camera = rCamera - rPin;

    mIsFlipped = ball.z * camera.x - ball.x * camera.z > 0.0f;
}
