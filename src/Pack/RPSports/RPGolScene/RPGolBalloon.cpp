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

extern "C" {
// TODO: Static member of RPGolCameraManager (whether the camera follows the
// ball from the place of the shot)
BOOL fn_8028ED9C();
f32 fn_8029683C(f32 x, f32 min, f32 max); // clamp
}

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

void RPGolBalloon::fn_802B03B8(const RPGolBall* pBall) {
    if (fn_8028ED9C() &&
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->IsUnk74()) {
        return;
    }

    int alpha = static_cast<u8>(
        RPGolUtlInline::Map(mFade, 0.0f, FADE_FRAME, 255.0f, 0.0f));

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

    f32 scale;
    if (depth < 150.0f) {
        scale = fn_8029683C(
            RPGolUtlInline::Map(depth, 0.0f, 150.0f, 0.001f, 15.0f), 0.001f,
            15.0f);
    } else if (depth < 3000.0f) {
        scale = RPGolUtlInline::Map(depth, 3000.0f, 150.0f, 180.0f, 15.0f);
    } else {
        scale = RPGolUtlInline::Map(depth, 3000.0f, 0.0f, 180.0f, 0.001f);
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

    RPGrpModel* pModel = mpModel;
    pModel->SetCallbackJointIndex(pModel->GetJointIndex("AvaFaceA"));

    Calc();
}

void RPGolBalloon::SetDrawOrder(int order) {
    mpModel->SetUnk3(RPGolDrawManager::UNK3_BALLOON + order);
    mpModel->SetUnk4(RPGolDrawManager::UNK4_PIN + order);
}

void RPGolBalloon::EditJointLocalMtx(RPGrpModel* pModel, u16 idx,
                                     nw4r::math::MTX34* pMtx,
                                     nw4r::math::VEC3* pScale) {
#pragma unused(pModel, idx, pScale)

    // Turn the face to the camera again
    pMtx->_00 = pMtx->_22 = mIsFlipped ? -1.0f : 1.0f;

    RPGrpModel* pMyModel = mpModel;
    pMyModel->SetCallbackJointIndex(pMyModel->GetJointIndex("AvaFaceB"));
}

void RPGolBalloon::fn_802B02F8() {
    mTimer = TIMER_VISIBLE;
    mFade = 0;
}

void RPGolBalloon::fn_802B02A8(BOOL near) {
    if (near) {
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

void RPGolBalloon::fn_802B020C() {
    // NOTE: Nonmatching. rPin and rCamera swap r30 and r31. About 30 forms were
    // tried (pointers, other orders and scopes, an inline test).
    const RPGolVec3& rPin = RPGolFieldManager::GetInstance()->GetPinPos();
    const RPGolVec3& rCamera =
        RPGolCameraManager::GetInstance()->GetShot()->GetPos();

    RPGolVec3 ball = *mpPos - rPin;
    RPGolVec3 camera = rCamera - rPin;

    mIsFlipped = ball.z * camera.x - ball.x * camera.z > 0.0f;
}
