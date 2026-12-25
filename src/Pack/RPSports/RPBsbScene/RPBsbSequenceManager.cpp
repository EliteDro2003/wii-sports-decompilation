#include <Pack/RPSports/RPBsbScene/RPBsbSequenceManager.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPBsbScene/RPBsbConfig.h>
#include <Pack/RPSports/RPBsbScene/RPBsbField.h>
#include <Pack/RPSports/RPBsbScene/RPBsbRemote.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSequenceHomerun.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSequenceRenzoku.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSequenceUchiwake.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSequenceVs.h>
#include <Pack/RPSports/RPSportsCommon.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPUtility/RPUtlDohGraphSun.h>

// NOTE: The name of the static variable is a guess.

static nw4r::math::VEC3 sSunPos(1200.0f, 1800.0f, 1700.0f);

RPBsbSequenceManager::RPBsbSequenceManager()
    : mStep(1.0f),
      mpRemotes(NULL),
      mpSequence(NULL),
      mpField(NULL),
      mpSun(NULL) {
    mMainState.Set(this, &RPBsbSequenceManager::EnterMain,
                   &RPBsbSequenceManager::CalcMain);
    mEndState.Set(this, &RPBsbSequenceManager::EnterEnd,
                  &RPBsbSequenceManager::CalcEnd);
}

RPBsbSequenceManager::~RPBsbSequenceManager() {}

/**
 * @brief Creates the remotes, the stadium and the sequence for the type of the
 * game
 *
 * @param pConfig Settings. They also get the remotes and the stadium.
 */
void RPBsbSequenceManager::Setup(RPBsbConfig* pConfig) {
    mpRemotes = new RPBsbRemote[cRemoteNum];

    for (int i = 0; i < cRemoteNum; i++) {
        mpRemotes[i].mChannel = RPSportsPlayerMgr::GetInstance()->GetChannel(i);
    }

    mpField = new RPBsbField();
    mpField->Create();

    pConfig->mpRemotes = mpRemotes;
    pConfig->mpField = mpField;

    switch (pConfig->mGameType) {
    case RPBsbConfig::EGameType_Vs: {
        mpSequence = new RPBsbSequenceVs();
        break;
    }

    case RPBsbConfig::EGameType_Homerun: {
        mpSequence = new RPBsbSequenceHomerun();
        break;
    }

    case RPBsbConfig::EGameType_Renzoku: {
        mpSequence = new RPBsbSequenceRenzoku();
        break;
    }

    case RPBsbConfig::EGameType_Uchiwake: {
        mpSequence = new RPBsbSequenceUchiwake();
        break;
    }

    default: {
        mpSequence = new RPBsbSequenceHomerun();
        break;
    }
    }

    mpSequence->Configure(pConfig);
    mpSequence->SetOwner(GetOwner());
}

/**
 * @brief Loads the stadium and the sequence, and creates the sun
 */
void RPBsbSequenceManager::OnLoadResource() {
    mpField->LoadResource();
    mpSequence->LoadResource();

    mpSun = new RPUtlDohGraphSun(2);
    mpSun->CreateModel();
    mpSun->GetEntry(0).viewID = 2; // Main view

    // The result is not used
    nw4r::math::VEC3 normal;
    nw4r::math::VEC3 dir(1200.0f, 1800.0f, 1700.0f);
    nw4r::math::VEC3Normalize(&normal, &dir);
}

/**
 * @brief Resets everything and goes back to the first state
 */
void RPBsbSequenceManager::OnReset() {
    mpField->Reset();
    mpSequence->Reset();
    mpSun->Reset();

    for (int i = 0; i < cRemoteNum; i++) {
        mpRemotes[i].Reset();
    }

    Reset();
}

/**
 * @brief Updates the current state
 */
BOOL RPBsbSequenceManager::OnCalculate() {
    Calc();
    return FALSE;
}

/**
 * @brief Draws the sequence and the sun
 * @details Each pass of the renderer has its own function in the sequence. They
 * run in the main and in the sub view.
 */
