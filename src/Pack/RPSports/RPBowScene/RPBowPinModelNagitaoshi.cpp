#include <Pack/RPSports/RPBowScene/RPBowPinModelNagitaoshi.h>

RPBowPinModelNagitaoshi::~RPBowPinModelNagitaoshi() {}

/**
 * @brief Sets the models
 *
 * @param pRealModel Model of the pins
 * @param pReflectionModel Model of the reflections
 */
void RPBowPinModelNagitaoshi::setModels(RPGrpModel* pRealModel,
                                        RPGrpModel* pReflectionModel) {
    mpModels[0] = pRealModel;
    mpModels[1] = pReflectionModel;

    mpModels[0]->SetCallback(this);
    mpModels[1]->SetCallback(this);
}

void RPBowPinModelNagitaoshi::Reset() {
    ;
}

/**
 * @brief Draws the pins and their reflections
 */
void RPBowPinModelNagitaoshi::Draw(nw4r::math::MTX34* /* pViewMtx */) {
    nw4r::math::MTX34 identityMtx;
    PSMTXIdentity(identityMtx);

    for (int i = 0; i < 2; i++) {
        nw4r::g3d::ScnObj* pScnObj = mpModels[i]->GetScnObj();

        if (pScnObj != NULL) {
            pScnObj->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &identityMtx);
        }

        mpModels[i]->UpdateFrame();
        mpModels[i]->Calc();
        mpModels[i]->Entry();
    }
}

void RPBowPinModelNagitaoshi::Update() {
    ;
}

/**
 * @brief Copies the pin matrices to the model's joints
 *
 * Joint 0 is the root, so the pins start at joint 1.
 */
void RPBowPinModelNagitaoshi::EditWorldMtx(RPGrpModel* pOther) {
    for (int i = 0; i < 2; i++) {
        if (pOther == mpModels[i]) {
            for (u16 j = 0; j < 91; j++) {
                nw4r::math::MTX34* pDst = pOther->ReferWorldMtx(j + 1);
                *pDst = (&mMatrixPairs[j].realMtx)[i];
            }
        }
    }
}

/**
 * @brief Sets the matrices of one pin and of its reflection
 *
 * @param pinIndex Pin (0-90)
 * @param pMtx Pose of the pin
 * @param yOffset Height of the point that pMtx places, above the bottom of the
 * pin
 */
void RPBowPinModelNagitaoshi::transformMatrix(
    int pinIndex, const nw4r::math::MTX34* pMtx, f32 yOffset) {
    nw4r::math::MTX34 offsetMtx;
    offsetMtx._00 = 1.0f;
    offsetMtx._01 = 0.0f;
    offsetMtx._02 = 0.0f;
    offsetMtx._03 = 0.0f;
    offsetMtx._10 = 0.0f;
    offsetMtx._11 = 1.0f;
    offsetMtx._12 = 0.0f;
    offsetMtx._13 = -yOffset;
    offsetMtx._20 = 0.0f;
    offsetMtx._21 = 0.0f;
    offsetMtx._22 = 1.0f;
    offsetMtx._23 = 0.0f;

    nw4r::math::MTX34 realMtx;
    MTX34Mult(&realMtx, pMtx, &offsetMtx);
    mMatrixPairs[pinIndex].realMtx = realMtx;

    nw4r::math::MTX34 mirrorOffsetMtx;
    mirrorOffsetMtx._00 = 1.0f;
    mirrorOffsetMtx._01 = 0.0f;
    mirrorOffsetMtx._02 = 0.0f;
    mirrorOffsetMtx._03 = 0.0f;
    mirrorOffsetMtx._10 = 0.0f;
    mirrorOffsetMtx._11 = 1.0f;
    mirrorOffsetMtx._12 = 0.0f;
    mirrorOffsetMtx._13 = -yOffset;
    mirrorOffsetMtx._20 = 0.0f;
    mirrorOffsetMtx._21 = 0.0f;
    mirrorOffsetMtx._22 = 1.0f;
    mirrorOffsetMtx._23 = 0.0f;

    nw4r::math::MTX34 reflectionMtx;
    nw4r::math::MTX34 mirrorMtx = *pMtx;

    // Mirror the pose at the floor
    mirrorMtx._10 *= -1.0f;
    mirrorMtx._11 *= -1.0f;
    mirrorMtx._12 *= -1.0f;
    mirrorMtx._13 *= -1.0f;

    MTX34Mult(&reflectionMtx, &mirrorMtx, &mirrorOffsetMtx);
    mMatrixPairs[pinIndex].reflectionMtx = reflectionMtx;
}

/**
 * @brief Hides the pins that are not in use, with a scale of zero
 *
 * @param startIndex First pin that is not in use
 */
void RPBowPinModelNagitaoshi::clearMatrices(int startIndex) {
    for (s32 i = startIndex; i < 91; i++) {
        mMatrixPairs[i].realMtx = nw4r::math::MTX34(
            0.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 0.0f
        );
        mMatrixPairs[i].reflectionMtx = nw4r::math::MTX34(
            0.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 0.0f
        );
    }
}
