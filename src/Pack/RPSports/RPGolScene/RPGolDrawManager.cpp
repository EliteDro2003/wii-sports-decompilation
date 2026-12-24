#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPGraphics/RPGrpModelMisc.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSingleton.h>
#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraManager.h>
#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolLayoutManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMain.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>

#include <egg/gfxe.h>

// NOTE: All names in this file are guesses.

//! Renderer views. The renderer draws them in the order of their numbers
enum EView {
    //! Course, player and ball
    EView_Main = 0,
    //! Map of the hole
    EView_Map = 5,
    //! Power gauge
    EView_Gauge = 1,
    //! Arrow of the wind
    EView_Small = 4,
    //! 2D, use unknown
    EView_Layout0 = 2,
    //! 2D, the layouts and their effects
    EView_Layout1 = 3,
    //! 2D, the parts of the layouts that lie over the map
    EView_Layout2 = 6,
};

//! Model scenes, each for one view
enum EScene {
    EScene_Main = 0,
    EScene_Map = 1,
    EScene_Gauge = 2,
    EScene_Small = 3,
    //! Effects of the layouts
    EScene_Layout = 4,
};

enum {
    //! Size of the map, in pixels
    MAP_WIDTH = 194,
    MAP_HEIGHT = 250,

    //! First size of the small view with the wind, in pixels
    SMALL_WIDTH = 80,
    SMALL_HEIGHT = 64,

    //! Change of the alpha per frame
    ALPHA_STEP = 4,
};

//! Color of the shadow volumes (the shadows of the balls)
static const GXColor sShadowVolumeColor = {0, 0, 32, 64};

//! Archive path of the common model settings
static const char* sModelMiscFile = "Environment/scene_ModelMisc.pmmisc";

const u8 RPGolDrawManager::OPA_FIELD = 0;
const u8 RPGolDrawManager::OPA_TREE = 1;
const u8 RPGolDrawManager::OPA_BALLOON = 2;
const u8 RPGolDrawManager::OPA_DEFAULT = 6;

const u8 RPGolDrawManager::XLU_TARGET_WATER = 0;
const u8 RPGolDrawManager::XLU_TARGET = 1;
const u8 RPGolDrawManager::XLU_SKY = 2;
const u8 RPGolDrawManager::XLU_DEFAULT = 3;
const u8 RPGolDrawManager::XLU_TARGET_WAVE = 4;
const u8 RPGolDrawManager::XLU_PIN = 12;

RP_SINGLETON_IMPL(RPGolDrawManager);

/**
 * @brief Creates the screens, the model scenes and the views
 */
RPGolDrawManager::RPGolDrawManager() {
    CreateScreen();

    RPGrpModelManager* pManager = RPGrpModelManager::GetCurrent();
    pManager->CreateModelScene(
        EScene_Main,
        RPGrpDrawPathManager::EFlag_DrawPathLightMap |
            RPGrpDrawPathManager::EFlag_DrawPathShadowTexture |
            RPGrpDrawPathManager::EFlag_DrawPathXluSnap |
            RPGrpDrawPathManager::EFlag_DrawPathSV |
            RPGrpDrawPathManager::EFlag_DrawPathBloom,
        1);
    pManager->CreateModelScene(EScene_Layout, 0, 1);
    pManager->CreateModelScene(EScene_Map, 0, 1);
    pManager->CreateModelScene(EScene_Gauge, 0, 1);
    pManager->CreateModelScene(EScene_Small, 0, 1);

    CreateView();

    mTargetAlpha = mAlpha = 255;
    mAlphaInit = true;
}

RPGolDrawManager::~RPGolDrawManager() {}

/**
 * @brief Sets up the shadow volumes and the light on the Miis
 */
void RPGolDrawManager::LoadResource() {
    RPGrpModelManager::GetCurrent()
        ->GetDrawPathManager(EScene_Main)
        ->GetDrawPathSV()
        ->SetColor(sShadowVolumeColor);

    RPSysKokeshiManager::GetInstance()->SetOutputAlpha(64);
    RPSysKokeshiManager::CreateLightTexture(EScene_Main);
}

/**
 * @brief Loads the common model settings from the archive
 */
