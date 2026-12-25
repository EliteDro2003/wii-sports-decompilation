#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpCamera.h>
#include <Pack/RPGraphics/RPGrpCaptureTexture.h>
#include <Pack/RPGraphics/RPGrpLightManager.h>
#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPGraphics/RPGrpModelManager.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPGraphics/RPGrpTexture.h>
#include <Pack/RPGraphics/RPGrpView.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPKernel/RPSysHomeMenuMgr.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPUtility/RPUtlDohMath.h>

#include <egg/gfxe/eggDrawGX.h>
#include <egg/gfxe/eggScreen.h>

#include <cstdio>

// NOTE: All names are guesses.

/******************************************************************************
 *
 * Resource tables
 *
 ******************************************************************************/

//! Model scene and effect scene of the wipes and texts
#define DRAW_SCENE 7

//! First and last text to load for each sport, besides the common ones (up to
//! RPSportsText3D::EType_Vs)
static const s16 sTextFirst[RPSportsWipeText3D::ESport_Max] = {
    RPSportsText3D::EType_PlayBall, 0, RPSportsText3D::EType_HoleInOne,
    RPSportsText3D::EType_Fight, RPSportsText3D::EType_Spare};
static const s16 sTextLast[RPSportsWipeText3D::ESport_Max] = {
    RPSportsText3D::EType_HomeRun1, -1, RPSportsText3D::EType_NiceOn,
    RPSportsText3D::EType_Ko, RPSportsText3D::EType_NiceThrow};

//! First and last numbered text to load for each sport
static const s16 sNumberFirst[RPSportsWipeText3D::ESport_Max] = {0, 0, 0, 0,
                                                                 0};
static const s16 sNumberLast[RPSportsWipeText3D::ESport_Max] = {
    -1, -1, -1, RPSportsText3DNumber::EType_Count10, -1};

//! Resource type of each animation type (RPGrpModelAnm::Anm)
static const RPGrpModelResManager::Type
    sAnmResTypes[RPGrpModelAnm::Anm_Shp + 1] = {
        RPGrpModelResManager::Type_ResAnmChr,
        RPGrpModelResManager::Type_ResAnmClr,
        RPGrpModelResManager::Type_ResAnmTexPat,
        RPGrpModelResManager::Type_ResAnmTexSrt,
        RPGrpModelResManager::Type_ResAnmVis,
        RPGrpModelResManager::Type_ResAnmShp};

//! Length of a fade in frames, by the speed that the caller gives
static const u16 sFadeDuration[] = {30, 30};

/******************************************************************************
 *
 * Inline helpers
 *
 ******************************************************************************/
/**
 * @brief Gets the view that draws the object, or NULL
 */
inline RPGrpView* RPSportsWipeObject::GetView() const {
    return mViewIdx != -1 ? mpParent->GetView(mViewIdx) : NULL;
}

/**
 * @brief Tests whether the view of the object is being drawn
 */
inline bool RPSportsWipeObject::IsCurrentViewID() const {
    return mViewIdx >= 0 ? mpParent->GetViewInfo(mViewIdx).viewNo ==
                               RPGrpRenderer::GetCurrentViewID()
                         : false;
}

/**
 * @brief Tests whether the view of the object is being drawn
 */
inline bool RPSportsText3DBase::IsCurrentView() const {
    return GetView() != NULL && RPGrpRenderer::GetCurrentView() == GetView();
}

/**
 * @brief Finds the view of a target
 * @details A new target gets the next view in turn, which may still belong to
 * an older one.
 *
 * @param targetNo ID of the target view
 * @return Index in mViews
 */
inline u8 RPSportsWipeText3D::FindView(u8 targetNo) {
    for (int i = 0; i < VIEW_MAX; i++) {
        if (targetNo == mViews[i].targetNo) {
            return i;
        }
    }

    u8 idx = mNextView;
    mViews[idx].targetNo = targetNo;
    mNextView = (mNextView + 1) % VIEW_MAX;
    return idx;
}

/**
 * @brief Sets a screen to the size of the TV picture
 */
static inline void InitScreen(EGG::Screen* pScreen) {
    pScreen->SetPosSize(0.0f, 0.0f, EGG::Screen::GetSizeXMax(),
                        EGG::Screen::GetSizeYMax());
    pScreen->SetCanvasMode(EGG::Frustum::CANVAS_CC);
}

static inline f32 Lerp(f32 t, f32 a, f32 b) {
    return a * (1.0f - t) + b * t;
}

/**
 * @brief Registers a resource file of an archive
 */
static inline RPGrpHandle CreateResFile(EGG::Archive* pArchive,
                                        const char* pName) {
    return RPGrpModelResManager::GetCurrent()->CreateData(
        RPGrpModelResManager::Type_ResFile,
        RPSysResourceManager::GetFileFromArchive(pArchive, pName));
}

/**
 * @brief Sets one axis of a matrix
 *
 * @param axis Column of the matrix (RPUtlDohMath::AxisType)
 * @param pBase New axis, or NULL for no change
 */
static inline void SetMtxBase(nw4r::math::MTX34* pMtx, int axis,
                              const nw4r::math::VEC3* pBase) {
    if (pBase != NULL) {
        pMtx->m[0][axis] = pBase->x;
        pMtx->m[1][axis] = pBase->y;
        pMtx->m[2][axis] = pBase->z;
    }
}

/**
 * @brief Places a model
 */
static inline void SetModelMtx(RPGrpModel* pModel,
                               const nw4r::math::MTX34* pMtx) {
    if (pModel->GetScnObj() != NULL) {
        pModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, pMtx);
    }
}

/**
 * @brief Gets the position of a model
 */
static inline void GetModelPos(nw4r::math::VEC3* pPos,
                               const RPGrpModel* pModel) {
    const nw4r::math::MTX34* pMtx =
        pModel->GetScnObj()->GetMtxPtr(nw4r::g3d::ScnObj::MTX_LOCAL);
    pPos->x = pMtx->_03;
    pPos->y = pMtx->_13;
    pPos->z = pMtx->_23;
}

/******************************************************************************
 *
 * RPSportsWipeText3D
 *
 ******************************************************************************/
/**
 * @brief Constructor
 *
 * @param sport Sport of the scene (ESport)
 */
RPSportsWipeText3D::RPSportsWipeText3D(u8 sport)
    : mSport(sport),
      mFirstViewNo(0),
      mpFade(NULL),
      mpScene(NULL),
      mpSlide(NULL),
      mpScore(NULL),
      mActiveViews(0),
      mpCaptureBuffer(NULL) {

    for (int i = 0; i < VIEW_MAX; i++) {
        mViews[i].viewNo = 0;
        mViews[i].targetNo = 0;
        mViews[i].pCamera = NULL;
        mViews[i].pScreen = NULL;
        mViews[i].pView = NULL;
        mViews[i].flags = 0;
        mViews[i].textIdx = -1;
        mViews[i].numberIdx = -1;
    }
    for (int i = 0; i < RPSportsText3D::EType_Max; i++) {
        mpText[i] = NULL;
    }
    for (int i = 0; i < RPSportsText3DNumber::EType_Max; i++) {
        mpNumber[i] = NULL;
    }
}

/**
 * @brief Does nothing
 */
void RPSportsWipeText3D::Configure() {}

/**
 * @brief Creates the model scene and the three views
 * @details The parameters are the IDs of the views. A higher ID is drawn later.
 */
void RPSportsWipeText3D::CreateView(u8 viewNo0, u8 viewNo1, u8 viewNo2) {
    mViews[0].viewNo = viewNo0;
    mViews[1].viewNo = viewNo1;
    mViews[2].viewNo = viewNo2;

    if (viewNo0 < viewNo1 && viewNo0 < viewNo2) {
        mFirstViewNo = viewNo0;
    } else if (viewNo1 < viewNo0 && viewNo1 < viewNo2) {
        mFirstViewNo = viewNo1;
    } else {
        mFirstViewNo = viewNo2;
    }

    RPGrpModelManager::GetCurrent()->CreateModelScene(DRAW_SCENE, 0, 3);

    for (int i = 0; i < VIEW_MAX; i++) {
        mViews[i].targetNo = 0;
        mViews[i].pCamera = new RPGrpCamera();
        mViews[i].pScreen = new RPGrpScreen();

        RPGrpRenderer::GetCurrent()->CreateView3D(
            mViews[i].viewNo, mViews[i].pCamera, mViews[i].pScreen);

        mViews[i].pView =
            RPGrpRenderer::GetCurrent()->GetView(mViews[i].viewNo);
        mViews[i].pView->SetDrawScene(DRAW_SCENE);
        mViews[i].pView->EnableFillBufferDepth();
        mViews[i].flags = 0;
    }
}

