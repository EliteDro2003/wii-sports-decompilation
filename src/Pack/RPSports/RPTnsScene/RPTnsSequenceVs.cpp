#include <Pack/RPSports/RPTnsScene/RPTnsSequenceVs.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytGameStart.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytReplay.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytSkillGraph.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallScore2D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCtrl.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDrawManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLayoutManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytText.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytVsScore.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMiss2D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsReplay.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceCommon.h>
#include <Pack/RPSports/RPTnsScene/RPTnsServerIcon2D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSound.h>

#include <egg/core/eggController.h>

#include <nw4r/math.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

/**
 * @brief Puts the players on the court for the first point
 */
void RPTnsSequenceVs::Start::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsSequenceManager* pSequenceMgr = pMain->GetSequenceManager();
    RPTnsRuleMatch* pRule = pMain->GetSequenceManager()->GetRuleMatch();
    RPTnsPlayerManager* pPlayerMgr = pMain->GetPlayerManager();

    pPlayerMgr->ClearFlag(RPTnsPlayer::EFlag_CanToss);
    pRule->StartMatch();
    BOOL isSplit = pSequenceMgr->IsVersus();
    pMain->GetDrawManager()->SetSplit(isSplit);

    int i = RPTnsPlayerManager::cPlayerNum - 1;
    do {
        pPlayerMgr->SetMove(i, RPTnsPlayerManager::EMove_Normal);
        pPlayerMgr->GetPlayer(i)->UpdateLevel();
    } while (--i >= 0);

    RPTnsCtrl::spServeParam =
        &RPTnsCtrl::sServeParams[RPTnsCtrl::EServe_Normal];
    SetNextPhase(EPhase_GameStart);
}

/**
 * @brief Shows the "Start" caption
 */
void RPTnsSequenceVs::GameStart::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();

    if (IsFirst(135)) {
        pMain->GetObjManager()->GetAudience()->Settle();
        pMain->GetObjManager()->mpDemoCameraCtrl->SetControl(TRUE);
    }

    if (Wait(138, 60)) {
        return;
    }

    if (IsFirst(150)) {
        RPSportsBaseScene::GetInstance()->GetLytGameStart()->Start();
        pMain->GetLayoutManager()->GetLytVsScore()->Show();
        pMain->GetLayoutManager()->GetBallScore()->Show();
    }

    TNS_WAIT_WHILE(
        152, RPSportsBaseScene::GetInstance()->GetLytGameStart()->IsPlaying());

    if (IsFirst(159)) {
        pMain->GetPlayerManager()->SetFlag(RPTnsPlayer::EFlag_CanToss);
    }

    SetNextPhase(EPhase_Serve);
}

/**
 * @brief Waits for the serve, with the score on the screen
 */
void RPTnsSequenceVs::Serve::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsBall* pBall = pMain->GetBallManager()->GetFirstBall();
    RPTnsRuleMatch* pRule = pMain->GetSequenceManager()->GetRuleMatch();
    RPTnsServerIcon2D* pServerIcon = pMain->GetLayoutManager()->GetServerIcon();
    RPTnsMiss2D* pMiss = pMain->GetLayoutManager()->GetMiss();
    RPTnsBallScore2D* pBallScore = pMain->GetLayoutManager()->GetBallScore();
    RPTnsNameIcon2D* pNameIcon = pMain->GetLayoutManager()->GetNameIcon();

    if (IsFirst(192)) {
        pServerIcon->Reset();
        pMiss->Reset();
        pNameIcon->Reset();
        pMain->GetObjManager()->mpDemoCameraCtrl->SetControl(TRUE);
    }

    if (pRule->mState != 1) {
        pMain->GetLayoutManager()->GetLytVsScore()->Hide();
        pServerIcon->Hide();
        pBallScore->Hide();
        pNameIcon->Hide();
        pMain->GetLayoutManager()->GetLytText()->Hide();
        SetNextPhase(EPhase_Rally);
        return;
    }

    if (pBall != NULL && pBall->mState == RPTnsBall::EState_Toss) {
        pMain->GetLayoutManager()->GetLytVsScore()->Hide();
        pServerIcon->Hide();
        pBallScore->Hide();
        pNameIcon->Hide();
        pMain->GetLayoutManager()->GetLytText()->Hide();
    } else {
        pMain->GetLayoutManager()->GetLytVsScore()->Show();
        pServerIcon->Show(
            pMain->GetPlayerManager()->GetPlayer(pRule->GetServer()), 0);
        pBallScore->Show();
        if (pMain->GetLayoutManager()->GetLytText()->IsClosed()) {
            pNameIcon->Show();
        }
    }

    // The names come back as soon as a player presses the pad
    int i = RPTnsConfig::GetInstance()->GetPlayerNum();
    while (--i >= 0) {
        if (EGG::CoreControllerMgr::instance()->getNthController(i)->downTrigger(
                0x000F000F)) {
            pNameIcon->ClearWaitTime();
        }
    }
}

