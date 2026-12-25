#include <Pack/RPSports/RPBowScene/RPBowGameModeState.h>
#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/archive/rp_Bow_sound.h>
#include <Pack/RPSports/RPBowScene/RPBowLayoutManager.h>
#include <Pack/RPSports/RPBowScene/RPBowSceneContext.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytGameStart.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerIntro.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytReplay.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>

#include <cstdio>
#include <cstring>

// NOTE: No official symbols exist for these functions. Names are guesses.
// The unit turns the requests of the Bowling game modes into layouts, sounds
// and texts.

// Only their strings are left in the original
static const char* const sPlayerNames[] = {"１Ｐさん", "２Ｐさま", "３Ｐくん", "４Ｐちゃん"};

extern "C" {

// Draws a debug text (in RPUtlDraw). The color is packed ARGB
void RPUtlDrawText(f32 x, f32 y, const char* pText, u32 color, BOOL centerH,
                   f32 scale);
// Shows or hides a layout
void RPBowLayoutManagerShow(RPBowLayoutManager* pSet, int idx, bool show);
// Hides a finished layout and tells whether the layout is over (-1: current)
bool RPBowLayoutManagerIsFinished(RPBowLayoutManager* pSet, int idx);
// Gets VF_0x2C of the current layout
bool fn_8034F53C(RPBowLayoutManager* pSet);

/**
 * @brief Does nothing. RPBowScene calls it after it allocates the state. The
 * purpose is unknown.
 */
void fn_8033082C() {}

/**
 * @brief Stores the messages of the scene. This unit never reads them.
 */
void RPBowDirectorSetMessage(RPBowGameModeState* pState,
                             RPSysMessage* pMessage) {
    pState->pMessage = pMessage;
}

/**
 * @brief Clears all requests for a new game
 */
void RPBowDirectorReset(RPBowGameModeState* pState) {
    std::memset(&pState->current, 0, sizeof(RPBowDirectorFlags));
    pState->previous = pState->current;
    pState->channelFlag = 0;
    pState->current.counter = 9999;
}

/**
 * @brief Fills the layout context, then shows the layouts and starts the
 * sounds and texts that the game mode asked for. The game modes call it at the
 * end of every frame.
 */
void RPBowDirectorUpdate(RPBowGameModeState* pState) {
    static SceneContext sContext;

    // State that all game modes share
    pState->current.counter++;
    sContext.mCounter = pState->current.counter;
    sContext.playerNum = pState->pScore->GetPlayerNum();

    if (pState->current.showFullScore) {
        sContext.showAllFrames = true;
    } else {
        sContext.showAllFrames = false;
    }

    sContext.currentPlayer = pState->pScore->GetCurrentPlayer();
    sContext.downNum =
        pState->current.showMiss ? -1 : pState->pScore->GetDownNum();
    sContext.isMoveMode = !pState->current.isTurnMode;
    sContext.isSwingReady = pState->current.isSwingReady;

    // Score of the current game mode
    if (pState->pStandard != NULL) {
        sContext.mCurrentRound = pState->pStandard->currentRound;

        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 10; j++) {
                std::memcpy(&sContext.mRounds[i][j],
                            &pState->pStandard->frames[i][j],
                            sizeof(BowlingRoundData));
            }
            sContext.mTotals[i] = pState->pStandard->GetTotal(i);
            sContext.mIsNewBest[i] = pState->pStandard->isNewBest[i];
        }
        RPBowStandardScore* pScore = pState->pStandard;
        sContext.isRightHand =
            pScore->pIsRightHand[pScore->GetCurrentPlayer()];
        sContext.pinStatus = pState->pStandard->pins;
        sContext.isDoubleScore = false;
        sContext.consecutiveStrikes = pState->pStandard->consecutiveStrikes;
    }

    if (pState->pChallenge != NULL) {
        PinStatus pins = pState->pChallenge->pins;
        sContext.pinStatus = pins;
        sContext.stage = pState->pChallenge->GetStage();
        sContext.usedBallNum =
            pState->pChallenge->stages[pState->pChallenge->current].missNum;
        sContext.isChallenge = true;
        sContext.isDoubleScore = false;
        sContext.ballType = pState->pChallenge->ballType;
    } else {
        sContext.isChallenge = false;
    }

    if (pState->pNagitaoshi != NULL) {
        sContext.pinStatus = pState->pNagitaoshi->pins;
        sContext.stage = pState->pNagitaoshi->GetStage();
        sContext.usedBallNum =
            pState->pNagitaoshi->stages[pState->pNagitaoshi->current].throwNum;

        for (int i = 0;
             i < pState->pNagitaoshi->stages[pState->pNagitaoshi->current]
                     .throwNum;
             i++) {
            u8 isStrike = pState->pNagitaoshi->IsStrikeAt(i);
            if (i < 10) {
                sContext.strikes[i] = isStrike;
            }
        }

        sContext.score =
            pState->pNagitaoshi->stages[pState->pNagitaoshi->current].score;
        sContext.isDoubleScore = pState->pNagitaoshi->IsStrike();
        sContext.ballType = pState->pNagitaoshi->ballType;
    }

    sContext.skipAnm = pState->current.skipAnm;
    sContext.isAimZoomed = pState->current.isAimZoomed;
    gBowLayoutManager->pContext = &sContext;

    // Show the layouts
    if (pState->current.showFullScore) {
        sContext.showAllFrames = true;
        RPBowLayoutManagerShow(gBowLayoutManager,
                               RPBowLayoutManager::ELayout_Score, true);
    } else if (pState->current.showShortScore) {
        sContext.showAllFrames = false;
        RPBowLayoutManagerShow(gBowLayoutManager,
                               RPBowLayoutManager::ELayout_Score, true);
    } else {
        RPBowLayoutManagerShow(gBowLayoutManager,
                               RPBowLayoutManager::ELayout_Score, false);
    }

    RPBowLayoutManagerShow(gBowLayoutManager,
                           RPBowLayoutManager::ELayout_Pin,
                           pState->current.showPins);
    RPBowLayoutManagerShow(gBowLayoutManager,
                           RPBowLayoutManager::ELayout_PlayerChange,
                           pState->current.showPlayerChange);
    RPBowLayoutManagerShow(gBowLayoutManager,
                           RPBowLayoutManager::ELayout_PlayerRecord,
                           pState->current.showPlayerRecord);
    RPBowLayoutManagerShow(gBowLayoutManager,
                           RPBowLayoutManager::ELayout_PinNagitaoshi,
                           pState->current.showNagitaoshi);
    RPBowLayoutManagerShow(gBowLayoutManager,
                           RPBowLayoutManager::ELayout_Guidance,
                           pState->current.showGuidance);
    RPBowLayoutManagerShow(gBowLayoutManager,
                           RPBowLayoutManager::ELayout_EventText,
                           pState->current.showDownNum ||
                               pState->current.showMiss);
    RPBowLayoutManagerShow(gBowLayoutManager,
                           RPBowLayoutManager::ELayout_Count,
                           pState->current.showCount);
    RPBowLayoutManagerShow(gBowLayoutManager,
                           RPBowLayoutManager::ELayout_CountNagitaoshi,
                           pState->current.showNagitaoshi);
    RPBowLayoutManagerShow(gBowLayoutManager,
                           RPBowLayoutManager::ELayout_MoveExplain,
                           pState->current.showMoveExplain);
    RPBowLayoutManagerShow(gBowLayoutManager,
                           RPBowLayoutManager::ELayout_TrainingStage,
                           pState->current.showChallengeStage);
    RPBowLayoutManagerShow(gBowLayoutManager,
                           RPBowLayoutManager::ELayout_PowerThrowsStage,
                           pState->current.showNagitaoshiStage);
    RPBowLayoutManagerShow(gBowLayoutManager,
                           RPBowLayoutManager::ELayout_Challenge,
                           pState->current.showChallengeClear);
    RPBowLayoutManagerShow(gBowLayoutManager,
                           RPBowLayoutManager::ELayout_BwgGlfScorecard,
                           pState->current.showScorecard);
    RPBowLayoutManagerShow(gBowLayoutManager,
                           RPBowLayoutManager::ELayout_GameOver,
                           pState->current.showGameOver);
    RPBowLayoutManagerShow(gBowLayoutManager,
                           RPBowLayoutManager::ELayout_Strike,
                           pState->current.showStrike);
    RPBowLayoutManagerShow(gBowLayoutManager,
                           RPBowLayoutManager::ELayout_Perfect,
                           pState->current.showPerfect);
    RPBowLayoutManagerShow(gBowLayoutManager,
                           RPBowLayoutManager::ELayout_Tutorial,
                           pState->current.showTutorial);
    sContext.showScorecard = pState->current.showScorecard;

    if (pState->current.showReplay) {
        pState->pScene->GetLytReplay()->Show();
    } else {
        pState->pScene->GetLytReplay()->Hide();
    }

    // Tell the game mode when the current layout is over
    pState->current.field_0x24 = fn_8034F53C(gBowLayoutManager);
    pState->current.done = false;
    if (RPBowLayoutManagerIsFinished(gBowLayoutManager, -1)) {
        pState->current.done = true;
    }

    if (pState->current.showStrike && pState->current.done) {
        pState->current.showStrike = false;
    }

    // Start the sounds of new requests
    if (pState->current.playStrike && !pState->previous.playStrike) {
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_NiceThrow);
        RPSndAudioMgr::GetInstance()->startFanfare(FANFARE_Strike);
    }

    if (pState->current.showSpare && !pState->previous.showSpare) {
        if (pState->current.isSplit) {
            RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_GreatShot);
        } else {
            RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_NiceCover);
        }
        RPSndAudioMgr::GetInstance()->startFanfare(FANFARE_SpareGet);
    }

    if (pState->current.showNiceThrow && !pState->previous.showNiceThrow) {
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_NiceThrow);
    }

    if (pState->current.showPerfect && !pState->previous.showPerfect) {
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_Perfect);
    }

    if (pState->current.showChallengeClear &&
        !pState->previous.showChallengeClear) {
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_ChallengeCleard);
    }

    if (pState->current.showMiss && !pState->previous.showMiss) {
        RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_Training_Miss);
    }

    if (pState->current.showDownNum && !pState->previous.showDownNum) {
        RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_PinScoreDisp);
    }

    if (pState->current.startResult && !pState->previous.startResult) {
        pState->pScene->StartNormalResult();
    }

    // Start caption, 60 frames after the request. It also starts the music.
    if (pState->current.showStartCaption) {
        if (!pState->previous.showStartCaption) {
            pState->current.timer = 0;
        }

        pState->current.done = false;
        if (++pState->current.timer == 60) {
            if (pState->pChallenge != NULL) {
                if (pState->pChallenge->isSpinControl) {
                    pState->pScene->GetLytGameStart()->Start(
                        BGM_Training_Gatetoshi);
                } else {
                    pState->pScene->GetLytGameStart()->Start(
                        BGM_Training_Spareget);
                }
            } else {
                pState->pScene->GetLytGameStart()->Start(
                    BGM_Training_Nagitaoshi);
            }
        }

        if (pState->current.timer > 60 &&
            !pState->pScene->GetLytGameStart()->IsPlaying()) {
            pState->current.done = true;
        }
    } else {
        pState->current.timer = 0;
    }

    // Finish caption
    if (pState->current.showFinishCaption) {
        if (!pState->previous.showFinishCaption) {
            pState->pScene->GetLytGameStart()->End();
        }
        pState->current.done =
            !pState->pScene->GetLytGameStart()->IsPlaying();
    }

    // Player introduction
    if (pState->current.showNagitaoshiIntro) {
        if (!pState->previous.showNagitaoshiIntro) {
            pState->pScene->GetLytPlayerIntro()->Open();
        }
        pState->current.done =
            pState->pScene->GetLytPlayerIntro()->IsClosed();
    }

    if (pState->current.showChallengeIntro) {
        if (!pState->previous.showChallengeIntro) {
            pState->pScene->GetLytPlayerIntro()->Open();
        }
        pState->current.done =
            pState->pScene->GetLytPlayerIntro()->IsClosed();
    }

    // Texts that stay on the screen as long as the request is set
    int text = RPSportsText3D::EType_Spare;
    if (pState->current.isSplit) {
        text = RPSportsText3D::EType_SplitGet;
    }

    RPSportsWipeText3D* const pWipeText =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();

    if (pState->current.showSpare && !pState->previous.showSpare) {
        pWipeText->StartText(1, text, false, 0.0f, 150.0f);
    }

    if (pState->current.showSpare) {
        pWipeText->HoldText(text);
    } else if (!pWipeText->IsTextEnd(text)) {
        pWipeText->StopText(text);
    }

    if (pState->current.showNiceThrow && !pState->previous.showNiceThrow) {
        pWipeText->StartText(1, RPSportsText3D::EType_NiceThrow, false, 0.0f,
                             150.0f);
    }

    if (pState->current.showNiceThrow) {
        pWipeText->HoldText(RPSportsText3D::EType_NiceThrow);
    } else if (!pWipeText->IsTextEnd(RPSportsText3D::EType_NiceThrow)) {
        pWipeText->StopText(RPSportsText3D::EType_NiceThrow);
    }

    pState->previous = pState->current;
}