/**
 * @brief Creates the buffer for the picture
 */
inline RPSportsWipeFade::RPSportsWipeFade(RPSportsWipeText3D* pParent)
    : RPSportsWipeBase(pParent) {
    mpScreen = new RPGrpScreen(RPGrpScreen::GetRootScreen());
    mpCapture = new RPGrpCaptureTexture(mpScreen, GX_TF_RGB565);
}

/**
 * @brief Loads the models and creates the objects that the sport uses
 */
void RPSportsWipeText3D::LoadResource() {
    RPGrpHandle handle = CreateResFile(
        RPSysResourceManager::GetInstance()->GetStaticCommonArchive(),
        "G3D/wipe_scene.brres");

    RPGrpModelManager::GetCurrent()->GetLightManager(DRAW_SCENE)->LoadScnLight(
        handle, "3Dfont_wipe_Scene", 0.0f, -1);

    mpFade = new RPSportsWipeFade(this);
    mpScene = new RPSportsWipeScene(this);

    if (mSport == ESport_Box || mSport == ESport_Bsb) {
        mpSlide = new RPSportsWipeSlide(this);
    }

    for (int i = sTextFirst[mSport]; i <= sTextLast[mSport]; i++) {
        mpText[i] = new RPSportsText3D(this, i);
    }
    for (int i = 0; i <= RPSportsText3D::EType_Vs; i++) {
        mpText[i] = new RPSportsText3D(this, i);
    }
    for (int i = sNumberFirst[mSport]; i <= sNumberLast[mSport]; i++) {
        mpNumber[i] = new RPSportsText3DNumber(this, i);
    }

    if (mSport == ESport_Bsb) {
        mpScore = new RPSportsText3DScore(this);
    }
}

/**
 * @brief Stops everything and frees the views from their targets
 */
void RPSportsWipeText3D::Reset() {
    for (int i = 0; i < VIEW_MAX; i++) {
        mViews[i].targetNo = 0;
        mViews[i].pCamera->Identity();

        InitScreen(mViews[i].pScreen);

        mViews[i].pView->DisableSysCalc();
        mViews[i].flags = 0;
    }

    mpFade->Reset();
    mpScene->Reset();

    if (mpSlide != NULL) {
        mpSlide->Reset();
    }

    for (int i = sTextFirst[mSport]; i <= sTextLast[mSport]; i++) {
        mpText[i]->Reset();
    }
    for (int i = 0; i <= RPSportsText3D::EType_Vs; i++) {
        mpText[i]->Reset();
    }
    for (int i = sNumberFirst[mSport]; i <= sNumberLast[mSport]; i++) {
        mpNumber[i]->Reset();
    }

    if (mpScore != NULL) {
        mpScore->Reset();
    }

    mNextView = 0;
    mActiveViews = 0;
    mIsCaptured = false;
}

/**
 * @brief Updates the views and all objects
 */
void RPSportsWipeText3D::Calc() {
    for (int i = 0; i < VIEW_MAX; i++) {
        View& rView = mViews[i];

        // A view is on while something plays in it. It covers its target
        if (rView.flags != 0) {
            rView.pScreen->CopyFromAnother(*RPGrpRenderer::GetCurrent()
                                                ->GetView(rView.targetNo)
                                                ->GetEnableScreen());
            rView.pScreen->SetNearZ(1.0f);
            rView.pScreen->SetFovy(45.0f);
            rView.pScreen->SetCanvasMode(EGG::Frustum::CANVAS_CC);

            // Clear the flags of the objects that have ended
            if (rView.flags & View::EFlag_Fade) {
                rView.pScreen->SetFovy(45.0f);

                if (!mpFade->IsPlaying()) {
                    rView.flags &= ~View::EFlag_Fade;
                }
            }

            if (rView.flags & View::EFlag_Scene) {
                rView.pScreen->SetFovy(45.0f);

                if (!mpScene->IsPlaying()) {
                    rView.flags &= ~View::EFlag_Scene;
                }
            }

            if (rView.flags & View::EFlag_Slide) {
                rView.pScreen->SetFovy(45.0f);

                if (IsSlideOpened()) {
                    rView.flags &= ~View::EFlag_Slide;
                }
            }

            if (rView.flags & View::EFlag_Text) {
                if (!mpText[rView.textIdx]->IsPlaying()) {
                    rView.flags &= ~View::EFlag_Text;
                    rView.textIdx = -1;
                }
            }

            if (rView.flags & View::EFlag_Number) {
                if (!mpNumber[rView.numberIdx]->IsPlaying()) {
                    rView.flags &= ~View::EFlag_Number;
                    rView.numberIdx = -1;
                }
            }

            if (rView.flags & View::EFlag_Score) {
                if (!mpScore->IsPlaying()) {
                    rView.flags &= ~View::EFlag_Score;
                }
            }
        } else {
            rView.pView->DisableSysCalc();
        }
    }

    // Update the objects
    mpFade->Calc();
    mpScene->Calc();

    if (mpSlide != NULL) {
        mpSlide->Calc();
    }

    for (int i = sTextFirst[mSport]; i <= sTextLast[mSport]; i++) {
        mpText[i]->Calc();
    }
    for (int i = 0; i <= RPSportsText3D::EType_Vs; i++) {
        mpText[i]->Calc();
    }
    for (int i = sNumberFirst[mSport]; i <= sNumberLast[mSport]; i++) {
        mpNumber[i]->Calc();
    }

    if (mpScore != NULL) {
        mpScore->Calc();
    }
}

/**
 * @brief Draws the objects, and the picture of the screen under the HOME Menu
 * @details The renderer calls it in each render pass.
 *
 * While the HOME Menu is open, the scene does not draw its views. The first
 * frame captures the screen after all of them. The next frames draw that
 * picture in the last view of the renderer.
 */
void RPSportsWipeText3D::UserDraw() {
    mpFade->UserDraw();
    mpScene->UserDraw();

    if (mpSlide != NULL) {
        mpSlide->UserDraw();
    }

    if (RPGrpRenderer::GetDrawPass() == RPGrpRenderer::RENDERPASS_SYSDRAW) {
        // Show each text only in its own view
        for (int i = sTextFirst[mSport]; i <= sTextLast[mSport]; i++) {
            mpText[i]->CalcVisible();
        }
        for (int i = 0; i <= RPSportsText3D::EType_Vs; i++) {
            mpText[i]->CalcVisible();
        }
        for (int i = sNumberFirst[mSport]; i <= sNumberLast[mSport]; i++) {
            mpNumber[i]->CalcVisible();
        }

        if (mpScore != NULL) {
            mpScore->CalcVisible();
        }
    } else if (RPGrpRenderer::GetDrawPass() ==
               RPGrpRenderer::RENDERPASS_SYSCALC) {
        // Before the views: turn them off if there is a picture
        if (RPSysHomeMenuMgr::GetInstance()->isActive()) {
            if (!mIsCaptured) {
                // Remember which views are on
                mActiveViews = 0;

                for (int i = 0; i < RPGrpRenderer::MAX_VIEW - 1; i++) {
                    RPGrpView* pView =
                        RPGrpRenderer::GetCurrent()->GetView((u8)i);
                    if (pView != NULL && pView->IsSysCalc()) {
                        mActiveViews |= 1 << i;
                    }
                }
            } else {
                for (int i = 0; i < RPGrpRenderer::MAX_VIEW - 1; i++) {
                    RPGrpView* pView =
                        RPGrpRenderer::GetCurrent()->GetView((u8)i);
                    if (pView != NULL && (mActiveViews & 1 << i)) {
                        pView->DisableSysCalc();
                    }
                }
            }
        } else if (mIsCaptured) {
            // The HOME Menu was closed
            mIsCaptured = false;
            mpCaptureBuffer->free();
            mpCaptureBuffer = NULL;
        }
    } else if (RPGrpRenderer::GetCurrentViewID() ==
               RPGrpRenderer::MAX_VIEW - 1) {
        // The last view, after all views of the scene
        if (RPGrpRenderer::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAWBEFORE) {
            if (RPSysHomeMenuMgr::GetInstance()->isActive()) {
                RPGrpScreen* pScreen = RPGrpRenderer::GetCurrentScreen();

                if (!mIsCaptured) {
                    mIsCaptured = true;

                    const EGG::Screen::DataEfb& rEfb = pScreen->GetDataEfb();
                    mpCaptureBuffer = EGG::TextureBuffer::alloc(
                        rEfb.vp.width, rEfb.vp.height, GX_TF_RGBA8);
                    mpCaptureBuffer->capture(rEfb.vp.x, rEfb.vp.y);
                } else {
                    // Draw the picture over the whole screen
                    EGG::Screen screen(*pScreen);
                    screen.SetNearZ(0.0f);
                    screen.SetFarZ(1.0f);
                    screen.SetCanvasMode(EGG::Frustum::CANVAS_LU);
                    screen.SetProjectionType(EGG::Frustum::PROJ_ORTHO);
                    screen.SetProjectionGX();

                    EGG::DrawGX::BeginDrawScreen(true, true, true);
                    GXInvalidateTexAll();
                    mpCaptureBuffer->load(GX_TEXMAP0);

                    nw4r::math::MTX34 mtx;
                    PSMTXScale(mtx, pScreen->GetWidth(), pScreen->GetHeight(),
                               1.0f);
                    EGG::DrawGX::DrawScreenTexture(mtx, EGG::DrawGX::WHITE);
                }
            }
        } else if (RPGrpRenderer::GetDrawPass() ==
                   RPGrpRenderer::RENDERPASS_DRAW) {
            // Turn the views on again
            if (mIsCaptured) {
                for (int i = 0; i < RPGrpRenderer::MAX_VIEW - 1; i++) {
                    RPGrpView* pView =
                        RPGrpRenderer::GetCurrent()->GetView((u8)i);
                    if (pView != NULL && (mActiveViews & 1 << i)) {
                        pView->EnableSysCalc();
                    }
                }
            }
        }
    }
}

