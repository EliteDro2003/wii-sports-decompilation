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

static nw4r::math::VEC3 sSunPos(1200.0f, 1800.0f, 1700.0f);

RPBsbSequenceManager::RPBsbSequenceManager()
    : mStep(1.0f), mpRemotes(NULL), mpSequence(NULL), mpField(NULL), mpSun(NULL) {
    mMainState.Set(this, &RPBsbSequenceManager::EnterMain,
                   &RPBsbSequenceManager::CalcMain);
    mEndState.Set(this, &RPBsbSequenceManager::EnterEnd,
                  &RPBsbSequenceManager::CalcEnd);
}

RPBsbSequenceManager::~RPBsbSequenceManager() {}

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

void RPBsbSequenceManager::OnLoadResource() {
    mpField->LoadResource();
    mpSequence->LoadResource();

    mpSun = new RPUtlDohGraphSun(2);
    mpSun->CreateModel();
    mpSun->GetEntry(0).viewID = 2;

    // The result is not used
    nw4r::math::VEC3 normal;
    nw4r::math::VEC3 dir(1200.0f, 1800.0f, 1700.0f);
    nw4r::math::VEC3Normalize(&normal, &dir);
}

void RPBsbSequenceManager::OnReset() {
    mpField->Reset();
    mpSequence->Reset();
    mpSun->Reset();

    for (int i = 0; i < cRemoteNum; i++) {
        mpRemotes[i].Reset();
    }

    Reset();
}

BOOL RPBsbSequenceManager::OnCalculate() {
    Calc();
    return FALSE;
}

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

BOOL RPBsbSequenceManager::OnDebugDraw() {
    u8 view = RPGrpRenderer::GetCurrentViewID();

    if (view != GetConfig().mainLayoutView &&
        (view == GetConfig().mainView || view == GetConfig().subView) &&
        RPGrpRenderer::sRenderPass == RPGrpRenderer::RENDERPASS_3DOPA) {
        mpSequence->DrawSubView();
    }

    return FALSE;
}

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

void RPBsbSequenceManager::EnterEnd() {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();

    switch (pStaticMem->mMode) {
    case 2: {
        RPSysSceneCreator::GetInstance()->changeSceneAfterFade(8, false);
        break;
    }

    case 0: {
        mpSequence->StoreResult();
        RPSportsBaseScene::GetInstance()->StartTrainingResult();
        break;
    }

    case 1: {
        u32 score = mpSequence->GetPhysicalScore();
        pStaticMem->SetCurrentPhysicalScore(score);
        pStaticMem->ChangePhysicalScene();
        break;
    }
    }
}

void RPBsbSequenceManager::CalcEnd() {
    mpSequence->CalcView();
    mpField->CalcView();
    mpSun->Calc(sSunPos);
}
