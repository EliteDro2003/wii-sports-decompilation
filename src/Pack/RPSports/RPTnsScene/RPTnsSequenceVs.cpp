#include <Pack/RPSports/RPTnsScene/RPTnsSequenceVs.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/archive/rp_Tns_sound.h>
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

//! View for the transitions, which cover the whole screen
static const u8 VIEW_ALL = 7;
//! Views for the "Win" and "Lose" texts: one per half of a split screen.
//! Without a split screen only the first one is used
static const u8 VIEW_HALF0 = 4;
static const u8 VIEW_HALF1 = 5;

// MATCH: The functions are in reverse address order (-inline deferred).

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

    if (pRule->mState != RPTnsRuleBase::EState_Ready) {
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

    // The D-pad and the stick of the Nunchuk end the wait of the name icons.
    // The game never sets a wait time, so this changes nothing
    int i = RPTnsConfig::GetInstance()->GetPlayerNum();
    while (--i >= 0) {
        if (EGG::CoreControllerMgr::instance()
                ->getNthController(i)
                ->downTrigger(EGG::cCORE_FSSTICK_BUTTONS |
                              EGG::cCORE_BUTTON_UP | EGG::cCORE_BUTTON_DOWN |
                              EGG::cCORE_BUTTON_LEFT |
                              EGG::cCORE_BUTTON_RIGHT)) {
            pNameIcon->ClearWaitTime();
        }
    }
}

/**
 * @brief Waits for the end of the point
 */
void RPTnsSequenceVs::Rally::Calc() {
    if (RPTnsMain::GetInstance()
            ->GetSequenceManager()
            ->GetRuleMatch()
            ->mState == RPTnsRuleBase::EState_End) {
        SetNextPhase(EPhase_Replay);
    }
}

/**
 * @brief Makes the audience look at the point between the players of a team
 *
 * @param player One player of the team
 */
static inline void WatchTeam(RPTnsMain* pMain, int player) {
    RPTnsPlayer* pPlayer = pMain->GetPlayerManager()->GetPlayer(player);
    RPTnsPlayer* pPartner = pPlayer->GetPartner();

    nw4r::math::VEC3 center;
    nw4r::math::VEC3Add(&center, &pPlayer->mPos, &pPartner->mPos);
    nw4r::math::VEC3Scale(&center, &center, 0.5f);
    pMain->GetObjManager()->GetAudience()->Watch(&center);
}

/**
 * @brief Updates the score and plays the replay of the point
 *
 * @details It also runs after the first fault of a serve. The score then stays
 * the same, and no voice calls it.
 */
