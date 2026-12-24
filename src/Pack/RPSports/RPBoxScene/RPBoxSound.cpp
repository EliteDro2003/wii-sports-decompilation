#include <Pack/RPSports/RPBoxScene/RPBoxSound.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpCamera.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpView.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraChanger.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCtrl.h>
#include <Pack/RPSports/RPBoxScene/RPBoxDirector.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMain.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSound3DActor.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSoundActor.h>
// Last, for the order of the virtual tables
#include <Pack/RPSports/RPBoxScene/RPBoxFxSetter.h>
#include <Pack/RPUtility/RPUtlDohMath.h>

#include <nw4r/snd.h>

// NOTE: The names of the tables are guesses. Most sounds come in pairs: the
// second one is for the speakers of the controllers (guess).

static const u32 GROUP_SE[14] = {0x53, 0x55, 0x71, 0x72, 0x2A, 0x40, 0x77,
                                 0x78, 0x79, 0x7A, 0x4E, 0x4F, 0x52, 0x51};
static const u32 GROUP_SE_REMOTE[12] = {0x54, 0x56, 0x73, 0x74, 0x2B, 0x41};

static const u32 SE[4] = {0x4D, 0xE1, 0x50, 0x67};

static const u32 RATE_SE[7] = {0x28, 0x4C, 0x32, 0x34, 0x36, 0x38, 0x3A};
static const u32 RATE_SE_REMOTE[7] = {0x29, 0x00, 0x33, 0x35,
                                      0x37, 0x39, 0x3B};

static const u32 COUNT_SE[10] = {0x95, 0x97, 0x99, 0x9B, 0x9D,
                                 0x9F, 0xA1, 0xA3, 0xA5, 0xA7};
static const u32 COUNT_SE_REMOTE[10] = {0x96, 0x98, 0x9A, 0x9C, 0x9E,
                                        0xA0, 0xA2, 0xA4, 0xA6, 0xA8};
static const u32 COUNT_SE_CPU[10] = {0xAD, 0xAE, 0xAF, 0xB0, 0xB1,
                                     0xB2, 0xB3, 0xB4, 0xB5, 0xB6};

static const u32 BELL_SE[6] = {0xB9, 0xBB, 0xBD, 0xBF, 0xAB, 0xA9};
static const u32 BELL_SE_REMOTE[6] = {0xBA, 0xBC, 0xBE, 0xC0, 0xAC, 0xAA};

static const u32 SWING_SE[2][5] = {{0x00, 0x02, 0x04, 0x06, 0x75},
                                   {0x57, 0x59, 0x5B, 0x5D, 0x75}};
static const u32 SWING_SE_REMOTE[2][5] = {{0x01, 0x03, 0x05, 0x07, 0x76},
                                          {0x58, 0x5A, 0x5C, 0x5E, 0x76}};

static const u32 HIT_SE[11] = {0x08, 0x0A, 0x0C, 0x0E, 0x10, 0x12,
                               0x2C, 0x2E, 0x30, 0x3C, 0x3E};
static const u32 HIT_SE_REMOTE[11] = {0x09, 0x0B, 0x0D, 0x0F, 0x11, 0x13,
                                      0x2D, 0x2F, 0x31, 0x3D, 0x3F};

static const u32 CHEER_HOLD_SE[3] = {0x7D, 0x7E, 0x7F};
static const u32 CHEER_HOLD_SE_10[3] = {0x80, 0x81, 0x82};
static const u32 CHEER_SE[9] = {0x84, 0x85, 0x87, 0x86, 0x8C,
                                0x8A, 0x8B, 0x88, 0x89};

static const u32 RING_SE[9] = {0x68, 0x69, 0x6A, 0x6B, 0x6C,
                               0x6D, 0x6E, 0x6F, 0x70};

static const u32 BGM[RPBoxSound::EBgm_Max] = {0x8D, 0x8D, 0x91, 0x8F, 0x90,
                                              0x8E, 0x00, 0x92, 0x93, 0x94};

static const u32 REMOTE_FLAGS[4] = {
    RPSndObject::FLAG_REMOTE_1, RPSndObject::FLAG_REMOTE_2,
    RPSndObject::FLAG_REMOTE_3, RPSndObject::FLAG_REMOTE_4};

static const u32 MAIN_SE[2] = {0x42, 0x43};

