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
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceKabeuchi.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceNeraiuchi.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceRenzoku.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceVs.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSound.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>

#include <egg/core/eggController.h>
#include <egg/gfxe/eggScreen.h>

//! Number of CPUs in EData_Cpu0 and in EData_NextCpu0
static const int CPU_NUM = 4;

//! Sounds, see rp_Tns_sound.h
static const unsigned int BGM_SELECT = 0x40; //!< BGM_SelectPosition
static const unsigned int SE_READY = 0x47;   //!< Fanfare_Set
static const unsigned int SE_FLY_IN = 0x30;  //!< SE_TR_StartFlyIn
static const unsigned int SE_INTRO = 0x33;   //!< SE_LV_TrainingStartENV

// MATCH: The functions are in reverse address order (-inline deferred).

/**
 * @brief Shows the position select until the players start the match or go back
 * to the main menu
 */
void RPTnsSequenceSelect::PosSelect::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsPlayerManager* pPlayerMgr = pMain->GetPlayerManager();
    RPTnsLytPosSelect* pLytPosSelect =
        pMain->GetLayoutManager()->GetLytPosSelect();

    if (IsFirst(123)) {
        pMain->GetDrawManager()->SetSplit(FALSE);
        pMain->GetDrawManager()->SetLight(RPTnsDrawManager::ELight_Select);
        pMain->GetDrawManager()->GetCameraManager(0)->ChangeCamera(
            RPTnsCameraManager::ECamera_Select, TRUE);
        pMain->GetDrawManager()->GetCameraManager(1)->ChangeCamera(
            RPTnsCameraManager::ECamera_Select, TRUE);

        // The places of the last match, or the defaults of RPTnsConfig. A place
        // without a human is a shade (EData_None) with ECtrl_Cpu
        int i = RPTnsPlayerManager::cPlayerNum - 1;
        do {
            int data = RPTnsConfig::sPlayerSelect[i];
            pPlayerMgr->Setup(i, data, data != 0,
                              RPTnsPlayerManager::EMove_Select);
        } while (--i >= 0);

        pPlayerMgr->SetFlag(RPTnsPlayer::EFlag_FixHead);
        RPSndAudioMgr::GetInstance()->startStreamOnce(BGM_SELECT);
    }

    if (Wait(125, 1)) {
        return;
    }

    if (IsFirst(132)) {
        pLytPosSelect->Show();
    }

    // Minus or B goes back, when no button of the screen was pushed yet
    if (pLytPosSelect->GetPushButton() < 0 &&
        pMain->GetSequenceManager()->IsTrigger(
            EGG::cCORE_BUTTON_MINUS | EGG::cCORE_BUTTON_B, NULL) &&
        RPSportsBaseScene::GetInstance()->isSceneDisplay()) {
        pLytPosSelect->ForcePush(RPTnsLytPosSelect::EButton_Back);
    }

    TNS_WAIT_WHILE(143, pLytPosSelect->GetEndButton() < 0);

    if (pLytPosSelect->GetEndButton() == RPTnsLytPosSelect::EButton_Back) {
        RP_GET_INSTANCE(RPSysSceneCreator)->changeSceneAfterFade(
            RPSysSceneCreator::ESceneID_RPSportsMainScene);
    } else {
        pPlayerMgr->SaveSelect();
        SetNextPhase(EPhase_Vs);
    }
}

/**
 * @brief Fills the free places with CPUs, closes the layout and waits two
 * seconds
 *
 * @details The CPUs depend on the human that they play with or against. Without
 * a human the match is a demo, in which the players move the camera.
 */