void RPTnsSequenceVs::Replay::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsRuleMatch* pRule = pMain->GetSequenceManager()->GetRuleMatch();
    RPTnsReplay* pReplay = pMain->GetReplay();
    RPTnsCameraReplay* pCamera;

    // The camera stops at the place where the point ended, and the crowd cheers
    if (IsFirst(294)) {
        pMain->GetObjManager()->mpDemoCameraCtrl->SetControl(FALSE);
        pMain->GetDrawManager()->GetCameraManager(0)->mpCameraNormal->mFlags &=
            ~RPTnsCameraNormal::EFlag_UpdateBall;
        pMain->GetDrawManager()->GetCameraManager(1)->mpCameraNormal->mFlags &=
            ~RPTnsCameraNormal::EFlag_UpdateBall;
        pMain->GetObjManager()->GetAudience()->Cheer();
        pMain->GetReplay()->AddKey(RPTnsReplay::EKey_Audience, NULL, 0);
    }

    WatchTeam(pMain, pRule->mPointPlayer);

    if (Wait(308, 20)) {
        return;
    }

    // Call the score and count it up on the screen
    if (IsFirst(323)) {
        pReplay->Stop();
        PlayScoreVoice();
        pMain->GetLayoutManager()->GetLytVsScore()->Show();
        pMain->GetLayoutManager()->GetBallScore()->Show();
        pMain->GetLayoutManager()->GetLytVsScore()->StartChange();
    }

    TNS_WAIT_WHILE(326,
                   !pMain->GetLayoutManager()->GetLytVsScore()->IsScoreEnd());

    // Change to the replay: with the replay transition after a game, else with
    // a cross fade
    if (pRule->IsGameEnd()) {
        if (IsFirst(340)) {
            RPSportsBaseScene::GetInstance()->GetWipeText3D()->StartScene(
                VIEW_ALL, RPSportsWipeScene::EType_Replay);
        }

        TNS_WAIT_WHILE(343, !RPSportsBaseScene::GetInstance()
                                 ->GetWipeText3D()
                                 ->IsSceneCovered());
    } else {
        if (IsFirst(354)) {
            StartCrossFade(RPSportsBaseScene::GetInstance()->GetWipeText3D(),
                           VIEW_ALL, 0);
        }

        if (Wait(357, 1)) {
            return;
        }
    }

    // Start the replay a little before the second-last shot
    if (IsFirst(398)) {
        pMain->GetLayoutManager()->GetServerIcon()->Reset();
        pMain->GetLayoutManager()->GetMiss()->Reset();

        int i = RPTnsPlayerManager::cPlayerNum - 1;
        do {
            pMain->GetPlayerManager()->GetPlayer(i)->StopEffect();
        } while (--i >= 0);

        pReplay->Start(2);
        pMain->GetDrawManager()->GetCameraManager(0)->ChangeCamera(
            RPTnsCameraManager::ECamera_Replay, TRUE);
        pCamera =
            pMain->GetDrawManager()->GetCameraManager(0)->mpCameraReplay;
        pCamera->mpBall =
            RPTnsMain::GetInstance()->GetBallManager()->GetFirstBall();
        pMain->GetDrawManager()->EnableDof();
        pMain->GetDrawManager()->SetSplit(FALSE);
        pMain->GetObjManager()->GetAudience()->Settle();
        RPSportsBaseScene::GetInstance()->GetLytReplay()->Show();

        if (pRule->mResult == RPTnsRuleMatch::EResult_Match) {
            RPSndAudioMgr::GetInstance()->startStreamOnce(BGM_GameSetReplay);
        }
    }

    pMain->GetSystemSound()->Play(SE_LV_Kansei_Replay);

    // After a game, show the new number of games before a player can skip
    if (pRule->IsGameEnd()) {
        if (Wait(409, 45)) {
            return;
        }

        if (IsFirst(414)) {
            RPTnsMain::GetInstance()
                ->GetLayoutManager()
                ->GetBallScore()->UpdateCount();
        }

        TNS_WAIT_WHILE(
            417, !pMain->GetLayoutManager()->GetBallScore()->IsFinished());
    }

    // The player that won the point can skip the replay. After a fault or a
    // double fault, mPointPlayer is the server, who can skip it then. If this
    // player is a CPU, then everyone can.
    RPTnsPlayer* pPlayer =
        pMain->GetPlayerManager()->GetPlayer(pRule->mPointPlayer);
    if (pPlayer->mCtrlKind == RPTnsPlayerManager::ECtrl_Player) {
        if (EGG::CoreControllerMgr::instance()
                ->getNthController(pPlayer->mpData->mChannel)
                ->downTrigger(EGG::cCORE_BUTTON_A | EGG::cCORE_BUTTON_B)) {
            RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
                "SE_TR_Common_Sports_DemoSkipButton",
                1 << pPlayer->mpData->mChannel);
            RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
                "SE_TR_Common_Sports_DemoSkipButton_TVSP", 0xF);
            SetNextPhase(EPhase_Next);
        }
    } else if (pMain->GetSequenceManager()->IsSkip()) {
        RPTnsMain::GetInstance()
            ->GetLayoutManager()
            ->GetBallScore()
            ->UpdateCount();
        SetNextPhase(EPhase_Next);
    }

    TNS_WAIT_WHILE(452, !RPTnsMain::GetInstance()->GetReplay()->IsLastFrame());

    SetNextPhase(EPhase_Next);
}