/**
 * @brief Makes the 100-pin game the current game mode
 */
void RPBowDirectorSetNagitaoshiScore(RPBowGameModeState* pState,
                                     RPSportsBaseScene* pScene,
                                     RPBowNagitaoshiScore* pScore) {
    pState->pNagitaoshi = pScore;
    pState->pStandard = NULL;
    pState->pChallenge = NULL;
    pState->pScore = pScore;
    pState->pScene = pScene;
}

/**
 * @brief Makes the standard game the current game mode
 */
void RPBowDirectorSetStandardScore(RPBowGameModeState* pState,
                                   RPSportsBaseScene* pScene,
                                   RPBowStandardScore* pScore) {
    pState->pStandard = pScore;
    pState->pNagitaoshi = NULL;
    pState->pChallenge = NULL;
    pState->pScore = pScore;
    pState->pScene = pScene;
}

/**
 * @brief Makes a challenge game the current game mode
 */
void RPBowDirectorSetChallengeScore(RPBowGameModeState* pState,
                                    RPSportsBaseScene* pScene,
                                    RPBowChallengeScore* pScore) {
    pState->pChallenge = pScore;
    pState->pStandard = NULL;
    pState->pNagitaoshi = NULL;
    pState->pScore = pScore;
    pState->pScene = pScene;
}