static inline u32 GetRemoteFlag(u8 boxer) {
    s8 channel = RPBoxScene::GetInstance()
                     ->GetObjManager()
                     ->GetBoxer(boxer)
                     ->mpCtrl->GetChannel();
    if (channel >= 0) {
        return REMOTE_FLAGS[channel];
    }
    return 0;
}

static inline BOOL IsHalf() {
    return RPBoxScene::GetInstance()->GetCameraChanger()->GetSplit() ==
           RPBoxCameraChanger::ESplit_Half;
}

static inline int GetSide(int boxer) {
    return boxer == 0 ? RPBoxSoundActor::ESide_Left
                      : RPBoxSoundActor::ESide_Right;
}

inline void RPBoxSound::SetRemote(u8 boxer) {
    u32 flag = GetRemoteFlag(boxer);
    mBoxers[boxer].pActor->setRemoteFlag(flag);
    mBoxers[boxer].pActor2D->mRemoteFlag = flag;
}

inline void RPBoxSound::SetArmRemote(int boxer, u8 arm) {
    u32 flag = GetRemoteFlag(boxer);
    mBoxers[boxer].pArmActors[arm]->setRemoteFlag(flag);
    mBoxers[boxer].pActor2D->mRemoteFlag = flag;
}

void RPBoxSound::Exit() {
    RPSndAudioMgr::GetInstance()->changeScene();
}

void RPBoxSound::StopCheer() {
    mpActor->StopAll(0x8C);
}

void RPBoxSound::StopWaveBgm(int frames) {
    RPSndAudioMgr::GetInstance()->stopWaveSound(frames);
}

void RPBoxSound::StopStreamBgm(int frames) {
    RPSndAudioMgr::GetInstance()->stopStream(frames);
}

void RPBoxSound::PlayBgm(int bgm) {
    if (bgm == EBgm_Tutorial) {
        RPSndAudioMgr::GetInstance()->startWaveSound("Bgm_Tutorial");
    } else if (bgm <= EBgm_5) {
        RPSndAudioMgr::GetInstance()->playStreamOnce(BGM[bgm]);
    } else {
        RPSndAudioMgr::GetInstance()->playWaveSound(BGM[bgm]);
    }
}

void RPBoxSound::HoldGym() {
    if (RPBoxScene::GetInstance()->GetMain()->mState.GetState() ==
        RPBoxMain::ETrainingState_End) {
        return;
    }
    mpActor->Hold(0x83);
}

void RPBoxSound::PlayRingSe(int se) {
    RPSndAudioMgr::GetInstance()->playSystemSe(RING_SE[se]);
}

void RPBoxSound::PlayCheer(int se) {
    if (se < 5) {
        mpActor->Start(CHEER_SE[se]);
    } else {
        RPSndAudioMgr::GetInstance()->playSystemSe(CHEER_SE[se]);
    }
}

void RPBoxSound::HoldCheer(u8 se, f32 rate) {
    if (RPBoxScene::GetInstance()->GetCameraChanger()->GetState() !=
        RPBoxCameraChanger::EState_ResultScreen) {
        mpActor->HoldCheer(CHEER_HOLD_SE[se], rate);
    } else {
        mpActor->HoldCheer(CHEER_HOLD_SE_10[se], rate);
    }
}

void RPBoxSound::PlayStep(int boxer, int type, f32 rate) {
    if (mMode == EMode_2) {
        return;
    }

    if (!IsHalf()) {
        mBoxers[boxer].pActor->PlayStep(type, rate);
    } else {
        mBoxers[boxer].pActor2D->PlayStep(GetSide(boxer), type, rate);
    }
}

void RPBoxSound::PlayHit(int boxer, u8 arm, int se, f32 rate) {
    if (mMode != EMode_Normal) {
        return;
    }

    SetArmRemote(boxer, arm);

    if (!IsHalf()) {
        mBoxers[boxer].pArmActors[arm]->StartPitch(HIT_SE[se], rate);
        mBoxers[boxer].pArmActors[arm]->StartPitch(HIT_SE_REMOTE[se], rate);
    } else {
        // On the side of the opponent
        mBoxers[boxer].pActor2D->StartPitch(HIT_SE[se], rate,
                                            GetSide(1 - boxer));
        mBoxers[boxer].pActor2D->StartPitch(HIT_SE_REMOTE[se], rate,
                                            GetSide(1 - boxer));
    }
}