void RPTnsSequenceSelect::Vs::Calc() {
    // CPU that was already picked for a place
    struct Used {
        // 0-3 for EData_Cpu0 and on, 4-7 for EData_NextCpu0 and on
        int idx;      // at 0x0
        int cpuIndex; // at 0x4, RPTnsPlayerData::mCpuIndex
    };

    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsPlayerManager* pPlayerMgr = pMain->GetPlayerManager();
    RPTnsLytPosSelect* pLytPosSelect =
        pMain->GetLayoutManager()->GetLytPosSelect();
    RPTnsAudience* pAudience = pMain->GetObjManager()->GetAudience();

    if (IsFirst(363)) {
        // Games to win, from the button that started the match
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

        // Pick a CPU for each place without a human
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
                    // Against a human: the CPU for this human. If it already
                    // plays, take the other one of the pair (CPU and next CPU)
                    // that it was picked from
                    int idx = pPlayerMgr->GetPlayer(opponent)->mpData->mChannel;

                    int cpuIndex =
                        pPlayerMgr->mpDatas[RPTnsPlayerManager::EData_Cpu0 +
                                            idx]
                            ->mCpuIndex;
                    int j = usedNum;
                    while (--j >= 0) {
                        if (cpuIndex == used[j].cpuIndex) {
                            if (used[j].idx >= CPU_NUM) {
                                idx = used[j].idx - CPU_NUM;
                            } else {
                                idx = used[j].idx + CPU_NUM;
                            }
                            break;
                        }
                    }

                    pPlayerMgr->SetPlayerData(
                        i, RPTnsPlayerManager::EData_Cpu0 + idx);
                    used[usedNum].cpuIndex =
                        pPlayerMgr->mpDatas[RPTnsPlayerManager::EData_Cpu0 +
                                            idx]
                            ->mCpuIndex;
                    used[usedNum].idx = idx;
                    usedNum++;
                } else if (pPlayerMgr->GetPlayer(opponent ^ 2)->mCtrlKind ==
                           RPTnsPlayerManager::ECtrl_Player) {
                    // Only the other opponent is a human: the next CPU for
                    // this human. If it already plays, do the same as above
                    int idx = pPlayerMgr->GetPlayer(opponent ^ 2)
                                  ->mpData->mChannel +
                              CPU_NUM;

                    int cpuIndex =
                        pPlayerMgr->mpDatas[RPTnsPlayerManager::EData_Cpu0 +
                                            idx]
                            ->mCpuIndex;
                    int j = usedNum;
                    while (--j >= 0) {
                        if (cpuIndex == used[j].cpuIndex) {
                            if (used[j].idx >= CPU_NUM) {
                                idx = used[j].idx - CPU_NUM;
                            } else {
                                idx = used[j].idx + CPU_NUM;
                            }
                            break;
                        }
                    }

                    pPlayerMgr->SetPlayerData(
                        i, RPTnsPlayerManager::EData_Cpu0 + idx);
                    used[usedNum].cpuIndex =
                        pPlayerMgr->mpDatas[RPTnsPlayerManager::EData_Cpu0 +
                                            idx]
                            ->mCpuIndex;
                    used[usedNum].idx = idx;
                    usedNum++;
                } else if (pPlayerMgr->GetPlayer(i ^ 2)->mCtrlKind ==
                           RPTnsPlayerManager::ECtrl_Player) {
                    // Partner of the only human
                    pPlayerMgr->SetPlayerData(
                        i, RPTnsPlayerManager::EData_Trainer);
                } else {
                    // No human in the match
                    pPlayerMgr->SetPlayerData(
                        i, RPTnsPlayerManager::EData_Cpu4 + i);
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

        // The audience is full in a demo and when humans play against each
        // other. Against CPUs it grows with the skill of the best human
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
        RPSndAudioMgr::GetInstance()->startWaveSound(SE_READY);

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
 * @brief Fades from the position select to the court, splits the screen when
 * humans play against each other, and starts the match
 */
void RPTnsSequenceSelect::VsStart::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsLytPosSelect* pLytPosSelect =
        pMain->GetLayoutManager()->GetLytPosSelect();
    RPTnsSequenceManager* pSequenceMgr = pMain->GetSequenceManager();
    RPTnsPlayerManager* pPlayerMgr = pMain->GetPlayerManager();

    if (IsFirst(391)) {
        StartCrossFade(RPSportsBaseScene::GetInstance()->GetWipeText3D(), 7, 1);
    }

    if (Wait(392, 1)) {
        return;
    }

    if (IsFirst(405)) {
        pMain->GetDrawManager()->SetLight(RPTnsDrawManager::ELight_Court);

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

    // This never waits, because the length is 0
    if (pMain->GetDrawManager()->mIsSplit) {
        if (Wait(427, 0)) {
            return;
        }
    }

    if (IsFirst(448)) {
        RPSndAudioMgr::GetInstance()->startSystemSe(SE_FLY_IN);

        pMain->GetDrawManager()->GetCameraManager(0)->ChangeCamera(
            RPTnsCameraManager::ECamera_Normal, TRUE);
        pMain->GetDrawManager()->GetCameraManager(1)->ChangeCamera(
            RPTnsCameraManager::ECamera_Normal, TRUE);
        pMain->GetDrawManager()->GetCameraManager(0)->mpCameraNormal->mFlags |=
            RPTnsCameraNormal::EFlag_ServeView;
        pMain->GetDrawManager()->GetCameraManager(1)->mpCameraNormal->mFlags |=
            RPTnsCameraNormal::EFlag_ServeView;

        pPlayerMgr->ClearFlag(RPTnsPlayer::EFlag_FixHead);
        SetNextPhase(RPTnsSequenceVs::EPhase_Start);
    }
}

/**
 * @brief Shows the player and the introduction layout before a training game,
 * until that layout closes
 */
void RPTnsSequenceSelect::Intro::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsPlayerManager* pPlayerMgr = pMain->GetPlayerManager();

    pMain->GetSystemSound()->Play(SE_INTRO);

    if (IsFirst(479)) {
        pMain->GetDrawManager()->GetCameraManager(0)->mpCameraIntro->mpPlayer =
            pPlayerMgr->GetPlayer(0);
        pMain->GetDrawManager()->GetCameraManager(0)->ChangeCamera(
            RPTnsCameraManager::ECamera_Intro, FALSE);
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
        StartCrossFade(RPSportsBaseScene::GetInstance()->GetWipeText3D(), 7, 1);
    }

    if (Wait(505, 1)) {
        return;
    }

    if (IsFirst(534)) {
        pMain->GetDrawManager()->GetCameraManager(0)->ChangeCamera(
            RPTnsCameraManager::ECamera_Normal, FALSE);
        pMain->GetDrawManager()
            ->GetCameraManager(0)
            ->mpCameraNormal->mBlendType = RPTnsCameraNormal::EBlend_None;

        // A left-handed player gets a moved picture in "Timing Your Swing" on
        // a 4:3 screen. The reason is unknown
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
        SetNextPhase(RPTnsSequenceRenzoku::EPhase_GameStart);
        break;
    case RPTnsConfig::EGameMode_Neraiuchi:
        SetNextPhase(RPTnsSequenceNeraiuchi::EPhase_GameStart);
        break;
    case RPTnsConfig::EGameMode_Kabeuchi:
        SetNextPhase(RPTnsSequenceKabeuchi::EPhase_GameStart);
        break;
    }
}

/**
 * @brief Changes to the camera of the game and waits half a second, then starts
 * the event of the fitness test
 */
void RPTnsSequenceSelect::PhysicalStart::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();

    if (IsFirst(578)) {
        pMain->GetDrawManager()->GetCameraManager(0)->ChangeCamera(
            RPTnsCameraManager::ECamera_Normal, FALSE);
        pMain->GetDrawManager()
            ->GetCameraManager(0)
            ->mpCameraNormal->mBlendType = RPTnsCameraNormal::EBlend_None;
    }

    if (Wait(581, 30)) {
        return;
    }

    switch (RPTnsConfig::GetInstance()->GetGameMode()) {
    case RPTnsConfig::EGameMode_Renzoku:
        SetNextPhase(RPTnsSequenceRenzoku::EPhase_GameStart);
        break;
    case RPTnsConfig::EGameMode_Neraiuchi:
        SetNextPhase(RPTnsSequenceNeraiuchi::EPhase_GameStart);
        break;
    case RPTnsConfig::EGameMode_Kabeuchi:
        SetNextPhase(RPTnsSequenceKabeuchi::EPhase_GameStart);
        break;
    }
}
