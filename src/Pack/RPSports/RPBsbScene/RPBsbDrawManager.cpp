#include <Pack/RPGraphics.h>
#include <Pack/RPGraphics/RPGrpModelMisc.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBsbScene/RPBsbDrawManager.h>
#include <Pack/RPUtility/RPUtlResourceManager.h>

#include <egg/gfxe.h>

static GXColor SHADOW_COLOR = {0, 0, 30, 64};

static const char* LIGHT_NAME = "environment/scene_Light.plight";
static const char* LIGHT_MAP_NAME = "environment/scene_Lm.plmap";
static const char* BLOOM_NAME = "environment/scene_Bloom.pblm";
static const char* MODEL_MISC_NAME = "environment/scene_ModelMisc.pmmisc";
static const char* SCENE_NAME = "Environment/G3D/scene.brres";

//! Length of the slides (frames)
static f32 SLIDE_OUT_FRAMES = 20.0f;
static f32 SLIDE_IN_FRAMES = 20.0f;

//! Renderer views. They are drawn in the order of their numbers.
enum {
    EView_Sub = 0,
    EView_Main = 2,
    EView_Layout0 = 3, //!< 2D over the main view
    EView_Text = 4,    //!< For 3D texts, off until RPSportsWipeText3D needs it
    EView_Layout1 = 1, //!< 2D over the sub view, always off
    EView_Layout2 = 5  //!< Layouts and fades over everything
};

RP_SINGLETON_IMPL(RPBsbDrawManager);

RPBsbDrawManager::RPBsbDrawManager()
    : unkA0(0), mTimer(0.0f), mSlideScreen(0), mIsEffectEnabled(true) {
    mpCameras[0] = mpCameras[1] = NULL;
    mpScreens[0] = mpScreens[1] = mpScreen2D = NULL;

    mIdleState.Set(this, &RPBsbDrawManager::EnterIdle,
                   &RPBsbDrawManager::CalcIdle);
    mSlideOutState.Set(this, &RPBsbDrawManager::EnterSlideOut,
                       &RPBsbDrawManager::CalcSlideOut);
    mSlideInState.Set(this, &RPBsbDrawManager::EnterSlideIn,
                      &RPBsbDrawManager::CalcSlideIn);
}

RPBsbDrawManager::~RPBsbDrawManager() {}

/**
 * @brief Moves and resizes a screen
 *
 * @param x, y Center of the screen
 */
inline void RPBsbDrawManager::SetScreenRect(RPGrpScreen* pScreen, s16 x, s16 y,
                                            u16 w, u16 h) {
    pScreen->SetPositionX(static_cast<s16>(x - w / 2));
    pScreen->SetPositionY(static_cast<s16>(y - h / 2));
    pScreen->SetWidth(w);
    pScreen->SetHeight(h);
}

/**
 * @brief Moves and resizes a screen
 */
inline void RPBsbDrawManager::SetScreenRect(RPGrpScreen* pScreen, Rect rect) {
    const u16 w = rect.w;
    const u16 h = rect.h;
    s16 x = rect.x - rect.w / 2;
    s16 y = rect.y - rect.h / 2;
    pScreen->SetPositionX(x);
    pScreen->SetPositionY(y);
    pScreen->SetWidth(w);
    pScreen->SetHeight(h);
}

/**
 * @brief Makes the main view fill the whole screen
 */
inline void RPBsbDrawManager::SetFullScreen() {
    // MATCH: Keep the order of these declarations
    s16 y = EGG::Screen::GetSizeYMax() / 2;
    s16 x = EGG::Screen::GetSizeXMax() / 2;
    u16 w = EGG::Screen::GetSizeXMax();
    u16 h = EGG::Screen::GetSizeYMax();
    SetScreenRect(mpScreens[0], x, y, w, h);
}

/**
 * @brief Creates the model scene, the cameras, the screens and the views
 * @details The sub view starts turned off.
 */
