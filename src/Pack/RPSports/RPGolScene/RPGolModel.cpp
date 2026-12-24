#include <Pack/RPSports/RPGolScene/RPGolModel.h>

#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlMtx.h>

nw4r::math::MTX34 RPGolModel::sBillboardMtx;

/**
 * @brief Creates a wrapper without a model, at the origin
 */
RPGolModel::RPGolModel() {
    mpDir = &mDir;
    mpPos = &mPos;
    mpModel = NULL;
    mpPlacement = NULL;

    mDir.x.x = 1.0f;
    mDir.x.y = 0.0f;
    mDir.x.z = 0.0f;
    mDir.y.x = 0.0f;
    mDir.y.y = 1.0f;
    mDir.y.z = 0.0f;
    mDir.z.x = 0.0f;
    mDir.z.y = 0.0f;
    mDir.z.z = 1.0f;
    mPos.x = 0.0f;
    mPos.y = 0.0f;
    mPos.z = 0.0f;
    mScale.x = mScale.y = mScale.z = 1.0f;
}

/**
 * @brief Sets how a new model is drawn
 *
 * @param group Order among the opaque models: 2 is drawn first, then 0, then 1.
 * No caller passes 2
 * @param scene Model scene (EScene in RPGolDrawManager.cpp)
 */
inline void RPGolModel::SetupModel(int group, int scene) {
    u8 drawGroup;
    switch (group) {
    case 0:
        drawGroup = 2;
        break;
    case 1:
        drawGroup = 0;
        break;
    case 2:
        drawGroup = 1;
        break;
    default:
        drawGroup = 0;
        break;
    }

    mpModel->SetDrawGroup(drawGroup);
    mpModel->SetDrawScene(scene);
    mpModel->SetPriorityOpa(RPGolDrawManager::OPA_DEFAULT);
    mpModel->SetPriorityXlu(RPGolDrawManager::XLU_DEFAULT);
    UpdateMtx();
}

/**
 * @brief Creates the model without a placement
 *
 * @param handle Model resource
 * @param pName Model name
 * @param group Draw order, see SetupModel
 * @param scene Model scene (EScene in RPGolDrawManager.cpp)
 * @param viewNum Number of views that draw the model
 * @param bufferOption Buffer option of RPGrpModel::Construct
 * @param typeOption Type option of RPGrpModel::Construct
 */
void RPGolModel::Construct(RPGrpHandle handle, const char* pName, int group,
                           int scene, int viewNum, u32 bufferOption,
                           u32 typeOption, int /* unused */) {
    mpModel =
        RPGrpModel::Construct(handle, pName, viewNum, typeOption, bufferOption);
    SetupModel(group, scene);
}

/**
 * @brief Creates the model at a placement
 *
 * @param pPlacement Placement in the course data
 * @param handle Model resource
 * @param pName Model name
 * @param group Draw order, see SetupModel
 * @param scene Model scene (EScene in RPGolDrawManager.cpp)
 * @param viewNum Number of views that draw the model
 * @param bufferOption Buffer option of RPGrpModel::Construct
 * @param typeOption Type option of RPGrpModel::Construct
 */
void RPGolModel::Construct(Placement* pPlacement, int /* unused */,
                           RPGrpHandle handle, const char* pName, int group,
                           int scene, int viewNum, u32 bufferOption,
                           u32 typeOption) {
    SetPlacementImpl(pPlacement);
    mpModel =
        RPGrpModel::Construct(handle, pName, viewNum, typeOption, bufferOption);
    SetupModel(group, scene);
}

/**
 * @brief Takes the orientation, position and scale of a placement
 */
void RPGolModel::SetPlacementImpl(Placement* pPlacement) {
    mpPlacement = pPlacement;
    *mpPos = pPlacement->pos;
    *mpDir = RPGolDir(pPlacement->dirX, pPlacement->dirY, pPlacement->dirZ);
    mScale = pPlacement->scale;
}

void RPGolModel::SetPlacement(Placement* pPlacement) {
    SetPlacementImpl(pPlacement);
}

/**
 * @brief Wraps a model that already exists
 *
 * @param pModel Model
 */
void RPGolModel::SetModel(RPGrpModel* pModel, const char* /* pName */) {
    mpModel = pModel;
}

/**
 * @brief Adds an animation to the model
 *
 * @param handle Resource file with the animation
 * @param anm Kind of animation
 * @param pName Name of the animation
 * @param play Whether it runs. Otherwise it stays at its first frame until the
 * caller changes the frame or the update rate
 */
void RPGolModel::RegistAnim(RPGrpHandle handle, RPGrpModelAnm::Anm anm,
                            const char* pName, bool play) {
    RPGrpModelAnm* pAnm = mpModel->GetModelAnm();

    pAnm->CreateBuffer(anm, 1);
    pAnm->RegistFromResFile(anm, 0, handle, pName, 0);
    pAnm->Start(anm, 0);
    if (!play) {
        pAnm->SetUpdateRate(anm, 0, 0.0f);
    }
}

/**
 * @brief Advances the animations
 */