void RPBoxSound::HoldSwing(int boxer, u8 arm, int se, bool type, f32 rate) {
    if (mMode != EMode_Normal) {
        return;
    }

    SetArmRemote(boxer, arm);

    if (!IsHalf()) {
        mBoxers[boxer].pArmActors[arm]->HoldPitch(SWING_SE[type ? 1 : 0][se],
                                                  rate);
        mBoxers[boxer].pArmActors[arm]->HoldPitch(
            SWING_SE_REMOTE[type ? 1 : 0][se], rate);
    } else {
        mBoxers[boxer].pActor2D->HoldPitch(SWING_SE[type ? 1 : 0][se], rate,
                                           GetSide(boxer));
        mBoxers[boxer].pActor2D->HoldPitch(SWING_SE_REMOTE[type ? 1 : 0][se],
                                           rate, GetSide(boxer));
    }
}

void RPBoxSound::PlayMainSe(int se) {
    RPSndAudioMgr::GetInstance()->playSystemSe(MAIN_SE[se]);
}

void RPBoxSound::PlayBell(int se, int players) {
    if (se == 4 || se == 5) {
        u32 flag = 0;
        if (players & 1) {
            flag = GetRemoteFlag(0);
        }
        if (players & 2) {
            flag |= GetRemoteFlag(1);
        }

        if (flag != 0) {
            RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(BELL_SE[se],
                                                                  flag);
            RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
                BELL_SE_REMOTE[se], flag);
        } else {
            RPSndAudioMgr::GetInstance()->startSystemSe(
                static_cast<unsigned int>(se == 4 ? 0xB8 : 0xB7));
        }
    } else {
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            BELL_SE[se], RPSndObject::FLAG_REMOTE_ALL);
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            BELL_SE_REMOTE[se], RPSndObject::FLAG_REMOTE_ALL);
    }
}

void RPBoxSound::PlayCount(u8 count, int players) {
    u32 flag = 0;
    if (players & 1) {
        flag = GetRemoteFlag(0);
    }
    if (players & 2) {
        flag |= GetRemoteFlag(1);
    }

    if (flag != 0) {
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(COUNT_SE[count],
                                                              flag);
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            COUNT_SE_REMOTE[count], flag);
    } else {
        RPSndAudioMgr::GetInstance()->playSystemSe(COUNT_SE_CPU[count]);
    }
}

void RPBoxSound::PlayGroupSe(int se, int boxer, f32 rate) {
    if (se == 0) {
        if (mMode != EMode_Normal) {
            return;
        }

        RPBoxMain::EMode mode = RPBoxScene::GetInstance()->GetMain()->GetMode();
        if (mode == RPBoxMain::EMode_Mitt || mode == RPBoxMain::EMode_Ball ||
            mode == RPBoxMain::EMode_Sandbag) {
            return;
        }

        SetRemote(boxer);

        if (!IsHalf()) {
            mBoxers[boxer].pActor->Hold(RATE_SE[se], rate);
            mBoxers[boxer].pActor->Hold(RATE_SE_REMOTE[se], rate);
        } else {
            mBoxers[boxer].pActor2D->Hold(RATE_SE[se], rate, GetSide(boxer));
            mBoxers[boxer].pActor2D->Hold(RATE_SE_REMOTE[se], rate,
                                          GetSide(boxer));
        }
    } else {
        SetRemote(0);
        mBoxers[0].pActor->StartVolume(RATE_SE[se], rate);

        if (se != 1) {
            SetRemote(0);
            mBoxers[0].pActor->StartVolume(RATE_SE_REMOTE[se], rate);
        }
    }
}

void RPBoxSound::PlaySe(int se) {
    RPSndAudioMgr::GetInstance()->playSystemSe(SE[se]);
}

void RPBoxSound::PlayGroupSe(int group, int boxer) {
    if (group > 5) {
        SetRemote(0);
        mBoxers[0].pActor->Start(GROUP_SE[group]);
    } else if (mMode != EMode_2 ||
               (mMode == EMode_2 && group > 10 && group < 13)) {
        SetRemote(boxer);

        if (!IsHalf()) {
            mBoxers[boxer].pActor->Start(GROUP_SE[group]);
        } else {
            mBoxers[boxer].pActor2D->Start(GROUP_SE[group], GetSide(boxer));
        }

        if (group < 6) {
            SetRemote(boxer);

            if (!IsHalf()) {
                mBoxers[boxer].pActor->Start(GROUP_SE_REMOTE[group]);
            } else {
                mBoxers[boxer].pActor2D->Start(GROUP_SE_REMOTE[group],
                                               GetSide(boxer));
            }
        }
    }
}

