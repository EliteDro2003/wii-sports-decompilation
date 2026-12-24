#include <Pack/RPSports/RPBsbScene/RPBsbMain.h>

#include <Pack/RPSports/RPBsbScene/RPBsbCameraData.h>
#include <Pack/RPSports/RPBsbScene/RPBsbConfig.h>
#include <Pack/RPSports/RPBsbScene/RPBsbGameText2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSequenceManager.h>
#include <Pack/RPSports/RPSportsCommon.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>

RPBsbMain::RPBsbMain()
    : mStep(0),
      mpConfig(NULL),
      unk1C(NULL),
      mpGameText(NULL),
      mpSequenceManager(NULL),
      unk30(NULL) {
    mpCameraData[0] = NULL;
    mpCameraData[1] = NULL;
}

RPBsbMain::~RPBsbMain() {}

/**
 * @brief Creates the settings and the other objects
 */
void RPBsbMain::OnConfigure() {
    mpConfig = new RPBsbConfig();
    mpConfig->InitSkill();
    InitConfig(mpConfig);

    mpCameraData[0] = new RPBsbCameraData();
    mpConfig->mpCameraData0 = mpCameraData[0];
    mpCameraData[1] = new RPBsbCameraData();
    mpConfig->mpCameraData1 = mpCameraData[1];

    RPBsbGameText2D::CreateInstance();
    mpGameText = RPBsbGameText2D::GetInstance();
    mpGameText->OnConfigure();

    mpSequenceManager = new RPBsbSequenceManager();
    mpSequenceManager->Setup(mpConfig);
}

/**
 * @brief Loads the resources of the other objects
 */
void RPBsbMain::OnLoadResource() {
    if (mpSequenceManager != NULL) {
        mpSequenceManager->OnLoadResource();
    }

    if (mpGameText != NULL) {
        mpGameText->OnLoadResource();
    }

    if (unk30 != NULL) {
        unk30->OnLoadResource();
    }
}

/**
 * @brief Connects the camera data to the views, and resets the other objects
 */
void RPBsbMain::OnReset() {
    mStep = EStep_Insert;

    const RPUtlObjectConfig& rConfig = GetConfig();
    mpCameraData[0]->SetView(
        reinterpret_cast<RPGrpCamera*>(rConfig.mainCamera.value),
        reinterpret_cast<RPGrpScreen*>(rConfig.mainScreen));
    mpCameraData[1]->SetView(reinterpret_cast<RPGrpCamera*>(rConfig.subCamera),
                             reinterpret_cast<RPGrpScreen*>(rConfig.subScreen));

    if (mpSequenceManager != NULL) {
        mpSequenceManager->OnReset();
    }

    if (mpGameText != NULL) {
        mpGameText->OnReset();
    }

    if (unk30 != NULL) {
        unk30->OnReset();
    }
}

/**
 * @brief Puts the other objects into the list, in the first update
 */
BOOL RPBsbMain::OnCalculate() {
    switch (mStep) {
    case EStep_Insert: {
        mpSequenceManager->Insert(0x4000, NULL);
        mpGameText->Insert(0x3FFE, NULL);
        mStep++;
        break;
    }

    case EStep_Run: {
        break;
    }
    }

    return FALSE;
}

/**
 * @brief Has nothing to draw
 */
BOOL RPBsbMain::OnDebugDraw() {
    return FALSE;
}

/**
 * @brief Ends the other objects and takes this one out of the list
 */
void RPBsbMain::OnExit() {
    if (mpGameText != NULL) {
        mpGameText->OnExit();
    }

    RPBsbGameText2D::DestroyInstance();

    if (mpSequenceManager != NULL) {
        mpSequenceManager->OnExit();
    }

    if (unk30 != NULL) {
        unk30->OnExit();
    }

    Remove();
}

/**
 * @brief Fills the settings from the choices in the menus
 * @details It sets the hands of the two players, the type of the game, and
 * which team belongs to the CPU.
 */
void RPBsbMain::InitConfig(RPBsbConfig* pConfig) {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    RPSportsPlayerMgr* pPlayerMgr = RPSportsPlayerMgr::GetInstance();

    if (pStaticMem == NULL) {
        return;
    }

    int mode = pStaticMem->mMode;
    int level = pStaticMem->mUnkC;

    pConfig->mTeams[0].handSecondary =
        pPlayerMgr->GetPlayer(0)->GetHandSecondary();
    pConfig->mTeams[0].handPrimary = pPlayerMgr->GetPlayer(0)->GetHandPrimary();
    pConfig->mTeams[1].handSecondary =
        pPlayerMgr->GetPlayer(1)->GetHandSecondary();
    pConfig->mTeams[1].handPrimary = pPlayerMgr->GetPlayer(1)->GetHandPrimary();

    switch (mode) {
    case RPSportsBaseScene::EMode_Normal: {
        pConfig->mGameType = RPBsbConfig::EGameType_Vs;

        // A single player plays against the CPU
        if (pPlayerMgr->GetPlayerNum() <= 1) {
            pConfig->mTeams[0].isCpu = false;
            pConfig->mCpuTeam = 1;
            pConfig->mTeams[1].isCpu = true;
        } else {
            pConfig->mCpuTeam = 0;
            pConfig->mTeams[0].isCpu = false;
            pConfig->mTeams[1].isCpu = false;
        }
        break;
    }

    case RPSportsBaseScene::EMode_Training:
    case RPSportsBaseScene::EMode_Physical: {
        switch (level) {
        case RPSportsBaseScene::ELevel_0: {
            pConfig->mGameType = RPBsbConfig::EGameType_Homerun;
            break;
        }

        case RPSportsBaseScene::ELevel_1: {
            pConfig->mGameType = RPBsbConfig::EGameType_Uchiwake;
            break;
        }

        case RPSportsBaseScene::ELevel_2: {
            pConfig->mGameType = RPBsbConfig::EGameType_Renzoku;
            break;
        }

        default: {
            pConfig->mGameType = RPBsbConfig::EGameType_Homerun;
            break;
        }
        }
        break;
    }
    }
}