/**
 * @brief Starts the next point or the next game, or ends the match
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
            StartCrossFade(pWipe, VIEW_ALL, 1);
        }

        if (Wait(499, 1)) {
            return;
        }

        // Go back from the replay to the normal cameras, without a blend
        pMain->GetDrawManager()->GetCameraManager(0)->ChangeCamera(
            RPTnsCameraManager::ECamera_Normal, FALSE);
        pMain->GetDrawManager()->GetCameraManager(1)->ChangeCamera(
            RPTnsCameraManager::ECamera_Normal, FALSE);
        pMain->GetDrawManager()->GetCameraManager(0)->mpCameraNormal->mFlags |=
            RPTnsCameraNormal::EFlag_UpdateBall;
        pMain->GetDrawManager()->GetCameraManager(1)->mpCameraNormal->mFlags |=
            RPTnsCameraNormal::EFlag_UpdateBall;
        pMain->GetDrawManager()
            ->GetCameraManager(0)
            ->mpCameraNormal->mBlendType = RPTnsCameraNormal::EBlend_None;
        pMain->GetDrawManager()
            ->GetCameraManager(1)
            ->mpCameraNormal->mBlendType = RPTnsCameraNormal::EBlend_None;
        BOOL isSplit = pSequenceMgr->IsVersus();
        pMain->GetDrawManager()->SetSplit(isSplit);
        pMain->GetDrawManager()->DisableDof();
        pMain->GetReplay()->Stop();
        RPSportsBaseScene::GetInstance()->GetLytReplay()->Hide();
        pMain->GetDrawManager()->GetCameraManager(0)->mpCameraNormal->mFlags |=
            RPTnsCameraNormal::EFlag_ServeView;
        pMain->GetDrawManager()->GetCameraManager(1)->mpCameraNormal->mFlags |=
            RPTnsCameraNormal::EFlag_ServeView;

        // Announce what the next point can decide. After a fault this shows the
        // same text again
        if (pRule->IsScore(3, 3)) {
            pMain->GetLayoutManager()->GetLytText()->Show(
                RPTnsLytText::EText_Deuce);
        } else if (pRule->mText == RPTnsRuleMatch::EText_Game) {
            pMain->GetLayoutManager()->GetLytText()->Show(
                RPTnsLytText::EText_GamePoint);
        } else if (pRule->mText == RPTnsRuleMatch::EText_Break) {
            pMain->GetLayoutManager()->GetLytText()->Show(
                RPTnsLytText::EText_BreakPoint);
        } else if (pRule->mText == RPTnsRuleMatch::EText_Match) {
            pMain->GetLayoutManager()->GetLytText()->Show(
                RPTnsLytText::EText_MatchPoint);
        }

        // Start the next game or the next point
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
 *
 * @details With a split screen, each half shows one team. Without it, the
 * screen shows the team of the humans, or the winners when only CPUs play.
 */
