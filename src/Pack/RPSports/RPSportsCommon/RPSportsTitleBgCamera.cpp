#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytTitle.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPackTitleScene/RPSportsPackTitleScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsTitleBgCamera.h>
#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RPUtlModel.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

// MWCC emits this file's functions in reverse source order, so the
// definitions run from the highest address down.


RPSportsTitleBgCamera::~RPSportsTitleBgCamera() {}

RPSportsTitleBgCamera::RPSportsTitleBgCamera() {
    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();
    RPGrpModelManager* pModelMgr = RPGrpModelManager::GetCurrent();

    RPUtlModel::SetDefaultDrawGroup(0);

    u16 width = RPGrpScreen::GetSizeXMax();
    u16 height = RPGrpScreen::GetSizeYMax();
    int halfW = width >> 1;
    int halfH = height >> 1;

    RPGrpScreen* pRoot = new RPGrpScreen(0.0f, 0.0f, width, height);
    pRoot->SetCanvasMode(RPGrpScreen::CANVAS_CC);

    RPGrpScreen* pLayoutScreen =
        new RPGrpScreen(static_cast<s16>(-halfW), halfH, width, height, pRoot);
    pLayoutScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);

    mpScreen = new RPGrpScreen(static_cast<s16>(-halfW), halfH, width, height, pRoot);
    mpScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);

    pModelMgr->CreateModelScene(0, 0, 1);

    mpCamera = new RPGrpCamera();
    mpCamera->SetCameraType(RPGrpCamera::ECameraType_Direct);

    pRenderer->CreateView3D(0, mpCamera, mpScreen);
    pRenderer->GetView(0)->SetProjType(RPGrpView::EProjType_Ortho);

    pRenderer->CreateView2D(1, pLayoutScreen);
    pRenderer->Configure();

    RPGrpModelResManager::GetCurrent()->CreateResourceList(128);
}

void RPSportsTitleBgCamera::Reset() {}

void RPSportsTitleBgCamera::Calc() {
    nw4r::math::VEC3 pos = RPUtlDirMath::VEC3_ZERO;
    RPUtlDir dir = RPUtlDirMath::DIR_IDENTITY;
    pos.z = 100.0f;

    nw4r::math::MTX34 mtx;
    RPUtlDirMath::MakeMtx(&mtx, pos, dir);
    mpCamera->SetDirectWorldMtx(mtx);
    mpCamera->CalcMatrix();

    f32 scale = 45.6f / mpScreen->GetHeight();
    mpScreen->SetScale(nw4r::math::VEC3(scale, scale, scale));
}

void RPSportsTitleBgCamera::Draw() {
    switch (RPGrpRenderer::GetCurrentViewID()) {
    case 0: {
        break;
    }

    case 1: {
        if (RPGrpRenderer::GetDrawPass() == RPGrpRenderer::RENDERPASS_DRAW2D) {
            RPSportsPackTitleScene::instance()->GetLytTitle()->Draw();
        }
        break;
    }
    }
}