void RPBsbDrawManager::OnConfigure() {
    RPGrpModelManager* pModelManager = RPGrpModelManager::GetCurrent();
    pModelManager->CreateModelScene(
        0,
        RPGrpDrawPathManager::EFlag_DrawPathLightMap |
            RPGrpDrawPathManager::EFlag_DrawPathShadowTexture |
            RPGrpDrawPathManager::EFlag_DrawPathSV |
            RPGrpDrawPathManager::EFlag_DrawPathBloom |
            RPGrpDrawPathManager::EFlag_DrawPathDOF,
        2);
    pModelManager->GetDrawPathManager(0)->GetDrawPathSV()->SetColor(
        SHADOW_COLOR);

    mpCameras[0] = new RPGrpCamera();
    mpCameras[1] = new RPGrpCamera();
    mpCameras[0]->SetCameraType(RPGrpCamera::ECameraType_LookAt);
    mpCameras[1]->SetCameraType(RPGrpCamera::ECameraType_LookAt);

    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();

    mpScreens[0] = new RPGrpScreen();
    mpScreens[0]->SetNearZ(1.0f);
    mpScreens[1] = new RPGrpScreen();
    mpScreens[1]->SetNearZ(1.0f);
    mpScreens[1]->SetFarZ(10000.0f);
    mpScreen2D = new RPGrpScreen();
    mpScreen2D->SetCanvasMode(RPGrpScreen::CANVAS_CC);

    pRenderer->CreateView3D(EView_Main, mpCameras[0], mpScreens[0]);
    pRenderer->CreateView3D(EView_Sub, mpCameras[1], mpScreens[1]);
    pRenderer->CreateView3D(EView_Text, NULL, NULL);
    pRenderer->CreateView2D(EView_Layout0, NULL);
    pRenderer->CreateView2D(EView_Layout1, NULL);
    pRenderer->CreateView2D(EView_Layout2, mpScreen2D);
    pRenderer->Configure();

    pRenderer->GetView(EView_Main)->EnableFillBufferColor();
    pRenderer->GetView(EView_Main)->SetClearColor((GXColor){0, 255, 0, 255});
    pRenderer->GetView(EView_Text)->DisableSysCalc();

    SetScreenEnable(true, false);
    SetFullScreen();
}

/**
 * @brief Loads the light, the fog, the light map and the bloom of the scene
 * from the archive
 */
void RPBsbDrawManager::OnLoadResource() {
    RPGrpModelManager* pModelManager = RPGrpModelManager::GetCurrent();
    RPUtlResourceManager* pResourceManager = RPUtlResourceManager::instance();
    RPGrpModelResManager* pModelResManager = RPGrpModelResManager::GetCurrent();
    RPGrpLightManager* pLightManager = pModelManager->GetLightManager(0);

    RPGrpHandle handle = pModelResManager->CreateData(
        RPGrpModelResManager::Type_ResFile,
        pResourceManager->GetFile(SCENE_NAME,
                                  RPUtlResourceManager::EArchive_GameCommon));
    pLightManager->LoadScnLight(handle, "BBLScene");
    pModelManager->GetFogManager(0)->LoadScnFog(handle, "BBLScene");

    RPSysKokeshiManager::CreateLightTexture(0);
    RPSysKokeshiManager::GetInstance()->SetOutputAlpha(16);

    pLightManager->SetBinary(pResourceManager->GetFile(
        LIGHT_NAME, RPUtlResourceManager::EArchive_GameCommon));

    void* pFile = pResourceManager->GetFile(
        LIGHT_MAP_NAME, RPUtlResourceManager::EArchive_GameCommon);
    pModelManager->GetDrawPathManager(0)->GetDrawPathLightMap()->SetBinary(
        pFile);

    nw4r::math::VEC3 lightPos(-10000.0f, 10000.0f, 0.0f);
    pLightManager->GetLightObj(0)->SetPos(lightPos);

    pFile = pResourceManager->GetFile(
        BLOOM_NAME, RPUtlResourceManager::EArchive_GameCommon);
    pModelManager->GetDrawPathManager(0)->GetDrawPathBloom()->SetBinary(pFile);

    RPGrpModelMisc* pModelMisc = pModelManager->GetModelMisc();
    pModelMisc->SetBinary(pResourceManager->GetFile(
        MODEL_MISC_NAME, RPUtlResourceManager::EArchive_GameCommon));
}

/**
 * @brief Starts again with the idle state
 */
