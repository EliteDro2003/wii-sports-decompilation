#include <Pack/RPGraphics.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDrawManager.h>

#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLayoutManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

#include <egg/gfxe.h>

RPTnsDrawManager::~RPTnsDrawManager() {}

RPTnsDrawManager::RPTnsDrawManager() {
    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();
    RPGrpModelManager* pModelManager = RPGrpModelManager::GetCurrent();

    RPUtlModel::SetDefaultDrawGroup(0);

    u16 width = EGG::Screen::GetSizeXMax();
    u16 height = EGG::Screen::GetSizeYMax();
    int halfWidth = width >> 1;
    int halfHeight = height >> 1;

    mpRootScreen = new RPGrpScreen(0.0f, 0.0f, width, height, NULL,
                                   RPGrpScreen::CANVAS_LU);
    mpRootScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);

    mpViewScreens[0] =
        new RPGrpScreen(static_cast<s16>(-halfWidth), halfHeight, width, height,
                        mpRootScreen, RPGrpScreen::CANVAS_LU);
    mpViewScreens[0]->SetCanvasMode(RPGrpScreen::CANVAS_CC);

    mpViewScreens[1] = new RPGrpScreen(0.0f, halfHeight, width, height,
                                   mpRootScreen, RPGrpScreen::CANVAS_LU);
    mpViewScreens[1]->SetCanvasMode(RPGrpScreen::CANVAS_CC);

    mpWholeScreen =
        new RPGrpScreen(static_cast<s16>(-halfWidth), halfHeight, width, height,
                        mpRootScreen, RPGrpScreen::CANVAS_LU);
    mpWholeScreen->SetCanvasMode(RPGrpScreen::CANVAS_LU);

    mpLayoutScreen =
        new RPGrpScreen(static_cast<s16>(-halfWidth), halfHeight, width, height,
                        mpRootScreen, RPGrpScreen::CANVAS_LU);
    mpLayoutScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);

    pModelManager->CreateModelScene(
        0,
        RPGrpDrawPathManager::EFlag_DrawPathLightMap |
            RPGrpDrawPathManager::EFlag_DrawPathShadowTexture |
            RPGrpDrawPathManager::EFlag_DrawPathBloom |
            RPGrpDrawPathManager::EFlag_DrawPathDOF,
        2);
    pModelManager->CreateModelScene(
        1, RPGrpDrawPathManager::EFlag_DrawPathLightMap, 1);
    pModelManager->CreateModelScene(
        2, RPGrpDrawPathManager::EFlag_DrawPathLightMap, 1);

    mpCameraManagers[0] = new RPTnsCameraManager(0);
    mpCameraManagers[1] = new RPTnsCameraManager(1);

    pRenderer->CreateView3D(0, mpCameraManagers[0]->mpCamera, mpViewScreens[0]);
    pRenderer->CreateView3D(1, mpCameraManagers[1]->mpCamera, mpViewScreens[1]);
    pRenderer->CreateView3D(2, mpCameraManagers[0]->mpCamera, mpViewScreens[0]);
    pRenderer->GetView(2)->SetDrawScene(1);
    pRenderer->CreateView3D(3, mpCameraManagers[1]->mpCamera, mpViewScreens[1]);
    pRenderer->GetView(3)->SetDrawScene(2);
    pRenderer->CreateView2D(6, mpWholeScreen);
    pRenderer->CreateView2D(8, mpWholeScreen);
    pRenderer->CreateView2D(4, mpViewScreens[0]);
    pRenderer->CreateView2D(5, mpViewScreens[1]);
    pRenderer->CreateView2D(7, mpLayoutScreen);
    pRenderer->GetView(7)->SetDrawScene(0);
    pRenderer->Configure();

    mpCameraManagers[0]->mpView = pRenderer->GetView(0);
    mpCameraManagers[1]->mpView = pRenderer->GetView(1);

    mIsSplit = FALSE;
}