void RPGolModel::UpdateFrame() {
    mpModel->UpdateFrame();
}

/**
 * @brief Gives the orientation, position and scale to the model
 */
void RPGolModel::UpdateMtx() {
    nw4r::math::MTX34 mtx(mDir.x.x, mDir.y.x, mDir.z.x, mPos.x, //
                          mDir.x.y, mDir.y.y, mDir.z.y, mPos.y, //
                          mDir.x.z, mDir.y.z, mDir.z.z, mPos.z);

    if (mpModel->GetScnObj() != NULL) {
        mpModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &mtx);
    }
    mpModel->SetBaseScale(mScale);
}

/**
 * @brief Turns the matrix of the billboards to the camera
 * @details The billboards stay upright: only the part of the Z axis on the
 * ground counts.
 *
 * @param rDir Orientation of the camera
 */
void RPGolModel::CalcBillboard(const RPGolDir& rDir) {
    RPGolVec2 xz;
    RPGolMath::GetXZ(&xz, rDir.z);
    RPGolMath::Normalize(&xz);

    struct {
        RPGolDir dir;
        RPGolVec3 pos;
    } view;
    RPGolUtlMtx::FromDirXZ(&view.dir, xz);
    view.pos.x = 0.0f;
    view.pos.y = 0.0f;
    view.pos.z = 0.0f;
    sBillboardMtx._00 = view.dir.x.x;
    sBillboardMtx._01 = view.dir.y.x;
    sBillboardMtx._02 = view.dir.z.x;
    sBillboardMtx._03 = view.pos.x;
    sBillboardMtx._10 = view.dir.x.y;
    sBillboardMtx._11 = view.dir.y.y;
    sBillboardMtx._12 = view.dir.z.y;
    sBillboardMtx._13 = view.pos.y;
    sBillboardMtx._20 = view.dir.x.z;
    sBillboardMtx._21 = view.dir.y.z;
    sBillboardMtx._22 = view.dir.z.z;
    sBillboardMtx._23 = view.pos.z;
}

/**
 * @brief Gives the billboard orientation, and the own position and scale, to
 * the model
 */
void RPGolModel::UpdateBillboardMtx() {
    sBillboardMtx._03 = mpPos->x;
    sBillboardMtx._13 = mpPos->y;
    sBillboardMtx._23 = mpPos->z;

    if (mpModel->GetScnObj() != NULL) {
        mpModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL,
                                     &sBillboardMtx);
    }
    mpModel->SetBaseScale(mScale);
}

/**
 * @brief Calculates the model and adds it to the draw list
 */
void RPGolModel::Calc() {
    mpModel->Calc();
    mpModel->Entry();
}

/**
 * @brief Sets one TEV constant color of every material
 */
void RPGolModel::SetTevKColor(int idx, const GXColor& rColor) {
    int num = mpModel->GetMaterialNum();
    for (int i = 0; i < num; i++) {
        RPGrpModelMaterial* pMaterial = mpModel->GetMaterials()[i];
        pMaterial->GetMatTevColor()->kColors[idx] = rColor;
        pMaterial->SetSyncFlags(RPGrpModelMaterial::ESyncFlag_ResMatTev);
    }
}

/**
 * @brief Sets one TEV color of every material
 */
void RPGolModel::SetTevColor(int idx, const GXColorS10& rColor) {
    int num = mpModel->GetMaterialNum();
    for (int i = 0; i < num; i++) {
        RPGrpModelMaterial* pMaterial = mpModel->GetMaterials()[i];
        pMaterial->GetMatTevColor()->colors[idx] = rColor;
        pMaterial->SetSyncFlags(RPGrpModelMaterial::ESyncFlag_ResMatTev);
    }
}

/**
 * @brief Sets one TEV color of one material
 */
void RPGolModel::SetTevColor(const char* pMaterialName, int idx,
                             const GXColorS10& rColor) {
    RPGrpModelMaterial* pMaterial = mpModel->GetMaterial(pMaterialName);
    pMaterial->GetMatTevColor()->colors[idx] = rColor;
    pMaterial->SetSyncFlags(RPGrpModelMaterial::ESyncFlag_ResMatTev);
}

/**
 * @brief Copies the orientation, position and scale of another model
 */
void RPGolModel::CopyTransform(const RPGolModel& rModel) {
    mDir = rModel.mDir;
    mPos = rModel.mPos;
    mScale = rModel.mScale;
}

void RPGolModel::ReplaceTexture(const char* pName,
                                const EGG::ResTIMG* pTexture) {
    RPGrpTexture texture(pTexture);
    mpModel->ReplaceTexture(pName, texture, true);
}

/**
 * @brief Sets whether every material writes to the depth buffer
 */
void RPGolModel::SetZUpdate(bool update) {
    int num = mpModel->GetMaterialNum();
    for (int i = 0; i < num; i++) {
        mpModel->GetMaterials()[i]->SetZUpdate(update);
    }
}

void RPGolModel::SetReverseCulling(BOOL reverse) {
    mpModel->SetReverseCulling(reverse);
}
