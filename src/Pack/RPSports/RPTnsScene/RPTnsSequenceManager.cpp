#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPhaseBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleKabeuchi.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleMatch.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleNeraiuchi.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleRenzoku.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceSelect.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceVs.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceRenzoku.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceNeraiuchi.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceKabeuchi.h>

#include <egg/core/eggController.h>

// MATCH: The functions are in reverse address order (-inline deferred).

/**
 * @brief Creates the sequences and the rules of every game mode
 */
RPTnsSequenceManager::RPTnsSequenceManager() {
    mpSequenceSelect = new RPTnsSequenceSelect();
    mpSequenceVs = new RPTnsSequenceVs();
    mpSequenceRenzoku = new RPTnsSequenceRenzoku();
    mpSequenceNeraiuchi = new RPTnsSequenceNeraiuchi();
    mpSequenceKabeuchi = new RPTnsSequenceKabeuchi();

    // Phases before a game
    mpPhases[RPTnsSequenceSelect::EPhase_PosSelect] =
        &mpSequenceSelect->mPosSelect;
    mpPhases[RPTnsSequenceSelect::EPhase_Vs] =
        &mpSequenceSelect->mVs;
    mpPhases[RPTnsSequenceSelect::EPhase_VsStart] =
        &mpSequenceSelect->mVsStart;
    mpPhases[RPTnsSequenceSelect::EPhase_Intro] =
        &mpSequenceSelect->mIntro;
    mpPhases[RPTnsSequenceSelect::EPhase_IntroEnd] =
        &mpSequenceSelect->mIntroEnd;
    mpPhases[RPTnsSequenceSelect::EPhase_PhysicalStart] =
        &mpSequenceSelect->mPhysicalStart;

    // Phases of a match
    mpPhases[RPTnsSequenceVs::EPhase_Start] =
        &mpSequenceVs->mStart;
    mpPhases[RPTnsSequenceVs::EPhase_GameStart] =
        &mpSequenceVs->mGameStart;
    mpPhases[RPTnsSequenceVs::EPhase_Serve] =
        &mpSequenceVs->mServe;
    mpPhases[RPTnsSequenceVs::EPhase_Rally] =
        &mpSequenceVs->mRally;
    mpPhases[RPTnsSequenceVs::EPhase_Replay] =
        &mpSequenceVs->mReplay;
    mpPhases[RPTnsSequenceVs::EPhase_Next] =
        &mpSequenceVs->mNext;
    mpPhases[RPTnsSequenceVs::EPhase_GameSet] =
        &mpSequenceVs->mGameSet;
    mpPhases[RPTnsSequenceVs::EPhase_Result] =
        &mpSequenceVs->mResult;

    // Phases of the training games
    mpPhases[RPTnsSequenceRenzoku::EPhase_Start] =
        &mpSequenceRenzoku->mStart;
    mpPhases[RPTnsSequenceRenzoku::EPhase_GameStart] =
        &mpSequenceRenzoku->mGameStart;
    mpPhases[RPTnsSequenceRenzoku::EPhase_Play] =
        &mpSequenceRenzoku->mPlay;
    mpPhases[RPTnsSequenceRenzoku::EPhase_Result] =
        &mpSequenceRenzoku->mResult;
    mpPhases[RPTnsSequenceRenzoku::EPhase_PhysicalResult] =
        &mpSequenceRenzoku->mPhysicalResult;

    mpPhases[RPTnsSequenceNeraiuchi::EPhase_Start] =
        &mpSequenceNeraiuchi->mStart;
    mpPhases[RPTnsSequenceNeraiuchi::EPhase_GameStart] =
        &mpSequenceNeraiuchi->mGameStart;
    mpPhases[RPTnsSequenceNeraiuchi::EPhase_Play] =
        &mpSequenceNeraiuchi->mPlay;
    mpPhases[RPTnsSequenceNeraiuchi::EPhase_Result] =
        &mpSequenceNeraiuchi->mResult;
    mpPhases[RPTnsSequenceNeraiuchi::EPhase_PhysicalResult] =
        &mpSequenceNeraiuchi->mPhysicalResult;

    mpPhases[RPTnsSequenceKabeuchi::EPhase_Start] =
        &mpSequenceKabeuchi->mStart;
    mpPhases[RPTnsSequenceKabeuchi::EPhase_GameStart] =
        &mpSequenceKabeuchi->mGameStart;
    mpPhases[RPTnsSequenceKabeuchi::EPhase_Play] =
        &mpSequenceKabeuchi->mPlay;
    mpPhases[RPTnsSequenceKabeuchi::EPhase_Result] =
        &mpSequenceKabeuchi->mResult;
    mpPhases[RPTnsSequenceKabeuchi::EPhase_PhysicalResult] =
        &mpSequenceKabeuchi->mPhysicalResult;

    mpRuleMatch = new RPTnsRuleMatch();
    mpRuleRenzoku = new RPTnsRuleRenzoku();
    mpRuleNeraiuchi = new RPTnsRuleNeraiuchi();
    mpRuleKabeuchi = new RPTnsRuleKabeuchi();

    // Reset picks the rule of the game mode
    mpRules[RPTnsConfig::ERule_Vs] = mpRuleMatch;
    mpRules[RPTnsConfig::ERule_Renzoku] = mpRuleRenzoku;
    mpRules[RPTnsConfig::ERule_Neraiuchi] = mpRuleNeraiuchi;
    mpRules[RPTnsConfig::ERule_Kabeuchi] = mpRuleKabeuchi;
    mpRule = mpRuleMatch;
}

