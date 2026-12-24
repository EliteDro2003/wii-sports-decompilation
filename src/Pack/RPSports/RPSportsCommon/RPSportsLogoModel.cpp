#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLogoModel.h>
#include <Pack/RPSystem/RPSysResourceManager.h>

#include <egg/gfxe.h>
#include <egg/math.h>

// NOTE: All names are guesses, modeled on RPSportsMenuBgModel.

/**
 * @brief Creates the data of a resource inside a loaded .brres file
 */
static inline RPGrpHandle CreateSubData(RPGrpModelResManager* pResMgr,
                                        RPGrpModelResManager::Type type,
                                        RPGrpHandle fileHandle,
                                        const char* pName) {
    return pResMgr->CreateData(type, pResMgr->GetPtr(type, fileHandle, pName));
}

RPSportsLogoModel::~RPSportsLogoModel() {}

/**
 * @brief Constructor
 *
 * @param viewNo Renderer view to create
 * @param drawScene Model scene to draw
 */
RPSportsLogoModel::RPSportsLogoModel(u8 viewNo, u8 drawScene)
    : mViewNo(viewNo), mDrawScene(drawScene), mpModel(NULL) {
    mpCamera = new RPGrpCamera();
    mpCamera->SetCameraType(RPGrpCamera::ECameraType_LookAt);

    RPGrpScreen* pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(EGG::Frustum::CANVAS_CC);
    pScreen->SetFovy(10.0f);

    RPGrpRenderer::GetCurrent()->CreateView3D(viewNo, mpCamera, pScreen);
    RPGrpRenderer::GetCurrent()->GetView(mViewNo)->EnableFillBufferTexture();
    RPGrpRenderer::GetCurrent()->GetView(viewNo)->SetDrawScene(drawScene);
}

/**
 * @brief Loads the model and its animation
 *
 * @param pArchive Archive to load from (NULL for the common archive of the game)
 */
void RPSportsLogoModel::createData(EGG::Archive* pArchive) {
    if (pArchive == NULL) {
        pArchive = RPSysResourceManager::LoadGameCommonArchive(-1, NULL);
    }

    RPGrpModelResManager* pResMgr = RPGrpModelResManager::GetCurrent();

    RPGrpHandle fileHandle = pResMgr->CreateData(
        RPGrpModelResManager::Type_ResFile,
        RPSysResourceManager::GetFileFromArchive(pArchive,
                                                 "G3D/logo_model.brres"));

    RPGrpHandle mdlHandle = CreateSubData(
        pResMgr, RPGrpModelResManager::Type_ResMdl, fileHandle, "logo_model");
    RPGrpHandle chrHandle = CreateSubData(
        pResMgr, RPGrpModelResManager::Type_ResAnmChr, fileHandle,
        "logo_model");

    mpModel = RPGrpModel::Construct(mdlHandle, 1, 0, 0);
    mpModel->GetModelAnm()->CreateBuffer(RPGrpModelAnm::Anm_Chr, 1);
    mpModel->GetModelAnm()->Regist(RPGrpModelAnm::Anm_Chr, 0, chrHandle);
    mpModel->SetDrawScene(mDrawScene);
}

/**
 * @brief Resets the camera and the transform, and starts the animation
 */
void RPSportsLogoModel::initCamera() {
    nw4r::math::VEC3 camPos(0.0f, 0.0f, 65.0f);
    mpCamera->SetPosition(camPos);

    mPos.x = 0.0f;
    mPos.y = 0.0f;
    mPos.z = 0.0f;
    mScale.x = 13.0f;
    mScale.y = 13.0f;
    mScale.z = 13.0f;

    mpModel->GetModelAnm()->Start(RPGrpModelAnm::Anm_Chr, 0, 0.0f);
}

/**
 * @brief Updates the camera and the model, and enters the model for drawing
 */
void RPSportsLogoModel::calcView() {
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

/**
 * @brief Moves the model to the world position under a screen position
 */
void RPSportsLogoModel::setScreenPos(const nw4r::math::VEC2& rScreenPos) {
    RPGrpRenderer::GetCurrent()->GetView(mViewNo)->GetScreenToWorld(
        &mPos, rScreenPos);
}
