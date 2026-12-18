#include <Pack/RPGraphics.h>
#include <Pack/RPUtility.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

s32 RPUtlModel::sDefaultDrawGroup;

RPUtlModel::~RPUtlModel() {}

void RPUtlModel::SetDefaultDrawGroup(s32 group) {
    sDefaultDrawGroup = group;
}

RPUtlModel::RPUtlModel() : mpModel(NULL) {
    mPos.x = RPUtlDirMath::VEC3_ZERO.x;
    mPos.y = RPUtlDirMath::VEC3_ZERO.y;
    mPos.z = RPUtlDirMath::VEC3_ZERO.z;

    mDir = RPUtlDirMath::DIR_IDENTITY;

    mScale.x = RPUtlDirMath::VEC3_ONE.x;
    mScale.y = RPUtlDirMath::VEC3_ONE.y;
    mScale.z = RPUtlDirMath::VEC3_ONE.z;
}

void RPUtlModel::Construct(u16 handle, const char* pName, s32 viewNo,
                           s32 drawGroup, u8 drawScene, u32 bufferOption) {
    if (drawGroup == -1) {
        drawGroup = sDefaultDrawGroup;
    }

    mpModel = RPGrpModel::Construct(handle, pName, viewNo, 0, bufferOption);
    mpModel->SetDrawGroup(drawGroup);
    mpModel->SetDrawScene(drawScene);
}

void RPUtlModel::Calc() {
    nw4r::math::MTX34 mtx;
    RPUtlDirMath::MakeMtx(&mtx, mPos, mDir);

    if (mpModel->GetScnObj() != NULL) {
        mpModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &mtx);
    }

    mpModel->SetBaseScale(mScale);
    mpModel->UpdateFrame();
    mpModel->Calc();
}

void RPUtlModel::Entry() {
    mpModel->Entry();
}