/**
 * @brief Waits for the end of the point
 */
void RPTnsSequenceVs::Rally::Calc() {
    if (RPTnsMain::GetInstance()->GetSequenceManager()->GetRuleMatch()->mState ==
        3) {
        SetNextPhase(EPhase_Replay);
    }
}

/**
 * @brief Points the audience at the middle of a team
 */
static inline void WatchTeam(RPTnsMain* pMain, int player) {
    RPTnsPlayer* pPlayer = pMain->GetPlayerManager()->GetPlayer(player);
    RPTnsPlayer* pPartner = pPlayer->GetPlayerXor2();

    nw4r::math::VEC3 center;
    nw4r::math::VEC3Add(&center, &pPlayer->mPos, &pPartner->mPos);
    nw4r::math::VEC3Scale(&center, &center, 0.5f);
    pMain->GetObjManager()->GetAudience()->Watch(&center);
}

/**
 * @brief Updates the score and plays the replay of the point
 */
void RPTnsSequenceVs::Replay::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsRuleMatch* pRule = pMain->GetSequenceManager()->GetRuleMatch();
    RPTnsReplay* pReplay = pMain->GetReplay();
    RPTnsCameraReplay* pCamera;

    if (IsFirst(294)) {
        pMain->GetObjManager()->mpDemoCameraCtrl->SetControl(FALSE);
        pMain->GetDrawManager()->GetCameraManager(0)->mpCameraNormal->mFlags &=
            ~RPTnsCameraNormal::EFlag_UpdateBall;
        pMain->GetDrawManager()->GetCameraManager(1)->mpCameraNormal->mFlags &=
            ~RPTnsCameraNormal::EFlag_UpdateBall;
        pMain->GetObjManager()->GetAudience()->Cheer();
        pMain->GetReplay()->AddKey(4, NULL, 0);
    }

    WatchTeam(pMain, pRule->mPointPlayer);

    if (Wait(308, 20)) {
        return;
    }

    if (IsFirst(323)) {
        pReplay->Stop();
        PlayScoreVoice();
        pMain->GetLayoutManager()->GetLytVsScore()->Show();
        pMain->GetLayoutManager()->GetBallScore()->Show();
        pMain->GetLayoutManager()->GetLytVsScore()->StartChange();
    }

    TNS_WAIT_WHILE(326,
                   !pMain->GetLayoutManager()->GetLytVsScore()->IsScoreEnd());

    if (pRule->IsGameEnd()) {
        if (IsFirst(340)) {
            RPSportsBaseScene::GetInstance()->GetWipeText3D()->StartScene(7, 0);
        }

        TNS_WAIT_WHILE(343, !RPSportsBaseScene::GetInstance()
                                 ->GetWipeText3D()
                                 ->IsSceneCovered());
    } else {
        if (IsFirst(354)) {
            StartWhiteFade(RPSportsBaseScene::GetInstance()->GetWipeText3D(), 7,
                           0);
        }

        if (Wait(357, 1)) {
            return;
        }
    }

    if (IsFirst(398)) {
        pMain->GetLayoutManager()->GetServerIcon()->Reset();
        pMain->GetLayoutManager()->GetMiss()->Reset();

        int i = RPTnsPlayerManager::cPlayerNum - 1;
        do {
            pMain->GetPlayerManager()->GetPlayer(i)->StopEffect();
        } while (--i >= 0);

        pReplay->Start(2);
        pMain->GetDrawManager()->GetCameraManager(0)->ChangeCamera(3, TRUE);
        pCamera =
            pMain->GetDrawManager()->GetCameraManager(0)->mpCameraReplay;
        pCamera->mpBall =
            RPTnsMain::GetInstance()->GetBallManager()->GetFirstBall();
        pMain->GetDrawManager()->EnableDof();
        pMain->GetDrawManager()->SetSplit(FALSE);
        pMain->GetObjManager()->GetAudience()->Settle();
        RPSportsBaseScene::GetInstance()->GetLytReplay()->Show();

        if (pRule->mResult == RPTnsRuleMatch::EResult_Match) {
            RPSndAudioMgr::GetInstance()->startStreamOnce(0x43);
        }
    }

    pMain->GetSystemSound()->Play(0x32);

    if (pRule->IsGameEnd()) {
        if (Wait(409, 45)) {
            return;
        }

        if (IsFirst(414)) {
            RPTnsMain::GetInstance()
                ->GetLayoutManager()
                ->GetBallScore()->UpdateCount();
        }

        TNS_WAIT_WHILE(417,
                       !pMain->GetLayoutManager()->GetBallScore()->IsFinished());
    }

    // The player that got the point can skip the replay. If it is a CPU, then
    // everyone can.
    RPTnsPlayer* pPlayer =
        pMain->GetPlayerManager()->GetPlayer(pRule->mPointPlayer);
    if (pPlayer->mCtrlKind == RPTnsPlayerManager::ECtrl_Player) {
        if (EGG::CoreControllerMgr::instance()
                ->getNthController(pPlayer->mpData->mChannel)
                ->downTrigger(0xC00)) {
            RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
                "SE_TR_Common_Sports_DemoSkipButton",
                1 << pPlayer->mpData->mChannel);
            RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
                "SE_TR_Common_Sports_DemoSkipButton_TVSP", 0xF);
            SetNextPhase(EPhase_Next);
        }
    } else if (pMain->GetSequenceManager()->IsSkip()) {
        RPTnsMain::GetInstance()->GetLayoutManager()->GetBallScore()->UpdateCount();
        SetNextPhase(EPhase_Next);
    }

    TNS_WAIT_WHILE(452, !RPTnsMain::GetInstance()->GetReplay()->IsLastFrame());

    SetNextPhase(EPhase_Next);
}

