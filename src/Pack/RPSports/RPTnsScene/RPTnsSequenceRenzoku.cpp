#include <Pack/RPSports/RPTnsScene/RPTnsSequenceRenzoku.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytGameStart.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsScore.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDrawManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLayoutManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytTrainingPoint.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytTrainingRemains.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMiss2D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveTraining.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleRenzoku.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceCommon.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceSelect.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

/**
 * @brief Sets up the players
 */
void RPTnsSequenceRenzoku::Start::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsPlayerManager* pPlayerMgr = pMain->GetPlayerManager();
    RPTnsConfig* pConfig = RPTnsConfig::GetInstance();
    int player = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();

    if (IsFirst(109)) {
        pMain->GetDrawManager()->SetSplit(FALSE);
        RPTnsPlayerMoveTraining::spPlace =
            &RPTnsPlayerMoveTraining::sPlaces
                [RPTnsPlayerMoveTraining::EPlace_Renzoku];
        RPTnsCtrlCpuTrainer::spParam =
            &RPTnsCtrlCpuTrainer::sParams[RPTnsCtrlCpuTrainer::EParam_Renzoku];

        pPlayerMgr->Setup(0, player + 1, RPTnsPlayerManager::ECtrl_Player,
                          RPTnsPlayerManager::EMove_Training);
        pPlayerMgr->Setup(1, 17, RPTnsPlayerManager::ECtrl_CpuTrainer,
                          RPTnsPlayerManager::EMove_Fixed);
        pPlayerMgr->SetActive(2, FALSE);
        pPlayerMgr->SetActive(3, FALSE);
        pMain->GetLayoutManager()->mpMiss->Reset();
        pPlayerMgr->SetFlag(4);
    }

    if (pConfig->mIsPhysical) {
        SetNextPhase(RPTnsSequenceSelect::EPhase_Retry);
    } else {
        SetNextPhase(RPTnsSequenceSelect::EPhase_Intro);
    }
}

/**
 * @brief Shows the "Start" caption and starts the training
 */
void RPTnsSequenceRenzoku::GameStart::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsPlayerManager* pPlayerMgr = pMain->GetPlayerManager();
    RPTnsConfig* pConfig = RPTnsConfig::GetInstance();
    RPTnsRuleRenzoku* pRule = pMain->GetSequenceManager()->GetRuleRenzoku();

    if (IsFirst(141)) {
        pMain->GetDrawManager()->GetCameraManager(0)->mpCameraNormal->mFlags &=
            ~1;
        RPSportsBaseScene::GetInstance()->GetLytGameStart()->Start(0x46);
    }

    TNS_WAIT_WHILE(
        144,
        RPSportsBaseScene::GetInstance()->GetLytGameStart()->IsPlaying());

    if (IsFirst(165)) {
        if (pConfig->mIsPhysical) {
            pMain->GetLayoutManager()->mpLytTrainingRemains->Show();
            pMain->GetLayoutManager()->mpLytTrainingRemains->SetRemains(
                pRule->mRemainNum);
        } else {
            pMain->GetLayoutManager()->mpLytTrainingPoint->Show();
        }
    }

    if (IsFirst(177)) {
        pRule->StartPoint();
        pPlayerMgr->ClearFlag(4);
        SetNextPhase(EPhase_Play);
    }
}

/**
 * @brief Updates the score layouts until the training ends
 */
void RPTnsSequenceRenzoku::Play::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsRuleRenzoku* pRule = pMain->GetSequenceManager()->GetRuleRenzoku();

    if (pMain->GetLayoutManager()->mpLytTrainingPoint != NULL) {
        pMain->GetLayoutManager()->mpLytTrainingPoint->SetPoint(pRule->mHitNum);
    }
    if (pMain->GetLayoutManager()->mpLytTrainingRemains != NULL) {
        pMain->GetLayoutManager()->mpLytTrainingRemains->SetRemains(
            pRule->mRemainNum);
    }

    if (pRule->mState == RPTnsRuleBase::EState_End) {
        if (RPTnsConfig::GetInstance()->mIsPhysical) {
            SetNextPhase(EPhase_PhysicalResult);
        } else {
            int player =
                pMain->GetPlayerManager()->GetPlayer(0)->mpData->GetPlayer();
            RPSportsScore score;
            score.SetValue(0, pRule->mHitNum);
            RPSportsPlayerMgr::GetInstance()->SetScore(score, player);
            SetNextPhase(EPhase_Result);
        }
    }
}

/**
 * @brief Shows the "Finish" caption and starts the results
 */
void RPTnsSequenceRenzoku::Result::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsPlayerManager* pPlayerMgr = pMain->GetPlayerManager();

    if (IsFirst(242)) {
        pPlayerMgr->GetPlayer(1)->mFlags &= ~1;
        RPSndAudioMgr::GetInstance()->stopStream(5);
    }

    if (Wait(245, 60)) {
        return;
    }

    if (IsFirst(252)) {
        RPSportsBaseScene::GetInstance()->GetLytGameStart()->End();
    }

    if (Wait(255, 180)) {
        return;
    }

    if (IsFirst(268)) {
        pMain->GetLayoutManager()->mpLytTrainingPoint->Hide();
        RPSportsBaseScene::GetInstance()->StartTrainingResult();
        pMain->SetPause(TRUE);
    }
}

/**
 * @brief Ends this event of the fitness test
 */
void RPTnsSequenceRenzoku::PhysicalResult::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsPlayerManager* pPlayerMgr = pMain->GetPlayerManager();
    RPTnsRuleRenzoku* pRule = pMain->GetSequenceManager()->GetRuleRenzoku();

    if (IsFirst(290)) {
        pPlayerMgr->GetPlayer(1)->mFlags &= ~1;
    }

    if (Wait(293, 60)) {
        return;
    }

    if (IsFirst(303)) {
        RPSportsBaseScene::GetInstance()->GetLytGameStart()->End();
        RPSndAudioMgr::GetInstance()->stopStream(5);
    }

    if (Wait(306, 180)) {
        return;
    }

    if (IsFirst(313)) {
        pMain->GetLayoutManager()->mpLytTrainingRemains->Hide();
    }

    FinishPhysical(pRule->mScore);
}
