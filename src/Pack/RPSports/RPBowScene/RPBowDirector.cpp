#include <Pack/RPSports/RPBowScene/RPBowGameModeState.h>
#include <Pack/RPAudio/RPSndAudioMgr.h>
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

// Only their strings are left in the original
static const char* const sPlayerNames[] = {"１Ｐさん", "２Ｐさま", "３Ｐくん", "４Ｐちゃん"};

extern "C" {

void fn_801C38B8(const char* pText, int a, int b, f32 x, f32 y, f32 scale);
void fn_8034F6A0(RPBowLayoutManager* pSet, int idx, bool show);
bool fn_8034F570(RPBowLayoutManager* pSet, int idx);
bool fn_8034F53C(RPBowLayoutManager* pSet);

void fn_8033082C() {}

/**
 * @brief Stores the startup mode
 */
void fn_80330824(RPBowGameModeState* pState, void* pStartupMode) {
    pState->startupModePtr = pStartupMode;
}

/**
 * @brief Clears all requests
 */
void fn_803305D8(RPBowGameModeState* pState) {
    std::memset(&pState->current, 0, sizeof(RPBowDirectorFlags));
    pState->previous = pState->current;
    pState->field_0x7C = 0;
    pState->current.counter = 9999;
}

/**
 * @brief Fills the layout context and starts the layouts, sounds and texts
 * that the current game mode asked for
 */
void fn_8032F6F8(RPBowGameModeState* pState) {
    // TODO: Matches once PinStatus has a constructor that sets all pins standing.
    // RPBowNPC and RPBowSequenceChallenge must be adapted to it first.
    static SceneContext sContext;

    pState->current.counter++;
    sContext.mCounter = pState->current.counter;
    sContext.mUnk4 = pState->pScore->GetPlayerNum();

    if (pState->current.showScore) {
        sContext.mUnk34 = true;
    } else {
        sContext.mUnk34 = false;
    }

    sContext.mUnk0 = pState->pScore->GetCurrentPlayer();
    sContext.field_0xC3C =
        pState->current.field_0x1A ? -1 : pState->pScore->GetStatus();
    sContext.mUnkC54 = !pState->current.field_0x25;
    sContext.mUnkC64 = pState->current.field_0x2F;

    if (pState->pStandard != NULL) {
        sContext.mCurrentRound = pState->pStandard->currentRound;

        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 10; j++) {
                std::memcpy(&sContext.mRounds[i][j], &pState->pStandard->frames[i][j], sizeof(BowlingRoundData));
            }
            sContext.mTotals[i] = pState->pStandard->GetTotal(i);
            sContext.mIsNewBest[i] = pState->pStandard->isNewBest[i];
        }
        RPBowStandardScore* pScore = pState->pStandard;
        sContext.mUnkC1C = pScore->pPlayerIds[pScore->GetCurrentPlayer()];
        sContext.pinStatus = pState->pStandard->pins;
        sContext.mUnkC55 = false;
        sContext.field_0xC58 = pState->pStandard->consecutiveStrikes;
    }

    if (pState->pChallenge != NULL) {
        PinStatus pins = pState->pChallenge->pins;
        sContext.pinStatus = pins;
        sContext.field_0xC38 = pState->pChallenge->GetTotal();
        sContext.field_0xC40 =
            pState->pChallenge->stages[pState->pChallenge->current].throwNum;
        sContext.mUnkC44 = true;
        sContext.mUnkC55 = false;
        sContext.unkC60 = pState->pChallenge->field_0xE0;
    } else {
        sContext.mUnkC44 = false;
    }

    if (pState->pNagitaoshi != NULL) {
        sContext.pinStatus = pState->pNagitaoshi->pins;
        sContext.field_0xC38 = pState->pNagitaoshi->GetTotal();
        sContext.field_0xC40 =
            pState->pNagitaoshi->stages[pState->pNagitaoshi->current].throwNum;

        for (int i = 0; i < pState->pNagitaoshi->stages[pState->pNagitaoshi->current].throwNum; i++) {
            u8 result = pState->pNagitaoshi->GetResult(i);
            if (i < 10) {
                sContext.unkC45[i] = result;
            }
        }

        sContext.unkC50 =
            pState->pNagitaoshi->stages[pState->pNagitaoshi->current].field_0xCC;
        sContext.mUnkC55 = pState->pNagitaoshi->VF_0x10();
        sContext.unkC60 = pState->pNagitaoshi->field_0x3DC;
    }

    sContext.mUnkC34 = pState->current.field_0x23;
    sContext.mUnkC5D = pState->current.field_0x2C;
    lbl_804BFA00->pContext = &sContext;

    if (pState->current.showScore) {
        sContext.mUnk34 = true;
        fn_8034F6A0(lbl_804BFA00, 0, true);
    } else if (pState->current.field_0x2) {
        sContext.mUnk34 = false;
        fn_8034F6A0(lbl_804BFA00, 0, true);
    } else {
        fn_8034F6A0(lbl_804BFA00, 0, false);
    }

    fn_8034F6A0(lbl_804BFA00, 1, pState->current.field_0x3);
    fn_8034F6A0(lbl_804BFA00, 2, pState->current.field_0x4);
    fn_8034F6A0(lbl_804BFA00, 3, pState->current.field_0x0);
    fn_8034F6A0(lbl_804BFA00, 4, pState->current.field_0xD);
    fn_8034F6A0(lbl_804BFA00, 5, pState->current.field_0x6);
    fn_8034F6A0(lbl_804BFA00, 6, pState->current.field_0x20 || pState->current.field_0x1A);
    fn_8034F6A0(lbl_804BFA00, 7, pState->current.showDebugB);
    fn_8034F6A0(lbl_804BFA00, 8, pState->current.field_0xD);
    fn_8034F6A0(lbl_804BFA00, 9, pState->current.field_0x21);
    fn_8034F6A0(lbl_804BFA00, 10, pState->current.field_0x14);
    fn_8034F6A0(lbl_804BFA00, 11, pState->current.field_0x11);
    fn_8034F6A0(lbl_804BFA00, 12, pState->current.field_0x1B);
    fn_8034F6A0(lbl_804BFA00, 13, pState->current.field_0x9);
    fn_8034F6A0(lbl_804BFA00, 14, pState->current.field_0xB);
    fn_8034F6A0(lbl_804BFA00, 15, pState->current.field_0x26);
    fn_8034F6A0(lbl_804BFA00, 16, pState->current.field_0x19);
    fn_8034F6A0(lbl_804BFA00, 17, pState->current.field_0x8);
    sContext.mUnkC5C = pState->current.field_0x9;

    if (pState->current.field_0x27) {
        pState->pScene->GetLytReplay()->Show();
    } else {
        pState->pScene->GetLytReplay()->Hide();
    }

    pState->current.field_0x24 = fn_8034F53C(lbl_804BFA00);
    pState->current.pressed = false;
    if (fn_8034F570(lbl_804BFA00, -1)) {
        pState->current.pressed = true;
    }

    if (pState->current.field_0x26 && pState->current.pressed) {
        pState->current.field_0x26 = false;
    }

    if (pState->current.field_0x1E && !pState->previous.field_0x1E) {
        RPSndAudioMgr::GetInstance()->startSystemSe(0x4Bu);
        RPSndAudioMgr::GetInstance()->startFanfare(0x44u);
    }

    if (pState->current.field_0x1F && !pState->previous.field_0x1F) {
        if (pState->current.field_0x2D) {
            RPSndAudioMgr::GetInstance()->startSystemSe(0x4Du);
        } else {
            RPSndAudioMgr::GetInstance()->startSystemSe(0x4Cu);
        }
        RPSndAudioMgr::GetInstance()->startFanfare(0x45u);
    }

    if (pState->current.field_0x17 && !pState->previous.field_0x17) {
        RPSndAudioMgr::GetInstance()->startSystemSe(0x4Bu);
    }

    if (pState->current.field_0x19 && !pState->previous.field_0x19) {
        RPSndAudioMgr::GetInstance()->startSystemSe(0x4Eu);
    }

    if (pState->current.field_0x1B && !pState->previous.field_0x1B) {
        RPSndAudioMgr::GetInstance()->startSystemSe(0x4Fu);
    }

    if (pState->current.field_0x1A && !pState->previous.field_0x1A) {
        RPSndAudioMgr::GetInstance()->startSystemSe(0x2Bu);
    }

    if (pState->current.field_0x20 && !pState->previous.field_0x20) {
        RPSndAudioMgr::GetInstance()->startSystemSe(0x2Eu);
    }

    if (pState->current.field_0xA && !pState->previous.field_0xA) {
        pState->pScene->StartNormalResult();
    }

    if (pState->current.field_0x1C) {
        if (!pState->previous.field_0x1C) {
            pState->current.timer = 0;
        }

        pState->current.pressed = false;
        if (++pState->current.timer == 60) {
            if (pState->pChallenge != NULL) {
                if (pState->pChallenge->field_0xD4) {
                    pState->pScene->GetLytGameStart()->Start(0x41);
                } else {
                    pState->pScene->GetLytGameStart()->Start(0x43);
                }
            } else {
                pState->pScene->GetLytGameStart()->Start(0x42);
            }
        }

        if (pState->current.timer > 60 &&
            !pState->pScene->GetLytGameStart()->IsPlaying()) {
            pState->current.pressed = true;
        }
    } else {
        pState->current.timer = 0;
    }

    if (pState->current.field_0x1D) {
        if (!pState->previous.field_0x1D) {
            pState->pScene->GetLytGameStart()->End();
        }
        pState->current.pressed =
            !pState->pScene->GetLytGameStart()->IsPlaying();
    }

    if (pState->current.field_0xC) {
        if (!pState->previous.field_0xC) {
            pState->pScene->GetLytPlayerIntro()->Open();
        }
        pState->current.pressed =
            pState->pScene->GetLytPlayerIntro()->IsClosed();
    }

    if (pState->current.field_0x12) {
        if (!pState->previous.field_0x12) {
            pState->pScene->GetLytPlayerIntro()->Open();
        }
        pState->current.pressed =
            pState->pScene->GetLytPlayerIntro()->IsClosed();
    }

    int text = 15;
    if (pState->current.field_0x2D) {
        text = 16;
    }

    RPSportsWipeText3D* const pWipeText =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();

    if (pState->current.field_0x1F && !pState->previous.field_0x1F) {
        pWipeText->StartText(1, text, false, 0.0f, 150.0f);
    }

    if (pState->current.field_0x1F) {
        pWipeText->HoldText(text);
    } else if (!pWipeText->IsTextEnd(text)) {
        pWipeText->StopText(text);
    }

    if (pState->current.field_0x17 && !pState->previous.field_0x17) {
        pWipeText->StartText(1, 17, false, 0.0f, 150.0f);
    }

    if (pState->current.field_0x17) {
        pWipeText->HoldText(17);
    } else if (!pWipeText->IsTextEnd(17)) {
        pWipeText->StopText(17);
    }

    pState->previous = pState->current;
}