/**
 * @brief Starts a cross fade from the current picture of a view
 *
 * @param targetNo View to cover
 * @param speed Index of the length. Both lengths (0 and 1) are 30 frames
 * @param rColor Color that the old picture turns to
 */
void RPSportsWipeText3D::StartFade(u8 targetNo, int speed,
                                   const GXColor& rColor) {
    u8 idx = FindView(targetNo);
    mpFade->Start(idx, sFadeDuration[speed], rColor);
    mViews[idx].flags |= View::EFlag_Fade;
    mViews[idx].pView->EnableSysCalc();
}

/**
 * @brief Tests whether no cross fade plays
 */
bool RPSportsWipeText3D::IsFadeEnd() {
    return mpFade->IsEnd();
}

/**
 * @brief Starts a transition with a model
 *
 * @param targetNo View to cover
 * @param type Transition (RPSportsWipeScene::EType)
 */
void RPSportsWipeText3D::StartScene(u8 targetNo, int type) {
    u8 idx = FindView(targetNo);
    mpScene->Start(idx, type);
    mViews[idx].flags |= View::EFlag_Scene;
    mViews[idx].pView->EnableSysCalc();
}

/**
 * @brief Tests whether no transition with a model plays
 */
bool RPSportsWipeText3D::IsSceneEnd() {
    return mpScene->IsEnd();
}

/**
 * @brief Tests whether the model covers the screen now. True for one frame only
 */
bool RPSportsWipeText3D::IsSceneCovered() {
    return mpScene->IsCovered();
}

/**
 * @brief Slides the versus screen in, where it stays until EndSlide
 *
 * @param targetNo View to cover
 * @param viewL View to show in the left half
 * @param viewR View to show in the right half
 */
void RPSportsWipeText3D::StartSlide(u8 targetNo, u8 viewL, u8 viewR) {
    u8 idx = FindView(targetNo);
    mpSlide->Start(idx, RPSportsWipeSlide::EType_In);
    mpSlide->AttachViews(viewL, viewR);
    mViews[idx].flags |= View::EFlag_Slide;
    mViews[idx].pView->EnableSysCalc();
}

/**
 * @brief Slides the versus screen out
 * @bug The condition sets the flag of the versus screen (|=) where it should
 * test it (&). It is always true, so the slide always goes to the first view.
 * If the versus screen were in another view, it would leave that view at once.
 * The game never reaches this case: the versus screen is the first object that
 * a match of Baseball or Boxing starts, so FindView gives it the first view.
 */
void RPSportsWipeText3D::EndSlide() {
    for (int i = 0; i < VIEW_MAX; i++) {
        if (mViews[i].flags |= View::EFlag_Slide) {
            mpSlide->Start(i, RPSportsWipeSlide::EType_Out);
            break;
        }
    }
}

/**
 * @brief Tests whether the versus screen stays on the screen
 */
bool RPSportsWipeSlide::IsHold() {
    return mIsHold;
}

/**
 * @brief Starts a 3D text
 *
 * @param targetNo View to draw over
 * @param type Text (RPSportsText3D::EType). It must belong to the sport
 * @param sound Whether to play the fanfare of a result, in Tennis, Baseball and
 * Boxing
 * @param x Position on the screen, 0 for the center
 * @param y Position on the screen, 0 for the center
 */
void RPSportsWipeText3D::StartText(u8 targetNo, int type, bool sound, f32 x,
                                   f32 y) {
    u8 idx = FindView(targetNo);
    mpText[type]->Start(idx, x, y);
    mViews[idx].flags |= View::EFlag_Text;
    mViews[idx].textIdx = type;
    mViews[idx].pView->EnableSysCalc();

    if (sound &&
        (mSport == ESport_Tns || mSport == ESport_Bsb ||
         mSport == ESport_Box)) {
        switch (type) {
        case RPSportsText3D::EType_Win:
            RPSndAudioMgr::GetInstance()->startSystemSe(
                "FANFARE_GameSet_Win");
            break;
        case RPSportsText3D::EType_Lose:
            RPSndAudioMgr::GetInstance()->startSystemSe(
                "FANFARE_GameSet_Lose");
            break;
        case RPSportsText3D::EType_Tie:
            RPSndAudioMgr::GetInstance()->startSystemSe(
                "FANFARE_GameSet_Tie");
            break;
        }
    }
}

/**
 * @brief Keeps a text on the screen. Call it in every frame
 */
void RPSportsWipeText3D::HoldText(int type) {
    mpText[type]->Hold();
}

/**
 * @brief Ends a text early
 */
void RPSportsWipeText3D::StopText(int type) {
    mpText[type]->Stop();
}

/**
 * @brief Tests whether a text does not play
 */
bool RPSportsWipeText3D::IsTextEnd(int type) {
    return mpText[type]->IsEnd();
}

/**
 * @brief Starts a numbered 3D text. Only Boxing has them
 *
 * @param targetNo View to draw over
 * @param type Kind of text (RPSportsText3DNumber::EType)
 * @param number Number from 0
 * @param x Position on the screen, 0 for the center
 * @param y Position on the screen, 0 for the center
 */
void RPSportsWipeText3D::StartNumber(u8 targetNo, int type, u16 number, f32 x,
                                     f32 y) {
    u8 idx = FindView(targetNo);
    mpNumber[type]->Start(idx, number, x, y);
    mViews[idx].flags |= View::EFlag_Number;
    mViews[idx].numberIdx = type;
    mViews[idx].pView->EnableSysCalc();
}

/**
 * @brief Tests whether a numbered text does not play
 */
bool RPSportsWipeText3D::IsNumberEnd(int type) {
    return mpNumber[type]->IsEnd();
}

/**
 * @brief Starts the score (see RPSportsWipeText3D::StartScore)
 */
inline void RPSportsText3DScore::Start(u8 viewIdx, int* pNewScore,
                                       int* pOldScore, int wait, f32 x,
                                       f32 y) {
    RPSportsText3DBase::Start(viewIdx, x, y);
    mTeam = -1;

    for (int i = 0; i < TEAM_MAX; i++) {
        mScore[i][1] = pNewScore[i];
        mScore[i][0] = pOldScore[i];

        // This team has scored
        if (pOldScore[i] != pNewScore[i]) {
            mTeam = i;
        }
    }

    mWait = wait;
}

/**
 * @brief Starts the score of a Baseball match
 *
 * @param targetNo View to draw over
 * @param pNewScore New number of runs of both teams
 * @param pOldScore Old number of runs of both teams
 * @param wait 0 to go away on its own, below 0 to stay until EndScoreWait
 * @param x Position on the screen, 0 for the center
 * @param y Position on the screen, 0 for the center
 */