void RPTnsDrawManager::LoadResource() {
    RPUtlGameResourceMgr* pResourceMgr = RPUtlGameResourceMgr::instance();

    void* pFile = pResourceMgr->GetFile(
        "G3D/scene.brres", RPUtlGameResourceMgr::EArchive_GameCommon);
    RPGrpHandle handle = RPGrpModelResManager::GetCurrent()->CreateData(
        RPGrpModelResManager::Type_ResFile, pFile);

    RPGrpModelManager* pModelManager = RPGrpModelManager::GetCurrent();
    pModelManager->GetLightManager(0)->LoadScnLight(handle, "TNSScene");
    pModelManager->GetFogManager(0)->LoadScnFog(handle, "TNSScene");

    mLights[0].pLight =
        pResourceMgr->GetFile("environment/scene_Light.plight",
                              RPUtlGameResourceMgr::EArchive_GameCommon);
    mLights[0].pLightMap =
        pResourceMgr->GetFile("environment/scene_Lm.plmap",
                              RPUtlGameResourceMgr::EArchive_GameCommon);
    mLights[1].pLight =
        pResourceMgr->GetFile("environment/scene_Light_select.plight",
                              RPUtlGameResourceMgr::EArchive_GameCommon);
    mLights[1].pLightMap =
        pResourceMgr->GetFile("environment/scene_Lm_select.plmap",
                              RPUtlGameResourceMgr::EArchive_GameCommon);
    mLights[2].pLight =
        pResourceMgr->GetFile("environment/scene_Light_b.plight",
                              RPUtlGameResourceMgr::EArchive_GameCommon);
    mLights[2].pLightMap =
        pResourceMgr->GetFile("environment/scene_Lm_b.plmap",
                              RPUtlGameResourceMgr::EArchive_GameCommon);

    RPSysKokeshiManager::CreateLightTexture(0);
    RPSysKokeshiManager::GetInstance()->SetOutputAlpha(32);

    SetLight(0);
}

void RPTnsDrawManager::SetLight(int light) {
    if (light == 0 && RPTnsConfig::GetInstance()->GetFieldType() ==
                          RPTnsConfig::EFieldType_Training) {
        light = 2;
    }

    RPGrpModelManager* pModelManager = RPGrpModelManager::GetCurrent();
    RPGrpLightManager* pLightManager = pModelManager->GetLightManager(0);
    RPGrpDrawPathLightMap* pLightMap =
        pModelManager->GetDrawPathManager(0)->GetDrawPathLightMap();

    pLightManager->SetBinary(mLights[light].pLight);
    pLightMap->SetBinary(mLights[light].pLightMap);
}

void RPTnsDrawManager::LoadBloom() {
    RPUtlGameResourceMgr* pResourceMgr = RPUtlGameResourceMgr::instance();

    const char* pName = RPTnsConfig::GetInstance()->GetFieldType() ==
                                RPTnsConfig::EFieldType_Training
                            ? "environment/scene_Bloom_b.pblm"
                            : "environment/scene_Bloom.pblm";

    RPGrpDrawPathBloom* pBloom = RPGrpModelManager::GetCurrent()
                                     ->GetDrawPathManager(0)
                                     ->GetDrawPathBloom();
    pBloom->SetBinary(pResourceMgr->GetFile(
        pName, RPUtlGameResourceMgr::EArchive_GameCommon));
}

void RPTnsDrawManager::Reset() {
    mpCameraManagers[0]->Reset();
    mpCameraManagers[1]->Reset();
    DisableDof();
}

void RPTnsDrawManager::Calc() {
    mpCameraManagers[0]->Calc();
    mpCameraManagers[1]->Calc();
}

void RPTnsDrawManager::CalcView() {
    mpCameraManagers[0]->CalcView();
    mpCameraManagers[1]->CalcView();
}

void RPTnsDrawManager::SetSplit(BOOL split) {
    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();
    mIsSplit = split;

    if (split) {
        pRenderer->GetView(1)->EnableSysCalc();
        pRenderer->GetView(5)->EnableSysCalc();
        pRenderer->GetView(3)->EnableSysCalc();

        u16 width = 0.5f * EGG::Screen::GetSizeXMax();
        mpViewScreens[0]->SetWidth(width);
        mpViewScreens[1]->SetWidth(width);
    } else {
        pRenderer->GetView(1)->DisableSysCalc();
        pRenderer->GetView(5)->DisableSysCalc();
        pRenderer->GetView(3)->DisableSysCalc();

        mpViewScreens[0]->SetWidth(EGG::Screen::GetSizeXMax());
    }
}