BOOL RPBsbSequenceManager::OnUserDraw() {
    u8 view = RPGrpRenderer::GetCurrentViewID();

    if (view == GetConfig().mainView || view == GetConfig().subView) {
        switch (RPGrpRenderer::sRenderPass) {
        case RPGrpRenderer::RENDERPASS_SYSDRAW: {
            mpSequence->SysDraw();
            break;
        }

        case RPGrpRenderer::RENDERPASS_DRAWBEFORE: {
            mpSequence->DrawBefore();
            break;
        }

        case RPGrpRenderer::RENDERPASS_DRAW: {
            // Only in the sub view: capture the picture for the screen
            if (view == GetConfig().subView) {
                mpField->Draw();
            }
            break;
        }

        case RPGrpRenderer::RENDERPASS_3DOPA: {
            mpSequence->DrawOpa();
            break;
        }

        case RPGrpRenderer::RENDERPASS_3DXLU: {
            mpSequence->DrawXlu();
            break;
        }

        case RPGrpRenderer::RENDERPASS_SV: {
            mpSequence->DrawShadow();
            break;
        }
        }
    }

    mpSun->Draw();
    return FALSE;
}

/**
 * @brief Calls DrawSubView of the sequence in the opaque pass of the main and
 * the sub view
 */
BOOL RPBsbSequenceManager::OnDebugDraw() {
    u8 view = RPGrpRenderer::GetCurrentViewID();

    if (view != GetConfig().mainLayoutView &&
        (view == GetConfig().mainView || view == GetConfig().subView) &&
        RPGrpRenderer::sRenderPass == RPGrpRenderer::RENDERPASS_3DOPA) {
        mpSequence->DrawSubView();
    }

    return FALSE;
}

/**
 * @brief Cleans up the sequence and takes this object out of the list
 */
void RPBsbSequenceManager::OnExit() {
    mpSequence->Exit();
    Remove();
}

void RPBsbSequenceManager::CalcInit() {
    SetNextState(&mMainState);
}

void RPBsbSequenceManager::EnterMain() {}

/**
 * @brief Updates the remotes of both teams
 */
static inline void CalcRemotes(RPBsbRemote*& rpRemotes) {
    for (int i = 0; i < RPBsbConfig::cTeamNum; i++) {
        rpRemotes[i].Calc();
    }
}

/**
 * @brief Updates the game and the stadium until the game is over
 */
void RPBsbSequenceManager::CalcMain() {
    f32 step = mStep;

    CalcRemotes(mpRemotes);

    BOOL isEnd = mpSequence->Update(step);
    mpField->Calc();

    if (isEnd) {
        SetNextState(&mEndState);
    }

    mpSequence->CalcView();
    mpField->CalcView();
    mpSun->Calc(sSunPos);
}

/**
 * @brief Leaves the game
 * @details A training shows its result. An event of the fitness test stores its
 * score and goes on with the test. The case for a match is never reached,
 * because RPBsbSequenceVs does not end (see there).
 */
void RPBsbSequenceManager::EnterEnd() {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();

    switch (pStaticMem->mMode) {
    case RPSportsBaseScene::EMode_Normal: {
        RPSysSceneCreator::GetInstance()->changeSceneAfterFade(
            RPSysSceneCreator::ESceneID_RPSportsPackTitleScene, false);
        break;
    }

    case RPSportsBaseScene::EMode_Training: {
        mpSequence->StoreResult();
        RPSportsBaseScene::GetInstance()->StartTrainingResult();
        break;
    }

    case RPSportsBaseScene::EMode_Physical: {
        u32 score = mpSequence->GetPhysicalScore();
        pStaticMem->SetCurrentPhysicalScore(score);
        pStaticMem->ChangePhysicalScene();
        break;
    }
    }
}

/**
 * @brief Keeps drawing the game while the scene changes
 */
void RPBsbSequenceManager::CalcEnd() {
    mpSequence->CalcView();
    mpField->CalcView();
    mpSun->Calc(sSunPos);
}
