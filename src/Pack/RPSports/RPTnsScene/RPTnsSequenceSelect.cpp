#include <Pack/RPSports/RPTnsScene/RPTnsSequenceSelect.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerIntro.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallScore2D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDrawManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLayoutManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytPosSelect.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytVsScore.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveSelect.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceCommon.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceVs.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSound.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>

#include <egg/gfxe/eggScreen.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

/**
 * @brief Shows the position select and waits for a button
 */
void RPTnsSequenceSelect::PosSelect::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsPlayerManager* pPlayerMgr = pMain->GetPlayerManager();
    RPTnsLytPosSelect* pLytPosSelect =
        pMain->GetLayoutManager()->GetLytPosSelect();

    if (IsFirst(123)) {
        pMain->GetDrawManager()->SetSplit(FALSE);
        pMain->GetDrawManager()->SetLight(1);
        pMain->GetDrawManager()->GetCameraManager(0)->ChangeCamera(1, TRUE);
        pMain->GetDrawManager()->GetCameraManager(1)->ChangeCamera(1, TRUE);

        int i = RPTnsPlayerManager::cPlayerNum - 1;
        do {
            int data = RPTnsConfig::sPlayerSelect[i];
            pPlayerMgr->Setup(i, data, data != 0,
                              RPTnsPlayerManager::EMove_Select);
        } while (--i >= 0);

        pPlayerMgr->SetFlag(4);
        RPSndAudioMgr::GetInstance()->startStreamOnce(0x40);
    }

    if (Wait(125, 1)) {
        return;
    }

    if (IsFirst(132)) {
        pLytPosSelect->Show();
    }

    // B or 1 goes back
    if (pLytPosSelect->GetPushButton() < 0 &&
        pMain->GetSequenceManager()->IsTrigger(0x1400, NULL) &&
        RPSportsBaseScene::GetInstance()->isSceneDisplay()) {
        pLytPosSelect->ForcePush(RPTnsLytPosSelect::EButton_Back);
    }

    TNS_WAIT_WHILE(143, pLytPosSelect->GetEndButton() < 0);

    if (pLytPosSelect->GetEndButton() == RPTnsLytPosSelect::EButton_Back) {
        RP_GET_INSTANCE(RPSysSceneCreator)->changeSceneAfterFade(9);
    } else {
        pPlayerMgr->SaveSelect();
        SetNextPhase(EPhase_Vs);
    }
}

/**
 * @brief Fills the free places with CPU players and closes the layout
 */