/**
 * @brief Starts the next point, or ends the match
 */
void RPTnsSequenceVs::Next::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsSequenceManager* pSequenceMgr = pMain->GetSequenceManager();
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();
    RPTnsRuleMatch* pRule = pMain->GetSequenceManager()->GetRuleMatch();

    if (IsFirst(489)) {
        RPSndAudioMgr::GetInstance()->stopStream(30);

        if (pRule->IsGameEnd()) {
            UpdateSkill();
        }
    }

    if (pRule->mResult != RPTnsRuleMatch::EResult_Match) {
        if (IsFirst(498)) {
            StartWhiteFade(pWipe, 7, 1);
        }

        if (Wait(499, 1)) {
            return;
        }

        pMain->GetDrawManager()->GetCameraManager(0)->ChangeCamera(0, FALSE);
        pMain->GetDrawManager()->GetCameraManager(1)->ChangeCamera(0, FALSE);
        pMain->GetDrawManager()->GetCameraManager(0)->mpCameraNormal->mFlags |=
            RPTnsCameraNormal::EFlag_UpdateBall;
        pMain->GetDrawManager()->GetCameraManager(1)->mpCameraNormal->mFlags |=
            RPTnsCameraNormal::EFlag_UpdateBall;
        pMain->GetDrawManager()->GetCameraManager(0)->mpCameraNormal->mBlendType =
            RPTnsCameraNormal::EBlend_None;
        pMain->GetDrawManager()->GetCameraManager(1)->mpCameraNormal->mBlendType =
            RPTnsCameraNormal::EBlend_None;
        BOOL isSplit = pSequenceMgr->IsVersus();
        pMain->GetDrawManager()->SetSplit(isSplit);
        pMain->GetDrawManager()->DisableDof();
        pMain->GetReplay()->Stop();
        RPSportsBaseScene::GetInstance()->GetLytReplay()->Hide();
        pMain->GetDrawManager()->GetCameraManager(0)->mpCameraNormal->mFlags |=
            RPTnsCameraNormal::EFlag_ServeView;
        pMain->GetDrawManager()->GetCameraManager(1)->mpCameraNormal->mFlags |=
            RPTnsCameraNormal::EFlag_ServeView;

        if (pRule->IsScore(3, 3)) {
            pMain->GetLayoutManager()->GetLytText()->Show(RPTnsLytText::EText_0);
        } else if (pRule->mText == RPTnsRuleMatch::EText_Game) {
            pMain->GetLayoutManager()->GetLytText()->Show(RPTnsLytText::EText_1);
        } else if (pRule->mText == RPTnsRuleMatch::EText_Break) {
            pMain->GetLayoutManager()->GetLytText()->Show(RPTnsLytText::EText_2);
        } else if (pRule->mText == RPTnsRuleMatch::EText_Match) {
            pMain->GetLayoutManager()->GetLytText()->Show(RPTnsLytText::EText_3);
        }

        if (pRule->mResult == RPTnsRuleMatch::EResult_Game) {
            pRule->StartGame();
            pMain->GetPlayerManager()->ClearFlag(RPTnsPlayer::EFlag_CanToss);
            SetNextPhase(EPhase_GameStart);
        } else {
            pRule->StartPoint();
            pMain->GetObjManager()->GetAudience()->Settle();
            SetNextPhase(EPhase_Serve);
        }
    } else {
        SetNextPhase(EPhase_GameSet);
    }
}

