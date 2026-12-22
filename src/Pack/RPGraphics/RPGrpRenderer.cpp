#include <RPGraphics.h>
#include <RPSystem.h>

#include <egg/core.h>
#include <egg/gfxe.h>

#include <nw4r/g3d.h>
#include <nw4r/math.h>
#include <nw4r/ut.h>

#include <revolution/GX.h>

// NOTE: Name is a guess.
/**
 * @brief Runs the render passes inside a 3D scene
 */
class DrawPathCallback : public RPGrpDrawPathManager::ICallback {
public:
    DrawPathCallback() : mIsDrawEffect(true) {}
    virtual ~DrawPathCallback() {} // at 0x8

    virtual void DrawProc(u16 idx) override; // at 0xC
    virtual void VF_0x10() override;         // at 0x10

    void SetDrawEffect(bool enable) {
        mIsDrawEffect = enable;
    }

private:
    //! Whether to draw effects after the scene
    bool mIsDrawEffect; // at 0x4
};

static DrawPathCallback sDrawPathCallback;

RPGrpRenderer* RPGrpRenderer::spCurrent = NULL;
u8 RPGrpRenderer::sRendering = 0;
u8 RPGrpRenderer::sCurrentViewID = 0;
RPGrpView* RPGrpRenderer::spCurrentView = NULL;
RPGrpScreen* RPGrpRenderer::spCurrentScreen = NULL;
RPGrpCamera* RPGrpRenderer::spCurrentCamera = NULL;

GXColor RPGrpRenderer::sClearColor = {0, 0, 0, 255};
RPGrpRenderer::RenderPassState RPGrpRenderer::sRenderPass = RENDERPASS_END;

nw4r::math::MTX34 RPGrpRenderer::sViewMtx;

/**
 * @brief Initializes the graphics system
 *
 * @param width Framebuffer width
 * @param height Framebuffer height
 */
void RPGrpRenderer::Initialize(u16 width, u16 height) {
    EGG::GfxEngine::initialize(width, height, NULL);

    EGG::StateGX::setDefaultPixelFormat(GX_PF_RGBA6_Z24);
    EGG::StateGX::s_flag |= EGG::StateGX::cFlag_EnableCache;

    nw4r::g3d::G3dInit(false);

    EGG::IBinary<EGG::DrawPathBloom>::SetBinaryExtension("pblm");
    EGG::IBinary<EGG::LightManager>::SetBinaryExtension("plight");
    EGG::IBinary<EGG::LightObject>::SetBinaryExtension("plobj");
    EGG::IBinary<EGG::LightTexture>::SetBinaryExtension("pltex");
    EGG::IBinary<EGG::LightTextureManager>::SetBinaryExtension("plmap");

    RPGrpCamera::Initialize();

    u16 maxX[EGG::Screen::TV_MODE_MAX] = {608, 832};
    u16 maxY[EGG::Screen::TV_MODE_MAX] = {height, height};
    RPGrpScreen::Initialize(maxX, maxY);

    RPGrpModelManager::Initialize();
}

/**
 * @brief Sets the color used to clear the display
 *
 * @param r Red channel
 * @param g Green channel
 * @param b Blue channel
 */
void RPGrpRenderer::SetClearColor(u8 r, u8 g, u8 b) {
    sClearColor.r = r;
    sClearColor.g = g;
    sClearColor.b = b;
    sClearColor.a = 0;

    RP_GET_INSTANCE(RPSysSystem)->setDisplayClearColor(sClearColor);
}

void RPGrpRenderer::Begin() {
    f32 modify;

    sRendering = 0;
    sRenderPass = RENDERPASS_BEGIN;
    spCurrentScreen = &RPGrpScreen::GetRootScreen();
    EGG::GfxEngine::beginDraw();
    modify = RP_GET_INSTANCE(RPSysSystem)->getModifyRatio();
    EGG::StateGX::setModifyRatio(modify);
}

void RPGrpRenderer::StartDebugDraw() {
    EGG::Matrix34f mtx;

    RPGrpScreen clone(RPGrpScreen::GetRootScreen());
    clone.SetNearZ(0.0f);
    clone.SetFarZ(1.0f);
    clone.SetProjectionType(EGG::Frustum::PROJ_ORTHO);
    clone.SetProjectionGX();

    nw4r::math::MTX34Identity(&mtx);
    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    GXLoadNrmMtxImm(mtx, GX_PNMTX0);
}