void RPTnsDrawManager::UserDraw() {
    RPTnsMain* pMain = RPTnsMain::GetInstance();

    switch (RPGrpRenderer::GetCurrentViewID()) {
    case 0:
    case 1: {
        switch (RPGrpRenderer::GetDrawPass()) {
        case RPGrpRenderer::RENDERPASS_3DOPA: {
            pMain->GetBallManager()->DrawShadow();
            pMain->GetPlayerManager()->DrawShadow();
            pMain->GetObjManager()->Draw();
            pMain->GetBallManager()->Draw();
            pMain->GetObjManager()->DrawAfterBall();
            break;
        }

        case RPGrpRenderer::RENDERPASS_3DXLU: {
            break;
        }
        }
        break;
    }

    case 6: {
        switch (RPGrpRenderer::GetDrawPass()) {
        case RPGrpRenderer::RENDERPASS_DRAW: {
            if (mIsSplit) {
                int x = 0.5f * mpWholeScreen->GetWidth();
                int height = mpWholeScreen->GetHeight();

                mpWholeScreen->BeginDrawQuad();
                GXColor color = {0, 0, 0, 255};
                mpWholeScreen->DrawQuad(x - 1.0f, 0.0f, 1.0f + x, height,
                                       color);
                EGG::DrawGX::BeginDrawLine(EGG::DrawGX::COLORCHAN_COLOR,
                                           EGG::DrawGX::ZMODE_XLU);
            }
            break;
        }
        }
        break;
    }

    case 7: {
        switch (RPGrpRenderer::GetDrawPass()) {
        case RPGrpRenderer::RENDERPASS_DRAW2D: {
            pMain->GetLayoutManager()->UserDraw();
            pMain->GetObjManager()->DrawLayout();
            break;
        }

        case RPGrpRenderer::RENDERPASS_DRAW: {
            break;
        }

        case RPGrpRenderer::RENDERPASS_DRAWDONE: {
            return;
        }
        }
        break;
    }

    case 8: {
        break;
    }
    }
}

void RPTnsDrawManager::WorldToRatio(int view, const nw4r::math::VEC3* pPos,
                                    nw4r::math::VEC3* pOut) const {
    nw4r::math::VEC3 viewPos;
    nw4r::math::VEC3TransformCoord(
        &viewPos, &mpCameraManagers[view]->mpCamera->GetViewMtx(), pPos);
    mpViewScreens[view]->GetViewToScreen(pOut, viewPos);

    const RPGrpScreen* pScreen = mpViewScreens[view];
    f32 x;
    f32 y;
    y = pOut->y;
    x = pOut->x;
    if (pScreen->GetCanvasMode() == RPGrpScreen::CANVAS_LU) {
        pOut->x = x - pScreen->GetSize().x / 2.0f;
        pOut->y = -(y - pScreen->GetSize().y / 2.0f);
        y = pOut->y;
        pOut->x = pOut->x / (pScreen->GetSize().x / 2.0f);
        pOut->y = y / (pScreen->GetSize().y / 2.0f);
    } else if (pScreen->GetCanvasMode() == RPGrpScreen::CANVAS_CC) {
        pOut->x = x / (pScreen->GetSize().x / 2.0f);
        pOut->y = y / (pScreen->GetSize().y / 2.0f);
    }
}

BOOL RPTnsDrawManager::WorldToScreen(int view, const nw4r::math::VEC3* pPos,
                                     nw4r::math::VEC3* pOut) const {
    nw4r::math::VEC3 screenPos;
    nw4r::math::VEC3 viewPos;
    nw4r::math::VEC3TransformCoord(
        &viewPos, &mpCameraManagers[view]->mpCamera->GetViewMtx(), pPos);
    mpViewScreens[view]->GetViewToScreen(&screenPos, viewPos);

    if (!RPGrpRenderer::GetCurrent()
             ->GetView(static_cast<u8>(view))
             ->IsSysCalc()) {
        return FALSE;
    }

    const RPGrpScreen* pScreen = mpViewScreens[view];
    f32 halfWidth = 0.5f * pScreen->GetWidth();
    f32 halfHeight = 0.5f * pScreen->GetHeight();

    if (screenPos.z < 0.0f) {
        return FALSE;
    }

    if (mIsSplit) {
        if (view == 0) {
            if (screenPos.x > halfWidth) {
                return FALSE;
            }
        } else if (screenPos.x < -halfWidth) {
            return FALSE;
        }
    }

    s16 x = pScreen->GetPosition().x;
    s16 y = pScreen->GetPosition().y;
    f32 offsetX = x;
    f32 offsetY = y;
    pOut->x = screenPos.x + (offsetX + halfWidth);
    pOut->y = screenPos.y + (offsetY - halfHeight);
    pOut->z = screenPos.z;
    return TRUE;
}

void RPTnsDrawManager::AdjustAspect(const nw4r::math::VEC3* pPos,
                                   nw4r::math::VEC3* pOut) const {
    *pOut = *pPos;

    if (EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_WIDE) {
        pOut->x *= static_cast<f32>(
                       EGG::Screen::GetSizeXMax(EGG::Screen::TV_MODE_STD)) /
                   static_cast<f32>(
                       EGG::Screen::GetSizeXMax(EGG::Screen::TV_MODE_WIDE));
    }
}

void RPTnsDrawManager::EnableDof() {
    RPGrpModelManager::GetCurrent()
        ->GetDrawPathManager(0)
        ->GetDrawPathDOF()
        ->On();
}

void RPTnsDrawManager::DisableDof() {
    RPGrpModelManager::GetCurrent()
        ->GetDrawPathManager(0)
        ->GetDrawPathDOF()
        ->Off();
}