/**
 * @brief Shows the winners and the losers
 */
void RPTnsSequenceVs::GameSet::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsSequenceManager* pSequenceMgr = pMain->GetSequenceManager();
    RPTnsRuleMatch* pRule = pMain->GetSequenceManager()->GetRuleMatch();
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();
    RPTnsPlayerManager* pPlayerMgr = pMain->GetPlayerManager();

    if (IsFirst(601)) {
        StartWhiteFade(pWipe, 7, 1);
    }

    if (Wait(602, 1)) {
        return;
    }

    if (IsFirst(610)) {
        BOOL isSplit = pSequenceMgr->IsVersus();
        pMain->GetDrawManager()->SetSplit(isSplit);
    }

    int winner = pRule->mWinner;
    BOOL isSwap = FALSE;

    // When only CPUs play, the camera always shows the winners
    BOOL isAllCpu = TRUE;
    int n = RPTnsPlayerManager::cPlayerNum - 1;
    do {
        if (pMain->GetPlayerManager()->GetPlayer(n)->mCtrlKind !=
            RPTnsPlayerManager::ECtrl_Cpu) {
            isAllCpu = FALSE;
            break;
        }
    } while (--n >= 0);

    if (isAllCpu && winner == 1) {
        isSwap = TRUE;
        winner = 0;
    }

    if (!pMain->GetDrawManager()->mIsSplit) {
        RPTnsPlayer* pPlayer0 = pPlayerMgr->GetPlayer(pRule->GetPlayerAt(1));
        RPTnsPlayer* pPlayer1 = pPlayerMgr->GetPlayer(pRule->GetPlayerAt(3));
        int kind0 = pPlayer0->mCtrlKind;
        int kind1 = pPlayer1->mCtrlKind;
        if (kind0 == RPTnsPlayerManager::ECtrl_Player ||
            kind1 == RPTnsPlayerManager::ECtrl_Player) {
            winner ^= 1;
            isSwap = TRUE;
        }
    }

    if (IsFirst(724)) {
        int i = RPTnsDrawManager::cViewNum - 1;
        do {
            pMain->GetDrawManager()
                ->GetCameraManager(i)
                ->mpCameraGameSet->SetPose(i != winner);
            pMain->GetDrawManager()
                ->GetCameraManager(i)
                ->mpCameraGameSet->mIsMirrored = i == 0 ? isSwap != 0 : TRUE;
        } while (--i >= 0);

        pMain->GetDrawManager()->GetCameraManager(0)->ChangeCamera(7, FALSE);
        pMain->GetDrawManager()->GetCameraManager(1)->ChangeCamera(7, FALSE);
        pMain->GetDrawManager()->DisableDof();
        pMain->GetReplay()->Stop();
        RPSportsBaseScene::GetInstance()->GetLytReplay()->Hide();
        pMain->GetDrawManager()->GetCameraManager(0)->mpCameraNormal->mFlags &=
            ~RPTnsCameraNormal::EFlag_ServeView;
        pMain->GetDrawManager()->GetCameraManager(1)->mpCameraNormal->mFlags &=
            ~RPTnsCameraNormal::EFlag_ServeView;

        int j = RPTnsPlayerManager::cPlayerNum - 1;
        do {
            RPTnsPlayer* pPlayer = pPlayerMgr->GetPlayer(j);
            pPlayer->StartGameSet();

            if (pRule->GetWinner() != pPlayer->GetTeam()) {
                pPlayer->mpMove->unk48 = 0.0f;
                pPlayer->mFlags |= RPTnsPlayer::EFlag_4;
            } else {
                pPlayer->mFlags |= RPTnsPlayer::EFlag_2;
            }
        } while (--j >= 0);

        pMain->GetObjManager()->Disable(RPTnsObjManager::EObj_Net0);
        pMain->GetObjManager()->GetAudience()->Cheer();
    }

    WatchTeam(pMain, pRule->mWinner);

    TNS_WAIT_WHILE(737, !pWipe->IsFadeEnd());

    if (Wait(740, 45)) {
        return;
    }

    if (IsFirst(766)) {
        bool isWinner1;
        int text0;
        int text1;
        BOOL isWinner0;
        if (winner == 0) {
            text0 = 0;
            text1 = 1;
            isWinner0 = TRUE;
        } else {
            text0 = 1;
            text1 = 0;
            isWinner0 = FALSE;
        }

        if (pMain->GetDrawManager()->mIsSplit) {
            isWinner1 = !isWinner0;
            pWipe->StartText(4, text0, !isWinner1, 0.0f, 0.0f);
            pWipe->StartText(5, text1, isWinner1, 0.0f, 0.0f);
        } else {
            pWipe->StartText(4, text0, true, 0.0f, 0.0f);
        }
    }

    if (Wait(770, 220)) {
        return;
    }

    RPSndAudioMgr::GetInstance()->startStreamOnce(0x41);

    TNS_WAIT_WHILE(777, !pWipe->IsTextEnd(0) | !pWipe->IsTextEnd(1));

    if (Wait(788, 20)) {
        return;
    }

    SetNextPhase(EPhase_Result);
}