void RPTnsSequenceSelect::Vs::Calc() {
    // CPU that was already picked for a player
    struct Used {
        int idx;      // at 0x0
        int cpuIndex; // at 0x4
    };

    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsPlayerManager* pPlayerMgr = pMain->GetPlayerManager();
    RPTnsLytPosSelect* pLytPosSelect =
        pMain->GetLayoutManager()->GetLytPosSelect();
    RPTnsAudience* pAudience = pMain->GetObjManager()->GetAudience();

    if (IsFirst(363)) {
        int gameNum;
        switch (pLytPosSelect->GetEndButton()) {
        case RPTnsLytPosSelect::EButton_Game0:
            gameNum = 1;
            break;
        case RPTnsLytPosSelect::EButton_Game1:
            gameNum = 2;
            break;
        case RPTnsLytPosSelect::EButton_Game2:
            gameNum = 3;
            break;
        }

        pMain->GetSequenceManager()->mpRuleMatch->mGameNum = gameNum;
        pMain->GetLayoutManager()->mpBallScore->SetBallNum(gameNum);

        Used used[RPTnsPlayerManager::cPlayerNum];
        int usedNum = 0;
        int cpuNum = 0;
        f32 maxSkill = 0.0f;

        for (int i = 0; i < RPTnsPlayerManager::cPlayerNum; i++) {
            RPTnsPlayer* pPlayer = pPlayerMgr->GetPlayer(i);

            if (pPlayer->mDataIndex == 0) {
                int opponent = i ^ 1;

                if (pPlayerMgr->GetPlayer(opponent)->mCtrlKind ==
                    RPTnsPlayerManager::ECtrl_Player) {
                    int idx = pPlayerMgr->GetPlayer(opponent)->mpData->mChannel;

                    // A player that controls two characters gets the other
                    // CPU of its pair for the second one
                    int cpuIndex = pPlayerMgr->mpDatas[idx + 5]->mCpuIndex;
                    int j = usedNum;
                    while (--j >= 0) {
                        if (cpuIndex == used[j].cpuIndex) {
                            if (used[j].idx >= 4) {
                                idx = used[j].idx - 4;
                            } else {
                                idx = used[j].idx + 4;
                            }
                            break;
                        }
                    }

                    pPlayerMgr->SetPlayerData(i, idx + 5);
                    used[usedNum].cpuIndex =
                        pPlayerMgr->mpDatas[idx + 5]->mCpuIndex;
                    used[usedNum].idx = idx;
                    usedNum++;
                } else if (pPlayerMgr->GetPlayer(opponent ^ 2)->mCtrlKind ==
                           RPTnsPlayerManager::ECtrl_Player) {
                    int idx =
                        pPlayerMgr->GetPlayer(opponent ^ 2)->mpData->mChannel + 4;

                    int cpuIndex = pPlayerMgr->mpDatas[idx + 5]->mCpuIndex;
                    int j = usedNum;
                    while (--j >= 0) {
                        if (cpuIndex == used[j].cpuIndex) {
                            if (used[j].idx >= 4) {
                                idx = used[j].idx - 4;
                            } else {
                                idx = used[j].idx + 4;
                            }
                            break;
                        }
                    }

                    pPlayerMgr->SetPlayerData(i, idx + 5);
                    used[usedNum].cpuIndex =
                        pPlayerMgr->mpDatas[idx + 5]->mCpuIndex;
                    used[usedNum].idx = idx;
                    usedNum++;
                } else if (pPlayerMgr->GetPlayer(i ^ 2)->mCtrlKind ==
                           RPTnsPlayerManager::ECtrl_Player) {
                    pPlayerMgr->SetPlayerData(i, 17);
                } else {
                    pPlayerMgr->SetPlayerData(i, i + 13);
                }

                pLytPosSelect->StartEffect(i, -1, FALSE);
                cpuNum++;
            } else {
                f32 skill = pPlayer->mpData->mSkill;
                if (skill >= maxSkill) {
                    maxSkill = skill;
                }
            }
        }

        pLytPosSelect->Hide();

        if (cpuNum == RPTnsPlayerManager::cPlayerNum) {
            // Demo with four CPUs
            pMain->GetObjManager()->mpDemoCameraCtrl->SetDemo(TRUE);
            pMain->GetLayoutManager()->mpNameIcon->SetClamp(FALSE);
            RPSportsBaseScene::GetInstance()->setDimming(false);
            if (pAudience != NULL) {
                pAudience->SetRatio(1.0f);
            }
        } else {
            pMain->GetLayoutManager()->mpNameIcon->SetClamp(TRUE);
            if (pAudience != NULL) {
                if (pMain->GetSequenceManager()->IsVersus()) {
                    pAudience->SetRatio(1.0f);
                } else {
                    pAudience->SetRatio(maxSkill / 1000.0f);
                }
            }
        }

        int i = RPTnsConfig::GetInstance()->GetPlayerNum() - 1;
        do {
            RP_GET_INSTANCE(RPSysCursorDrawMgr)
                ->fadePlayerCursor(static_cast<RPSysCursorDrawMgr::EPlayer>(i));
        } while (--i >= 0);
        RP_GET_INSTANCE(RPSysCursorDrawMgr)->finishDpdCheck();

        RPSndAudioMgr::GetInstance()->stopStream(5);
        RPSndAudioMgr::GetInstance()->startWaveSound(0x47);

        i = RPTnsPlayerManager::cPlayerNum - 1;
        do {
            RPSysKokeshiIcon* pIcon =
                RPTnsMain::GetInstance()->GetPlayerManager()->GetIcon(i);
            RPTnsMain::GetInstance()->GetLayoutManager()->mpLytVsScore->SetIcon(
                i, pIcon);
        } while (--i >= 0);
    }

    if (Wait(366, 120)) {
        return;
    }

    SetNextPhase(EPhase_VsStart);
}

/**
 * @brief Moves from the position select to the court
 */
