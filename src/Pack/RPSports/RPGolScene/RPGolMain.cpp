// These set the order of the virtual tables
#include <Pack/RPSports/RPGolScene/RPGolMain.h>
#include <Pack/RPSports/RPGolScene/RPGolFxSetter.h>

#include <Pack/RPAudio.h>
#include <Pack/RPGraphics.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraManager.h>
#include <Pack/RPSports/RPGolScene/RPGolClubManager.h>
#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolGlobal.h>
#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolLayoutManager.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolScene.h>
#include <Pack/RPSports/RPGolScene/RPGolSequenceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolString.h>
#include <Pack/RPSports/RPSportsCommon.h>

#include <revolution/WPAD.h>

static void LoadEffectResource();

RPGolMain* RPGolMain::spInstance;

void RPGolMain::CreateInstance() {
    spInstance = new RPGolMain();
}

void RPGolMain::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

RPGolMain::RPGolMain() {}

RPGolMain::~RPGolMain() {}

/**
 * @brief Sets the reverb on a bus, in the version that fits the output mode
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
 * @brief Sets the range of the 3D sounds and the reverb of the course
 *
 * @param type Number of the setting. Only 0 exists
 */
void RPGolFxSetter::Apply(int type) {
    switch (type) {
    case 0: {
        RPSndAudioMgr::TAudioSound3DMgrArg param;
        param.maxPrioReduction = 32;
        param.interiorSize = 1000.0f;
        param.maxVolumeDistance = 100.0f;
        param.unitDistance = 400.0f;
        mpAudioMgr->setParam3D(&param);

        nw4r::snd::FxReverbHi::ReverbHiParam reverb;
        reverb.preDelayTime = 0.02f;
        reverb.fusedTime = 1.2f;
        reverb.coloration = 0.6f;
        reverb.damping = 0.4f;
        reverb.crossTalk = 0.1f;
        reverb.outGain = 0.7f;
        SetReverb(RPSndAudioMgr::GetInstance(), nw4r::snd::AUX_A, &reverb);
        break;
    }
    }
}

/**
 * @brief Sets up the audio and creates the managers
 */
void RPGolMain::Configure() {
    RPSndAudioMgr::GetInstance()->configureMiniGame(1);

    mpFxSetter = new RPGolFxSetter();
    mpFxSetter->Apply(0);

    RPGolLayoutManager::CreateInstance();
    // The draw manager does not exist yet, but this function uses no member
    RPGolDrawManager::GetInstance()->CreateLayout();
    RPGolGlobal::CreateInstance();
    RPGolConfig::CreateInstance();
    RPGolSequenceManager::CreateInstance();
    RPGolString::CreateInstance();
    RPGolResourceManager::CreateInstance();
    RPGolKColManager::CreateInstance();
    RPGolFieldManager::CreateInstance();
    RPGolBallManager::CreateInstance();
    RPGolClubManager::CreateInstance();
    RPGolPlayerManager::CreateInstance();
    RPGolCameraManager::CreateInstance();
    RPGolDrawManager::CreateInstance();

    RPGrpModelResManager::GetCurrent()->CreateResourceList(256);
}

/**
 * @brief Loads the course, the sounds, the messages and the files of the
 * managers
 */
void RPGolMain::LoadResource() {
    RPGolResourceManager::getGameArchive(
        RPGolString::GetInstance()->FormatFixed(
            0, "glf_course_%s.carc", RPGolConfig::GetCourseName()));

    RPSndAudioMgr* pAudioMgr = RPSndAudioMgr::GetInstance();
    pAudioMgr->attachArchive("rp_Gol_sound.brsar", false);
    pAudioMgr->loadGroup(0u);

    RPGolLayoutManager* pLayoutManager = RPGolLayoutManager::GetInstance();
    void* pMessage =
        RPSysResourceManager::GetMessageResource("sports_message.bmg");
    mpMessage = new RPSysMessage(pMessage);
    pLayoutManager->LoadResource(
        RPSysResourceManager::LoadGameLocalArchive(),
        RPSysResourceManager::GetInstance()->GetStaticLocalArchive(),
        mpMessage);
    RPGolDrawManager::GetInstance()->LoadResource();
    RPGolGlobal::GetInstance()->LoadResource();
    RPGolFieldManager::GetInstance()->LoadResource();
    RPGolBallManager::GetInstance()->LoadResource();
    RPGolClubManager::GetInstance()->LoadResource();
    RPGolPlayerManager::GetInstance()->LoadResource();
    RPGolCameraManager::GetInstance()->LoadResource();
    RPGolSequenceManager::GetInstance()->LoadResource();
    RPGolConfig::GetInstance()->LoadResource();

    LoadEffectResource();
    RPGolDrawManager::GetInstance()->LoadModelMisc();
}

/**
 * @brief Resets the managers when the scene starts
 */
void RPGolMain::Reset() {
    mIsStop = false;
    mIsHideGauge = false;

    RPGolLayoutManager::GetInstance()->Reset();
    RPGolConfig::GetInstance()->Reset();
    RPGolSequenceManager::GetInstance()->Reset();
    RPGolFieldManager::GetInstance()->Reset();
    RPGolBallManager::GetInstance()->Reset();
    RPGolClubManager::GetInstance()->Reset();
    RPGolPlayerManager::GetInstance()->Reset();
    RPGolCameraManager::GetInstance()->Reset();
}

