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

static f32 SLIDE_OUT_FRAMES = 20.0f;
static f32 SLIDE_IN_FRAMES = 20.0f;

//! Renderer views
enum {
    EView_Sub = 0,
    EView_Main = 2,
    EView_Layout0 = 3,
    EView_Unk4 = 4,
    EView_Layout1 = 1,
    EView_Layout2 = 5
};

RP_SINGLETON_IMPL(RPBsbDrawManager);

RPBsbDrawManager::RPBsbDrawManager()
    : unkA0(0), mTimer(0.0f), mSubView(0), unkAC(true) {
    mpCameras[0] = mpCameras[1] = NULL;
    mpScreens[0] = mpScreens[1] = mpScreen2D = NULL;

    mState0.Set(this, &RPBsbDrawManager::EnterState0,
                &RPBsbDrawManager::CalcState0);
    mState1.Set(this, &RPBsbDrawManager::EnterState1,
                &RPBsbDrawManager::CalcState1);
    mState2.Set(this, &RPBsbDrawManager::EnterState2,
                &RPBsbDrawManager::CalcState2);
}

RPBsbDrawManager::~RPBsbDrawManager() {}

inline void RPBsbDrawManager::SetScreenRect(RPGrpScreen* pScreen, s16 x, s16 y,
                                            u16 w, u16 h) {
    pScreen->SetPositionX(static_cast<s16>(x - w / 2));
    pScreen->SetPositionY(static_cast<s16>(y - h / 2));
    pScreen->SetWidth(w);
    pScreen->SetHeight(h);
}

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

inline void RPBsbDrawManager::SetFullScreen() {
    // The order of these picks the registers
    s16 y = EGG::Screen::GetSizeYMax() / 2;
    s16 x = EGG::Screen::GetSizeXMax() / 2;
    u16 w = EGG::Screen::GetSizeXMax();
    u16 h = EGG::Screen::GetSizeYMax();
    SetScreenRect(mpScreens[0], x, y, w, h);
}

void RPBsbDrawManager::VF_0xC() {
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
    pRenderer->CreateView3D(EView_Unk4, NULL, NULL);
    pRenderer->CreateView2D(EView_Layout0, NULL);
    pRenderer->CreateView2D(EView_Layout1, NULL);
    pRenderer->CreateView2D(EView_Layout2, mpScreen2D);
    pRenderer->Configure();

    pRenderer->GetView(EView_Main)->EnableFillBufferColor();
    pRenderer->GetView(EView_Main)->SetClearColor((GXColor){0, 255, 0, 255});
    pRenderer->GetView(EView_Unk4)->DisableSysCalc();

    SetScreenEnable(true, false);
    SetFullScreen();
}

void RPBsbDrawManager::VF_0x10() {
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

void RPBsbDrawManager::VF_0x14() {
    Reset();
}

BOOL RPBsbDrawManager::VF_0x18() {
    Calc();
    mpCameras[0]->CalcMatrix();
    mpCameras[1]->CalcMatrix();
    return FALSE;
}

BOOL RPBsbDrawManager::VF_0x1C() {
    u8 viewID = RPGrpRenderer::GetCurrentViewID();
    RPGrpView* pView = RPGrpRenderer::GetCurrentView();
    s32 pass = RPGrpRenderer::GetDrawPass();
    RPGrpDrawPathManager* pManager =
        RPGrpModelManager::GetCurrent()->GetDrawPathManager(0);

    if (viewID == GetConfig().unk10) {
        switch (pass) {
        case RPGrpRenderer::RENDERPASS_SYSDRAW: {
            if (unkAC) {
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
    } else if (viewID == GetConfig().unk11) {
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

void RPBsbDrawManager::VF_0x24() {
    Remove();
}

void RPBsbDrawManager::SetSplitView() {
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

RPUtlObjectConfig RPBsbDrawManager::GetObjectConfig() {
    RPUtlObjectConfig config;

    // The config keeps the pointers as numbers
    config.unk0.value = reinterpret_cast<u32>(mpCameras[0]);
    config.unk8 = reinterpret_cast<u32>(mpScreens[0]);
    config.unk4 = reinterpret_cast<u32>(mpCameras[1]);
    config.unkC = reinterpret_cast<u32>(mpScreens[1]);
    config.unk10 = EView_Main;
    config.unk12 = EView_Layout0;
    config.unk11 = EView_Sub;
    config.unk13 = EView_Layout1;
    config.unk14 = EView_Layout2;

    return config;
}

void RPBsbDrawManager::CalcInit() {
    SetNextState(&mState0);
}

void RPBsbDrawManager::EnterState0() {}

void RPBsbDrawManager::CalcState0() {}

inline RPBsbDrawManager::Rect RPBsbDrawManager::CalcRect(f32 ratio) const {
    Rect rect;
    rect.x =
        ratio * (mEndRect.x - mStartRect.x) + mStartRect.x;
    rect.y =
        ratio * (mEndRect.y - mStartRect.y) + mStartRect.y;
    rect.w =
        ratio * (mEndRect.w - mStartRect.w) + mStartRect.w;
    rect.h =
        ratio * (mEndRect.h - mStartRect.h) + mStartRect.h;
    return rect;
}

void RPBsbDrawManager::EnterState1() {
    RPGrpScreen* pScreen = GetScreen(mSubView);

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

// NOTE: Only registers differ: the x, width and height of the rectangle are in
// r4, r3 and r6 in the original, in r6, r4 and r3 here. The same is true for
// CalcState2. The const width and height in SetScreenRect remove the two extra
// stores of 0, and the local step fixes the last sum. Tried for the registers:
// the order of the assignments and locals in CalcRect, a setter, LerpRect with
// references, other constructors of Rect, and the ratio, the rectangle or the
// whole block in an inline, and const on the helpers and their parameters.
void RPBsbDrawManager::CalcState1() {
    f32 ratio = mTimer / SLIDE_OUT_FRAMES;
    if (ratio > 1.0f) {
        ratio = 1.0f;
    } else if (ratio < 0.0f) {
        ratio = 0.0f;
    }

    SetScreenRect(mpScreens[mSubView], CalcRect(ratio));

    f32 step = 1.0f;
    mTimer += step;
    if (mTimer > SLIDE_OUT_FRAMES) {
        mTimer = SLIDE_OUT_FRAMES;
        SetScreenEnable(true, false);
    }
}

void RPBsbDrawManager::EnterState2() {
    RPGrpScreen* pScreen = mpScreens[mSubView];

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

void RPBsbDrawManager::CalcState2() {
    f32 ratio = mTimer / SLIDE_IN_FRAMES;
    if (ratio > 1.0f) {
        ratio = 1.0f;
    } else if (ratio < 0.0f) {
        ratio = 0.0f;
    }

    SetScreenRect(mpScreens[mSubView], CalcRect(ratio));
    SetScreenEnable(true, true);

    f32 step = 1.0f;
    mTimer += step;
    if (mTimer > SLIDE_IN_FRAMES) {
        SetNextState(&mState0);
    }
}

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
