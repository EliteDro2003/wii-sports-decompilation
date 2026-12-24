#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsMenuBgModel.h>
#include <Pack/RPSystem/RPSysResourceManager.h>

#include <egg/gfxe.h>
#include <egg/math.h>

// NOTE: calcView, initCamera, createData and the constructor's signature are
// from upstream's symbols. The rest are guesses.

/**
 * @brief Creates the data of a resource inside a loaded .brres file
 */
static inline RPGrpHandle CreateSubData(RPGrpModelResManager* pResMgr,
                                        RPGrpModelResManager::Type type,
                                        RPGrpHandle fileHandle,
                                        const char* pName) {
    return pResMgr->CreateData(type, pResMgr->GetPtr(type, fileHandle, pName));
}

RPSportsMenuBgModel::~RPSportsMenuBgModel() {}

/**
 * @brief Constructor
 *
 * @param viewNo Renderer view to create
 * @param drawScene Model scene to draw into
 * @param colorFrame Frame of the color animation: 0 for the main menu and the
 * sports, 1 for the fitness test, 2 for training
 */
RPSportsMenuBgModel::RPSportsMenuBgModel(u8 viewNo, u8 drawScene,
                                         u16 colorFrame)
    : mViewNo(viewNo),
      mDrawScene(drawScene),
      mColorFrame(colorFrame),
      mpModel(NULL) {
    mpCamera = new RPGrpCamera();
    mpCamera->SetCameraType(RPGrpCamera::ECameraType_LookAt);

    RPGrpScreen* pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(EGG::Frustum::CANVAS_CC);
    pScreen->SetFovy(30.0f);

    RPGrpRenderer::GetCurrent()->CreateView3D(viewNo, mpCamera, pScreen);
    RPGrpRenderer::GetCurrent()->GetView(viewNo)->SetDrawScene(drawScene);

    GXColor ambient = {150, 150, 150, 255};
    RPGrpModelManager::GetCurrent()
        ->GetLightManager(drawScene)
        ->GetAmbientColor(0) = ambient;
}

/**
 * @brief Loads the model and its animations
 *
 * @param pArchive Archive to load from (NULL for the common one of the game)
 */
void RPSportsMenuBgModel::createData(EGG::Archive* pArchive) {
    if (pArchive == NULL) {
        pArchive = RPSysResourceManager::LoadGameCommonArchive(-1, NULL);
    }

    RPGrpModelResManager* pResMgr = RPGrpModelResManager::GetCurrent();

    RPGrpHandle fileHandle = pResMgr->CreateData(
        RPGrpModelResManager::Type_ResFile,
        RPSysResourceManager::GetFileFromArchive(
            pArchive, "G3D/menu_BG_model.brres"));

    RPGrpHandle mdlHandle =
        CreateSubData(pResMgr, RPGrpModelResManager::Type_ResMdl, fileHandle,
                      "menu_BG_model");
    RPGrpHandle chrHandle =
        CreateSubData(pResMgr, RPGrpModelResManager::Type_ResAnmChr, fileHandle,
                      "menu_BG_model");
    RPGrpHandle srtHandle =
        CreateSubData(pResMgr, RPGrpModelResManager::Type_ResAnmTexSrt, fileHandle,
                      "menu_BG_model");
    RPGrpHandle clrHandle =
        CreateSubData(pResMgr, RPGrpModelResManager::Type_ResAnmClr, fileHandle,
                      "menu_BG_model");
    mpModel = RPGrpModel::Construct(mdlHandle, 1, 0, 0);

    mpModel->GetModelAnm()->CreateBuffer(RPGrpModelAnm::Anm_Chr, 1);
    mpModel->GetModelAnm()->CreateBuffer(RPGrpModelAnm::Anm_TexSrt, 1);
    mpModel->GetModelAnm()->CreateBuffer(RPGrpModelAnm::Anm_Clr, 1);

    mpModel->GetModelAnm()->Regist(RPGrpModelAnm::Anm_Chr, 0, chrHandle);
    mpModel->GetModelAnm()->Regist(RPGrpModelAnm::Anm_TexSrt, 0, srtHandle);
    mpModel->GetModelAnm()->Regist(RPGrpModelAnm::Anm_Clr, 0, clrHandle);

    mpModel->SetDrawScene(mDrawScene);
}

/**
 * @brief Resets the camera and the transform, and starts the animations
 */
void RPSportsMenuBgModel::initCamera() {
    nw4r::math::VEC3 camPos(0.0f, 0.0f, 65.0f);
    mpCamera->SetPosition(camPos);

    mPos.x = 0.0f;
    mPos.y = 0.0f;
    mPos.z = 0.0f;
    mScale.x = 1.0f;
    mScale.y = 1.0f;
    mScale.z = 1.0f;

    mpModel->GetModelAnm()->Start(RPGrpModelAnm::Anm_Chr, 0, 0.0f);
    mpModel->GetModelAnm()->Start(RPGrpModelAnm::Anm_TexSrt, 0, 0.0f);
    // The color animation stands still on the frame of the menu
    mpModel->GetModelAnm()->Start(RPGrpModelAnm::Anm_Clr, 0, 0.0f);
    mpModel->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_Clr, 0, mColorFrame);
    mpModel->GetModelAnm()->SetUpdateRate(RPGrpModelAnm::Anm_Clr, 0, 0.0f);
}

/**
 * @brief Updates the camera and the model, and enters the model to be drawn
 */
void RPSportsMenuBgModel::calcView() {
    mpCamera->CalcMatrix();

    EGG::Matrix34f mtx;
    mtx.makeIdentity();
    mtx(0, 3) = mPos.x;
    mtx(1, 3) = mPos.y;
    mtx(2, 3) = mPos.z;

    if (mpModel->GetScnObj() != NULL) {
        mpModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &mtx);
    }

    mpModel->SetBaseScale(mScale);
    mpModel->UpdateFrame();
    mpModel->Calc();
    mpModel->Entry();
}