void RPGolDrawManager::LoadModelMisc() {
    RPGrpModelManager::GetCurrent()->GetModelMisc()->SetBinary(
        RPGolResourceManager::hasFile(
            sModelMiscFile,
            RPGolResourceManager::EArchive_GameCommon));
}

/**
 * @brief Creates the screens of the views
 *
 * They are children of one root screen, whose origin is the center of the
 * picture. PlaceMap() and PlaceSmall() move two of them later.
 */
void RPGolDrawManager::CreateScreen() {
    u16 width = EGG::Screen::GetSizeXMax();
    u16 height = EGG::Screen::GetSizeYMax();
    u32 halfWidth = width / 2;
    u32 halfHeight = height / 2;

    RPGrpScreen* pRoot = new RPGrpScreen(0.0f, 0.0f, width, height, NULL,
                                         RPGrpScreen::CANVAS_LU);
    pRoot->SetCanvasMode(RPGrpScreen::CANVAS_CC);

    f32 pos = 0.0f;
    u16 mapWidth = MAP_WIDTH;
    u16 mapHeight = MAP_HEIGHT;
    u16 smallWidth = SMALL_WIDTH;
    u16 smallHeight = SMALL_HEIGHT;

    mpBaseScreen = new RPGrpScreen(static_cast<s16>(-halfWidth),
                                   static_cast<s16>(halfHeight), width, height,
                                   pRoot, RPGrpScreen::CANVAS_LU);
    mpMainScreen = new RPGrpScreen(static_cast<s16>(-halfWidth),
                                   static_cast<s16>(halfHeight), width, height,
                                   pRoot, RPGrpScreen::CANVAS_LU);
    mpMapScreen =
        new RPGrpScreen(static_cast<s16>(pos), static_cast<s16>(pos), mapWidth,
                        mapHeight, pRoot, RPGrpScreen::CANVAS_LU);
    mpGaugeScreen = new RPGrpScreen(static_cast<s16>(-halfWidth),
                                    static_cast<s16>(halfHeight), width, height,
                                    pRoot, RPGrpScreen::CANVAS_LU);
    mpSmallScreen =
        new RPGrpScreen(static_cast<s16>(pos), static_cast<s16>(pos),
                        smallWidth, smallHeight, pRoot, RPGrpScreen::CANVAS_LU);

    mpBaseScreen->SetCanvasMode(RPGrpScreen::CANVAS_LU);
    mpMainScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    mpMapScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    mpGaugeScreen->SetCanvasMode(RPGrpScreen::CANVAS_LU);
    mpSmallScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
}

/**
 * @brief Creates the views, and connects them to the screens and the scenes
 *
 * The cameras are attached later (RPGolCameraManager).
 */
void RPGolDrawManager::CreateView() {
    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();

    pRenderer->CreateView3D(EView_Main, NULL, mpMainScreen);
    mpMainScreen->SetNearZ(0.1f);

    pRenderer->CreateView3D(EView_Map, NULL, mpMapScreen);
    pRenderer->GetView(EView_Map)->SetProjType(RPGrpView::EProjType_Ortho);
    pRenderer->GetView(EView_Map)->SetDrawScene(EScene_Map);

    pRenderer->CreateView3D(EView_Gauge, NULL, mpGaugeScreen);
    pRenderer->GetView(EView_Gauge)->SetProjType(RPGrpView::EProjType_Ortho);
    pRenderer->GetView(EView_Gauge)->EnableFillBufferTexture();
    pRenderer->GetView(EView_Gauge)->SetDrawScene(EScene_Gauge);

    pRenderer->CreateView3D(EView_Small, NULL, mpSmallScreen);
    pRenderer->GetView(EView_Small)->SetDrawScene(EScene_Small);

    pRenderer->CreateView2D(EView_Layout0, mpBaseScreen);
    pRenderer->CreateView2D(EView_Layout1, mpMainScreen);
    pRenderer->CreateView2D(EView_Layout2, mpMainScreen);
    pRenderer->GetView(EView_Layout1)->SetDrawScene(EScene_Layout);

    pRenderer->Configure();
}

