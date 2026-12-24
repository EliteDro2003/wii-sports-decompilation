#include <Pack/RPGraphics.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraChanger.h>
#include <Pack/RPSports/RPBoxScene/RPBoxDirector.h>
#include <Pack/RPSports/RPBoxScene/RPBoxField.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMain.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxReplay.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSlowManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSound.h>
#include <Pack/RPSports/RPSportsCommon.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

RPBoxScene* RPBoxScene::spInstance = NULL;

void* RPBoxScene::GetStageFile(const char* pName) {
    return RPSysResourceManager::GetFileFromArchive(
        RPSysResourceManager::LoadGameStageArchive("MainGame.carc"), pName,
        NULL);
}

void* RPBoxScene::GetStageFile2(const char* pName) {
    return RPSysResourceManager::GetFileFromArchive(
        RPSysResourceManager::LoadGameStageArchive("MainGame.carc"), pName,
        NULL);
}

void* RPBoxScene::GetCommonFile(const char* pName) {
    return RPSysResourceManager::GetFileFromArchive(
        RPSysResourceManager::LoadGameCommonArchive(-1, NULL), pName, NULL);
}

void RPBoxScene::SetDrawPath(EDrawPath path) {
    RPGrpDrawPathManager* pManager =
        RPGrpModelManager::GetCurrent()->GetDrawPathManager(0);

    pManager->GetDrawPathXluSnap()->GetXluSnap()->setFlag(4);

    switch (path) {
    case EDrawPath_Normal: {
        pManager->GetDrawPathShadowTexture()->On();

        if (mIsXluSnap == TRUE) {
            pManager->GetDrawPathXluSnap()->On();
        } else {
            pManager->GetDrawPathXluSnap()->Off();
        }

        pManager->GetDrawPathBloom()->On();

        if (mpReplay->IsPlay()) {
            pManager->GetDrawPathDOF()->On();
        } else {
            pManager->GetDrawPathDOF()->Off();
        }
        break;
    }

    case EDrawPath_Training: {
        pManager->GetDrawPathShadowTexture()->On();

        if (mIsXluSnap == TRUE) {
            pManager->GetDrawPathXluSnap()->On();
        } else {
            pManager->GetDrawPathXluSnap()->Off();
        }

        pManager->GetDrawPathBloom()->On();
        pManager->GetDrawPathDOF()->Off();
        break;
    }

    case EDrawPath_Off: {
        pManager->GetDrawPathShadowTexture()->Off();
        pManager->GetDrawPathXluSnap()->Off();
        pManager->GetDrawPathBloom()->Off();
        pManager->GetDrawPathDOF()->Off();
        break;
    }

    case EDrawPath_Title: {
        pManager->GetDrawPathShadowTexture()->On();
        pManager->GetDrawPathXluSnap()->Off();
        pManager->GetDrawPathBloom()->On();
        pManager->GetDrawPathDOF()->Off();
        break;
    }
    }
}

void RPBoxScene::OnUserDraw() {
    if (RPGrpRenderer::GetDrawPass() == RPGrpRenderer::RENDERPASS_SYSDRAW) {
        RPGrpModelManager::GetCurrent()->GetDrawPathManager(0);

        switch (RPGrpRenderer::GetCurrentViewID()) {
        case EView_0:
        case EView_1: {
            SetDrawPath(EDrawPath_Off);
            break;
        }

        case EView_Main:
        case EView_Left:
        case EView_Right: {
            if (mFlags & EFlag_Training) {
                SetDrawPath(EDrawPath_Training);
            } else if (mFlags & EFlag_Title) {
                SetDrawPath(EDrawPath_Title);
            } else {
                SetDrawPath(EDrawPath_Normal);
            }
            break;
        }
        }
    }

    mpObjManager->Draw();
    mpMain->UserDraw();
    mpCameraChanger->UserDraw();
}