void RPBoxSound::Calc() {
    RPBoxSound3DActor::SetSlowOff();
    mpActor->SetSlowOff();
    for (int i = 0; i < BOXER_MAX; i++) {
        mBoxers[i].pActor2D->SetSlowOff();
    }

    if (RPBoxScene::GetInstance()->GetDirector()->mStatus &
        RPBoxDirector::EStatus_SlowSound) {
        RPBoxSound3DActor::SetSlowOn();
        mpActor->SetSlowOn();
        for (int i = 0; i < BOXER_MAX; i++) {
            mBoxers[i].pActor2D->SetSlowOn();
        }
    }

    for (int i = 0; i < BOXER_MAX; i++) {
        mBoxers[i].pActor->set3DPosition(mBoxers[i].pos);
        for (int j = 0; j < 2; j++) {
            mBoxers[i].pArmActors[j]->set3DPosition(mBoxers[i].armPos[j]);
        }
    }

    const nw4r::math::MTX34& rMtx = RPGrpRenderer::GetCurrent()
                                        ->GetView(RPBoxScene::EView_Main)
                                        ->GetEnableCamera()
                                        ->GetViewMtx();
    RPSndAudioMgr* pMgr = RPSndAudioMgr::GetInstance();
    pMgr->updateListenerMatrix(0, rMtx);
}

void RPBoxSound::Reset() {
    for (int i = 0; i < BOXER_MAX; i++) {
        mBoxers[i].pos = RPUtlDohMath::VEC3_ZERO;
        for (int j = 0; j < 2; j++) {
            mBoxers[i].armPos[j] = RPUtlDohMath::VEC3_ZERO;
        }
    }
    mMode = EMode_Normal;
}

void RPBoxSound::LoadResource() {
    RPSndAudioMgr::GetInstance()->attachArchive("rp_Box_sound.brsar", false);
    RPSndAudioMgr::GetInstance()->loadGroup(0u);

    for (int i = 0; i < BOXER_MAX; i++) {
        mBoxers[i].pActor = new RPBoxSound3DActor();
        mBoxers[i].pos = RPUtlDohMath::VEC3_ZERO;
        for (int j = 0; j < 2; j++) {
            mBoxers[i].pArmActors[j] = new RPBoxSound3DActor();
            mBoxers[i].armPos[j] = RPUtlDohMath::VEC3_ZERO;
        }
        mBoxers[i].pActor2D = new RPBoxSoundActor();
    }

    mpActor = new RPBoxSoundActor();
}

RPBoxSound::RPBoxSound() : mpFxSetter(NULL), mpActor(NULL) {
    RPSndAudioMgr::GetInstance()->configureMiniGame(1);
    mpFxSetter = new RPBoxFxSetter();
    mpFxSetter->Apply(0);
}

/**
 * @brief Sets the reverb that fits the output mode
 */
static inline void
SetReverb(RPSndAudioMgr* pMgr, nw4r::snd::AuxBus bus,
          const nw4r::snd::FxReverbHi::ReverbHiParam* pParam) {
    if (nw4r::snd::detail::AxManager::GetInstance().GetOutputMode() ==
        nw4r::snd::OUTPUT_MODE_DPL2) {
        pMgr->setFxReverbHiDpl2(
            bus,
            reinterpret_cast<
                const nw4r::snd::FxReverbHiDpl2::ReverbHiDpl2Param*>(pParam));
    } else {
        pMgr->setFxReverbHi(bus, pParam);
    }
}

void RPBoxFxSetter::Apply(int type) {
    switch (type) {
    case 0: {
        RPSndAudioMgr::TAudioSound3DMgrArg param;
        param.maxPrioReduction = 32;
        param.interiorSize = 3500.0f;
        param.maxVolumeDistance = 500.0f;
        param.unitDistance = 2000.0f;
        mpAudioMgr->setParam3D(&param);

        nw4r::snd::FxReverbHi::ReverbHiParam reverb;
        reverb.preDelayTime = 0.02f;
        reverb.fusedTime = 2.2f;
        reverb.coloration = 0.6f;
        reverb.damping = 0.4f;
        reverb.crossTalk = 0.1f;
        reverb.outGain = 0.5f;
        SetReverb(RPSndAudioMgr::GetInstance(), nw4r::snd::AUX_A, &reverb);
        break;
    }
    }
}
