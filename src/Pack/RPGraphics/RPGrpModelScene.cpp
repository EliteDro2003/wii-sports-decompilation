// NOTE: The include order decides the order of the virtual function tables.
#include <Pack/RPGraphics/RPGrpModelScene.h>
#include <Pack/RPGraphics/RPGrpLightManager.h>
#include <Pack/RPGraphics/RPGrpFogManager.h>

#include <Pack/RPGraphics.h>

#include <egg/gfxe.h>

#include <nw4r/g3d.h>
#include <nw4r/math.h>

EGG::Allocator* RPGrpModelScene::spAllocator = NULL;

/**
 * @brief Does nothing in this version
 */
void RPGrpModelScene::CalculateBackgroundAll() {}

/**
 * @brief Constructor
 *
 * @param pathFlags Draw paths to create (see RPGrpDrawPathManager)
 * @param viewNum Number of renderer views
 * @param pLightManager Light manager (or NULL to create a new one)
 * @param pFogManager Fog manager (or NULL to create a new one)
 */
RPGrpModelScene::RPGrpModelScene(u32 pathFlags, u8 viewNum,
                                 RPGrpLightManager* pLightManager,
                                 RPGrpFogManager* pFogManager)
    : mDrawListNum(0),
      mViewNum(viewNum),
      mFlags(EFlag_Dither | EFlag_3 | EFlag_ListEmpty),
      mpPriorityOpa(NULL),
      mpPriorityXlu(NULL),
      mpLightManager(pLightManager),
      mpFogManager(pFogManager),
      mpDrawPathManager(NULL),
      mpScnRoot(NULL),
      mpDrawLists(NULL) {

    static const u32 PRIORITY_TIMING_OPA[EDrawGroup_Max] = {
        EGG::ScnRenderer::cTiming_Opa4th,
        EGG::ScnRenderer::cTiming_Opa1st,
        EGG::ScnRenderer::cTiming_Opa2nd,
    };
    static const u32 PRIORITY_TIMING_XLU[EDrawGroup_Max] = {
        EGG::ScnRenderer::cTiming_Xlu1st,
        EGG::ScnRenderer::cTiming_Xlu1st,
        EGG::ScnRenderer::cTiming_Xlu1st,
    };

    u32 size;
    mpScnRoot =
        nw4r::g3d::ScnRoot::Construct(spAllocator, &size, 1024, 1024, 16, 8);

    nw4r::math::MTX34 cameraMtx;
    nw4r::math::MTX34Identity(&cameraMtx);

    for (int i = 0; i < MAX_PROJECTION; i++) {
        mpScnRoot->GetCamera(static_cast<u8>(i))
            .SetCameraMtxDirectly(cameraMtx);
    }

    if (mpLightManager == NULL) {
        mpLightManager = new RPGrpLightManager(16, 8, viewNum);
        mpLightManager->Reset();
    }

    // NOTE: These checks are present in the final build, unlike RP_ASSERT
    for (int i = 0; i < 8; i++) {
        nw4r::g3d::LightSet l = mpScnRoot->GetLightSet(i);
#line 90
        EGG_ASSERT(l.IsValid());
        bool success = l.SelectAmbLightObj(0);
        EGG_ASSERT(success);

        for (int j = 0; j < mpLightManager->GetNum(); j++) {
            if (j < 8) {
                bool success = l.SelectLightObj(j, j);
#line 98
                EGG_ASSERT(success);
            }
        }
    }

    if (mpFogManager == NULL) {
        mpFogManager = new RPGrpFogManager();
        mpFogManager->Reset();
    }

    u32 createFlags = 0;

    if (pathFlags & RPGrpDrawPathManager::EFlag_DrawPathXluSnap) {
        createFlags |= EGG::ScnRenderer::cCreateFlag_XluSnap;
    }
    if (pathFlags & RPGrpDrawPathManager::EFlag_DrawPathSV) {
        createFlags |= EGG::ScnRenderer::cCreateFlag_SV;
    }
    if (pathFlags & RPGrpDrawPathManager::EFlag_DrawPathHDR) {
        createFlags |= EGG::ScnRenderer::cCreateFlag_HDR;
    }
    if (pathFlags & RPGrpDrawPathManager::EFlag_DrawPathBloom) {
        createFlags |= EGG::ScnRenderer::cCreateFlag_Bloom;
    }
    if (pathFlags & RPGrpDrawPathManager::EFlag_DrawPathDOF) {
        createFlags |= EGG::ScnRenderer::cCreateFlag_DOF;
    }

    mpScnRenderer = new EGG::ScnRenderer(mpScnRoot);
    mpScnRenderer->configure();
    mpScnRenderer->setLightManager(mpLightManager);
    mpScnRenderer->setFogManager(mpFogManager);
    mpScnRenderer->createPath(createFlags, spAllocator);

    mpPriorityOpa = new u8[EDrawGroup_Max];
    mpPriorityXlu = new u8[EDrawGroup_Max];

    for (int i = 0; i < EDrawGroup_Max; i++) {
        mpScnRenderer->getTimingPriorityRange(PRIORITY_TIMING_OPA[i],
                                              &mpPriorityOpa[i], NULL);
        mpScnRenderer->getTimingPriorityRange(PRIORITY_TIMING_XLU[i],
                                              &mpPriorityXlu[i], NULL);
    }

    mpDrawPathManager = RPGrpDrawPathManager::Construct(pathFlags, this);

    mDrawListNum = 1;
    mpDrawLists = new DrawList[mDrawListNum];

    InitDrawList();

    for (int i = 0; i < MAX_PROJECTION; i++) {
        mpProjectionObjects[i] = NULL;
    }
}