// TODO: Only registers differ (58 lines). The original has pMain in r25, pScene
// in r27 and isDone in r26; here they are in r27, r26 and r25. Tried without
// effect: the loop body or the whole block in an inline function, other
// declaration orders, and other forms of the winner test. The end of the loop body
// (from "int winner") in an inline function gives 50 lines and the right scratch
// registers, but pMain, pScene and isDone still rotate.
/**
 * @brief Updates the players and starts the results
 */
void RPTnsSequenceVs::Result::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();

    if (IsFirst(809)) {
        StartWhiteFade(pWipe, 7, 1);
    }

    if (Wait(811, 1)) {
        return;
    }

    if (IsFirst(842)) {
        pMain->GetDrawManager()->GetCameraManager(0)->ChangeCamera(5, TRUE);
        pMain->GetPlayerManager()->SetFlag(RPTnsPlayer::EFlag_Hide);
        pMain->GetObjManager()->Disable(RPTnsObjManager::EObj_Audience);
        pMain->GetDrawManager()->SetSplit(FALSE);
        pMain->GetLayoutManager()->GetLytVsScore()->Disable();
        pMain->GetLayoutManager()->GetBallScore()->Disable();
        RPSportsBaseScene::GetInstance()->GetLytReplay()->Hide();
        pMain->GetDrawManager()->EnableDof();
        pMain->GetReplay()->Stop();
        RPSportsBaseScene::GetInstance()->setDimming(true);
        pMain->GetObjManager()->Enable(RPTnsObjManager::EObj_Net0);
    }

    TNS_WAIT_WHILE(845, !pWipe->IsFadeEnd());

    RPSportsBaseScene* pScene = RPSportsBaseScene::GetInstance();
    BOOL isDone[RPTnsPlayerManager::cPlayerNum] = {FALSE};

    if (IsFirst(920)) {
        RPTnsRuleMatch* pRule = pMain->GetSequenceManager()->GetRuleMatch();
        int gameNum = pRule->mGames[0][0] + pRule->mGames[1][0];

        int i = RPTnsPlayerManager::cPlayerNum - 1;
        do {
            RPTnsPlayer* pPlayer = pMain->GetPlayerManager()->GetPlayer(i);
            RPTnsPlayer* pOpponent0 = pPlayer->GetPlayerXor1();
            if (pOpponent0->mCtrlKind != RPTnsPlayerManager::ECtrl_Cpu) {
                continue;
            }
            RPTnsPlayer* pOpponent1 = pPlayer->GetPlayerXor3();
            if (pOpponent1->mCtrlKind != RPTnsPlayerManager::ECtrl_Cpu) {
                continue;
            }
            if (pPlayer->mCtrlKind != RPTnsPlayerManager::ECtrl_Player) {
                continue;
            }

            int channel = pPlayer->mpData->mChannel;
            if (isDone[channel]) {
                continue;
            }

            // @bug This compares the skill with that of another channel's
            // partner. The test for the same channel looks inverted.
            f32 skill = pPlayer->mpData->mSkill;
            if (pPlayer->GetPlayerXor2()->mCtrlKind ==
                    RPTnsPlayerManager::ECtrl_Player &&
                channel != pPlayer->GetPlayerXor2()->mpData->mChannel) {
                if (pScene->GetLytSkillGraph()->GetSkillLevel(channel) >
                    skill) {
                    skill = pScene->GetLytSkillGraph()->GetSkillLevel(channel);
                }
            }

            pScene->GetLytSkillGraph()->SetSkillLevel(channel, skill);
            isDone[channel] = TRUE;

            RPSportsPlayer* pSportsPlayer =
                RPSportsPlayerMgr::GetInstance()->GetPlayer(channel);
            pSportsPlayer->AddStandardPlayCount(static_cast<u16>(gameNum));

            int winner =
                pMain->GetSequenceManager()->GetRuleMatch()->GetWinner();
            if (pPlayer->GetTeam() == winner) {
                int id0 = pOpponent0->mpData->mCpuId;
                int id1 = pOpponent1->mpData->mCpuId;
                if (id0 == 0 || id1 == 0) {
                    pSportsPlayer->SetDefeatChampion();
                }
            }
        } while (--i >= 0);

        pScene->StartNormalResult();
        pMain->SetPause(TRUE);
    }
}