/**
 * @brief Selects the 100-pin score
 */
void fn_8032F6DC(RPBowGameModeState* pState, RPSportsBaseScene* pScene,
                 RPBowNagitaoshiScore* pScore) {
    pState->pNagitaoshi = pScore;
    pState->pStandard = NULL;
    pState->pChallenge = NULL;
    pState->pScore = pScore;
    pState->pScene = pScene;
}

/**
 * @brief Selects the standard score
 */
void fn_8032F6C0(RPBowGameModeState* pState, RPSportsBaseScene* pScene,
                 RPBowStandardScore* pScore) {
    pState->pStandard = pScore;
    pState->pNagitaoshi = NULL;
    pState->pChallenge = NULL;
    pState->pScore = pScore;
    pState->pScene = pScene;
}

/**
 * @brief Selects the challenge score
 */
void fn_8032F6A4(RPBowGameModeState* pState, RPSportsBaseScene* pScene,
                 RPBowChallengeScore* pScore) {
    pState->pChallenge = pScore;
    pState->pStandard = NULL;
    pState->pNagitaoshi = NULL;
    pState->pScore = pScore;
    pState->pScene = pScene;
}

/**
 * @brief Draws the debug overlay
 */
void fn_8032F514(RPBowGameModeState* pState) {
    char buffer[256];

    if (pState->current.showDebugD) {
        fn_801C38B8("トライアゲイン", -128, 1, 400.0f, 100.0f, 2.0f);
    }

    if (pState->current.showDebugA) {
        std::sprintf(buffer, "%dピン", pState->pNagitaoshi->stages[0].field_0xCC);
        fn_801C38B8(buffer, -1, 1, 300.0f, 260.0f, 2.0f);

        std::sprintf(buffer, "体力測定用得点 : %f ", pState->pNagitaoshi->field_0x3E0);
        fn_801C38B8(buffer, -1, 1, 300.0f, 300.0f, 1.8f);
    }

    if (pState->current.showDebugB) {
        // The original keeps this test; its text was probably removed
        f32 y = 150.0f;
        y += 100.0f;
    }

    if (pState->current.showDebugC) {
        int count = 0;
        for (int i = 0; i < pState->pChallenge->stages[0].resultNum; i++) {
            if (pState->pChallenge->stages[0].results[i]) {
                count++;
            }
        }

        std::sprintf(buffer, "%d 回成功", count);
        fn_801C38B8(buffer, -1, 1, 300.0f, 260.0f, 2.0f);

        std::sprintf(buffer, "体力測定用得点 : %f ", pState->pChallenge->field_0xDC);
        fn_801C38B8(buffer, -1, 1, 300.0f, 300.0f, 1.8f);
    }
}

} // extern "C"