void RPBsbDrawManager::OnReset() {
    Reset();
}

/**
 * @brief Updates the state and the matrices of both cameras
 */
BOOL RPBsbDrawManager::OnCalculate() {
    Calc();
    mpCameras[0]->CalcMatrix();
    mpCameras[1]->CalcMatrix();
    return FALSE;
}

/**
 * @brief Chooses the effects of the view that is drawn now
 * @details The main view has them if mIsEffectEnabled is set, the sub view
 * never.
 */
BOOL RPBsbDrawManager::OnUserDraw() {
    u8 viewID = RPGrpRenderer::GetCurrentViewID();
    RPGrpView* pView = RPGrpRenderer::GetCurrentView();
    s32 pass = RPGrpRenderer::GetDrawPass();
    RPGrpDrawPathManager* pManager =
        RPGrpModelManager::GetCurrent()->GetDrawPathManager(0);

    if (viewID == GetConfig().mainView) {
        switch (pass) {
        case RPGrpRenderer::RENDERPASS_SYSDRAW: {
            if (mIsEffectEnabled) {
                pManager->GetDrawPathBloom()->On();
                pManager->GetDrawPathShadowTexture()->On();
                pManager->GetDrawPathSV()->On();
                pView->EnableCaptureEfb();
                pView->EnableDrawEffect();
            } else {
                pManager->GetDrawPathBloom()->Off();
                pManager->GetDrawPathShadowTexture()->Off();
                pManager->GetDrawPathSV()->Off();
                pView->DisableCaptureEfb();
                pView->DisableDrawEffect();
            }
            break;
        }
        }
    } else if (viewID == GetConfig().subView) {
        switch (pass) {
        case RPGrpRenderer::RENDERPASS_SYSDRAW: {
            pManager->GetDrawPathBloom()->Off();
            pManager->GetDrawPathShadowTexture()->Off();
            pManager->GetDrawPathSV()->Off();
            pView->DisableCaptureEfb();
            pView->DisableDrawEffect();
            break;
        }
        }
    }

    return FALSE;
}

/**
 * @brief Takes the manager out of the object list
 */
void RPBsbDrawManager::OnExit() {
    Remove();
}

/**
 * @brief Turns the sub view on, with 128x64 pixels in the top left corner
 * @details The main view is drawn over it later.
 */
void RPBsbDrawManager::SetupSubView() {
    SetScreenEnable(true, true);
    SetFullScreen();

    RPGrpScreen* pScreen = GetScreen(1);
    u16 w = 128;
    u16 h = 64;
    pScreen->SetPositionX(0.0f);
    pScreen->SetPositionY(0.0f);
    pScreen->SetWidth(w);
    pScreen->SetHeight(h);
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    pScreen->SetVpSizeAbsolute();
}

/**
 * @brief Gets the cameras, screens and views that the objects of the scene use
 */
RPUtlObjectConfig RPBsbDrawManager::GetObjectConfig() {
    RPUtlObjectConfig config;

    // The config keeps the pointers as numbers
    config.mainCamera.value = reinterpret_cast<u32>(mpCameras[0]);
    config.mainScreen = reinterpret_cast<u32>(mpScreens[0]);
    config.subCamera = reinterpret_cast<u32>(mpCameras[1]);
    config.subScreen = reinterpret_cast<u32>(mpScreens[1]);
    config.mainView = EView_Main;
    config.mainLayoutView = EView_Layout0;
    config.subView = EView_Sub;
    config.subLayoutView = EView_Layout1;
    config.layoutView = EView_Layout2;

    return config;
}

/**
 * @brief Starts the idle state
 */
void RPBsbDrawManager::CalcInit() {
    SetNextState(&mIdleState);
}

void RPBsbDrawManager::EnterIdle() {}

void RPBsbDrawManager::CalcIdle() {}

/**
 * @brief Gets the place of the screen during a slide
 *
 * @param ratio From 0 (mStartRect) to 1 (mEndRect)
 */