/**
 * @brief Enables the objects of the game mode and starts its first phase
 */
void RPTnsSequenceManager::Reset() {
    RPTnsConfig* pConfig = RPTnsConfig::GetInstance();
    RPTnsObjManager* pObjMgr = RPTnsMain::GetInstance()->GetObjManager();
    int phase;

    pObjMgr->ClearList();
    pObjMgr->Enable(RPTnsObjManager::EObj_Field);

    switch (pConfig->GetGameMode()) {
    case RPTnsConfig::EGameMode_Vs: {
        phase = RPTnsSequenceSelect::EPhase_PosSelect;

        if (pConfig->GetFieldType() == RPTnsConfig::EFieldType_Stadium) {
            pObjMgr->Enable(RPTnsObjManager::EObj_Audience);
        } else {
            pObjMgr->Enable(RPTnsObjManager::EObj_Net1);
            pObjMgr->Enable(RPTnsObjManager::EObj_Net2);
        }
        pObjMgr->Enable(RPTnsObjManager::EObj_Net0);
        pObjMgr->Enable(RPTnsObjManager::EObj_DemoCameraCtrl);

        // The players point at the position select with their remotes
        RP_GET_INSTANCE(RPSysCursorDrawMgr)->startDpdCheck();
        int i = RPTnsConfig::GetInstance()->GetPlayerNum() - 1;
        do {
            RP_GET_INSTANCE(RPSysCursorDrawMgr)
                ->createPlayerCursor(
                    static_cast<RPSysCursorDrawMgr::EPlayer>(i));
        } while (--i >= 0);
        break;
    }

    case RPTnsConfig::EGameMode_Renzoku:
        phase = RPTnsSequenceRenzoku::EPhase_Start;
        pObjMgr->Enable(RPTnsObjManager::EObj_Net0);
        pObjMgr->Enable(RPTnsObjManager::EObj_Net1);
        pObjMgr->Enable(RPTnsObjManager::EObj_Net2);
        break;

    case RPTnsConfig::EGameMode_Neraiuchi:
        phase = RPTnsSequenceNeraiuchi::EPhase_Start;
        pObjMgr->Enable(RPTnsObjManager::EObj_Pole);
        pObjMgr->Enable(RPTnsObjManager::EObj_Net0);
        pObjMgr->Enable(RPTnsObjManager::EObj_Net1);
        pObjMgr->Enable(RPTnsObjManager::EObj_Net2);
        break;

    case RPTnsConfig::EGameMode_Kabeuchi:
        phase = RPTnsSequenceKabeuchi::EPhase_Start;
        pObjMgr->Enable(RPTnsObjManager::EObj_Wall);
        pObjMgr->Enable(RPTnsObjManager::EObj_Target);
        break;
    }

    mNextPhase = -1;
    mPhase = phase;
    mpPhase = mpPhases[phase];
    mpCounterEnd = mCounters;

    mpRule = mpRules[pConfig->GetRule()];
    mpRule->Reset();
}

/**
 * @brief Changes the phase if needed, then updates it
 */
void RPTnsSequenceManager::Calc() {
    if (mNextPhase >= 0) {
        mPhase = mNextPhase;
        mpPhase = mpPhases[mNextPhase];
        mpCounterEnd = mCounters;
        mNextPhase = -1;
    }

    mpPhase->Calc();
}