/**
 * @brief Resets the pins of the course, once the managers are reset
 */
void RPGolMain::SetupFirst() {
    RPGolFieldManager::GetInstance()->SetupFirst();
}

/**
 * @brief Prepares the managers for the next shot
 *
 * @param retry Whether the last shot does not count. Every caller passes FALSE
 */
void RPGolMain::SetupShot(BOOL retry) {
    // In these two training games, the tee and the pin can change between shots
    if (RPGolConfig::GetInstance()->IsNearpin() ||
        RPGolConfig::GetInstance()->IsOnepat()) {
        RPGolFieldManager::GetInstance()->SetupPin();
    }

    RPGolPlayerManager::GetInstance()->SetupShot(retry);
    RPGolBallManager::GetInstance()->SetupShot();
    RPGolCameraManager::GetInstance()->SetupShot(retry);
    RPGolFieldManager::GetInstance()->SetupShot(retry);
    RPGolClubManager::GetInstance()->SetupShot();
}

/**
 * @brief Moves the listener of the 3D sounds to a camera
 *
 * @param view Number of the listener
 * @param rMtx View matrix of the camera
 */
static inline void SetListener(s32 view, const nw4r::math::MTX34& rMtx) {
    RPSndAudioMgr* pAudioMgr = RPSndAudioMgr::GetInstance();
    pAudioMgr->updateListenerMatrix(view, rMtx);
}

/**
 * @brief Updates the game by one frame
 */
void RPGolMain::Calc() {
    RPGolLayoutManager::GetInstance()->Calc();
    RPGolString::GetInstance()->Clear();
    RPGolFieldManager::GetInstance()->PreCalc();

    if (!mIsStop) {
        if (!RPGolCameraManager::GetInstance()->IsDemo()) {
            RPGolPlayerManager::GetInstance()->PreCalc();
        }

        RPGolSequenceManager::GetInstance()->Calc();
        RPGolCameraManager::GetInstance()->PreCalc();

        // A ball step is a quarter of a frame, see RPGolGlobal::STEP_TIME
        for (int i = 0; i < 4; i++) {
            RPGolBallManager::GetInstance()->SubCalc(i == 3);
        }
        RPGolBallManager::GetInstance()->Calc();

        RPGolCameraManager::GetInstance()->Calc();
        SetListener(0, RPGolCameraManager::GetInstance()
                           ->GetCurrent()
                           ->GetCamera()
                           ->GetViewMtx());

        RPGolFieldManager::GetInstance()->Calc();
        RPGolFieldManager::GetInstance()->PostCalc();
        RPGolPlayerManager::GetInstance()->Calc();
    } else {
        RPGolSequenceManager::GetInstance()->Calc();
    }

    // The models are added to the draw lists in every frame
    RPGolFieldManager::GetInstance()->CalcModel();
    RPGolBallManager::GetInstance()->CalcModel();
    RPGolPlayerManager::GetInstance()->CalcModel();
    RPGolDrawManager::GetInstance()->Calc();
}

/**
 * @brief Destroys the managers and stops the rumble
 */
void RPGolMain::Exit() {
    RPGolGlobal::DestroyInstance();
    RPGolConfig::DestroyInstance();
    RPGolSequenceManager::DestroyInstance();
    RPGolString::DestroyInstance();
    RPGolResourceManager::DestroyInstance();
    RPGolKColManager::DestroyInstance();
    RPGolFieldManager::DestroyInstance();
    RPGolBallManager::DestroyInstance();
    RPGolClubManager::DestroyInstance();
    RPGolPlayerManager::DestroyInstance();
    RPGolCameraManager::DestroyInstance();
    RPGolDrawManager::DestroyInstance();
    RPGolLayoutManager::DestroyInstance();

    for (int i = 0; i < WPAD_MAX_CONTROLLERS; i++) {
        WPADControlMotor(i, WPAD_MOTOR_STOP);
    }
}

/**
 * @brief Draws the layouts, and what the draw manager adds to the current view
 */
void RPGolMain::UserDraw() {
    RPGolLayoutManager::GetInstance()->UserDraw(
        RPGrpRenderer::GetCurrentViewID(), RPGrpRenderer::GetDrawPass());
    RPGolDrawManager::GetInstance()->UserDraw();
}

void RPGolMain::EnablePause() {
    mpScene->SetPauseEnable(TRUE);
}

void RPGolMain::DisablePause() {
    mpScene->SetPauseEnable(FALSE);
}

/**
 * @brief Gives the effects of golf to the scene
 */
// MATCH: This comes last in the file, because its strings are the first of the
// pool.
static void LoadEffectResource() {
    void* pEffect = RPGolResourceManager::hasFile(
        "sports_golf.breff", RPGolResourceManager::EArchive_GameCommon);
    void* pTexture = RPGolResourceManager::hasFile(
        "sports_golf.breft", RPGolResourceManager::EArchive_GameCommon);
    RPSportsBaseScene::GetInstance()->getEffectCreator()->setEffectResource(
        pEffect, pTexture);
}