void RPSportsWipeText3D::StartScore(u8 targetNo, int* pNewScore,
                                    int* pOldScore, int wait, f32 x,
                                    f32 y) {
    u8 idx = FindView(targetNo);
    mpScore->Start(idx, pNewScore, pOldScore, wait, x, y);
    mViews[idx].flags |= View::EFlag_Score;
    mViews[idx].pView->EnableSysCalc();
}

/**
 * @brief Lets the score go away
 */
void RPSportsWipeText3D::EndScoreWait() {
    mpScore->SetWait(0);
}

/******************************************************************************
 *
 * RPSportsWipeObject
 *
 ******************************************************************************/
/**
 * @brief Makes the object idle, without a view
 */
void RPSportsWipeObject::Reset() {
    mState.Clear();
    mState.Init(RPSportsWipeState::EState_Idle);
    mViewIdx = -1;
    mType = -1;
}

/**
 * @brief Updates the state
 */
void RPSportsWipeObject::Calc() {
    mState.Calc();
}

/******************************************************************************
 *
 * RPSportsWipeBase
 *
 ******************************************************************************/
/**
 * @brief Makes the transition idle
 */
void RPSportsWipeBase::Reset() {
    RPSportsWipeObject::Reset();
    mDuration = 0;

    GXColor white = {255, 255, 255, 255};
    mColor = white;
    mRatio = 0.0f;
}

/**
 * @brief Updates the transition and ends it when its time is over or CalcPlay
 * is done
 */
void RPSportsWipeBase::Calc() {
    RPSportsWipeObject::Calc();

    int frame = static_cast<int>(mState.GetFrame());

    switch (mState.GetState()) {
    case RPSportsWipeState::EState_Idle:
        if (frame == 0) {
            mRatio = 0.0f;
        }

        CalcIdle(frame);
        break;

    case RPSportsWipeState::EState_Play:
        if (mDuration > 0) {
            mRatio = static_cast<f32>(frame) / static_cast<f32>(mDuration);
        }

        if (CalcPlay(frame) || (mDuration >= 0 && mDuration <= frame)) {
            mState.Change(RPSportsWipeState::EState_Idle);
        }
        break;
    }
}

/**
 * @brief Starts a transition with a fixed length
 *
 * @param viewIdx Index of the view to draw in
 * @param duration Length in frames
 * @param rColor Color to fade to
 */
void RPSportsWipeBase::Start(u8 viewIdx, u16 duration, const GXColor& rColor) {
    mState.Clear();
    mViewIdx = viewIdx;
    mType = -1;
    mDuration = duration;
    mColor = rColor;
    mState.Init(RPSportsWipeState::EState_Play);
}

/**
 * @brief Starts a transition that ends when CalcPlay is done
 *
 * @param viewIdx Index of the view to draw in
 * @param type Transition (EType of the class)
 */
void RPSportsWipeBase::Start(u8 viewIdx, u8 type) {
    mViewIdx = viewIdx;
    mType = type;
    mDuration = -1;
    mState.Init(RPSportsWipeState::EState_Play);
}

/******************************************************************************
 *
 * RPSportsWipeFade
 *
 ******************************************************************************/
/**
 * @brief Makes the fade idle
 */
void RPSportsWipeFade::Reset() {
    RPSportsWipeBase::Reset();
}

/**
 * @brief Copies the area of the view. The fixed length ends the fade
 */
bool RPSportsWipeFade::CalcPlay(int /* frame */) {
    mpScreen->CopyFromAnother(*mpParent->GetViewInfo(mViewIdx).pScreen);
    return false;
}

/**
 * @brief Captures the picture in the first frame, then draws it over the view
 */
void RPSportsWipeFade::UserDraw() {
    if (mState.GetState() == RPSportsWipeState::EState_Idle) {
        return;
    }
    if (!IsCurrentViewID()) {
        return;
    }
    if (RPGrpRenderer::GetDrawPass() != RPGrpRenderer::RENDERPASS_DRAW) {
        return;
    }

    if (mState.GetState() == RPSportsWipeState::EState_Play &&
        static_cast<int>(mState.GetFrame()) == 0) {
        mpCapture->Capture();
        return;
    }

    RPGrpTexture texture(mpCapture);
    GXLoadTexObj(&texture.GetTexObj(), GX_TEXMAP0);

    nw4r::math::VEC3 pos;
    nw4r::math::VEC2 screenPos(-mpScreen->GetWidth() / 2.0f,
                               -mpScreen->GetHeight() / 2.0f);
    GetView()->GetScreenToWorld(&pos, screenPos);

    nw4r::math::MTX34 mtx;
    PSMTXScale(mtx, mpScreen->GetWidth(), mpScreen->GetHeight(), 1.0f);
    PSMTXTransApply(mtx, mtx, pos.x, pos.y, pos.z);

    EGG::DrawGX::BeginDrawScreen(false, true, true);

    // From the picture as it is to a transparent one in the color
    GXColor color;
    f32 t = mRatio;
    color.r = Lerp(t, 255.0f, mColor.r);
    color.g = Lerp(t, 255.0f, mColor.g);
    color.b = Lerp(t, 255.0f, mColor.b);
    color.a = Lerp(t, 255.0f, 0.0f);
    EGG::DrawGX::DrawScreenTexture(mtx, color);
}

/******************************************************************************
 *
 * RPSportsWipeScene
 *
 ******************************************************************************/
/**
 * @brief Loads the models of all types
 */
RPSportsWipeScene::RPSportsWipeScene(RPSportsWipeText3D* pParent)
    : RPSportsWipeBase(pParent), mIsCovered(false) {
    static const char* sSceneFiles[RPSportsWipeScene::EType_Max] = {
        "G3D/wipe_replay.brres",
        "G3D/bwg_strike_model.brres",
        "G3D/bwg_strike_model.brres",
    };
    static const char* sSceneChrNames[RPSportsWipeScene::EType_Max] = {
        "wipe_replay",
        "strike0",
        "strike1",
    };
    static const char* sSceneModelNames[RPSportsWipeScene::EType_Max] = {
        "wipe_replay",
        "strike",
        "strike",
    };

    for (int i = 0; i < EType_Max; i++) {
        EGG::Archive* pArchive;
        if (i == EType_Replay) {
            pArchive =
                RPSysResourceManager::GetInstance()->GetStaticCommonArchive();
        } else {
            pArchive =
                RPSysResourceManager::GetInstance()->GetStaticLocalArchive();
        }

        RPGrpHandle handle = CreateResFile(pArchive, sSceneFiles[i]);

        mpModels[i] =
            RPGrpModel::Construct(handle, sSceneModelNames[i], 3, 0, 0);
        mpModels[i]->SetDrawScene(DRAW_SCENE);

        RPGrpModelAnm* pAnm = mpModels[i]->GetModelAnm();
        pAnm->CreateBuffer(RPGrpModelAnm::Anm_Chr, 1);
        pAnm->RegistFromResFile(RPGrpModelAnm::Anm_Chr, 0, handle,
                                sSceneChrNames[i]);
        pAnm->CreateBuffer(RPGrpModelAnm::Anm_Clr, 1);
        pAnm->RegistFromResFile(RPGrpModelAnm::Anm_Clr, 0, handle,
                                sSceneModelNames[i]);
        pAnm->CreateBuffer(RPGrpModelAnm::Anm_TexSrt, 1);
        pAnm->RegistFromResFile(RPGrpModelAnm::Anm_TexSrt, 0, handle,
                                sSceneModelNames[i]);
    }
}

/**
 * @brief Makes the transition idle
 */
void RPSportsWipeScene::Reset() {
    RPSportsWipeBase::Reset();
    mIsCovered = false;
}

/**
 * @brief Plays the animation of the model
 * @details The replay transition covers the screen in frame 75 of 80. The two
 * strikes do so in their last frame.
 *
 * @param frame Frames since the start
 * @return Whether the animation is over
 */