/**
 * @brief Fades the player and the trees to the lowest limit of this frame
 *
 * After ResetAlpha(), the alpha jumps there at once. It does not fade while the
 * game is stopped.
 */
void RPGolDrawManager::Calc() {
    if (!mAlphaInit) {
        mAlpha = mTargetAlpha;
        mAlphaInit = true;
    } else if (!RPGolMain::GetInstance()->IsStop()) {
        int target = mTargetAlpha;
        int alpha = mAlpha;
        if (target > alpha) {
            alpha += ALPHA_STEP;
            if (alpha > target) {
                alpha = target;
            }
            mAlpha = alpha;
        } else {
            alpha -= ALPHA_STEP;
            if (alpha < target) {
                alpha = target;
            }
            mAlpha = alpha;
        }
    }

    u8 alpha = mAlpha;
    RPGrpModelManager::GetCurrent()
        ->GetDrawPathManager(EScene_Main)
        ->GetDrawPathXluSnap()
        ->SetAlpha(alpha);

    mTargetAlpha = 255;
}

void RPGolDrawManager::SetCamera(const RPGolCameraBase* pCamera) {
    RPGrpRenderer::GetCurrent()->GetView(EView_Main)->AttachCamera(
        pCamera->GetCamera());
}

void RPGolDrawManager::SetMapCamera(const RPGolCameraBase* pCamera) {
    RPGrpRenderer::GetCurrent()->GetView(EView_Map)->AttachCamera(
        pCamera->GetCamera());
}

void RPGolDrawManager::SetGaugeCamera(const RPGolCameraBase* pCamera) {
    RPGrpRenderer::GetCurrent()->GetView(EView_Gauge)->AttachCamera(
        pCamera->GetCamera());
}

void RPGolDrawManager::SetSmallCamera(const RPGolCameraBase* pCamera) {
    RPGrpRenderer::GetCurrent()->GetView(EView_Small)->AttachCamera(
        pCamera->GetCamera());
}

/**
 * @brief Copies the field of view of a camera to the main view
 */
void RPGolDrawManager::SetFovy(RPGolCameraBase* pCamera) {
    RPGrpRenderer::GetCurrent()->GetView(EView_Main)->GetScreen()->SetFovy(
        pCamera->GetFovy());
}

/**
 * @brief Copies the field of view of a camera to the view of the wind
 */
void RPGolDrawManager::SetSmallFovy(RPGolCameraBase* pCamera) {
    RPGrpRenderer::GetCurrent()->GetView(EView_Small)->GetScreen()->SetFovy(
        pCamera->GetFovy());
}

// MATCH: The same test as RPGolDrawManager::IsHideMap. UserDraw needs the form
// with one result variable, IsHideMap the form with an early return.
/**
 * @brief Tests whether the map and the wind are hidden in this mode
 */
static inline BOOL IsHideMapView() {
    BOOL hide;
    if (RPGolConfig::IsDebugMode()) {
        hide = TRUE;
    } else {
        hide = FALSE;
        if (RPGolConfig::GetInstance()->GetMode() == RPGolConfig::EMode_1 &&
            RPGolCameraManager::GetInstance()->IsDemo()) {
            hide = TRUE;
        }
    }
    return hide;
}

/**
 * @brief Draws the parts of golf that are not models
 *
 * This runs for each view and each pass of the renderer. The parts are the
 * shadows of the balls, the lines of the pin and of the shot, and the sun.
 */
void RPGolDrawManager::UserDraw() {
    RP_GET_INSTANCE(RPSysTextWriter)->SetDrawFlag(0);
    RPGolFieldManager::GetInstance()->DrawSun();

    switch (RPGrpRenderer::GetCurrentViewID()) {
    case EView_Main: {
        switch (RPGrpRenderer::GetDrawPass()) {
        case RPGrpRenderer::RENDERPASS_SV: {
            EGG::DrawGX::BeginDrawShadowVolume(1);
            RPGolBallManager::GetInstance()->DrawShadow();
            break;
        }

        case RPGrpRenderer::RENDERPASS_3DOPA: {
            RPGolFieldManager::GetInstance()->DrawOpa();
            RPGolPlayerManager::GetInstance()->DrawOpa();
            break;
        }
        }
        break;
    }

    case EView_Gauge: {
        break;
    }

    case EView_Map: {
        if (IsHideMapView()) {
            break;
        }

        switch (RPGrpRenderer::GetDrawPass()) {
        case RPGrpRenderer::RENDERPASS_DRAWBEFORE: {
            RPGolFieldManager::GetInstance()->DrawMap();
            break;
        }
        }
        break;
    }

    case EView_Small: {
        if (IsHideMapView()) {
            break;
        }

        switch (RPGrpRenderer::GetDrawPass()) {
        case RPGrpRenderer::RENDERPASS_DRAWBEFORE: {
            RPGolFieldManager::GetInstance()->DrawSmall();
            break;
        }
        }
        break;
    }

    case EView_Layout1: {
        break;
    }
    }
}

