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
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

//! Effects of EView_2D and EView_2DLeft
static const u8 DRAW_SCENE_2D = 6;
//! Effects of EView_2DRight
static const u8 DRAW_SCENE_2D_RIGHT = 7;

//! DrawPathXluSnap::cFlag_DrawLate, which is private
static const u8 XLU_SNAP_DRAW_LATE = 1 << 2;

RPBoxScene* RPBoxScene::spInstance = NULL;

/**
 * @brief Gets a file from the Boxing stage archive
 */
void* RPBoxScene::GetStageFile(const char* pName) {
    return RPSysResourceManager::GetFileFromArchive(
        RPSysResourceManager::LoadGameStageArchive("MainGame.carc"), pName,
        NULL);
}

/**
 * @brief Gets a file from the Boxing stage archive, same as GetStageFile
 */
void* RPBoxScene::GetStageFile2(const char* pName) {
    return RPSysResourceManager::GetFileFromArchive(
        RPSysResourceManager::LoadGameStageArchive("MainGame.carc"), pName,
        NULL);
}

/**
 * @brief Gets a file from the Sports common archive
 */
void* RPBoxScene::GetCommonFile(const char* pName) {
    return RPSysResourceManager::GetFileFromArchive(
        RPSysResourceManager::LoadGameCommonArchive(-1, NULL), pName, NULL);
}

/**
 * @brief Turns the draw paths on or off for the view that is drawn next
 */
void RPBoxScene::SetDrawPath(EDrawPath path) {
    RPGrpDrawPathManager* pManager =
        RPGrpModelManager::GetCurrent()->GetDrawPathManager(0);

    pManager->GetDrawPathXluSnap()->GetXluSnap()->setFlag(XLU_SNAP_DRAW_LATE);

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

/**
 * @brief Picks the draw paths of a view before it is drawn, and lets the
 * managers draw their own parts in every pass
 */
void RPBoxScene::OnUserDraw() {
    if (RPGrpRenderer::GetDrawPass() == RPGrpRenderer::RENDERPASS_SYSDRAW) {
        RPGrpModelManager::GetCurrent()->GetDrawPathManager(0);

        switch (RPGrpRenderer::GetCurrentViewID()) {
        case EView_Audience:
        case EView_HallScreen: {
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

/**
 * @brief Gets the game speed, or the speed of the replay of a knockout
 */
f32 RPBoxScene::GetFrameStep() const {
    if (mpMain->IsReplay()) {
        return mpReplay->GetSpeed();
    }

    return RPUtlDohObjMgrBase::GetFrameStep();
}

/**
 * @brief Tests whether this is an even frame, the argument is not used
 */
BOOL RPBoxScene::IsEvenFrame(u8 /* no */) const {
    return (mFrame & 1) == 0;
}

/**
 * @brief Does nothing. RPBoxMain calls it in the intro of a match and before
 * the next rounds
 */
void RPBoxScene::Stub_802CAD10() {}

/**
 * @brief Runs one frame of every manager
 */
void RPBoxScene::OnCalculate() {
    mpObjManager->ClearModels();
    mpMain->Calc();
    mpSlowManager->Calc();
    mpCameraChanger->Calc();
    mpReplay->Calc();

    getEffectCreator()->setFrameRate(GetFrameStep());

    mpObjManager->Calc();
    mpMain->VF_0x1C();
    // Moves the objects and collides them, in steps
    mpObjManager->CalcPhysics();
    // Records the frame, or puts the objects where the recorded frame had them
    mpReplay->Apply();
    mpObjManager->Entry();
    mpDirector->Calc();
    mpCameraChanger->CalcCamera();
    mpSound->Calc();
    mpMain->CalcLayout();

    // Only one 2D view draws the effects of a scene
    if (mpCameraChanger->GetSplit() == RPBoxCameraChanger::ESplit_Whole) {
        mpViews[EView_2D]->SetDrawScene(DRAW_SCENE_2D);
        mpViews[EView_2DLeft]->SetDrawScene(RPGrpRenderer::DRAW_SCENE_NONE);
        mpViews[EView_2DRight]->SetDrawScene(RPGrpRenderer::DRAW_SCENE_NONE);
    } else {
        mpViews[EView_2D]->SetDrawScene(RPGrpRenderer::DRAW_SCENE_NONE);
        mpViews[EView_2DLeft]->SetDrawScene(DRAW_SCENE_2D);
        mpViews[EView_2DRight]->SetDrawScene(DRAW_SCENE_2D_RIGHT);
    }

    if (mpMain->mState.GetState() == 0) {
        mFlags |= EFlag_Title;
    } else {
        mFlags &= ~EFlag_Title;
    }

    // The big screen gets a new picture in every second frame
    bool isCapture = false;
    if (!(mFlags & EFlag_Training) && mFrame % 2 == 1 &&
        mpObjManager->GetField()->IsDrawCapture()) {
        isCapture = true;
    }

    if (isCapture) {
        mpViews[EView_HallScreen]->EnableSysCalc();
    } else {
        mpViews[EView_HallScreen]->DisableSysCalc();
    }

    mFrame++;
    unk108++;
}

/**
 * @brief Places the halves of the split screen and resets every manager
 */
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

/**
 * @brief Loads the effects, the sounds, the layouts and the objects
 */
void RPBoxScene::OnLoadResource() {
    void* pEffect = GetCommonFile("Effect/sports_boxing.breff");
    void* pTexture = GetCommonFile("Effect/sports_boxing.breft");

    getEffectCreator()->setEffectResource(pEffect, pTexture);
    getEffectCreator()->createSlowSystem();

    mpSound->LoadResource();
    mpMain->LoadResource();
    mpObjManager->LoadResource();
}

/**
 * @brief Creates the views and their screens
 * @details The first two views draw textures, so their screens have a fixed
 * size. OnReset places the halves.
 */
void RPBoxScene::CreateView() {
    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();

    for (int i = 0; i < EView_Max; i++) {
        RPGrpScreen* pScreen = new RPGrpScreen();
        mpScreens[i] = pScreen;

        pScreen->SetNearZ(1.0f);
        pScreen->SetFarZ(10000.0f);

        switch (i) {
        case EView_Audience: {
            pScreen->SetPosSize(0.0f, 0.0f, 512.0f, 256.0f);
            pScreen->SetCanvasMode(EGG::Screen::CANVAS_CC);
            pScreen->SetNearZ(0.0f);
            pScreen->SetVpSizeAbsolute();
            break;
        }

        case EView_HallScreen: {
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

    mpViews[EView_Audience]->SetProjType(RPGrpView::EProjType_Ortho);
    mpViews[EView_Audience]->DisableSysDraw();
    mpViews[EView_HallScreen]->DisableDrawEffect();
}

/**
 * @brief Ends the objects, the layouts and the sounds
 */
void RPBoxScene::OnExit() {
    mpObjManager->Exit();
    mpMain->Exit();
    mpSound->Exit();
    spInstance = NULL;
}

/**
 * @brief Creates the model scene, the views and the managers
 */
void RPBoxScene::OnConfigure() {
    spInstance = this;

    RPGrpModelManager::GetCurrent()->CreateModelScene(
        0,
        RPGrpDrawPathManager::EFlag_DrawPathLightMap |
            RPGrpDrawPathManager::EFlag_DrawPathShadowTexture |
            RPGrpDrawPathManager::EFlag_DrawPathXluSnap |
            RPGrpDrawPathManager::EFlag_DrawPathBloom |
            RPGrpDrawPathManager::EFlag_DrawPathDOF,
        3);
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