bool RPSportsWipeScene::CalcPlay(int frame) {
    static const char* sSceneEffectNames[RPSportsWipeScene::EType_Max] = {
        "Scm_wipe",
        NULL,
        NULL,
    };

    RPGrpModelAnm* pAnm = mpModels[mType]->GetModelAnm();

    if (frame == 0) {
        RPSndAudioMgr::GetInstance()->startSystemSe("SE_TR_Common_Sports_Wipe");
        pAnm->Start(RPGrpModelAnm::Anm_Chr, 0, 0.0f);
        pAnm->Start(RPGrpModelAnm::Anm_Clr, 0, 0.0f);
        pAnm->Start(RPGrpModelAnm::Anm_TexSrt, 0, 0.0f);
    } else {
        pAnm->SetFrame(RPGrpModelAnm::Anm_Chr, 0, frame);
        pAnm->SetFrame(RPGrpModelAnm::Anm_Clr, 0, frame);
        pAnm->SetFrame(RPGrpModelAnm::Anm_TexSrt, 0, frame);
    }

    if (mType == EType_Replay) {
        mIsCovered = frame == 75;
    } else {
        mIsCovered = frame == pAnm->GetNumFrame(RPGrpModelAnm::Anm_Chr, 0);
    }

    nw4r::math::MTX34 mtx;
    PSMTXTrans(mtx, 0.0f, 0.0f, -23.0f);

    SetModelMtx(mpModels[mType], &mtx);
    mpModels[mType]->Calc();
    mpModels[mType]->Entry();

    if (frame == 0 && sSceneEffectNames[mType] != NULL) {
        RPSysEffect effect("Scm_wipe", DRAW_SCENE, 0);
        effect.create();
        effect.setMtx(mtx);
        effect.update();
    }

    f32 numFrame = pAnm->GetNumFrame(RPGrpModelAnm::Anm_Chr, 0);
    return pAnm->GetFrame(RPGrpModelAnm::Anm_Chr, 0) >= numFrame;
}

/**
 * @brief Shows the model only in its own view
 */
void RPSportsWipeScene::UserDraw() {
    if (mState.GetState() != RPSportsWipeState::EState_Play) {
        return;
    }
    if (RPGrpRenderer::GetDrawPass() != RPGrpRenderer::RENDERPASS_SYSDRAW) {
        return;
    }

    RPGrpModel* pModel = mpModels[mType];
    if (pModel->IsEntered()) {
        pModel->SetVisible(IsCurrentViewID());
    }
}

/******************************************************************************
 *
 * RPSportsWipeSlide
 *
 ******************************************************************************/
/**
 * @brief Loads the model and gives its halves the pictures of the two views
 */
RPSportsWipeSlide::RPSportsWipeSlide(RPSportsWipeText3D* pParent)
    : RPSportsWipeBase(pParent), mpModel(NULL), mNumFrame(0) {
    static const char* sSlideFiles[] = {
        "G3D/wipe_slide.brres",
        "G3D/wipe_slide.brres",
    };
    static const char* sSlideChrNames[] = {
        "wipe_slide_bbl",
        "wipe_slide_box",
    };
    static const char* sSlideTextureNames[RPSportsWipeSlide::VIEW_MAX] = {
        "dammy_L",
        "dammy_R",
    };
    static const char* sSlideEffectNames[RPSportsWipeSlide::EFFECT_MAX] = {
        "Scm_vs_sparkline01_top",     "Scm_vs_sparkline01_thund01",
        "Scm_vs_sparkline01_thund02", "Scm_vs_sparkline01_thund03",
        "Scm_vs_sparkline01_thund04", "Scm_vs_sparkline01_glow",
    };

    int idx = pParent->GetSport() != RPSportsWipeText3D::ESport_Bsb ? 1 : 0;

    RPGrpHandle handle = CreateResFile(
        RPSysResourceManager::GetInstance()->GetStaticCommonArchive(),
        sSlideFiles[idx]);

    mpModel = RPGrpModel::Construct(handle, "wipe_slide", 3, 0, 0);
    mpModel->SetDrawScene(DRAW_SCENE);

    RPGrpModelAnm* pAnm = mpModel->GetModelAnm();
    pAnm->CreateBuffer(RPGrpModelAnm::Anm_Chr, 1);
    pAnm->RegistFromResFile(RPGrpModelAnm::Anm_Chr, 0, handle,
                            sSlideChrNames[idx]);
    mNumFrame = pAnm->GetNumFrame(RPGrpModelAnm::Anm_Chr, 0);

    for (int i = 0; i < VIEW_MAX; i++) {
        mpScreen[i] = new RPGrpScreen(0.0f, 0.0f, EGG::Screen::GetSizeYMax(),
                                      EGG::Screen::GetSizeYMax(), NULL,
                                      EGG::Frustum::CANVAS_CC);
        mpScreen[i]->SetProjectionAbsolute();

        mpCapture[i] = new RPGrpCaptureTexture(mpScreen[i], GX_TF_RGB565);
        // Clear the color, the alpha and the depth after the capture
        mpCapture[i]->SetEfbFlags(7);

        mpModel->ReplaceTexture(sSlideTextureNames[i],
                                RPGrpTexture(mpCapture[i]), false);
    }

    for (int i = 0; i < VIEW_MAX; i++) {
        mpOldScreen[i] = NULL;
        mViewNo[i] = -1;
    }

    for (int i = 0; i < EFFECT_MAX; i++) {
        mpEffect[i] = new RPSysEffect(sSlideEffectNames[i], DRAW_SCENE, 0);
    }
}

/**
 * @brief Makes the versus screen idle and gives the two views their screens
 * back
 */
void RPSportsWipeSlide::Reset() {
    RPSportsWipeBase::Reset();
    mIsHold = false;

    for (int i = 0; i < VIEW_MAX; i++) {
        if (mpOldScreen[i] != NULL) {
            RPGrpRenderer::GetCurrent()
                ->GetView((u8)mViewNo[i])
                ->AttachScreen(mpOldScreen[i]);
            mpOldScreen[i] = NULL;
            mViewNo[i] = -1;
        }
    }
}

/**
 * @brief Makes two views draw into the pictures of the halves
 *
 * @param viewL View for the left half
 * @param viewR View for the right half
 */
// NOTE: Always inlined. The linker strips this copy, but its constants stay.
void RPSportsWipeSlide::AttachViews(u8 viewL, u8 viewR) {
    mViewNo[0] = viewL;
    mViewNo[1] = viewR;

    for (int i = 0; i < VIEW_MAX; i++) {
        mpOldScreen[i] = RPGrpRenderer::GetCurrent()
                             ->GetView((u8)mViewNo[i])
                             ->AttachScreen(mpScreen[i]);

        mpScreen[i]->SetFovy(mpOldScreen[i]->GetFovy());
        mpScreen[i]->SetNearZ(mpOldScreen[i]->GetNearZ());
        mpScreen[i]->SetFarZ(mpOldScreen[i]->GetFarZ());
    }
}

/**
 * @brief Slides the halves in or out
 * @details The way out plays the same animation backwards. The two views get
 * their screens back at its start, so the halves then keep their last pictures.
 *
 * @param frame Frames since the start
 * @return Whether the slide is over
 */
bool RPSportsWipeSlide::CalcPlay(int frame) {
    RPGrpModelAnm* pAnm = mpModel->GetModelAnm();

    int anmFrame;
    if (mType == EType_In) {
        anmFrame = frame;
    } else {
        anmFrame = mNumFrame - frame;
    }

    if (frame == 0) {
        pAnm->Start(RPGrpModelAnm::Anm_Chr, 0, 0.0f);

        switch (mType) {
        case EType_Out:
            for (int i = 0; i < VIEW_MAX; i++) {
                RPGrpRenderer::GetCurrent()
                    ->GetView((u8)mViewNo[i])
                    ->AttachScreen(mpOldScreen[i]);
                mpOldScreen[i] = NULL;
                mViewNo[i] = -1;
            }
            for (int i = 0; i < EFFECT_MAX; i++) {
                mpEffect[i]->forceKill();
            }
            break;

        case EType_In:
            RPGrpRenderer::GetCurrent()
                ->GetView((u8)mViewNo[0])
                ->EnableSysCalc();
            RPGrpRenderer::GetCurrent()
                ->GetView((u8)mViewNo[1])
                ->EnableSysCalc();
            break;
        }
    }

    // Sparks between the halves
    if (mType == EType_In && anmFrame == 19) {
        for (int i = EFFECT_MAX - 1; i >= 0; i--) {
            mpEffect[i]->create();
        }
    }

    pAnm->SetFrame(RPGrpModelAnm::Anm_Chr, 0, anmFrame);

    bool done = false;
    if (frame >= mNumFrame) {
        done = true;

        switch (mType) {
        case EType_Out:
            break;
        case EType_In:
            mIsHold = true;
            break;
        }
    }

    CalcModel();
    return done;
}

/**
 * @brief Keeps the versus screen on the screen until it slides out
 *
 * @param frame Frames since the slide ended
 */
void RPSportsWipeSlide::CalcIdle(int frame) {
    if (frame == 0 && mType == EType_Out) {
        mIsHold = false;
    }

    if (mIsHold) {
        CalcModel();
    }
}