void RPGrpRenderer::End() {
    sRenderPass = RENDERPASS_END;
}

/**
 * @brief Constructor
 *
 * @param pAllocator Allocator for the model manager
 * @param id Renderer ID
 */
inline RPGrpRenderer::RPGrpRenderer(EGG::Allocator* pAllocator, u16 id)
    : mID(id), mStateFlags(0), mFlags(EFlag_Calc), mColor((GXColor){0, 0, 0, 128}), mpViewHead(NULL) {
    mpModelManager = new RPGrpModelManager(pAllocator, pAllocator);

    for (int i = 0; i < MAX_VIEW; i++) {
        mpDrawViews[i] = NULL;
    }

    mpDrawObjTail = NULL;
    mpDrawObjHead = NULL;
}

/**
 * @brief Creates a renderer and makes it the active instance
 *
 * @param pAllocator Allocator for the model manager
 * @param id Renderer ID
 */
RPGrpRenderer* RPGrpRenderer::Construct(EGG::Allocator* pAllocator, u16 id) {
    RPGrpRenderer* pRenderer = new RPGrpRenderer(pAllocator, id);

    pRenderer->BecomeCurrent();
    sRenderPass = RENDERPASS_END;

    return pRenderer;
}

/**
 * @brief Destroys this renderer's resources
 */
void RPGrpRenderer::Destruct() {
    mpModelManager->Destruct();
}

/**
 * @brief Makes this renderer the active instance
 */
void RPGrpRenderer::BecomeCurrent() {
    spCurrent = this;
    mpModelManager->BecomeCurrent();
    RPGrpView::SetDrawSceneMax(RPGrpModelManager::MAX_SCENE);
}

/**
 * @brief Draws all objects
 *
 * @param pass Render pass
 */
inline void RPGrpRenderer::DrawObjects(RenderPassState pass) const {
    sRenderPass = pass;

    for (IRPGrpDrawObject* pIt = mpDrawObjHead; pIt != NULL;
         pIt = pIt->GetNext()) {

        pIt->UserDraw();
    }
}

/**
 * @brief Sets up the current view and draws all objects
 *
 * @param pass Render pass
 */
inline void RPGrpRenderer::DrawObjectsGX(RenderPassState pass) const {
    sRenderPass = pass;
    spCurrentView->PrepareDrawGX();

    for (IRPGrpDrawObject* pIt = mpDrawObjHead; pIt != NULL;
         pIt = pIt->GetNext()) {

        pIt->UserDraw();
    }
}

/**
 * @brief Calculates vertices and materials in the background
 */
void RPGrpRenderer::CalculateBackground() {
    mpModelManager->CalculateBackground();
    DrawObjects(RENDERPASS_SYSCALC);
}

/**
 * @brief Draws effects which sample the framebuffer
 *
 * @param pScreen Current screen
 * @param scene Effect draw scene ID
 * @param group Effect draw group
 */
static inline void DrawEffectCapture(const RPGrpScreen* pScreen, u8 scene,
                                     u32 group) {

    const EGG::Screen::DataEfb& rEfb = pScreen->GetDataEfb();

    RPSysEffectMgr::EfbTexData data;
    data.format = GX_TF_RGB565;
    data.width = rEfb.vp.width / 2.0f;
    data.height = rEfb.vp.height / 2.0f;

    EGG::TextureBuffer* pBuffer =
        EGG::TextureBuffer::alloc(data.width, data.height, GX_TF_RGB565);

    pBuffer->capture(rEfb.vp.x, rEfb.vp.y, true);
    RP_GET_INSTANCE(RPSysEffectMgr)->setCaptureEfb(pBuffer->getBuffer(), data);
    pBuffer->free();

    RP_GET_INSTANCE(RPSysEffectMgr)
        ->draw(RPGrpRenderer::sViewMtx, scene, group);
}

/**
 * @brief Renders all views
 */
