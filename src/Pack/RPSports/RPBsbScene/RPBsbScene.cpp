#include <Pack/RPSports/RPBsbScene/RPBsbScene.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFxSetter.h>

#include <Pack/RPAudio.h>
#include <Pack/RPGraphics.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBsbScene/RPBsbDrawManager.h>
#include <Pack/RPSports/RPBsbScene/RPBsbMain.h>
#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlObject.h>
#include <Pack/RPUtility/RPUtlResourceManager.h>

static const char* EFFECT_PROJECT_NAME = "effect/sports_baseball.breff";
static const char* EFFECT_TEXTURE_NAME = "effect/sports_baseball.breft";

RPBsbScene::~RPBsbScene() {}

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

void RPBsbFxSetter::Apply(int type) {
    switch (type) {
    case 0: {
        RPSndAudioMgr::TAudioSound3DMgrArg param;
        param.maxPrioReduction = 32;
        param.interiorSize = 1000.0f;
        param.maxVolumeDistance = 100.0f;
        param.unitDistance = 440.0f;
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

void RPBsbScene::OnConfigure() {
    RPBsbDrawManager::CreateInstance();
    RPBsbDrawManager::GetInstance()->VF_0xC();

    mpRootObject = new RPUtlObject();
    mpRootObject->SetName("root ( RPBsbScene )");

    mpMain = new RPBsbMain();
    mpMain->VF_0xC();

    RPUtlResourceManager::CreateInstance();
    RPSndAudioMgr::GetInstance()->configureMiniGame(1);

    mpFxSetter = new RPBsbFxSetter();
    mpFxSetter->Apply(0);
}

void RPBsbScene::OnLoadResource() {
    RPUtlResourceManager* pResMgr = RPUtlResourceManager::instance();
    pResMgr->LoadGameCommonArchive();
    pResMgr->LoadGameLocalArchive();

    RPSndAudioMgr::GetInstance()->attachArchive("rp_Bsb_sound.brsar", false,
                                                NULL);
    RPSndAudioMgr::GetInstance()->loadGroup(0U, NULL, 0);

    RPBsbDrawManager::GetInstance()->VF_0x10();
    mpMain->VF_0x10();

    getEffectCreator()->setEffectResource(
        pResMgr->GetFile(EFFECT_PROJECT_NAME,
                         RPUtlResourceManager::EArchive_GameCommon),
        pResMgr->GetFile(EFFECT_TEXTURE_NAME,
                         RPUtlResourceManager::EArchive_GameCommon));
}

void RPBsbScene::OnReset() {
    RPUtlObject::Init(this, mpRootObject);

    RPBsbDrawManager* pDrawManager = RPBsbDrawManager::GetInstance();
    RPUtlObject::SetConfig(pDrawManager->GetObjectConfig());
    RPUtlObject::RemoveAll();

    mpMain->VF_0x14();
    mpMain->Insert(0x4000, NULL);

    pDrawManager->VF_0x14();
    pDrawManager->Insert(0x3FFD, NULL);
}

/**
 * @brief Moves the listener of a view to its camera
 */
static inline void SetListener(s32 view, const nw4r::math::MTX34& rMtx) {
    RPSndAudioMgr* pAudioMgr = RPSndAudioMgr::GetInstance();
    pAudioMgr->updateListenerMatrix(view, rMtx);
}

void RPBsbScene::OnCalculate() {
    RPUtlObject::UpdateAll();

    RPBsbDrawManager* pDrawManager = RPBsbDrawManager::GetInstance();
    SetListener(0, pDrawManager->GetCamera(0)->GetViewMtx());
    SetListener(1, pDrawManager->GetCamera(1)->GetViewMtx());
}

void RPBsbScene::OnUserDraw() {
    RPUtlShadowDrawer::SetCameraMtx(RPGrpRenderer::sViewMtx);
    RPUtlObject::CalcAll();
}

void RPBsbScene::OnDebugDraw() {
    RPUtlShadowDrawer::SetCameraMtx(RPGrpRenderer::sViewMtx);
    RPUtlObject::DrawAll();
}

void RPBsbScene::OnExit() {
    RPSndAudioMgr::GetInstance()->changeScene();

    mpMain->VF_0x24();

    RPBsbDrawManager::GetInstance()->VF_0x24();
    RPBsbDrawManager::DestroyInstance();

    RPUtlResourceManager::DestroyInstance();
    RPUtlObject::ClearRoot();
}