inline RPBsbDrawManager::Rect RPBsbDrawManager::CalcRect(f32 ratio) const {
    // MATCH: Keep the order of these declarations
    u16 h, w;
    s16 y, x;
    Rect rect;

    x = ratio * (mEndRect.x - mStartRect.x) + mStartRect.x;
    y = ratio * (mEndRect.y - mStartRect.y) + mStartRect.y;
    w = ratio * (mEndRect.w - mStartRect.w) + mStartRect.w;
    h = ratio * (mEndRect.h - mStartRect.h) + mStartRect.h;

    rect.x = x;
    rect.y = y;
    rect.w = w;
    rect.h = h;
    return rect;
}

/**
 * @brief Prepares to move the screen up by 140 pixels
 */
void RPBsbDrawManager::EnterSlideOut() {
    RPGrpScreen* pScreen = GetScreen(mSlideScreen);

    u16 h = pScreen->GetHeight();
    u16 w = pScreen->GetWidth();
    s16 y = pScreen->GetPosition().y;
    s16 x = pScreen->GetPosition().x;
    mStartRect.Set(x, y, w, h);

    h = pScreen->GetHeight();
    w = pScreen->GetWidth();
    y = static_cast<s16>(pScreen->GetPosition().y) - 140;
    x = pScreen->GetPosition().x;
    mEndRect.Set(x, y, w, h);

    mTimer = 0.0f;
}

/**
 * @brief Moves the screen up, then turns the sub view off
 * @details It stays in this state.
 */
void RPBsbDrawManager::CalcSlideOut() {
    f32 ratio = mTimer / SLIDE_OUT_FRAMES;
    if (ratio > 1.0f) {
        ratio = 1.0f;
    } else if (ratio < 0.0f) {
        ratio = 0.0f;
    }

    SetScreenRect(mpScreens[mSlideScreen], CalcRect(ratio));

    f32 step = 1.0f;
    mTimer += step;
    if (mTimer > SLIDE_OUT_FRAMES) {
        mTimer = SLIDE_OUT_FRAMES;
        SetScreenEnable(true, false);
    }
}

/**
 * @brief Prepares to move the screen back to where EnterSlideOut found it
 */
void RPBsbDrawManager::EnterSlideIn() {
    RPGrpScreen* pScreen = mpScreens[mSlideScreen];

    mEndRect = mStartRect;
    u16 h = pScreen->GetHeight();
    u16 w = pScreen->GetWidth();
    s16 y = pScreen->GetPosition().y;
    s16 x = pScreen->GetPosition().x;
    mStartRect.x = x + w / 2;
    mStartRect.y = y + h / 2;
    mStartRect.w = w;
    mStartRect.h = h;

    mTimer = 0.0f;
}

/**
 * @brief Moves the screen back, with the sub view on, then goes to the idle
 * state
 */
void RPBsbDrawManager::CalcSlideIn() {
    f32 ratio = mTimer / SLIDE_IN_FRAMES;
    if (ratio > 1.0f) {
        ratio = 1.0f;
    } else if (ratio < 0.0f) {
        ratio = 0.0f;
    }

    SetScreenRect(mpScreens[mSlideScreen], CalcRect(ratio));
    SetScreenEnable(true, true);

    f32 step = 1.0f;
    mTimer += step;
    if (mTimer > SLIDE_IN_FRAMES) {
        SetNextState(&mIdleState);
    }
}

/**
 * @brief Turns the main view and the sub view on or off
 *
 * @param main Whether to draw the main view and its 2D view
 * @param sub Whether to draw the sub view. Its 2D view stays off.
 */
void RPBsbDrawManager::SetScreenEnable(bool main, bool sub) {
    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();

    if (main) {
        pRenderer->GetView(EView_Main)->EnableSysCalc();
        pRenderer->GetView(EView_Layout0)->EnableSysCalc();
    } else {
        pRenderer->GetView(EView_Main)->DisableSysCalc();
        pRenderer->GetView(EView_Layout0)->DisableSysCalc();
    }

    if (sub) {
        pRenderer->GetView(EView_Sub)->EnableSysCalc();
        pRenderer->GetView(EView_Layout1)->DisableSysCalc();
    } else {
        pRenderer->GetView(EView_Sub)->DisableSysCalc();
        pRenderer->GetView(EView_Layout1)->DisableSysCalc();
    }
}