/**
 * @brief Tests whether the teams have a certain score
 */
static inline BOOL IsScore(int score0, int score1, int target0, int target1) {
    return score0 == target0 && score1 == target1;
}

/**
 * @brief Plays the voice that calls the score
 */
void RPTnsSequenceVs::PlayScoreVoice() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPSndAudioMgr* pAudioMgr = RPSndAudioMgr::GetInstance();
    RPTnsRuleMatch* pRule = pMain->GetSequenceManager()->GetRuleMatch();
    RPTnsPlayerManager* pPlayerMgr = pMain->GetPlayerManager();

    if (pRule->mFaultNum > 0) {
        return;
    }

    // Score of the server, score of the other team
    const u32 scoreIds[4][4] = {{0, 0x48, 0x49, 0x4A},
                                {0x4B, 0x4C, 0x4D, 0x4E},
                                {0x4F, 0x50, 0x51, 0x52},
                                {0x53, 0x54, 0x55, 0x56}};

    int score0 = pRule->mScores[0];
    int score1 = pRule->mScores[1];

    if (score0 <= 3 && score1 <= 3) {
        if (IsScore(score0, score1, 3, 3) && pRule->mDeuceNum > 1) {
            pAudioMgr->startSystemSe(0x57);
        } else {
            int server = pRule->mServerPosition;
            pAudioMgr->playSystemSe(
                scoreIds[pRule->mScores[server]][pRule->mScores[server ^ 1]]);
        }
        return;
    }

    u32 id;
    if (pMain->GetDrawManager()->mIsSplit) {
        if (pRule->mResult != 0) {
            if (pRule->mWinner == 0) {
                id = 0x5E;
            } else {
                id = 0x5F;
            }
        } else if (IsScore(score0, score1, 4, 3)) {
            id = 0x5A;
        } else if (IsScore(score0, score1, 3, 4)) {
            id = 0x5B;
        }
    } else {
        u32 gameIds[2] = {0x5C, 0x5D};
        u32 advantageIds[2] = {0x58, 0x59};

        RPTnsPlayer* pPlayer0 = pPlayerMgr->GetPlayer(pRule->GetPlayerAt(1));
        RPTnsPlayer* pPlayer1 = pPlayerMgr->GetPlayer(pRule->GetPlayerAt(3));
        int kind0 = pPlayer0->mCtrlKind;
        int kind1 = pPlayer1->mCtrlKind;
        int isBack;
        if (kind0 == RPTnsPlayerManager::ECtrl_Player ||
            kind1 == RPTnsPlayerManager::ECtrl_Player) {
            isBack = 1;
        } else {
            isBack = 0;
        }

        if (pRule->mResult != 0) {
            id = gameIds[isBack ^ pRule->mWinner];
        } else if (IsScore(score0, score1, 4, 3)) {
            id = advantageIds[isBack];
        } else if (IsScore(score0, score1, 3, 4)) {
            id = advantageIds[isBack ^ 1];
        }
    }

    pAudioMgr->playSystemSe(id);
}

