#include <Pack/RPSports/RPTnsScene/RPTnsSequenceKabeuchi.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytGameStart.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsScore.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCtrl.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDrawManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLayoutManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytTrainingPoint.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytTrainingRemains.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMiss2D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleKabeuchi.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceCommon.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceSelect.h>
#include <Pack/RPSports/RPTnsScene/RPTnsServerIcon2D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsTarget.h>
#include <Pack/RPSports/RPTnsScene/RPTnsWall.h>

//! Music of the game, BGM_Training_Kabeuchi of rp_Tns_sound.h
static const u32 BGM_TRAINING = 0x44;

// MATCH: The functions are in reverse address order (-inline deferred).

/**
 * @brief Sets up the player, then goes on with the introduction or, in the
 * fitness test, without one
 */
void RPTnsSequenceKabeuchi::Start::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsPlayerManager* pPlayerMgr = pMain->GetPlayerManager();
    RPTnsConfig* pConfig = RPTnsConfig::GetInstance();
    int player = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();

    if (IsFirst(106)) {
        pMain->GetDrawManager()->SetSplit(FALSE);
        RPTnsCtrl::spServeParam =
            &RPTnsCtrl::sServeParams[RPTnsCtrl::EServe_Straight];

        pPlayerMgr->Setup(0, RPTnsPlayerManager::EData_Player + player,
                          RPTnsPlayerManager::ECtrl_Player,
                          RPTnsPlayerManager::EMove_Kabeuchi);
        int i = RPTnsPlayerManager::cPlayerNum - 1;
        do {
            pPlayerMgr->SetActive(i, FALSE);
        } while (--i >= 1);
        pPlayerMgr->SetFlag(RPTnsPlayer::EFlag_FixHead);
    }

    if (pConfig->mIsPhysical) {
        SetNextPhase(RPTnsSequenceSelect::EPhase_PhysicalStart);
    } else {
        SetNextPhase(RPTnsSequenceSelect::EPhase_Intro);
    }
}

/**
 * @brief Shows the "Start" caption with the music, then starts the game
 */
void RPTnsSequenceKabeuchi::GameStart::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsConfig* pConfig = RPTnsConfig::GetInstance();
    RPTnsRuleKabeuchi* pRule = pMain->GetSequenceManager()->GetRuleKabeuchi();
    RPTnsPlayerManager* pPlayerMgr = pMain->GetPlayerManager();

    if (IsFirst(136)) {
        RPSportsBaseScene::GetInstance()->GetLytGameStart()->Start(
            BGM_TRAINING);
    }

    TNS_WAIT_WHILE(
        139,
        RPSportsBaseScene::GetInstance()->GetLytGameStart()->IsPlaying());

    if (IsFirst(160)) {
        if (pConfig->mIsPhysical) {
            pMain->GetLayoutManager()->mpLytTrainingRemains->Show();
            pMain->GetLayoutManager()->mpLytTrainingRemains->SetRemains(
                pRule->mRemainNum);
        } else {
            pMain->GetLayoutManager()->mpLytTrainingPoint->Show();
        }
    }

    if (IsFirst(172)) {
        pRule->StartPoint();
        pPlayerMgr->ClearFlag(RPTnsPlayer::EFlag_FixHead);
        SetNextPhase(EPhase_Play);
    }
}

/**
 * @brief Updates the score layouts until the game ends
 *
 * @details A training shows the number of hits, the fitness test the number of
 * targets left. Only one of the two layouts exists.
 */
void RPTnsSequenceKabeuchi::Play::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsRuleKabeuchi* pRule = pMain->GetSequenceManager()->GetRuleKabeuchi();
    RPTnsServerIcon2D* pServerIcon = pMain->GetLayoutManager()->GetServerIcon();

    if (pMain->GetLayoutManager()->mpLytTrainingPoint != NULL) {
        pMain->GetLayoutManager()->mpLytTrainingPoint->SetPoint(pRule->mHitNum);
    }
    if (pMain->GetLayoutManager()->mpLytTrainingRemains != NULL) {
        pMain->GetLayoutManager()->mpLytTrainingRemains->SetRemains(
            pRule->mRemainNum);
    }

    // The icon asks the player to serve, until the ball is in the air
    if (pRule->mState == RPTnsRuleBase::EState_Ready) {
        RPTnsBall* pBall = pMain->GetBallManager()->GetFirstBall();
        if (pBall != NULL && pBall->mState == RPTnsBall::EState_Toss) {
            pServerIcon->Hide();
        } else {
            pServerIcon->Show(
                RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(0), 0);
        }
    }

    if (pRule->mState == RPTnsRuleBase::EState_End) {
        pServerIcon->Hide();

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
void RPTnsSequenceKabeuchi::Result::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();

    if (Wait(252, 60)) {
        return;
    }

    if (IsFirst(262)) {
        RPSportsBaseScene::GetInstance()->GetLytGameStart()->End();
        RPSndAudioMgr::GetInstance()->stopStream(5);
    }

    if (Wait(265, 180)) {
        return;
    }

    if (IsFirst(278)) {
        pMain->GetLayoutManager()->mpLytTrainingPoint->Hide();
        RPSportsBaseScene::GetInstance()->StartTrainingResult();
        pMain->SetPause(TRUE);
    }
}

/**
 * @brief Starts the next ball when targets are left, or ends this event of the
 * fitness test
 */
void RPTnsSequenceKabeuchi::PhysicalResult::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsRuleKabeuchi* pRule = pMain->GetSequenceManager()->GetRuleKabeuchi();

    if (pRule->mRemainNum > 0) {
        if (Wait(297, 120)) {
            return;
        }

        if (IsFirst(303)) {
            StartCrossFade(RPSportsBaseScene::GetInstance()->GetWipeText3D(),
                           VIEW_ALL, 0);
        }

        if (Wait(304, 1)) {
            return;
        }

        pRule->StartPoint();
        pMain->GetObjManager()->mpWall->Reset();
        pMain->GetObjManager()->mpTarget->Reset();
        pMain->GetLayoutManager()->mpServerIcon->Reset();
        pMain->GetLayoutManager()->mpMiss->Reset();
        pMain->GetDrawManager()->GetCameraManager(0)->ChangeCamera(
            RPTnsCameraManager::ECamera_Normal, FALSE);
        pMain->GetDrawManager()
            ->GetCameraManager(0)
            ->mpCameraNormal->mBlendType = RPTnsCameraNormal::EBlend_None;
        SetNextPhase(EPhase_Play);
        return;
    }

    if (Wait(331, 60)) {
        return;
    }

    if (IsFirst(341)) {
        RPSportsBaseScene::GetInstance()->GetLytGameStart()->End();
        RPSndAudioMgr::GetInstance()->stopStream(5);
    }

    if (Wait(346, 180)) {
        return;
    }

    if (IsFirst(353)) {
        pMain->GetLayoutManager()->mpLytTrainingRemains->Hide();
    }

    FinishPhysical(pRule->mScore);
}