void RPTnsSequenceSelect::VsStart::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsLytPosSelect* pLytPosSelect =
        pMain->GetLayoutManager()->GetLytPosSelect();
    RPTnsSequenceManager* pSequenceMgr = pMain->GetSequenceManager();
    RPTnsPlayerManager* pPlayerMgr = pMain->GetPlayerManager();

    if (IsFirst(391)) {
        StartWhiteFade(RPSportsBaseScene::GetInstance()->GetWipeText3D(), 7, 1);
    }

    if (Wait(392, 1)) {
        return;
    }

    if (IsFirst(405)) {
        pMain->GetDrawManager()->SetLight(0);

        int i = RPTnsPlayerManager::cPlayerNum - 1;
        do {
            pPlayerMgr->mpMoveSelects[i]->SetCourt();
        } while (--i >= 0);
    }

    if (Wait(407, 30)) {
        return;
    }

    if (IsFirst(424)) {
        pLytPosSelect->StartNameOut();

        BOOL isSplit = pSequenceMgr->IsVersus();
        if (isSplit) {
            pMain->GetDrawManager()->GetCameraManager(0)->StartSlide();
            pMain->GetDrawManager()->GetCameraManager(1)->StartSlide();
        }
        pMain->GetDrawManager()->SetSplit(isSplit);
    }

    if (pMain->GetDrawManager()->mIsSplit) {
        if (Wait(427, 0)) {
            return;
        }
    }

    if (IsFirst(448)) {
        RPSndAudioMgr::GetInstance()->startSystemSe(0x30);

        pMain->GetDrawManager()->GetCameraManager(0)->ChangeCamera(0, TRUE);
        pMain->GetDrawManager()->GetCameraManager(1)->ChangeCamera(0, TRUE);
        pMain->GetDrawManager()->GetCameraManager(0)->mpCameraNormal->mFlags |=
            RPTnsCameraNormal::EFlag_ServeView;
        pMain->GetDrawManager()->GetCameraManager(1)->mpCameraNormal->mFlags |=
            RPTnsCameraNormal::EFlag_ServeView;

        pPlayerMgr->ClearFlag(4);
        SetNextPhase(RPTnsSequenceVs::EPhase_Start);
    }
}

/**
 * @brief Shows the player before a training game
 */
void RPTnsSequenceSelect::Intro::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsPlayerManager* pPlayerMgr = pMain->GetPlayerManager();

    pMain->GetSystemSound()->Play(0x33);

    if (IsFirst(479)) {
        pMain->GetDrawManager()->GetCameraManager(0)->mpCameraIntro->mpPlayer =
            pPlayerMgr->GetPlayer(0);
        pMain->GetDrawManager()->GetCameraManager(0)->ChangeCamera(4, FALSE);
        RPSportsBaseScene::GetInstance()->GetLytPlayerIntro()->Open();
        pMain->GetDrawManager()->EnableDof();
    }

    TNS_WAIT_WHILE(
        482,
        !RPSportsBaseScene::GetInstance()->GetLytPlayerIntro()->IsClosing());

    SetNextPhase(EPhase_IntroEnd);
}

/**
 * @brief Fades from the introduction to the training game
 */
void RPTnsSequenceSelect::IntroEnd::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();

    if (IsFirst(504)) {
        StartWhiteFade(RPSportsBaseScene::GetInstance()->GetWipeText3D(), 7, 1);
    }

    if (Wait(505, 1)) {
        return;
    }

    if (IsFirst(534)) {
        pMain->GetDrawManager()->GetCameraManager(0)->ChangeCamera(0, FALSE);
        pMain->GetDrawManager()->GetCameraManager(0)->mpCameraNormal->mBlendType =
            RPTnsCameraNormal::EBlend_None;

        f32 offset = 0.0f;
        if (pMain->GetPlayerManager()->GetPlayer(0)->mpData->mHand != 0 &&
            EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_STD &&
            RPTnsConfig::GetInstance()->GetGameMode() ==
                RPTnsConfig::EGameMode_Neraiuchi) {
            offset = 30.0f;
        }
        pMain->GetDrawManager()
            ->GetCameraManager(0)
            ->mpCameraNormal->mScreenOffsetX = offset;

        pMain->GetDrawManager()->DisableDof();
    }

    if (Wait(537, 30)) {
        return;
    }

    switch (RPTnsConfig::GetInstance()->GetGameMode()) {
    case RPTnsConfig::EGameMode_Renzoku:
        SetNextPhase(15);
        break;
    case RPTnsConfig::EGameMode_Neraiuchi:
        SetNextPhase(20);
        break;
    case RPTnsConfig::EGameMode_Kabeuchi:
        SetNextPhase(25);
        break;
    }
}

/**
 * @brief Starts a training game again, without the introduction
 */
void RPTnsSequenceSelect::Retry::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();

    if (IsFirst(578)) {
        pMain->GetDrawManager()->GetCameraManager(0)->ChangeCamera(0, FALSE);
        pMain->GetDrawManager()->GetCameraManager(0)->mpCameraNormal->mBlendType =
            RPTnsCameraNormal::EBlend_None;
    }

    if (Wait(581, 30)) {
        return;
    }

    switch (RPTnsConfig::GetInstance()->GetGameMode()) {
    case RPTnsConfig::EGameMode_Renzoku:
        SetNextPhase(15);
        break;
    case RPTnsConfig::EGameMode_Neraiuchi:
        SetNextPhase(20);
        break;
    case RPTnsConfig::EGameMode_Kabeuchi:
        SetNextPhase(25);
        break;
    }
}