/**
 * @brief Places the model and its effects
 * @details The model fills the wide screen. The effects follow the line between
 * the halves, from the joint "eff_under" to "eff_top".
 */
void RPSportsWipeSlide::CalcModel() {
    nw4r::math::VEC3 scale(
        EGG::Screen::GetSizeXMax(EGG::Screen::TV_MODE_WIDE) / 42.0f,
        EGG::Screen::GetSizeYMax(EGG::Screen::TV_MODE_WIDE) / 24.0f, 1.0f);

    nw4r::math::VEC3 pos;
    f32 zero = 0.0f;
    nw4r::math::VEC2 center(zero, zero);
    GetView()->GetScreenToWorld(&pos, center);

    nw4r::math::MTX34 mtx;
    PSMTXTrans(mtx, pos.x, pos.y, pos.z);

    mpModel->SetBaseScale(scale);
    SetModelMtx(mpModel, &mtx);
    mpModel->Calc();
    mpModel->Entry();

    // Direction of the line between the halves
    const nw4r::math::MTX34* pTop =
        mpModel->GetWorldMtxPtr(mpModel->GetJointIndex("eff_top"));
    const nw4r::math::MTX34* pUnder =
        mpModel->GetWorldMtxPtr(mpModel->GetJointIndex("eff_under"));

    nw4r::math::VEC3 dir(pTop->_03 - pUnder->_03, pTop->_13 - pUnder->_13,
                         pTop->_23 - pUnder->_23);
    PSVECNormalize(dir, dir);

    SetMtxBase(&mEffectMtx, RPUtlDohMath::AxisType_Y, &dir);
    SetMtxBase(&mEffectMtx, RPUtlDohMath::AxisType_Z, &RPUtlDohMath::AXIS_ZP);
    RPUtlDohMath::MTX34Normalize(&mEffectMtx, &mEffectMtx,
                                 RPUtlDohMath::AxisOrder_ZY);

    mEffectMtx._03 = mtx._03;
    mEffectMtx._13 = mtx._13;
    mEffectMtx._23 = mtx._23;

    mEffectScale = scale;
    mEffectScale.z = scale.y;
    mEffectScale.y = scale.y;
    mEffectScale.x = scale.y;

    for (int i = 0; i < EFFECT_MAX; i++) {
        mpEffect[i]->setMtx(mEffectMtx);
        mpEffect[i]->setScale(mEffectScale);
        mpEffect[i]->update();
    }
}

/**
 * @brief Shows the model only in its own view and captures the two views
 */
void RPSportsWipeSlide::UserDraw() {
    if (mState.GetState() != RPSportsWipeState::EState_Idle || mIsHold) {
        if (RPGrpRenderer::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_SYSDRAW) {
            mpModel->SetVisible(IsCurrentViewID());
        } else if (RPGrpRenderer::GetDrawPass() ==
                   RPGrpRenderer::RENDERPASS_DRAW) {
            for (int i = 0; i < VIEW_MAX; i++) {
                if (mViewNo[i] == RPGrpRenderer::GetCurrentViewID()) {
                    mpCapture[i]->Capture();
                }
            }
        }
    }
}

/******************************************************************************
 *
 * RPSportsText3DBase
 *
 ******************************************************************************/
/**
 * @brief Makes the text idle
 */
void RPSportsText3DBase::Reset() {
    RPSportsWipeObject::Reset();
    mPos.y = 0.0f;
    mPos.x = 0.0f;
    mFlags = 0;
}

/**
 * @brief Tests whether the text repeats until it is stopped
 */
bool RPSportsText3DBase::IsLoop() {
    return false;
}

/**
 * @brief Plays the animations and places the model
 */
void RPSportsText3DBase::Calc() {
    RPSportsWipeObject::Calc();

    switch (mState.GetState()) {
    case RPSportsWipeState::EState_Play: {
        if (static_cast<u32>(mState.GetFrame()) == 0) {
            mFrame = 0;

            for (int i = 0; i <= RPGrpModelAnm::Anm_Shp; i++) {
                RPGrpModelAnm* pAnm = mpModel->GetModelAnm();
                if (pAnm->HasAnm(static_cast<RPGrpModelAnm::Anm>(i))) {
                    pAnm->Start(static_cast<RPGrpModelAnm::Anm>(i), 0, 0.0f);
                }
            }
        }

        // End
        if (mFrame >= mNumFrame || (mFlags & EFlag_Stop)) {
            mState.Change(RPSportsWipeState::EState_Idle);
            break;
        }

        if (mpModel == NULL) {
            break;
        }

        for (int i = 0; i <= RPGrpModelAnm::Anm_Shp; i++) {
            RPGrpModelAnm* pAnm = mpModel->GetModelAnm();
            if (pAnm->HasAnm(static_cast<RPGrpModelAnm::Anm>(i))) {
                pAnm->SetFrame(static_cast<RPGrpModelAnm::Anm>(i), 0, mFrame);
            }
        }

        // Next frame. A held text stops at frame 30 or its last one
        if (IsLoop()) {
            mFrame = (mFrame + 1) % mNumFrame;
        } else if (!(mFlags & EFlag_Hold) ||
                   mFrame < (mNumFrame - 1 < 30 ? mNumFrame - 1 : 30)) {
            mFrame++;
        }

        nw4r::math::VEC3 pos;
        GetView()->GetScreenToWorld(&pos, mPos);

        nw4r::math::MTX34 mtx;
        PSMTXTrans(mtx, pos.x, pos.y, pos.z);

        f32 scale = GetScale();
        mpModel->SetBaseScale(scale, scale, scale);
        SetModelMtx(mpModel, &mtx);
        mpModel->Calc();
        mpModel->Entry();

        mFlags &= ~EFlag_Hold;
        break;
    }

    case RPSportsWipeState::EState_Idle:
        if (static_cast<u32>(mState.GetFrame()) == 0) {
            mViewIdx = -1;
        }
        break;
    }

    mFlags &= ~EFlag_Stop;
}

/**
 * @brief Shows the model only in its own view
 */
void RPSportsText3DBase::CalcVisible() {
    if (mpModel != NULL && mpModel->IsEntered()) {
        mpModel->SetVisible(IsCurrentView());
    }
}

/**
 * @brief Gets the size of the model for the width of its view
 * @details A narrow view, for example half of the screen, gets a smaller text.
 */
inline f32 RPSportsText3DBase::CalcScale() {
    f32 scale = 22.0f;
    f32 min =
        EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_WIDE ? 0.625f : 0.25f;

    f32 t = static_cast<f32>(GetView()->GetScreen()->GetWidth()) /
            static_cast<f32>(EGG::Screen::GetSizeXMax());

    return scale * Lerp(t, min, 1.0f);
}

/**
 * @brief Gets the size of the model
 */
f32 RPSportsText3DBase::GetScale() {
    return CalcScale();
}

/******************************************************************************
 *
 * RPSportsText3D
 *
 ******************************************************************************/
/**
 * @brief Loads the model and its animations
 *
 * @param type Text to load (EType)
 */
RPSportsText3D::RPSportsText3D(RPSportsWipeText3D* pParent, int type)
    : RPSportsText3DBase(pParent), mTextType(type), mpEffect(NULL) {
    static const char* sTextFiles[RPSportsText3D::EType_Max] = {
        "all_win",
        "all_lose",
        "all_tie",
        "all_VS",
        "bbl_play_ball_model",
        "bbl_game_set_model",
        "bbl_home_run0_model",
        "bbl_home_run1_model",
        "glf_hole_in_one_model",
        "glf_chip_in_model",
        "glf_nice_in_model",
        "glf_nice_on_model",
        "box_fight_model",
        "box_down_model",
        "box_KO_model",
        "bwg_spare_model",
        "bwg_spare_model",
        "bwg_nice_throw_model",
    };
    static const char* sTextNames[RPSportsText3D::EType_Max] = {
        "win",       "lose",     "tie",       "VS",        "play_ball",
        "game_set",  "home_run0", "home_run1", "hole_in_one", "chip_in",
        "nice_in",   "nice_on",  "fight",     "down",      "KO",
        "spare",     "spare",    "nice_throw",
    };

    char path[256];
    std::sprintf(path, "G3D/%s.brres", sTextFiles[type]);

    if (sTextFiles[type] != NULL) {
        RPGrpHandle handle = CreateResFile(
            RPSysResourceManager::GetInstance()->GetStaticLocalArchive(), path);

        mpModel = RPGrpModel::Construct(handle, sTextNames[type], 3, 0, 0);
        mpModel->SetDrawScene(DRAW_SCENE);

        RPGrpModelAnm* pAnm = mpModel->GetModelAnm();

        for (int i = 0; i <= RPGrpModelAnm::Anm_Shp; i++) {
            RPGrpModelAnm::Anm anm = static_cast<RPGrpModelAnm::Anm>(i);

            if (RPGrpModelResManager::GetCurrent()->HasFile(
                    sAnmResTypes[i], handle, sTextNames[type])) {
                pAnm->CreateBuffer(anm, 1);
                pAnm->RegistFromResFile(anm, 0, handle, sTextNames[type]);

                int num = pAnm->GetNumFrame(anm, 0);
                mNumFrame = mNumFrame > num ? mNumFrame : num;
            }
        }
    }

    if (mTextType == EType_Win) {
        mpEffect = new RPSysEffect("Scm_win", DRAW_SCENE, 0);
    }
}