/**
 * @brief Draws the debug texts that the game mode asked for
 */
void RPBowDirectorDrawDebug(RPBowGameModeState* pState) {
    char buffer[256];

    if (pState->current.showDebugTryAgain) {
        RPUtlDrawText(400.0f, 100.0f, "トライアゲイン", -128, 1, 2.0f);
    }

    if (pState->current.showDebugNagitaoshi) {
        std::sprintf(buffer, "%dピン", pState->pNagitaoshi->stages[0].score);
        RPUtlDrawText(300.0f, 260.0f, buffer, -1, 1, 2.0f);

        std::sprintf(buffer, "体力測定用得点 : %f ",
                     pState->pNagitaoshi->fitnessScore);
        RPUtlDrawText(300.0f, 300.0f, buffer, -1, 1, 1.8f);
    }

    if (pState->current.showCount) {
        // Only the position is left. A text was probably removed here
        f32 y = 150.0f;
        y += 100.0f;
    }

    if (pState->current.showDebugChallenge) {
        int count = 0;
        for (int i = 0; i < pState->pChallenge->stages[0].throwNum; i++) {
            if (pState->pChallenge->stages[0].results[i]) {
                count++;
            }
        }

        std::sprintf(buffer, "%d 回成功", count);
        RPUtlDrawText(300.0f, 260.0f, buffer, -1, 1, 2.0f);

        std::sprintf(buffer, "体力測定用得点 : %f ", pState->pChallenge->fitnessScore);
        RPUtlDrawText(300.0f, 300.0f, buffer, -1, 1, 1.8f);
    }
}

} // extern "C"