void RPGrpRenderer::Rendering() {
    sRendering++;
    BecomeCurrent();

    sCurrentViewID = MAX_VIEW;
    nw4r::math::MTX34Identity(&sViewMtx);
    spCurrentScreen = NULL;
    spCurrentView = NULL;

    for (RPGrpView* pView = mpViewHead; pView != NULL;
         pView = pView->GetNext()) {

        if (!pView->IsSysCalc()) {
            continue;
        }

        spCurrentView = pView;
        sCurrentViewID = pView->GetViewNo();
        spCurrentCamera = pView->GetEnableCamera();
        spCurrentScreen = pView->GetEnableScreen();

        nw4r::math::MTX34Copy(&sViewMtx,
                              &spCurrentCamera->GetSavedCameraMatrix());
        EGG::DrawGX::SetCameraMtx(sViewMtx);

        sDrawPathCallback.SetDrawEffect(pView->IsDrawEffect());

        EGG::StateGX::GXSetColorUpdate_(true);
        EGG::StateGX::GXSetAlphaUpdate_(false);

        DrawObjects(RENDERPASS_SYSDRAW);
        pView->PrepareDraw();

        DrawObjectsGX(RENDERPASS_DRAWBEFORE);
        pView->Draw();

        if (pView->GetType() == RPGrpView::EType_Render2D &&
            pView->IsSysDraw()) {

            BeginDraw2D();

            DrawObjectsGX(RENDERPASS_DRAW2D);

            u8 scene = pView->GetDrawScene();

            if (scene != DRAW_SCENE_NONE) {
                EGG::Screen screen(*spCurrentScreen);
                screen.SetNearZ(-10000.0f);
                screen.SetFarZ(10000.0f);
                screen.SetProjectionType(EGG::Frustum::PROJ_ORTHO);
                screen.SetProjectionGX();

                EGG::StateGX::AutoDither dither(true);
                EGG::StateGX::AutoAlphaUpdate alphaUpdate(false);

                if (pView->IsCaptureEfb()) {
                    DrawEffectCapture(spCurrentScreen, scene,
                                      RPSysEffectMgr::cDrawGroup_2DCapture);
                }

                RP_GET_INSTANCE(RPSysEffectMgr)
                    ->draw(sViewMtx, scene, RPSysEffectMgr::cDrawGroup_2D);
            }
        }

        DrawObjectsGX(RENDERPASS_DRAW);
    }

    mpModelManager->DrawFinish();

    nw4r::math::MTX34 identity;
    nw4r::math::MTX34Identity(&identity);
    EGG::DrawGX::SetCameraMtx(identity);

    mStateFlags |= EStateFlag_DoneDraw;
    sRenderPass = RENDERPASS_BEGIN;
}

/**
 * @brief Prepares for calculation
 */
void RPGrpRenderer::PreCalculate() {
    mpModelManager->PreCalculate();
}

/**
 * @brief Calculates the model scenes and views
 */
void RPGrpRenderer::PostCalculate() {
    mpModelManager->SetPause(!(mFlags & EFlag_Calc));
    mpModelManager->PostCalculate();

    if (mpDrawObjTail != NULL) {
        mpDrawObjTail->SetNext(NULL);
    }

    for (RPGrpView* pView = mpViewHead; pView != NULL;
         pView = pView->GetNext()) {

        pView->Calc();
    }
}

/**
 * @brief Calculates the model scenes and views during a pause
 */
void RPGrpRenderer::CalculateInPause() {
    mpModelManager->CalculateInPause();

    for (RPGrpView* pView = mpViewHead; pView != NULL;
         pView = pView->GetNext()) {

        pView->Calc();
    }
}

/**
 * @brief Runs the last render pass, after the frame has been drawn
 */
void RPGrpRenderer::DrawDone() {
    DrawObjects(RENDERPASS_DRAWDONE);
}

/**
 * @brief Creates a view of a 3D scene
 *
 * @param viewNo View ID
 * @param pCamera View camera (or NULL to use the default camera)
 * @param pScreen View screen (or NULL to use the root screen)
 */
void RPGrpRenderer::CreateView3D(u8 viewNo, RPGrpCamera* pCamera,
                                 RPGrpScreen* pScreen) {

    RPGrpViewRender3D* pView = new RPGrpViewRender3D(viewNo);

    pView->Configure();
    pView->AttachCamera(pCamera);
    pView->AttachScreen(pScreen);

    mpDrawViews[viewNo] = pView;
}

