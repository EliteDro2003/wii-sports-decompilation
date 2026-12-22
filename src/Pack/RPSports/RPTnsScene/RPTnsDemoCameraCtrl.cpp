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

RPTnsDemoCameraCtrl::~RPTnsDemoCameraCtrl() {}

void RPTnsDemoCameraCtrl::Channel::Calc() {
    EGG::CoreController* pController =
        EGG::CoreControllerMgr::instance()->getNthController(mChannel);

    if (mpParent->mFlags & EFlag_Active) {
        RPTnsCameraManager* pCameraManager =
            RPTnsMain::GetInstance()->GetDrawManager()->GetCameraManager(0);
        pCameraManager->ChangeCamera(6, TRUE);
        RPTnsMain::GetInstance()->GetDrawManager()->EnableDof();

        mpParent->Move(pController);

        if (EGG::CoreControllerMgr::instance()
                ->getNthController(mChannel)
                ->downTrigger(EGG::cCORE_BUTTON_A | EGG::cCORE_BUTTON_B)) {
            pCameraManager->ChangeCamera(0, TRUE);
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

void RPTnsDemoCameraCtrl::OnReset() {
    mFlags = 0;
    mYaw = 0.0f;
    mPitch = 0.0f;
    mYawSpeed = 0.0f;
    mPitchSpeed = 0.0f;
}

void RPTnsDemoCameraCtrl::Calc() {
    if (mFlags & EFlag_Demo && mFlags & EFlag_Control) {
        int i = cChannelNum - 1;
        do {
            mpChannels[i]->Calc();
        } while (--i >= 0);
    }
}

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

void RPTnsDemoCameraCtrl::Move(const EGG::CoreController* pController) {
    if (pController->downTrigger(EGG::cCORE_BUTTON_LEFT |
                                 EGG::cCORE_BUTTON_RIGHT)) {
        mYawSpeed = 0.0f;
    }

    if (pController->down(EGG::cCORE_BUTTON_RIGHT)) {
        mYawSpeed += 0.02f;
        if (mYawSpeed > 1.0f) {
            mYawSpeed = 1.0f;
        }
        mYaw += mYawSpeed;
        if (mYaw > 180.0f) {
            mYaw -= 360.0f;
        }
    } else if (pController->down(EGG::cCORE_BUTTON_LEFT)) {
        mYawSpeed += 0.02f;
        if (mYawSpeed > 1.0f) {
            mYawSpeed = 1.0f;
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
        mPitchSpeed += 0.02f;
        if (mPitchSpeed > 1.0f) {
            mPitchSpeed = 1.0f;
        }
        mPitch += mPitchSpeed;
        if (mPitch > 45.0f) {
            mPitch = 45.0f;
        }
    } else if (pController->down(EGG::cCORE_BUTTON_DOWN)) {
        mPitchSpeed += 0.02f;
        if (mPitchSpeed > 1.0f) {
            mPitchSpeed = 1.0f;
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