void RPGolDrawManager::SetShadowTexture(int idx, RPGrpShadowTexture* pTexture) {
    RPGrpModelManager::GetCurrent()
        ->GetModelScene(EScene_Main)
        ->GetDrawPathManager()
        ->GetDrawPathShadowTexture()
        ->SetTexture(static_cast<u8>(idx), pTexture);
}

/**
 * @brief Gets the scale at which an area fits into the map
 *
 * @param width Width of the area
 * @param height Height of the area
 * @param scale Factor for both sizes
 * @param min Smallest result
 */
f32 RPGolDrawManager::CalcMapScale(f32 width, f32 height, f32 scale,
                                   f32 min) {
    f32 scaleX = nw4r::ut::Max(width * scale / mpMapScreen->GetWidth(), min);
    f32 scaleY = nw4r::ut::Max(height * scale / mpMapScreen->GetHeight(), min);
    return scaleX > scaleY ? scaleX : scaleY;
}

void RPGolDrawManager::SetMapScale(f32 scale) {
    mpMapScreen->SetScale(nw4r::math::VEC3(scale, scale, scale));
}

/**
 * @brief Tests whether the map and the wind are hidden in this mode
 *
 * This is the case in debug mode, and during the demo of EMode_1.
 */
BOOL RPGolDrawManager::IsHideMap() const {
    if (RPGolConfig::IsDebugMode()) {
        return TRUE;
    }
    return (RPGolConfig::GetInstance()->GetMode() == RPGolConfig::EMode_1 &&
            RPGolCameraManager::GetInstance()->IsDemo())
               ? true
               : false;
}

/**
 * @brief Makes the next Calc() set the alpha without a fade
 */
void RPGolDrawManager::ResetAlpha() {
    mAlphaInit = false;
}

/**
 * @brief Creates the golf layouts
 *
 * RPGolMain calls this before the instance exists. It does not use any member.
 */
void RPGolDrawManager::CreateLayout() {
    RPGolLayoutManager::GetInstance()->Create(EView_Layout1, 3, 0, 0,
                                               EView_Layout2, EScene_Layout);
}

/**
 * @brief Moves the map to the center of its pane in the layout
 */
void RPGolDrawManager::PlaceMap() {
    RPGolLayoutManager* pManager = RPGolLayoutManager::GetInstance();
    int width = MAP_WIDTH;
    int height = MAP_HEIGHT;

    mpMapScreen->SetPositionX(
        static_cast<s16>(pManager->GetMapPos().x - width / 2));
    mpMapScreen->SetPositionY(
        static_cast<s16>(pManager->GetMapPos().y + height / 2));
    mpMapScreen->SetWidth(width);
    mpMapScreen->SetHeight(height);
}

/**
 * @brief Moves the wind to the center of its pane in the layout
 *
 * The size follows the pane too.
 */
void RPGolDrawManager::PlaceSmall() {
    RPGolLayoutManager* pManager = RPGolLayoutManager::GetInstance();
    int width = pManager->GetSmallWidth();
    int height = pManager->GetSmallHeight();

    mpSmallScreen->SetPositionX(
        static_cast<s16>(pManager->GetSmallPos().x - width / 2));
    mpSmallScreen->SetPositionY(
        static_cast<s16>(pManager->GetSmallPos().y + height / 2));
    mpSmallScreen->SetWidth(width);
    mpSmallScreen->SetHeight(height);
}
