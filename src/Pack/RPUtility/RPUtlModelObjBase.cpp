#include <Pack/RPGraphics.h>
#include <Pack/RPUtility/RPSportsUtlModel.h>

#include <egg/math.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

namespace {
inline f32 Max(f32 a, f32 b) {
    return a > b ? a : b;
}
} // namespace

void RPSportsUtlModel::SetModel(RPGrpModel* pModel) {
    mpModel = pModel;
}

RPGrpModel* RPSportsUtlModel::GetModel() {
    return mpModel;
}

void RPSportsUtlModel::SetScale(f32 scale) {
    mScale = scale;
}

f32 RPSportsUtlModel::GetScale() {
    return mScale;
}

void RPSportsUtlModel::SetAxisX(const nw4r::math::VEC3& rAxis) {
    mAxisX = rAxis;
}

nw4r::math::VEC3& RPSportsUtlModel::GetAxisX() {
    return mAxisX;
}

void RPSportsUtlModel::SetAxisY(const nw4r::math::VEC3& rAxis) {
    mAxisY = rAxis;
}

nw4r::math::VEC3& RPSportsUtlModel::GetAxisY() {
    return mAxisY;
}

void RPSportsUtlModel::SetAxisZ(const nw4r::math::VEC3& rAxis) {
    mAxisZ = rAxis;
}

nw4r::math::VEC3& RPSportsUtlModel::GetAxisZ() {
    return mAxisZ;
}

void RPSportsUtlModel::SetVec28(const nw4r::math::VEC3& rVec) {
    mVec28 = rVec;
}

nw4r::math::VEC3& RPSportsUtlModel::GetVec28() {
    return mVec28;
}

void RPSportsUtlModel::SetVelocity(const nw4r::math::VEC3& rVec) {
    mVelocity = rVec;
}

nw4r::math::VEC3& RPSportsUtlModel::GetVelocity() {
    return mVelocity;
}

void RPSportsUtlModel::SetPos(const nw4r::math::VEC3& rPos) {
    mPos = rPos;
}

nw4r::math::VEC3& RPSportsUtlModel::GetPos() {
    return mPos;
}

RPSportsUtlModel::~RPSportsUtlModel() {}

/**
 * @brief Creates an object at the origin, without a model
 */
RPSportsUtlModel::RPSportsUtlModel() {
    nw4r::math::VEC3 axes[3] = {nw4r::math::VEC3(1.0f, 0.0f, 0.0f),
                                nw4r::math::VEC3(0.0f, 1.0f, 0.0f),
                                nw4r::math::VEC3(0.0f, 0.0f, 1.0f)};
    mAxisX = axes[0];
    mAxisY = axes[1];
    mAxisZ = axes[2];

    mPos = EGG::Vector3f::zero;
    mVelocity = EGG::Vector3f::zero;
    mVec28 = EGG::Vector3f::zero;

    mScale = 1.0f;
    mpModel = NULL;
}

/**
 * @brief Moves the model to the object, updates it and adds it for drawing
 * @details SetModel must have been called. The scale is at least 0.001.
 */
void RPSportsUtlModel::Calc() {
    nw4r::math::MTX34 mtx;
    mtx._00 = mAxisX.x;
    mtx._10 = mAxisX.y;
    mtx._20 = mAxisX.z;
    mtx._01 = mAxisY.x;
    mtx._11 = mAxisY.y;
    mtx._21 = mAxisY.z;
    mtx._02 = mAxisZ.x;
    mtx._12 = mAxisZ.y;
    mtx._22 = mAxisZ.z;
    mtx._03 = mPos.x;
    mtx._13 = mPos.y;
    mtx._23 = mPos.z;

    if (mpModel->GetScnObj() != NULL) {
        mpModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &mtx);
    }

    mpModel->SetBaseScale(Max(0.001f, mScale));
    mpModel->UpdateFrame();
    mpModel->Calc();
    mpModel->Entry();
}

// Not in the final game (stripped by the linker), but needed to order the
// float constants. The name and body are guesses.
void RPSportsUtlModel::ResetAxisX() {
    mAxisX.x = 1.0f;
    mAxisX.y = 0.0f;
    mAxisX.z = 0.0f;
}
