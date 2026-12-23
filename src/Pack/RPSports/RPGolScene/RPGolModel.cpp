#include <Pack/RPSports/RPGolScene/RPGolModel.h>

#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlMtx.h>

nw4r::math::MTX34 RPGolModel::sBillboardMtx;

RPGolModel::~RPGolModel() {}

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
    mpModel->SetUnk3(RPGolDrawManager::UNK3_DEFAULT);
    mpModel->SetUnk4(RPGolDrawManager::UNK4_DEFAULT);
    UpdateMtx();
}

void RPGolModel::Construct(RPGrpHandle handle, const char* pName, int group,
                           int scene, int view, u32 bufferOption,
                           u32 typeOption) {
    mpModel =
        RPGrpModel::Construct(handle, pName, view, typeOption, bufferOption);
    SetupModel(group, scene);
}

void RPGolModel::Construct(const Placement* pPlacement, int /* unused */,
                           RPGrpHandle handle, const char* pName, int group,
                           int scene, int view, u32 bufferOption,
                           u32 typeOption) {
    SetPlacementImpl(pPlacement);
    mpModel =
        RPGrpModel::Construct(handle, pName, view, typeOption, bufferOption);
    SetupModel(group, scene);
}

// TODO: The stores to mpPos come after the loads from the placement here, and
// before them in the original. Tried: loads through the parameter, a reference
// and a non-const pointer, local copies, inline setters and member-wise copies.
void RPGolModel::SetPlacementImpl(const Placement* pPlacement) {
    mpPlacement = pPlacement;

    *mpPos = mpPlacement->pos;
    *mpDir = RPGolDir(mpPlacement->dirX, mpPlacement->dirY, mpPlacement->dirZ);
    mScale = mpPlacement->scale;
}

void RPGolModel::SetPlacement(const Placement* pPlacement) {
    SetPlacementImpl(pPlacement);
}

void RPGolModel::SetModel(RPGrpModel* pModel) {
    mpModel = pModel;
}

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

void RPGolModel::UpdateFrame() {
    mpModel->UpdateFrame();
}

void RPGolModel::UpdateMtx() {
    nw4r::math::MTX34 mtx(mDir.x.x, mDir.y.x, mDir.z.x, mPos.x, //
                          mDir.x.y, mDir.y.y, mDir.z.y, mPos.y, //
                          mDir.x.z, mDir.y.z, mDir.z.z, mPos.z);

    if (mpModel->GetScnObj() != NULL) {
        mpModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &mtx);
    }
    mpModel->SetBaseScale(mScale);
}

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

void RPGolModel::Calc() {
    mpModel->Calc();
    mpModel->Entry();
}

void RPGolModel::SetTevKColor(int idx, const GXColor& rColor) {
    int num = mpModel->GetMaterialNum();
    for (int i = 0; i < num; i++) {
        RPGrpModelMaterial* pMaterial = mpModel->GetMaterials()[i];
        pMaterial->GetMatTevColor()->kColors[idx] = rColor;
        pMaterial->SetSyncFlags(RPGrpModelMaterial::ESyncFlag_ResMatTev);
    }
}

void RPGolModel::SetTevColor(int idx, const GXColorS10& rColor) {
    int num = mpModel->GetMaterialNum();
    for (int i = 0; i < num; i++) {
        RPGrpModelMaterial* pMaterial = mpModel->GetMaterials()[i];
        pMaterial->GetMatTevColor()->colors[idx] = rColor;
        pMaterial->SetSyncFlags(RPGrpModelMaterial::ESyncFlag_ResMatTev);
    }
}

void RPGolModel::SetTevColor(const char* pMaterialName, int idx,
                             const GXColorS10& rColor) {
    RPGrpModelMaterial* pMaterial = mpModel->GetMaterial(pMaterialName);
    pMaterial->GetMatTevColor()->colors[idx] = rColor;
    pMaterial->SetSyncFlags(RPGrpModelMaterial::ESyncFlag_ResMatTev);
}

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

void RPGolModel::SetZUpdate(bool update) {
    int num = mpModel->GetMaterialNum();
    for (int i = 0; i < num; i++) {
        mpModel->GetMaterials()[i]->SetZUpdate(update);
    }
}

void RPGolModel::SetReverseCulling(BOOL reverse) {
    mpModel->SetReverseCulling(reverse);
}