void RPTnsSequenceVs::GameSet::Calc() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsSequenceManager* pSequenceMgr = pMain->GetSequenceManager();
    RPTnsRuleMatch* pRule = pMain->GetSequenceManager()->GetRuleMatch();
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();
    RPTnsPlayerManager* pPlayerMgr = pMain->GetPlayerManager();

    if (IsFirst(601)) {
        StartCrossFade(pWipe, VIEW_ALL, 1);
    }

    if (Wait(602, 1)) {
        return;
    }

    if (IsFirst(610)) {
        BOOL isSplit = pSequenceMgr->IsVersus();
        pMain->GetDrawManager()->SetSplit(isSplit);
    }

    // From here on, winner is the view of the winners: 0 when view 0 shows
    // them. isSwap turns view 0 to the far end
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

    // Humans at the far end: the camera is there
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

    // Set up the cameras and the poses of the players
    if (IsFirst(724)) {
        int i = RPTnsDrawManager::cViewNum - 1;
        do {
            // EPose_Win for the winners, else EPose_Lose
            pMain->GetDrawManager()
                ->GetCameraManager(i)
                ->mpCameraGameSet->SetPose(i != winner);
            pMain->GetDrawManager()
                ->GetCameraManager(i)
                ->mpCameraGameSet->mIsMirrored = i == 0 ? isSwap != 0 : TRUE;
        } while (--i >= 0);

        pMain->GetDrawManager()->GetCameraManager(0)->ChangeCamera(
            RPTnsCameraManager::ECamera_GameSet, FALSE);
        pMain->GetDrawManager()->GetCameraManager(1)->ChangeCamera(
            RPTnsCameraManager::ECamera_GameSet, FALSE);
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
                pPlayer->mpMove->mStamina = 0.0f;
                pPlayer->mFlags |= RPTnsPlayer::EFlag_HangHead;
            } else {
                pPlayer->mFlags |= RPTnsPlayer::EFlag_FixHead;
            }
        } while (--j >= 0);

        pMain->GetObjManager()->Disable(RPTnsObjManager::EObj_Net0);
        pMain->GetObjManager()->GetAudience()->Cheer();
    }

    // Players 0 and 1 are in teams 0 and 1, so the team works as a player
    // number
    WatchTeam(pMain, pRule->mWinner);

    TNS_WAIT_WHILE(737, !pWipe->IsFadeEnd());

    if (Wait(740, 45)) {
        return;
    }

    // Show "Win" or "Lose" in each view, with the sound of view 0 or, with a
    // split screen, only that of the winners
    if (IsFirst(766)) {
        bool isWinner1;
        int text0;
        int text1;
        BOOL isWinner0;
        if (winner == 0) {
            text0 = RPSportsText3D::EType_Win;
            text1 = RPSportsText3D::EType_Lose;
            isWinner0 = TRUE;
        } else {
            text0 = RPSportsText3D::EType_Lose;
            text1 = RPSportsText3D::EType_Win;
            isWinner0 = FALSE;
        }

        if (pMain->GetDrawManager()->mIsSplit) {
            isWinner1 = !isWinner0;
            pWipe->StartText(VIEW_HALF0, text0, !isWinner1, 0.0f, 0.0f);
            pWipe->StartText(VIEW_HALF1, text1, isWinner1, 0.0f, 0.0f);
        } else {
            pWipe->StartText(VIEW_HALF0, text0, true, 0.0f, 0.0f);
        }
    }

    if (Wait(770, 220)) {
        return;
    }

    RPSndAudioMgr::GetInstance()->startStreamOnce(BGM_GameResultDisp);

    TNS_WAIT_WHILE(777, !pWipe->IsTextEnd(RPSportsText3D::EType_Win) |
                            !pWipe->IsTextEnd(RPSportsText3D::EType_Lose));

    if (Wait(788, 20)) {
        return;
    }

    SetNextPhase(EPhase_Result);
}

/**
 * @brief Remembers that a player's team won against the strongest CPU
 *
 * @details CPU 0 is the strongest one. It is enough when one of the two
 * opponents is that CPU.
 *
 * MATCH: This helper is a guess. Without it, the registers in Result::Calc
 * change.
 */
static inline void CheckDefeatChampion(RPSportsPlayer* pSportsPlayer,
                                       RPTnsPlayer* pOpponent0,
                                       RPTnsPlayer* pOpponent1, int team,
                                       int winner) {
    if (team == winner) {
        int id0 = pOpponent0->mpData->mCpuId;
        int id1 = pOpponent1->mpData->mCpuId;
        if (id0 == 0 || id1 == 0) {
            pSportsPlayer->SetDefeatChampion();
        }
    }
}

/**
 * @brief Saves the skill and the records of the players and starts the results
 *
 * @details Only humans who played against two CPUs get a new skill.
 */