/**
 * @brief Gets how much the skill changes for a score of the losers
 */
static inline f32 GetSkillChange(const RPTnsRuleMatch* pRule, int loser) {
    // Fewer points for the losers mean a bigger change
    f32 value;
    switch (pRule->mScores[loser]) {
    case 0:
        value = 60.0f;
        break;
    case 1:
        value = 45.0f;
        break;
    case 2:
        value = 30.0f;
        break;
    case 3:
        value = 20.0f;
        break;
    }

    return value;
}

/**
 * @brief Updates the difficulty of a player that only played against CPUs
 */
static inline void UpdatePlayerDifficulty(const RPTnsRuleMatch* pRule,
                                          int winner, int loser,
                                          RPTnsPlayer* pPlayer) {
    if (pPlayer->GetPlayerXor1()->mCtrlKind ==
            RPTnsPlayerManager::ECtrl_Cpu &&
        pPlayer->GetPlayerXor3()->mCtrlKind ==
            RPTnsPlayerManager::ECtrl_Cpu &&
        pPlayer->mCtrlKind == RPTnsPlayerManager::ECtrl_Player) {
        RPTnsPlayerData* pData = pPlayer->mpData;

        f32 result;
        switch (pRule->mScores[loser]) {
        case 0:
            result = 1.0f;
            break;
        case 1:
            result = 0.75f;
            break;
        case 2:
            result = 0.5f;
            break;
        case 3:
            result = 0.33333334f;
            break;
        }

        if (winner != pPlayer->GetTeam()) {
            result = -result;
        }
        pData->UpdateDifficulty(result);
    }
}