/**
 * @brief Makes the text idle
 */
void RPSportsText3D::Reset() {
    RPSportsText3DBase::Reset();
}

/**
 * @brief Moves an effect to the model
 */
inline void RPSportsText3D::SetEffectPos(RPSysEffect* pEffect) {
    nw4r::math::VEC3 pos;
    GetModelPos(&pos, mpModel);
    pEffect->setPos(pos);
    pEffect->setScale(mpModel->GetBaseScale());
}

/**
 * @brief Updates the text and starts its effect
 */
void RPSportsText3D::Calc() {
    RPSportsText3DBase::Calc();

    switch (mState.GetState()) {
    case RPSportsWipeState::EState_Play:
        switch (mTextType) {
        case EType_Win:
            if (static_cast<u32>(mState.GetFrame()) == 0) {
                mpEffect->create();
                SetEffectPos(mpEffect);
                mpEffect->update();
            }
            break;

        case EType_HomeRun0:
            if (static_cast<u32>(mState.GetFrame()) == 0) {
                RPSysEffect effect("Scm_bsb_homerun00", DRAW_SCENE, 0);
                effect.create();
                SetEffectPos(&effect);
                effect.update();
            }
            break;

        case EType_HomeRun1:
            if (static_cast<u32>(mState.GetFrame()) == 0) {
                RPSysEffect effect("Scm_bsb_homerun01", DRAW_SCENE, 0);
                effect.create();
                SetEffectPos(&effect);
                effect.update();
            }
            break;

        case EType_Ko:
            if (static_cast<u32>(mState.GetFrame()) == 31) {
                RPSysEffect effect("Scm_box_ko_spark", DRAW_SCENE, 0);
                effect.create();
                SetEffectPos(&effect);
                effect.update();
            }
            break;

        case EType_SplitGet:
            if (static_cast<u32>(mState.GetFrame()) == 0) {
                RPSysEffect effect("Scm_bow_splitget", DRAW_SCENE, 0);
                effect.create();
                SetEffectPos(&effect);
                effect.update();
            }
            break;
        }
        break;
    }
}

/**
 * @brief Gets the size of the model
 */
f32 RPSportsText3D::GetScale() {
    f32 scale = 1.0f;
    return scale * RPSportsText3DBase::GetScale();
}

/**
 * @brief Tests whether the text repeats until it is stopped
 */
bool RPSportsText3D::IsLoop() {
    return mTextType == EType_Vs;
}

/**
 * @brief Shows the model and the effect of a win only in their own view
 */
void RPSportsText3D::CalcVisible() {
    RPSportsText3DBase::CalcVisible();

    if (mState.GetState() == RPSportsWipeState::EState_Play &&
        mTextType == EType_Win) {
        mpEffect->setDisableDraw(!IsCurrentView());
    }
}

/******************************************************************************
 *
 * RPSportsText3DNumber
 *
 ******************************************************************************/
//! Number of models of each type
static const u16 sNumberNum[RPSportsText3DNumber::EType_Max] = {3, 10};

/**
 * @brief Loads the models and their animations
 *
 * @param type Kind of text (EType)
 */
RPSportsText3DNumber::RPSportsText3DNumber(RPSportsWipeText3D* pParent,
                                           int type)
    : RPSportsText3DBase(pParent), mNumberType(type), mppModels(NULL) {
    static const char* sNumberFiles[RPSportsText3DNumber::EType_Max] = {
        "G3D/box_round_model.brres",
        "G3D/box_count10.brres",
    };
    static const char* sRoundModelNames[] = {
        "round1",
        "round2",
        "final_round",
    };
    static const char* sCount10ModelNames[] = {
        "count10_1", "count10_2", "count10_3", "count10_4", "count10_5",
        "count10_6", "count10_7", "count10_8", "count10_9", "count10_10",
    };
    static const char** sNumberModelNames[RPSportsText3DNumber::EType_Max] = {
        sRoundModelNames,
        sCount10ModelNames,
    };
    static const char* sNumberAnmNames[RPSportsText3DNumber::EType_Max] = {
        "round",
        "count10",
    };

    if (sNumberFiles[type] != NULL) {
        mppModels = new RPGrpModel*[sNumberNum[type]];

        RPGrpHandle handle = CreateResFile(
            RPSysResourceManager::GetInstance()->GetStaticLocalArchive(),
            sNumberFiles[type]);

        for (int i = 0; i < sNumberNum[mNumberType]; i++) {
            mppModels[i] = RPGrpModel::Construct(
                handle, sNumberModelNames[type][i], 3, 0, 0);
            mppModels[i]->SetDrawScene(DRAW_SCENE);

            RPGrpModelAnm* pAnm = mppModels[i]->GetModelAnm();

            for (int j = 0; j <= RPGrpModelAnm::Anm_Shp; j++) {
                RPGrpModelAnm::Anm anm = static_cast<RPGrpModelAnm::Anm>(j);

                if (RPGrpModelResManager::GetCurrent()->HasFile(
                        sAnmResTypes[j], handle, sNumberAnmNames[type])) {
                    pAnm->CreateBuffer(anm, 1);
                    pAnm->RegistFromResFile(anm, 0, handle,
                                            sNumberAnmNames[type]);

                    int num = pAnm->GetNumFrame(anm, 0);
                    mNumFrame = mNumFrame > num ? mNumFrame : num;
                }
            }
        }
    }
}

/**
 * @brief Makes the text idle
 */
void RPSportsText3DNumber::Reset() {
    RPSportsText3DBase::Reset();
}

/**
 * @brief Updates the text
 */
void RPSportsText3DNumber::Calc() {
    RPSportsText3DBase::Calc();
}

/******************************************************************************
 *
 * RPSportsText3DScore
 *
 ******************************************************************************/
/**
 * @brief Loads the models of the score
 * @details There are several copies of each digit, because it can be on the
 * screen more than once.
 */
RPSportsText3DScore::RPSportsText3DScore(RPSportsWipeText3D* pParent)
    : RPSportsText3DBase(pParent), mTeam(0) {
    static const char* sScoreFile = "G3D/bbl_score_model.brres";
    // For a number with one digit, then for one with two digits
    static const char* sScoreModelNames[2][10] = {
        {"score_0a", "score_1a", "score_2a", "score_3a", "score_4a", "score_5a",
         "score_6a", "score_7a", "score_8a", "score_9a"},
        {"score_0b", "score_1b", "score_2b", "score_3b", "score_4b", "score_5b",
         "score_6b", "score_7b", "score_8b", "score_9b"},
    };
    static const char* sScoreChrNames[RPSportsText3DScore::TEAM_MAX] = {
        "score_set_anim_1P",
        "score_set_anim_2P",
    };
    static const char* sScoreClrNames[] = {
        "score_keep", // team that has not scored
        "score_in",   // new number
        "score_out",  // old number
    };

    RPGrpHandle handle = RPGrpModelResManager::GetCurrent()->CreateData(
        RPGrpModelResManager::Type_ResFile,
        RPSysResourceManager::GetFileFromArchive(
            RPSysResourceManager::GetInstance()->GetStaticLocalArchive(),
            sScoreFile));

    mpModel = RPGrpModel::Construct(handle, "score_set", 3, 0, 0);
    mpModel->SetDrawScene(DRAW_SCENE);

    mpModel->GetModelAnm()->CreateBuffer(RPGrpModelAnm::Anm_Chr, TEAM_MAX);
    for (int i = 0; i < TEAM_MAX; i++) {
        mpModel->GetModelAnm()->RegistFromResFile(
            RPGrpModelAnm::Anm_Chr, (u8)i, handle, sScoreChrNames[i]);
    }

    mpModel->GetModelAnm()->CreateBuffer(RPGrpModelAnm::Anm_Clr, 1);
    mpModel->GetModelAnm()->RegistFromResFile(RPGrpModelAnm::Anm_Clr, 0, handle,
                                              "score_set");

    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 10; j++) {
            for (int k = 0; k < 8; k++) {
                RPGrpModel* pModel = RPGrpModel::Construct(
                    handle, sScoreModelNames[i][j], 3, 0, 0x108);
                mpNumber[i][j][k] = pModel;
                pModel->SetDrawScene(DRAW_SCENE);

                RPGrpModelAnm* pAnm = pModel->GetModelAnm();
                pAnm->CreateBuffer(RPGrpModelAnm::Anm_Clr, 3);

                for (int l = 0; l < 3; l++) {
                    pAnm->RegistFromResFile(RPGrpModelAnm::Anm_Clr, (u8)l,
                                            handle, sScoreClrNames[l]);

                    int num =
                        pAnm->GetNumFrame(RPGrpModelAnm::Anm_Clr, (u8)l);
                    mNumFrame = mNumFrame > num ? mNumFrame : num;
                }
            }
        }
    }

    mNumFrame = 80;
}