/**
 * @brief Creates a view for 2D layouts
 *
 * @param viewNo View ID
 * @param pScreen View screen (or NULL to use the root screen)
 */
void RPGrpRenderer::CreateView2D(u8 viewNo, RPGrpScreen* pScreen) {
    RPGrpViewRender2D* pView = new RPGrpViewRender2D(viewNo);

    pView->Configure();
    pView->AttachScreen(pScreen);
    pView->SetDrawScene(DRAW_SCENE_NONE);

    mpDrawViews[viewNo] = pView;
}

/**
 * @brief Links all views once they have been created
 */
void RPGrpRenderer::Configure() {
    for (int i = 0; i < RPGrpModelManager::MAX_SCENE; i++) {
        if (mpModelManager->GetModelScene(static_cast<u8>(i)) != NULL) {
            mpModelManager->GetDrawPathManager(i)->SetCallback(
                &sDrawPathCallback);
        }
    }

    RPGrpView* pPrev = NULL;

    for (int i = 0; i < MAX_VIEW; i++) {
        RPGrpView* pView = mpDrawViews[i];

        if (pView != NULL) {
            if (pPrev != NULL) {
                pPrev->SetNext(pView);
            } else {
                mpViewHead = pView;
            }

            pPrev = pView;
        }
    }

    if (pPrev != NULL) {
        pPrev->SetNext(NULL);
    }

    mStateFlags |= EStateFlag_Configured;
}

/**
 * @brief Appends an object to the draw list
 *
 * @param pObject Object to draw
 */
void RPGrpRenderer::AppendDrawObject(IRPGrpDrawObject* pObject) {
    if (mpDrawObjTail != NULL) {
        mpDrawObjTail->SetNext(pObject);
        mpDrawObjTail = pObject;
    } else {
        mpDrawObjTail = pObject;
        mpDrawObjHead = pObject;
    }
}

/**
 * @brief Resets the GX state before drawing 2D layouts
 */
void RPGrpRenderer::BeginDraw2D() {
    EGG::StateGX::resetGX();
    RPSysLayout::drawInit();
}

/**
 * @brief Prepares this view for a new render pass
 */
void RPGrpView::PrepareDrawGX() {
    SetProjectionGX();
}

/**
 * @brief Draws a timing of a 3D scene
 *
 * @param idx Timing index
 */
void DrawPathCallback::DrawProc(u16 idx) {
    static const RPGrpRenderer::RenderPassState PASS_TABLE[] = {
        RPGrpRenderer::RENDERPASS_3DOPA,    RPGrpRenderer::RENDERPASS_3DXLU,
        RPGrpRenderer::RENDERPASS_EFFECT_2, RPGrpRenderer::RENDERPASS_SVBEFORE,
        RPGrpRenderer::RENDERPASS_SV,       RPGrpRenderer::RENDERPASS_NULL,
    };

    RPGrpRenderer::RenderPassState pass = PASS_TABLE[idx];

    if (pass != RPGrpRenderer::RENDERPASS_NULL) {
        RPGrpRenderer::GetCurrent()->DrawObjectsGX(pass);
    }

    if (idx == 5 && mIsDrawEffect) {
        RPGrpView* pView = RPGrpRenderer::GetCurrentView();

        EGG::StateGX::AutoColorUpdate colorUpdate(true);
        EGG::StateGX::AutoAlphaUpdate alphaUpdate(false);
        EGG::StateGX::AutoDither dither(true);

        const RPGrpScreen* pScreen = RPGrpRenderer::GetCurrentScreen();
        u8 scene = pView->GetDrawScene();

        if (pView->IsCaptureEfb()) {
            DrawEffectCapture(pScreen, scene,
                              RPSysEffectMgr::cDrawGroup_3DCapture);
        }

        RP_GET_INSTANCE(RPSysEffectMgr)
            ->draw(RPGrpRenderer::sViewMtx, scene,
                   RPSysEffectMgr::cDrawGroup_3D);
    }
}

void DrawPathCallback::VF_0x10() {}
