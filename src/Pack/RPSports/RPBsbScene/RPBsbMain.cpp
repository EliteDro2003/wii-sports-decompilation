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

void RPBsbMain::VF_0xC() {
    mpConfig = new RPBsbConfig();
    mpConfig->InitSkill();
    InitConfig(mpConfig);

    mpCameraData[0] = new RPBsbCameraData();
    mpConfig->mpCameraData0 = mpCameraData[0];
    mpCameraData[1] = new RPBsbCameraData();
    mpConfig->mpCameraData1 = mpCameraData[1];

    RPBsbGameText2D::CreateInstance();
    mpGameText = RPBsbGameText2D::GetInstance();
    mpGameText->VF_0xC();

    mpSequenceManager = new RPBsbSequenceManager();
    mpSequenceManager->Setup(mpConfig);
}

void RPBsbMain::VF_0x10() {
    if (mpSequenceManager != NULL) {
        mpSequenceManager->VF_0x10();
    }

    if (mpGameText != NULL) {
        mpGameText->VF_0x10();
    }

    if (unk30 != NULL) {
        unk30->VF_0x10();
    }
}

void RPBsbMain::VF_0x14() {
    mStep = 0;

    const RPUtlObjectConfig& rConfig = GetConfig();
    mpCameraData[0]->SetView(
        reinterpret_cast<RPGrpCamera*>(rConfig.unk0.value),
        reinterpret_cast<RPGrpScreen*>(rConfig.unk8));
    mpCameraData[1]->SetView(reinterpret_cast<RPGrpCamera*>(rConfig.unk4),
                             reinterpret_cast<RPGrpScreen*>(rConfig.unkC));

    if (mpSequenceManager != NULL) {
        mpSequenceManager->VF_0x14();
    }

    if (mpGameText != NULL) {
        mpGameText->VF_0x14();
    }

    if (unk30 != NULL) {
        unk30->VF_0x14();
    }
}

BOOL RPBsbMain::VF_0x18() {
    switch (mStep) {
    case 0: {
        mpSequenceManager->Insert(0x4000, NULL);
        mpGameText->Insert(0x3FFE, NULL);
        mStep++;
        break;
    }

    case 1: {
        break;
    }
    }

    return FALSE;
}

BOOL RPBsbMain::VF_0x20() {
    return FALSE;
}

void RPBsbMain::VF_0x24() {
    if (mpGameText != NULL) {
        mpGameText->VF_0x24();
    }

    RPBsbGameText2D::DestroyInstance();

    if (mpSequenceManager != NULL) {
        mpSequenceManager->VF_0x24();
    }

    if (unk30 != NULL) {
        unk30->VF_0x24();
    }

    Remove();
}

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
    case 2: {
        pConfig->mGameType = RPBsbConfig::EGameType_Vs;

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

    case 0:
    case 1: {
        switch (level) {
        case 0: {
            pConfig->mGameType = RPBsbConfig::EGameType_Homerun;
            break;
        }

        case 1: {
            pConfig->mGameType = RPBsbConfig::EGameType_Uchiwake;
            break;
        }

        case 2: {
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
