#include <Pack/RPGraphics.h>
#include <Pack/RPUtility.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

s32 RPUtlModel::sDefaultDrawGroup;

/**
 * @brief Sets the draw group of models that ask for the default
 */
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

/**
 * @brief Creates the model
 *
 * @param handle Resource, see RPGrpModelResManager
 * @param pName Name of the model in the resource
 * @param viewNum Number of views that draw it
 * @param drawGroup Draw group, -1 for the default
 * @param drawScene Draw scene
 * @param bufferOption Buffer option of RPGrpModel::Construct
 */
void RPUtlModel::Construct(u16 handle, const char* pName, s32 viewNum,
                           s32 drawGroup, u8 drawScene, u32 bufferOption) {
    if (drawGroup == -1) {
        drawGroup = sDefaultDrawGroup;
    }

    mpModel = RPGrpModel::Construct(handle, pName, viewNum, 0, bufferOption);
    mpModel->SetDrawGroup(drawGroup);
    mpModel->SetDrawScene(drawScene);
}

/**
 * @brief Moves the model to its place, then updates its animations and itself
 */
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

/**
 * @brief Adds the model for drawing in this frame
 */
void RPUtlModel::Entry() {
    mpModel->Entry();
}
