#include <Pack/RPSports/RPTnsScene/RPTnsDemoCameraCtrl.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraDemo.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraNormal.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDrawManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLayoutManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytCamera.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>

#include <egg/core.h>

//! Change of the turning speed in each frame, in degrees per frame
static const f32 SPEED_STEP = 0.02f;
//! Largest turning speed, in degrees per frame
static const f32 SPEED_MAX = 1.0f;
//! Highest position of the camera, in degrees. The lowest is 0
static const f32 PITCH_MAX = 45.0f;

RPTnsDemoCameraCtrl::~RPTnsDemoCameraCtrl() {}

/**
 * @brief Turns the demo camera on or off, and moves it while it is on
 */
void RPTnsDemoCameraCtrl::Channel::Calc() {
    EGG::CoreController* pController =
        EGG::CoreControllerMgr::instance()->getNthController(mChannel);

    if (mpParent->mFlags & EFlag_Active) {
        // This also brings the camera back after a replay, which ends with the
        // normal camera
        RPTnsCameraManager* pCameraManager =
            RPTnsMain::GetInstance()->GetDrawManager()->GetCameraManager(0);
        pCameraManager->ChangeCamera(RPTnsCameraManager::ECamera_Demo, TRUE);
        RPTnsMain::GetInstance()->GetDrawManager()->EnableDof();

        mpParent->Move(pController);

        if (EGG::CoreControllerMgr::instance()
                ->getNthController(mChannel)
                ->downTrigger(EGG::cCORE_BUTTON_A | EGG::cCORE_BUTTON_B)) {
            pCameraManager->ChangeCamera(RPTnsCameraManager::ECamera_Normal,
                                         TRUE);
            pCameraManager->mpCameraNormal->mBlendType =
                RPTnsCameraNormal::EBlend_None;
            RPTnsMain::GetInstance()->GetDrawManager()->DisableDof();
            mpParent->mFlags &= ~EFlag_Active;

            RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
                "SE_TR_Common_ModeChange_CTSP", 1 << mChannel);
            RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
                "SE_TR_Common_ModeChange_TVSP", 0xF);
        }
    } else if (EGG::CoreControllerMgr::instance()
                   ->getNthController(mChannel)
                   ->downTrigger(
                       EGG::cCORE_BUTTON_A | EGG::cCORE_BUTTON_B |
                       EGG::cCORE_BUTTON_UP | EGG::cCORE_BUTTON_DOWN |
                       EGG::cCORE_BUTTON_LEFT | EGG::cCORE_BUTTON_RIGHT)) {
        // The D-pad turns it on without a sound
        if (EGG::CoreControllerMgr::instance()
                ->getNthController(mChannel)
                ->downTrigger(EGG::cCORE_BUTTON_A | EGG::cCORE_BUTTON_B)) {
            RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
                "SE_TR_Common_ModeChange_CTSP", 1 << mChannel);
            RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
                "SE_TR_Common_ModeChange_TVSP", 0xF);
        }

        mpParent->mFlags |= EFlag_Active;
    }
}

RPTnsDemoCameraCtrl::RPTnsDemoCameraCtrl() : mFlags(0) {
    int i = cChannelNum - 1;
    do {
        mpChannels[i] = new Channel(i, this);
    } while (--i >= 0);
}

/**
 * @brief Forbids the control, and goes back to the start of the arc
 */
void RPTnsDemoCameraCtrl::OnReset() {
    mFlags = 0;
    mYaw = 0.0f;
    mPitch = 0.0f;
    mYawSpeed = 0.0f;
    mPitchSpeed = 0.0f;
}

/**
 * @brief Checks the controllers, while the camera may be moved
 */
void RPTnsDemoCameraCtrl::Calc() {
    if (mFlags & EFlag_Demo && mFlags & EFlag_Control) {
        int i = cChannelNum - 1;
        do {
            mpChannels[i]->Calc();
        } while (--i >= 0);
    }
}

/**
 * @brief Sets whether only CPUs play in this match
 * @details The position select calls it at its end. Nothing passes FALSE.
 */
void RPTnsDemoCameraCtrl::SetDemo(BOOL isDemo) {
    RPTnsLytCamera* pLytCamera =
        RPTnsMain::GetInstance()->GetLayoutManager()->mpLytCamera;

    if (isDemo) {
        mFlags |= EFlag_Demo;
    } else {
        mFlags &= ~EFlag_Demo;
        pLytCamera->Hide();
    }
}

/**
 * @brief Sets whether the camera may be moved now
 * @details The phases of the match call it in every match. The camera icon only
 * appears when EFlag_Demo is set too.
 */
void RPTnsDemoCameraCtrl::SetControl(BOOL isEnable) {
    RPTnsLytCamera* pLytCamera =
        RPTnsMain::GetInstance()->GetLayoutManager()->mpLytCamera;

    if (isEnable) {
        mFlags |= EFlag_Control;
        if (mFlags & EFlag_Demo) {
            pLytCamera->Show();
        }
    } else {
        mFlags &= ~EFlag_Control;
        pLytCamera->Hide();
    }
}

/**
 * @brief Moves the demo camera with the D-pad
 * @details Left and right move it around the court, up and down change its
 * height. It gets faster while a button is held.
 */
void RPTnsDemoCameraCtrl::Move(const EGG::CoreController* pController) {
    if (pController->downTrigger(EGG::cCORE_BUTTON_LEFT |
                                 EGG::cCORE_BUTTON_RIGHT)) {
        mYawSpeed = 0.0f;
    }

    if (pController->down(EGG::cCORE_BUTTON_RIGHT)) {
        mYawSpeed += SPEED_STEP;
        if (mYawSpeed > SPEED_MAX) {
            mYawSpeed = SPEED_MAX;
        }
        mYaw += mYawSpeed;
        if (mYaw > 180.0f) {
            mYaw -= 360.0f;
        }
    } else if (pController->down(EGG::cCORE_BUTTON_LEFT)) {
        mYawSpeed += SPEED_STEP;
        if (mYawSpeed > SPEED_MAX) {
            mYawSpeed = SPEED_MAX;
        }
        mYaw -= mYawSpeed;
        if (mYaw < -180.0f) {
            mYaw += 360.0f;
        }
    }

    if (pController->downTrigger(EGG::cCORE_BUTTON_UP |
                                 EGG::cCORE_BUTTON_DOWN)) {
        mPitchSpeed = 0.0f;
    }

    if (pController->down(EGG::cCORE_BUTTON_UP)) {
        mPitchSpeed += SPEED_STEP;
        if (mPitchSpeed > SPEED_MAX) {
            mPitchSpeed = SPEED_MAX;
        }
        mPitch += mPitchSpeed;
        if (mPitch > PITCH_MAX) {
            mPitch = PITCH_MAX;
        }
    } else if (pController->down(EGG::cCORE_BUTTON_DOWN)) {
        mPitchSpeed += SPEED_STEP;
        if (mPitchSpeed > SPEED_MAX) {
            mPitchSpeed = SPEED_MAX;
        }
        mPitch -= mPitchSpeed;
        if (mPitch < 0.0f) {
            mPitch = 0.0f;
        }
    }

    RPTnsCameraManager* pCameraManager =
        RPTnsMain::GetInstance()->GetDrawManager()->GetCameraManager(0);
    pCameraManager->mpCameraDemo->mArcYaw = mYaw;
    pCameraManager->mpCameraDemo->mArcPitch = mPitch;
}