void RPTnsSequenceVs::Result::Calc() {
    // MATCH: Without the const, the registers of pMain, pScene and isDone
    // change
    RPTnsMain* const pMain = RPTnsMain::GetInstance();
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();

    if (IsFirst(809)) {
        StartCrossFade(pWipe, VIEW_ALL, 1);
    }

    if (Wait(811, 1)) {
        return;
    }

    // Switch to the camera of the results, with no players and no audience
    if (IsFirst(842)) {
        pMain->GetDrawManager()->GetCameraManager(0)->ChangeCamera(
            RPTnsCameraManager::ECamera_Result, TRUE);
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
    // A human can control two characters, but counts only once
    BOOL isDone[RPTnsPlayerManager::cPlayerNum] = {FALSE};

    if (IsFirst(920)) {
        RPTnsRuleMatch* pRule = pMain->GetSequenceManager()->GetRuleMatch();
        int gameNum = pRule->mGames[0][0] + pRule->mGames[1][0];

        int i = RPTnsPlayerManager::cPlayerNum - 1;
        do {
            RPTnsPlayer* pPlayer = pMain->GetPlayerManager()->GetPlayer(i);
            RPTnsPlayer* pOpponent0 = pPlayer->GetOpponent0();
            if (pOpponent0->mCtrlKind != RPTnsPlayerManager::ECtrl_Cpu) {
                continue;
            }
            RPTnsPlayer* pOpponent1 = pPlayer->GetOpponent1();
            if (pOpponent1->mCtrlKind != RPTnsPlayerManager::ECtrl_Cpu) {
                continue;
            }
            if (pPlayer->mCtrlKind != RPTnsPlayerManager::ECtrl_Player) {
                continue;
            }

            int channel = pPlayer->mpData->GetChannel();
            if (isDone[channel]) {
                continue;
            }

            // With two humans in a team, the skill of each cannot fall: the
            // graph still has the old skill of this player
            f32 skill = pPlayer->mpData->mSkill;
            if (pPlayer->GetPartner()->mCtrlKind ==
                    RPTnsPlayerManager::ECtrl_Player &&
                channel != pPlayer->GetPartner()->mpData->GetChannel()) {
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

            CheckDefeatChampion(
                pSportsPlayer, pOpponent0, pOpponent1, pPlayer->GetTeam(),
                pMain->GetSequenceManager()->GetRuleMatch()->GetWinner());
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
 *
 * @details Nothing plays after the first fault of a serve. With a split screen
 * the voice names the teams left and right. Else it names them front and rear,
 * as the camera sees them.
 */
void RPTnsSequenceVs::PlayScoreVoice() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPSndAudioMgr* pAudioMgr = RPSndAudioMgr::GetInstance();
    RPTnsRuleMatch* pRule = pMain->GetSequenceManager()->GetRuleMatch();
    RPTnsPlayerManager* pPlayerMgr = pMain->GetPlayerManager();

    if (pRule->mFaultNum > 0) {
        return;
    }

    // Score of the server, score of the other team. The first entry is never
    // used, because this runs after a point
    const u32 scoreIds[4][4] = {
        {0, VOICE_TR_Love_Fifteen, VOICE_TR_Love_Thirty, VOICE_TR_Love_Forty},
        {VOICE_TR_Fifteen_Love, VOICE_TR_Fifteen_all, VOICE_TR_Fifteen_Thirty,
         VOICE_TR_Fifteen_Forty},
        {VOICE_TR_Thirty_Love, VOICE_TR_Thirty_Fifteen, VOICE_TR_Thirty_all,
         VOICE_TR_Thirty_Forty},
        {VOICE_TR_Forty_Love, VOICE_TR_Forty_Fifteen, VOICE_TR_Forty_Thirty,
         VOICE_TR_Forty_all_Deuce}};

    int score0 = pRule->mScores[0];
    int score1 = pRule->mScores[1];

    if (score0 <= 3 && score1 <= 3) {
        // Only the first deuce of a match is called "Forty all, deuce"
        if (IsScore(score0, score1, 3, 3) && pRule->mDeuceNum > 1) {
            pAudioMgr->startSystemSe(VOICE_TR_Deuce);
        } else {
            int server = pRule->mServerPosition;
            pAudioMgr->playSystemSe(
                scoreIds[pRule->mScores[server]][pRule->mScores[server ^ 1]]);
        }
        return;
    }

    // Game or advantage
    u32 id;
    if (pMain->GetDrawManager()->mIsSplit) {
        if (pRule->mResult != RPTnsRuleMatch::EResult_Point) {
            if (pRule->mWinner == 0) {
                id = VOICE_TR_Game_won_by_Left_Team;
            } else {
                id = VOICE_TR_Game_won_by_Right_Team;
            }
        } else if (IsScore(score0, score1, 4, 3)) {
            id = VOICE_TR_Advantage_Left_Team;
        } else if (IsScore(score0, score1, 3, 4)) {
            id = VOICE_TR_Advantage_Right_Team;
        }
    } else {
        u32 gameIds[2] = {VOICE_TR_Game_won_by_Front_Team,
                          VOICE_TR_Game_won_by_Rear_Team};
        u32 advantageIds[2] = {VOICE_TR_Advantage_Front_Team,
                               VOICE_TR_Advantage_Rear_Team};

        RPTnsPlayer* pPlayer0 = pPlayerMgr->GetPlayer(pRule->GetPlayerAt(1));
        RPTnsPlayer* pPlayer1 = pPlayerMgr->GetPlayer(pRule->GetPlayerAt(3));
        int kind0 = pPlayer0->mCtrlKind;
        int kind1 = pPlayer1->mCtrlKind;
        // With a human in team 1 the camera is at their end, so team 0 is the
        // rear team
        int isBack;
        if (kind0 == RPTnsPlayerManager::ECtrl_Player ||
            kind1 == RPTnsPlayerManager::ECtrl_Player) {
            isBack = 1;
        } else {
            isBack = 0;
        }

        if (pRule->mResult != RPTnsRuleMatch::EResult_Point) {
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
 * @brief Gets how much the points of the losers change the skill
 *
 * @details Fewer points for the losers mean a bigger change.
 */
static inline f32 GetSkillChange(const RPTnsRuleMatch* pRule, int loser) {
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
    if (pPlayer->GetOpponent0()->mCtrlKind == RPTnsPlayerManager::ECtrl_Cpu &&
        pPlayer->GetOpponent1()->mCtrlKind == RPTnsPlayerManager::ECtrl_Cpu &&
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

/**
 * @brief Updates the skill and the difficulty of the players after a game
 *
 * @details This only counts for a human who plays against two CPUs. The skill
 * loses 5% and then gains a quarter of this sum: 60, plus or minus 20 to 60
 * for a won or lost game, plus up to 120 for the difficulty at the start of the
 * match. A human who controls two characters loses the 5% once but gains twice.
 *
 * MATCH: The two inline helpers are guesses. mpRuleMatch is read directly, as
 * GetRuleMatch gives pRule another register.
 */
void RPTnsSequenceVs::UpdateSkill() {
    int i;
    RPTnsRuleMatch* pRule =
        RPTnsMain::GetInstance()->GetSequenceManager()->mpRuleMatch;
    int winner = pRule->GetWinner();
    int loser = winner ^ 1;

    // Allow one update of each data. Two characters can share it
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
        if (pPlayer->GetOpponent0()->mCtrlKind ==
                RPTnsPlayerManager::ECtrl_Cpu &&
            pPlayer->GetOpponent1()->mCtrlKind ==
                RPTnsPlayerManager::ECtrl_Cpu &&
            pPlayer->mCtrlKind == RPTnsPlayerManager::ECtrl_Player) {
            pPlayer->mpData->UpdateSkill();
        }
    } while (--i >= 0);

    // Add the result to the skill
    f32 value = GetSkillChange(pRule, winner ^ 1);

    i = RPTnsPlayerManager::cPlayerNum - 1;
    do {
        RPTnsPlayer* pPlayer =
            RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(i);
        if (pPlayer->GetOpponent0()->mCtrlKind ==
                RPTnsPlayerManager::ECtrl_Cpu &&
            pPlayer->GetOpponent1()->mCtrlKind ==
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