void RPTnsSequenceManager::CalcRule() {
    mpRule->Update();
}

/**
 * @brief Tests whether the current phase still has to wait
 *
 * @details It counts down by one in each call after the first.
 *
 * @param key Unique key
 * @param value Number of calls that return TRUE, so a value of 0 never waits
 */
BOOL RPTnsSequenceManager::Wait(int key, int value) {
    Counter* pNew = mpCounterEnd;

    Counter* pCounter = pNew;
    while (--pCounter >= mCounters) {
        if (pCounter->key == key) {
            if (--pCounter->value <= 0) {
                pCounter->value = 0;
                return FALSE;
            }
            return TRUE;
        }
    }

    mpCounterEnd++;
    pNew->key = key;
    pNew->value = value;
    return value != 0;
}

/**
 * @brief Tests whether the current phase passes this key for the first time
 *
 * @param key Unique key
 */
BOOL RPTnsSequenceManager::IsFirst(int key) {
    Counter* pNew = mpCounterEnd;

    Counter* pCounter = pNew;
    while (--pCounter >= mCounters) {
        if (pCounter->key == key) {
            return FALSE;
        }
    }

    mpCounterEnd++;
    pNew->key = key;
    return TRUE;
}

/**
 * @brief Tests whether a counter is above zero. A new one starts at one
 *
 * @param key Unique key
 */
BOOL RPTnsSequenceManager::IsCounterOn(int key) {
    Counter* pNew = mpCounterEnd;

    Counter* pCounter = pNew;
    while (--pCounter >= mCounters) {
        if (pCounter->key == key) {
            return pCounter->value > 0;
        }
    }

    mpCounterEnd++;
    pNew->key = key;
    pNew->value = 1;
    return TRUE;
}

/**
 * @brief Changes the value of a counter that exists
 *
 * @param key Unique key
 * @param value New value
 */
void RPTnsSequenceManager::SetCounter(int key, int value) {
    Counter* pCounter = mpCounterEnd;
    while (--pCounter >= mCounters) {
        if (pCounter->key == key) {
            pCounter->value = value;
            return;
        }
    }
}

void RPTnsSequenceManager::SetNextPhase(int phase) {
    mNextPhase = phase;
}

/**
 * @brief Tests whether a human plays in each team. Then the screen is split
 */
BOOL RPTnsSequenceManager::IsVersus() {
    RPTnsPlayerManager* pPlayerMgr =
        RPTnsMain::GetInstance()->GetPlayerManager();

    return (pPlayerMgr->GetPlayer(0)->mCtrlKind ==
                RPTnsPlayerManager::ECtrl_Player ||
            pPlayerMgr->GetPlayer(2)->mCtrlKind ==
                RPTnsPlayerManager::ECtrl_Player) &&
           (pPlayerMgr->GetPlayer(1)->mCtrlKind ==
                RPTnsPlayerManager::ECtrl_Player ||
            pPlayerMgr->GetPlayer(3)->mCtrlKind ==
                RPTnsPlayerManager::ECtrl_Player);
}

/**
 * @brief Tests whether a player pressed A or B to skip a demo, and plays the
 * sound
 */
BOOL RPTnsSequenceManager::IsSkip() {
    int i = RPTnsConfig::GetInstance()->GetPlayerNum();
    while (--i >= 0) {
        if (EGG::CoreControllerMgr::instance()
                ->getNthController(i)
                ->downTrigger(EGG::cCORE_BUTTON_A | EGG::cCORE_BUTTON_B)) {
            RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
                "SE_TR_Common_Sports_DemoSkipButton", 1 << i);
            RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
                "SE_TR_Common_Sports_DemoSkipButton_TVSP", 0xF);
            return TRUE;
        }
    }

    return FALSE;
}

/**
 * @brief Tests whether a player pressed one of the buttons
 *
 * @param buttons Button mask
 * @param[out] pPlayer Player that pressed it (may be NULL). When several did,
 * the one with the highest number
 */
BOOL RPTnsSequenceManager::IsTrigger(u32 buttons, int* pPlayer) {
    int i = RPTnsConfig::GetInstance()->GetPlayerNum();
    while (--i >= 0) {
        if (buttons & EGG::CoreControllerMgr::instance()
                          ->getNthController(i)
                          ->getCoreStatus()
                          ->getTrigger()) {
            if (pPlayer != NULL) {
                *pPlayer = i;
            }
            return TRUE;
        }
    }

    return FALSE;
}