f32 RPBoxScene::GetFrameStep() const {
    if (mpMain->IsReplay()) {
        return mpReplay->GetSpeed();
    }

    return RP_DEBUG_STUB_7::GetFrameStep();
}

BOOL RPBoxScene::IsEvenFrame(u8 /* no */) const {
    return (mFrame & 1) == 0;
}

void RPBoxScene::Stub_802CAD10() {}

void RPBoxScene::OnCalculate() {
    mpObjManager->ClearModels();
    mpMain->Calc();
    mpSlowManager->Calc();
    mpCameraChanger->Calc();
    mpReplay->Calc();

    getEffectCreator()->setFrameRate(GetFrameStep());

    mpObjManager->Calc();
    mpMain->VF_0x1C();
    mpObjManager->CalcPhysics();
    mpReplay->Apply();
    mpObjManager->Entry();
    mpDirector->Calc();
    mpCameraChanger->CalcCamera();
    mpSound->Calc();
    mpMain->CalcLayout();

    if (mpCameraChanger->GetSplit() == RPBoxCameraChanger::ESplit_Whole) {
        mpViews[EView_2D]->SetDrawScene(6);
        mpViews[EView_2DLeft]->SetDrawScene(RPGrpRenderer::DRAW_SCENE_NONE);
        mpViews[EView_2DRight]->SetDrawScene(RPGrpRenderer::DRAW_SCENE_NONE);
    } else {
        mpViews[EView_2D]->SetDrawScene(RPGrpRenderer::DRAW_SCENE_NONE);
        mpViews[EView_2DLeft]->SetDrawScene(6);
        mpViews[EView_2DRight]->SetDrawScene(7);
    }

    if (mpMain->mState.GetState() == 0) {
        mFlags |= EFlag_Title;
    } else {
        mFlags &= ~EFlag_Title;
    }

    bool isCapture = false;
    if (!(mFlags & EFlag_Training) && mFrame % 2 == 1 &&
        mpObjManager->GetField()->IsDrawCapture()) {
        isCapture = true;
    }

    if (isCapture) {
        mpViews[EView_1]->EnableSysCalc();
    } else {
        mpViews[EView_1]->DisableSysCalc();
    }

    mFrame++;
    unk108++;
}

void RPBoxScene::OnReset() {
    RPGrpDrawPathManager* pManager =
        RPGrpModelManager::GetCurrent()->GetDrawPathManager(0);

    pManager->GetDrawPathXluSnap()->SetAlpha(255);
    pManager->GetDrawPathShadowTexture()->Reset();

    for (int i = 0; i < EView_Max; i++) {
        RPGrpScreen* pScreen = mpScreens[i];

        switch (i) {
        case EView_Left:
        case EView_2DLeft: {
            pScreen->SetPosSize(
                0.0f, 0.0f, static_cast<u16>(EGG::Screen::GetSizeXMax() / 2),
                EGG::Screen::GetSizeYMax());
            pScreen->SetCanvasMode(EGG::Screen::CANVAS_CC);
            break;
        }

        case EView_Right:
        case EView_2DRight: {
            pScreen->SetPosSize(
                static_cast<s16>(EGG::Screen::GetSizeXMax() / 2), 0.0f,
                static_cast<u16>(EGG::Screen::GetSizeXMax() / 2),
                EGG::Screen::GetSizeYMax());
            pScreen->SetCanvasMode(EGG::Screen::CANVAS_CC);
            break;
        }
        }
    }

    mpSound->Reset();
    mpSlowManager->Reset();
    mpMain->Reset();
    mpObjManager->Reset();
    mpCameraChanger->Reset();
    mpReplay->Reset();
    mpDirector->Reset();

    mFlags &= ~EFlag_Training;
    if (mpMain->GetMode() == RPBoxMain::EMode_Mitt ||
        mpMain->GetMode() == RPBoxMain::EMode_Ball ||
        mpMain->GetMode() == RPBoxMain::EMode_Sandbag) {
        mFlags |= EFlag_Training;
    }

    mFrame = 0;
    unk108 = 0;
}