/**
 * @brief Destructor
 */
RPGrpModelScene::~RPGrpModelScene() {
    delete mpScnRenderer;
}

/**
 * @brief Clears the draw lists for the first time
 */
inline void RPGrpModelScene::InitDrawList() {
    for (int i = 0; i < mDrawListNum; i++) {
        DrawList& rList = mpDrawLists[i];
        rList.Clear();
    }
}

/**
 * @brief Empties the draw lists
 */
void RPGrpModelScene::ClearDrawList() {
    for (int i = 0; i < mDrawListNum; i++) {
        DrawList& rList = mpDrawLists[i];

        for (RPGrpModel* pIt = rList.pHead; pIt != NULL;
             pIt = pIt->GetEntryNext()) {

            pIt->ClearEntered();
        }

        rList.Clear();
    }

    mpScnRoot->Clear();
    mFlags |= EFlag_ListEmpty;
}

/**
 * @brief Calculates the animation and world matrices of this scene
 */
void RPGrpModelScene::CalcView() {
    mpScnRenderer->UpdateFrame();
    mpScnRenderer->CalcWorld();
}

/**
 * @brief Builds the NW4R scene from this scene's draw lists
 */
void RPGrpModelScene::CalcDrawList() {
    for (int i = 0; i < mDrawListNum; i++) {
        DrawList& rList = mpDrawLists[i];

        if (rList.pTail == NULL) {
            continue;
        }

        rList.pTail->SetEntryNext(NULL);

        for (RPGrpModel* pIt = rList.pHead; pIt != NULL;
             pIt = pIt->GetEntryNext()) {

            mpScnRoot->PushBack(pIt->GetScnObj());
            mFlags |= EFlag_HasModel;
        }
    }

    mCameraIdx = 0;

    for (int i = 0; i < MAX_PROJECTION; i++) {
        if (mpProjectionObjects[i] != NULL) {
            mpProjectionObjects[i]->Calc(mpScnRoot->GetCamera(i));
        }
    }

    mpScnRenderer->pushBackDrawPath();
    mpDrawPathManager->pushBackToScnGroup(mpScnRoot);
}

/**
 * @brief Calculates the vertices and materials of this scene
 */
void RPGrpModelScene::g_calc_background() {
    mCameraIdx = 0;
    mpScnRenderer->CalcVtx();
    mpScnRenderer->CalcMaterial();
}

/**
 * @brief Calculates this scene for a renderer view
 *
 * @param pCamera View camera
 * @param pScreen View screen
 */
void RPGrpModelScene::DrawPrepare(const RPGrpCamera* pCamera,
                                  const RPGrpScreen* pScreen) {

    mpScnRenderer->SetCurrentCamera(
        mCameraIdx++, pCamera->GetSavedCameraMatrix(), *pScreen);
    mpScnRenderer->CalcView();
}

/**
 * @brief Draws this scene
 */
void RPGrpModelScene::Draw() {
    for (int i = 0; i < mDrawListNum; i++) {
        for (RPGrpModel* pIt = mpDrawLists[i].pHead; pIt != NULL;
             pIt = pIt->GetEntryNext()) {

            pIt->CalcBeforeDraw();

            if (pIt->IsVisible()) {
                setDrawPriority(pIt);
            }
        }
    }

    mpScnRenderer->GatherDrawScnObj();
    mpScnRenderer->ZSort();

    if (mFlags & EFlag_Dither) {
        mpScnRenderer->setDitherOpa(true);
        mpScnRenderer->setDitherXlu(true);
    } else {
        mpScnRenderer->setDitherOpa(false);
        mpScnRenderer->setDitherXlu(false);
    }

    mpScnRenderer->DrawOpa();
    mpScnRenderer->DrawXlu();
}

/**
 * @brief Finishes drawing this scene
 */
void RPGrpModelScene::DrawFinish() {
    mpScnRenderer->finishDraw();
}

/**
 * @brief Attaches a projection object to the camera with its number
 *
 * @param pObject Projection object
 */
void RPGrpModelScene::AttachProjectionObject(RPGrpProjectionObject* pObject) {
    mpProjectionObjects[pObject->GetCameraNo()] = pObject;
}

/**
 * @brief Detaches the projection object of a camera
 *
 * @param pObject Projection object with the number of the camera
 */
void RPGrpModelScene::DetachProjectionObject(RPGrpProjectionObject* pObject) {
    mpProjectionObjects[pObject->GetCameraNo()] = NULL;
}

/**
 * @brief Applies a model's draw group and priority
 *
 * @param pModel Target model
 */
void RPGrpModelScene::setDrawPriority(RPGrpModel* pModel) {
    u8 group = pModel->GetDrawGroup();

    pModel->GetScnObj()->SetPriorityDrawOpa(
        static_cast<u8>(mpPriorityOpa[group] + pModel->GetPriorityOpa()));
    pModel->GetScnObj()->SetPriorityDrawXlu(
        static_cast<u8>(mpPriorityXlu[group] + pModel->GetPriorityXlu()));
}

/**
 * @brief Appends a model to the draw list
 *
 * @param pModel Model to draw
 */
void RPGrpModelScene::AppendModel(RPGrpModel* pModel) {
    DrawList& rList = mpDrawLists[0];
    rList.Append(pModel);
}

/**
 * @brief Sets up the projection matrix, ambient lights, and fog
 */
void RPGrpModelScene::setupEnvironment() const {
    mpScnRenderer->getScreen().SetProjectionGX();
    mpLightManager->SetChanAmbColor();
    mpLightManager->LoadObjIndxGX();
    mpFogManager->GetFog(0)->SetGX();
}
