// MATCH: These two come first, for the order of the virtual tables
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsFxSetter.h>

#include <Pack/RPAudio.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsFxSetter.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDrawManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLayoutManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsReplay.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSound.h>
#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>
#include <Pack/RPUtility/RPUtlRand.h>

#include <egg/core/eggController.h>

#include <revolution/OS.h>
#include <revolution/WPAD.h>

RPTnsMain* RPTnsMain::spInstance;

// Not used: the scene loads the messages itself
static const char* sMessageName = "sports_message.bmg";

void RPTnsMain::CreateInstance() {
    spInstance = new RPTnsMain();
}

void RPTnsMain::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

RPTnsMain::~RPTnsMain() {
    RPSndAudioMgr::GetInstance()->changeScene();
    RPUtlGameResourceMgr::DestroyInstance();
    RPTnsConfig::DestroyInstance();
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

/**
 * @brief Sets the range of the 3D sounds, the reverb and the chorus
 *
 * @param type Kind of place. Tennis only has 0
 */
void RPTnsFxSetter::Apply(int type) {
    switch (type) {
    case 0: {
        RPSndAudioMgr::TAudioSound3DMgrArg param;
        param.maxPrioReduction = 32;
        param.interiorSize = 700.0f;
        param.maxVolumeDistance = 60.0f;
        param.unitDistance = 310.0f;
        mpAudioMgr->setParam3D(&param);

        SetReverb(mpAudioMgr, nw4r::snd::AUX_A,
                  EGG::AudioFxMgr::getDefaultFxReverbHi());

        EGG::AudioFxMgr& rFxMgr = *mpAudioMgr;
        rFxMgr.setFxChorus(nw4r::snd::AUX_B,
                           EGG::AudioFxMgr::getDefaultFxChorus());
        break;
    }
    }
}

/**
 * @brief Creates the managers, and sets up the sound for two views
 */
void RPTnsMain::Configure() {
    RPTnsConfig::CreateInstance();
    mpConfig = RPTnsConfig::GetInstance();

    mpLayoutManager = new RPTnsLayoutManager();
    mpDrawManager = new RPTnsDrawManager();
    mpReplay = new RPTnsReplay();
    mpPlayerManager = new RPTnsPlayerManager();
    mpBallManager = new RPTnsBallManager();

    RPSndAudioMgr::GetInstance()->configureMiniGame(2);

    mpFxSetter = new RPTnsFxSetter();
    mpFxSetter->Apply(0);
    mpSystemSound = new RPTnsSystemSound();

    mpSequenceManager = new RPTnsSequenceManager();
    mpObjManager = new RPTnsObjManager();

    RPUtlGameResourceMgr::CreateInstance();

    mStepTime = 0.97f;
    mStopTime = 0;
    mNextStopTime = 0;
}

/**
 * @brief Loads the archive of the court and the sounds
 */
void RPTnsMain::LoadArchive() {
    const char* pStageName;

    switch (mpConfig->GetFieldType()) {
    case RPTnsConfig::EFieldType_Training: {
        pStageName = "tns_Field_b.carc";
        break;
    }

    case RPTnsConfig::EFieldType_Stadium: {
        pStageName = "tns_Field_a.carc";
        break;
    }
    }

    RPUtlGameResourceMgr::instance()->Load(pStageName);

    RPSndAudioMgr::GetInstance()->attachArchive("rp_Tns_sound.brsar", false);
    RPSndAudioMgr::GetInstance()->loadGroup(0u);
}

/**
 * @brief Loads the resources of the effects and of every manager
 */
void RPTnsMain::LoadResource() {
    RPUtlGameResourceMgr* pResourceMgr = RPUtlGameResourceMgr::instance();

    void* pEffect =
        pResourceMgr->GetFile("effect/sports_tennis.breff",
                              RPUtlGameResourceMgr::EArchive_GameCommon);
    void* pTexture =
        pResourceMgr->GetFile("effect/sports_tennis.breft",
                              RPUtlGameResourceMgr::EArchive_GameCommon);
    RPSportsBaseScene::GetInstance()->getEffectCreator()->setEffectResource(
        pEffect, pTexture);

    mpMessage = RPSportsBaseScene::GetInstance()->GetMessage();

    mpDrawManager->LoadResource();
    mpPlayerManager->LoadResource();
    mpBallManager->LoadResource();
    mpObjManager->LoadResource();
    mpLayoutManager->LoadResource();
    mpDrawManager->LoadBloom();
}

/**
 * @brief Resets the random numbers and every manager
 */
void RPTnsMain::Reset() {
    // Take the start values from the clock, but not 0
    do {
        RPUtlRand::sLcgState = OSGetTick();
    } while (RPUtlRand::sLcgState == 0);

    do {
        RPUtlRand::sLfsrState = OSGetTick();
    } while (RPUtlRand::sLfsrState == 0);

    mIsPause = FALSE;

    mpConfig->Reset();
    mpDrawManager->Reset();
    mpObjManager->Reset();
    mpBallManager->Reset();
    mpSequenceManager->Reset();
    mpPlayerManager->Reset();
    mpLayoutManager->Reset();
    mpReplay->Reset();
}

/**
 * @brief Updates the scene once per frame, before the ball steps
 * @details The sequence and the cameras also run while the court stands still.
 */
void RPTnsMain::PreCalc() {
    // Make the random numbers depend on the buttons that are held
    int i = 3;
    do {
        if (EGG::CoreControllerMgr::instance()->getNthController(i)->down(
                WPAD_BUTTON_LEFT | WPAD_BUTTON_RIGHT | WPAD_BUTTON_DOWN |
                WPAD_BUTTON_UP | WPAD_BUTTON_A | WPAD_BUTTON_B |
                WPAD_BUTTON_1 | WPAD_BUTTON_2)) {
            RPUtlRand::Rand();
        }
    } while (--i >= 0);

    mpSequenceManager->Calc();
    mpDrawManager->Calc();

    // One more, because this frame counts down at once
    if (mNextStopTime > 0) {
        mStopTime = mNextStopTime + 1;
        mNextStopTime = 0;
    }

    if (--mStopTime <= 0) {
        mStopTime = 0;
        mpLayoutManager->Calc();
        mpObjManager->PreCalc();
        mpBallManager->PreCalc();
        mpPlayerManager->PreCalc();
    }
}

/**
 * @brief Updates the scene for one ball step
 */
void RPTnsMain::SubCalc() {
    if (mStopTime <= 0) {
        mpBallManager->SubCalc();
        mpPlayerManager->SubCalc();
        mpObjManager->SubCalc();
    }
}

/**
 * @brief Updates the scene once per frame, after the ball steps
 */
void RPTnsMain::Calc() {
    if (mStopTime <= 0) {
        mpObjManager->Calc();
        mpBallManager->Calc();
        mpPlayerManager->Calc();
        mpReplay->Calc();
        mpSequenceManager->CalcRule();
    }
}

/**
 * @brief Moves the listener of a view to its camera
 */
static inline void SetListener(s32 view, const nw4r::math::MTX34& rMtx) {
    RPSndAudioMgr* pAudioMgr = RPSndAudioMgr::GetInstance();
    pAudioMgr->updateListenerMatrix(view, rMtx);
}

/**
 * @brief Updates the layouts, the models, the cameras and the sound listeners
 */
void RPTnsMain::CalcView() {
    mpLayoutManager->CalcView();
    mpObjManager->CalcModel();
    mpBallManager->CalcModel();
    mpPlayerManager->CalcModel();
    mpDrawManager->CalcView();
    mpObjManager->CalcView();

    SetListener(0, mpDrawManager->GetCameraManager(0)->mpCamera->GetViewMtx());
    SetListener(1, mpDrawManager->GetCameraManager(1)->mpCamera->GetViewMtx());
}

void RPTnsMain::UserDraw() {
    mpDrawManager->UserDraw();
}

void RPTnsMain::PauseCallBack(bool enter) {
    mpLayoutManager->PauseCallBack(enter);
}