// TODO: Only registers differ (16 lines). The original has pRule in r30 and the
// pPlayer of the second loop in r29; here they are swapped. The two inline helpers
// (guesses) fixed the loop counters, GetWinner and "winner ^ 1" as an argument fixed
// winner and loser. Tried without effect: every declaration order, helpers for the
// other loops, other types and parameters for the two helpers.
/**
 * @brief Updates the skill and the difficulty of the players after a game
 */
void RPTnsSequenceVs::UpdateSkill() {
    int i;
    RPTnsRuleMatch* pRule =
        RPTnsMain::GetInstance()->GetSequenceManager()->GetRuleMatch();
    int winner = pRule->GetWinner();
    int loser = winner ^ 1;

    i = RPTnsPlayerManager::cPlayerNum - 1;
    do {
        RPTnsMain::GetInstance()
            ->GetPlayerManager()
            ->GetPlayer(i)
            ->mpData->SetPlayed();
    } while (--i >= 0);

    i = RPTnsPlayerManager::cPlayerNum - 1;
    do {
        RPTnsPlayer* pPlayer =
            RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(i);
        if (pPlayer->GetPlayerXor1()->mCtrlKind ==
                RPTnsPlayerManager::ECtrl_Cpu &&
            pPlayer->GetPlayerXor3()->mCtrlKind ==
                RPTnsPlayerManager::ECtrl_Cpu &&
            pPlayer->mCtrlKind == RPTnsPlayerManager::ECtrl_Player) {
            pPlayer->mpData->UpdateSkill();
        }
    } while (--i >= 0);

    f32 value = GetSkillChange(pRule, winner ^ 1);

    i = RPTnsPlayerManager::cPlayerNum - 1;
    do {
        RPTnsPlayer* pPlayer =
            RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(i);
        if (pPlayer->GetPlayerXor1()->mCtrlKind ==
                RPTnsPlayerManager::ECtrl_Cpu &&
            pPlayer->GetPlayerXor3()->mCtrlKind ==
                RPTnsPlayerManager::ECtrl_Cpu &&
            pPlayer->mCtrlKind == RPTnsPlayerManager::ECtrl_Player) {
            RPTnsPlayerData* pData = pPlayer->mpData;
            f32 skill;
            if (winner == pPlayer->GetTeam()) {
                skill = 60.0f + value;
            } else {
                skill = 60.0f + -value;
            }

            f32 difficulty = pData->mStartDifficulty;
            skill += 120.0f * (difficulty * difficulty);
            skill *= 0.25f;
            pData->AddSkill(skill);
        }
    } while (--i >= 0);

    i = RPTnsPlayerManager::cPlayerNum - 1;
    do {
        RPTnsPlayer* pPlayer =
            RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(i);
        UpdatePlayerDifficulty(pRule, winner, loser, pPlayer);
    } while (--i >= 0);
}