void RPBoxScene::OnLoadResource() {
    void* pEffect = GetCommonFile("Effect/sports_boxing.breff");
    void* pTexture = GetCommonFile("Effect/sports_boxing.breft");

    getEffectCreator()->setEffectResource(pEffect, pTexture);
    getEffectCreator()->createSlowSystem();

    mpSound->LoadResource();
    mpMain->LoadResource();
    mpObjManager->LoadResource();
}

void RPBoxScene::CreateView() {
    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();

    for (int i = 0; i < EView_Max; i++) {
        RPGrpScreen* pScreen = new RPGrpScreen();
        mpScreens[i] = pScreen;

        pScreen->SetNearZ(1.0f);
        pScreen->SetFarZ(10000.0f);

        switch (i) {
        case EView_0: {
            pScreen->SetPosSize(0.0f, 0.0f, 512.0f, 256.0f);
            pScreen->SetCanvasMode(EGG::Screen::CANVAS_CC);
            pScreen->SetNearZ(0.0f);
            pScreen->SetVpSizeAbsolute();
            break;
        }

        case EView_1: {
            pScreen->SetPosSize(0.0f, 0.0f, 128.0f, 64.0f);
            pScreen->SetCanvasMode(EGG::Screen::CANVAS_CC);
            pScreen->SetVpSizeAbsolute();
            break;
        }

        default: {
            pScreen->SetPosSize(0.0f, 0.0f, EGG::Screen::GetSizeXMax(),
                                EGG::Screen::GetSizeYMax());
            pScreen->SetCanvasMode(EGG::Screen::CANVAS_CC);
            break;
        }
        }
    }

    for (int i = 0; i < EView_2DLeft; i++) {
        pRenderer->CreateView3D(i, NULL, mpScreens[i]);
    }

    pRenderer->CreateView2D(EView_2DLeft, mpScreens[EView_2DLeft]);
    pRenderer->CreateView2D(EView_2DRight, mpScreens[EView_2DRight]);
    pRenderer->CreateView2D(EView_2D, mpScreens[EView_2D]);
    pRenderer->Configure();

    for (int i = 0; i < EView_Max; i++) {
        mpViews[i] = pRenderer->GetView(i);
    }

    for (int i = 0; i < EView_2DLeft; i++) {
        mpViews[i]->SetDrawScene(0);
        mpViews[i]->EnableCaptureEfb();
    }

    mpViews[EView_0]->SetProjType(RPGrpView::EProjType_Ortho);
    mpViews[EView_0]->DisableSysDraw();
    mpViews[EView_1]->DisableDrawEffect();
}

void RPBoxScene::OnExit() {
    mpObjManager->Exit();
    mpMain->Exit();
    mpSound->Exit();
    spInstance = NULL;
}

void RPBoxScene::OnConfigure() {
    spInstance = this;

    RPGrpModelManager::GetCurrent()->CreateModelScene(0, 0x67, 3);
    RPSysKokeshiManager::CreateLightTexture(0);
    RP_GET_INSTANCE(RPSysKokeshiManager)->SetOutputAlpha(50);

    CreateView();

    RPGrpModelManager::GetCurrent()->GetDrawPathManager(0);

    mpMain = new RPBoxMain();
    mpMain->Configure();

    mpObjManager = new RPBoxObjManager();
    mpObjManager->Create();

    mpCameraChanger = new RPBoxCameraChanger();
    mpSlowManager = new RPBoxSlowManager();
    mpSound = new RPBoxSound();
    mpReplay = new RPBoxReplay();
    mpDirector = new RPBoxDirector();

    mFlags = EFlag_0;
    unkF8 = 0;
    mIsXluSnap = TRUE;
}

RPBoxScene::~RPBoxScene() {}