/**
 * @brief Makes the score idle
 */
void RPSportsText3DScore::Reset() {
    RPSportsText3DBase::Reset();
    mWait = 0;
    mAnmFrame = 0.0f;
}

/**
 * @brief Picks the models for the digits of a number
 *
 * @param i Team
 * @param j 0 for the old number, 1 for the new one
 */
inline void RPSportsText3DScore::SetNumbers(int i, int j) {
    int tens = mScore[i][j] / 10;
    int ones = mScore[i][j] - tens * 10;

    if (tens > 0) {
        mpDigit[i][j * DIGIT_MAX + 0] = NULL;
        mpDigit[i][j * DIGIT_MAX + 1] = mpNumber[1][ones][i * 4 + j * 2];
        RPGrpModel* pTens = mpNumber[1][tens][i * 4 + j * 2 + 1];
        // MATCH: the first store does nothing, but the registers need it
        mpDigit[i][j * DIGIT_MAX + 2] = NULL;
        mpDigit[i][j * DIGIT_MAX + 2] = pTens;

        // Draw order: the tens of the first team and the ones of the second
        // team come before the other digit
        int digit = 1;
        if (i == 0) {
            digit = 2;
        }
        mpDigit[i][j * DIGIT_MAX + digit]->SetPriorityXlu(0);
    } else {
        mpDigit[i][j * DIGIT_MAX + 0] = mpNumber[0][ones][i * 4 + j * 2];
        mpDigit[i][j * DIGIT_MAX + 1] = NULL;
        mpDigit[i][j * DIGIT_MAX + 2] = NULL;
    }
}

/**
 * @brief Updates the score
 */
void RPSportsText3DScore::Calc() {
    // Joints of the digits: team, old (A) or new (B) number, place of the digit
    static const char* sScoreJointNames[RPSportsText3DScore::TEAM_MAX * 2 *
                                        RPSportsText3DScore::DIGIT_MAX] = {
        "set_1P_A_a",  "set_1P_A_b0", "set_1P_A_b1", "set_1P_B_a",
        "set_1P_B_b0", "set_1P_B_b1", "set_2P_A_a",  "set_2P_A_b0",
        "set_2P_A_b1", "set_2P_B_a",  "set_2P_B_b0", "set_2P_B_b1",
    };

    RPSportsWipeObject::Calc();

    switch (mState.GetState()) {
    case RPSportsWipeState::EState_Play: {
        // End
        if (mAnmFrame >= mNumFrame) {
            mState.Change(RPSportsWipeState::EState_Idle);
            break;
        }

        if (static_cast<u32>(mState.GetFrame()) == 0) {
            mAnmFrame = 0.0f;

            // Start: pick the digits and their colors. Only the team that has
            // scored has a new number
            for (int i = 0; i < TEAM_MAX; i++) {
                for (int j = 0; j < 2; j++) {
                    if (j == 0 || (j == 1 && mTeam == i)) {
                        SetNumbers(i, j);

                        for (int k = 0; k < DIGIT_MAX; k++) {
                            RPGrpModel* pModel = mpDigit[i][j * DIGIT_MAX + k];
                            if (pModel == NULL) {
                                continue;
                            }

                            for (int l = 0; l < 3; l++) {
                                pModel->GetModelAnm()->Cancel(
                                    RPGrpModelAnm::Anm_Clr, (u8)l);
                            }

                            if (mTeam == i) {
                                if (j == 0) {
                                    pModel->GetModelAnm()->Start(
                                        RPGrpModelAnm::Anm_Clr, 2, 0.0f);
                                } else {
                                    pModel->GetModelAnm()->Start(
                                        RPGrpModelAnm::Anm_Clr, 1, 0.0f);
                                }
                            } else {
                                pModel->GetModelAnm()->Start(
                                    RPGrpModelAnm::Anm_Clr, 0, 0.0f);
                            }
                        }
                    } else {
                        mpDigit[i][j * DIGIT_MAX + 0] = NULL;
                        mpDigit[i][j * DIGIT_MAX + 1] = NULL;
                        mpDigit[i][j * DIGIT_MAX + 2] = NULL;
                    }
                }
            }

            // The board moves the digits of the team that has scored
            if (mTeam == 0) {
                mpModel->GetModelAnm()->Start(RPGrpModelAnm::Anm_Chr, 0, 0.0f);
            } else if (mTeam == 1) {
                mpModel->GetModelAnm()->Start(RPGrpModelAnm::Anm_Chr, 1, 0.0f);
            } else {
                mpModel->GetModelAnm()->Cancel(RPGrpModelAnm::Anm_Chr, 0);
                mpModel->GetModelAnm()->Cancel(RPGrpModelAnm::Anm_Chr, 1);
            }

            mpModel->GetModelAnm()->Start(RPGrpModelAnm::Anm_Clr, 0, 0.0f);
        }

        // Stop the animation at frame 68 while the score has to stay
        bool update;
        if (mWait >= 0) {
            update = true;
            if (static_cast<u32>(mState.GetFrame()) >= 68 &&
                mWait + 68 > static_cast<u32>(mState.GetFrame())) {
                update = false;
            }
        } else {
            update = static_cast<u32>(mState.GetFrame()) <= 68;
        }

        if (mWait > 0) {
            mWait--;
        }

        nw4r::math::VEC3 pos;
        GetView()->GetScreenToWorld(&pos, mPos);

        nw4r::math::MTX34 mtx;
        PSMTXTrans(mtx, pos.x, pos.y, pos.z);

        f32 scale = GetScale();
        mpModel->SetBaseScale(scale, scale, scale);
        SetModelMtx(mpModel, &mtx);

        if (update) {
            mAnmFrame += 1.0f;
            mpModel->UpdateFrame();
        }

        mpModel->Calc();
        mpModel->Entry();

        // Place the digits on the joints. In frame 34 the effect starts at the
        // new number
        int effectIdx = -1;
        if (mTeam == 0) {
            effectIdx = 3;
        }
        if (mTeam == 1) {
            effectIdx = 9;
        }

        for (int i = 0; i < TEAM_MAX; i++) {
            for (int j = 0; j < 2; j++) {
                for (int k = 0; k < DIGIT_MAX; k++) {
                    RPGrpModel* pModel = mpDigit[i][j * DIGIT_MAX + k];
                    int idx = i * (2 * DIGIT_MAX) + j * DIGIT_MAX + k;
                    const nw4r::math::MTX34* pMtx = mpModel->GetWorldMtxPtr(
                        mpModel->GetJointIndex(sScoreJointNames[idx]));

                    if (idx == effectIdx && 34.0f == mAnmFrame) {
                        RPSysEffect effect("Scm_bsb_scoreup", DRAW_SCENE, 0);
                        effect.create();
                        effect.setMtx(*pMtx);
                        effect.update();
                    }

                    if (pModel != NULL) {
                        SetModelMtx(pModel, pMtx);

                        if (update) {
                            pModel->UpdateFrame();
                        }

                        pModel->Calc();
                        pModel->Entry();
                    }
                }
            }
        }
        break;
    }

    case RPSportsWipeState::EState_Idle:
        if (static_cast<u32>(mState.GetFrame()) == 0) {
            mViewIdx = -1;
            mAnmFrame = 0.0f;
        }
        break;
    }
}
