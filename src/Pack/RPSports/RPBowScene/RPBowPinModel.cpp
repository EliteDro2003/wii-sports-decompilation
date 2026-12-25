#include <Pack/RPSports/RPBowScene/RPBowPinModel.h>

// Tests whether a sphere is in view (in RPUtlDraw, which declares it with other
// types)
extern "C" bool RPUtlDrawIsInView(nw4r::math::MTX34* pClipper,
                                  nw4r::math::VEC3* pPos, f32 radius);

// A pin that is not drawn gets a scale of zero. Its position stays near the
// others, because Draw measures the shadow over all ten.
#define PIN_HIDDEN_Z -193.0f

#define PIN_REFLECTION_END_Z -196.0f // Pins beyond this have no reflection
#define PIN_LANE_END_Z -192.0f       // The floor ends here

static inline nw4r::math::VEC3 GetPinPos(const nw4r::math::MTX34& rPinMtx) {
    return nw4r::math::VEC3(rPinMtx._03, rPinMtx._13, rPinMtx._23);
}

static inline bool IsPinInView(nw4r::math::MTX34* pClipper,
                               const nw4r::math::MTX34& rPinMtx) {
    nw4r::math::VEC3 pos(rPinMtx._03, rPinMtx._13, rPinMtx._23);
    return RPUtlDrawIsInView(pClipper, &pos, 4.0f);
}

RPBowPinModel::~RPBowPinModel() {}

/**
 * @brief Sets the models
 *
 * @param pRealModel Model of the pins
 * @param pReflectionModel Model of the reflections, or NULL to draw none
 */
void RPBowPinModel::initializeModels(RPGrpModel* pRealModel,
                                     RPGrpModel* pReflectionModel) {
    mModels[0] = pRealModel;
    mModels[1] = pReflectionModel;

    mModels[0]->SetCallback(this);

    if (mModels[1] != NULL) {
        mModels[1]->SetCallback(this);
    }

    mModels[0]->CreateBoundingInfo(1);
}

void RPBowPinModel::Reset() {
    ;
}

/**
 * @brief Draws the pins and their reflections, and for the first model also the
 * shadow
 */
void RPBowPinModel::Draw(nw4r::math::MTX34* /* pViewMtx */) {
    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34Identity(&mtx);

    if (mIndex == 0) {
        // Put the model at the center of its pins, and make the shadow texture
        // large enough for all of them
        mpShadowTexture->AddModel(mModels[0], 1.0f);

        nw4r::math::VEC3 minBox(0.0f, 0.0f, 0.0f);
        nw4r::math::VEC3 maxBox(0.0f, 0.0f, 0.0f);

        for (int i = 0; i < 10; i++) {
            nw4r::math::VEC3 pos(
                mMatrices[i][0]._03,
                mMatrices[i][0]._13,
                mMatrices[i][0]._23
            );

            if (i == 0 || minBox.x > pos.x) minBox.x = pos.x;
            if (i == 0 || minBox.y > pos.y) minBox.y = pos.y;
            if (i == 0 || minBox.z > pos.z) minBox.z = pos.z;

            if (i == 0 || maxBox.x < pos.x) maxBox.x = pos.x;
            if (i == 0 || maxBox.y < pos.y) maxBox.y = pos.y;
            if (i == 0 || maxBox.z < pos.z) maxBox.z = pos.z;
        }

        nw4r::math::VEC3 center = (minBox + maxBox) * 0.5f;

        float maxDist = 0.0f;
        for (int i = 0; i < 10; i++) {
            nw4r::math::VEC3 diff = GetPinPos(mMatrices[i][0]) - center;
            float dist = nw4r::math::VEC3Len(&diff);

            if (maxDist < dist) {
                maxDist = dist;
            }
        }

        mpShadowTexture->setAdjust((4.0f + maxDist) / 2.0f);

        mtx._03 = center.x;
        mtx._13 = center.y;
        mtx._23 = center.z;
    }

    for (int i = 0; i < 2; i++) {
        if (mModels[i] != NULL) {
            if (mModels[i]->GetModelEx()->getScnObj() != 0) {
                mModels[i]->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL,
                                                &mtx);
            }

            mModels[i]->UpdateFrame();
            mModels[i]->Calc();
            mModels[i]->Entry();
        }
    }
}

void RPBowPinModel::Update() {
    ;
}

/**
 * @brief Copies the pin matrices to the model's joints
 *
 * Joint 0 is the root, so the pins start at joint 1.
 */
void RPBowPinModel::EditWorldMtx(RPGrpModel* pModel) {
    for (int j = 0; j < 2; j++) {
        if (pModel == mModels[j]) {
            for (u16 i = 0; i < 10; i++) {
                nw4r::math::MTX34* pOutMtx = pModel->ReferWorldMtx(i + 1);
                *pOutMtx = mMatrices[i][j];
            }
        }
    }
}

/**
 * @brief Sets the matrices of one pin and of its reflection
 *
 * @param index Pin (0-9)
 * @param yOffset Height of the point that pPinMtx places, above the bottom of
 * the pin
 * @param pClipper Clipper of the camera (see RPUtlDraw). A pin out of its view
 * is hidden.
 * @param pPinMtx Pose of the pin
 * @param pIsThrowView Only a flag: if NULL, the reflection is moved down where
 * it would stick out of the floor
 */
void RPBowPinModel::calculatePinTransforms(int index, f32 yOffset,
                                           nw4r::math::MTX34* pClipper,
                                           const nw4r::math::MTX34* pPinMtx,
                                           nw4r::math::MTX34* pIsThrowView) {
    // The pin itself
    nw4r::math::MTX34 transMtx1(
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, -yOffset,
        0.0f, 0.0f, 1.0f, 0.0f
    );

    nw4r::math::MTX34 outMtx1;
    nw4r::math::MTX34Mult(&outMtx1, pPinMtx, &transMtx1);

    if (!IsPinInView(pClipper, outMtx1)) {
        mMatrices[index][0] = nw4r::math::MTX34(
            0.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 0.0f, PIN_HIDDEN_Z
        );
    } else {
        mMatrices[index][0] = outMtx1;
    }

    if (pPinMtx->_23 < PIN_REFLECTION_END_Z) {
        mMatrices[index][1] = nw4r::math::MTX34(
            0.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 0.0f, PIN_HIDDEN_Z
        );
        return;
    }

    // The reflection: the same pose, mirrored at the floor
    nw4r::math::MTX34 transMtx2(
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, -yOffset,
        0.0f, 0.0f, 1.0f, 0.0f
    );

    nw4r::math::MTX34 outMtx2;
    nw4r::math::MTX34 mirrorMtx = *pPinMtx;
    mirrorMtx._10 *= -1.0f;
    mirrorMtx._11 *= -1.0f;
    mirrorMtx._12 *= -1.0f;
    mirrorMtx._13 *= -1.0f;

    nw4r::math::MTX34Mult(&outMtx2, &mirrorMtx, &transMtx2);

    if (pIsThrowView == NULL) {
        // Move the reflection down until these spheres along the pin are below
        // the floor. Behind the lane there is no floor.
        f32 radius = 0.6f;
        nw4r::math::VEC3 checkVecs[6] = {
            nw4r::math::VEC3(0.0f, 0.6f, 0.0f),
            nw4r::math::VEC3(0.0f, 1.2f, 0.0f),
            nw4r::math::VEC3(0.0f, 1.8f, 0.0f),
            nw4r::math::VEC3(0.0f, 2.4f, 0.0f),
            nw4r::math::VEC3(0.0f, 2.9f, 0.0f),
            nw4r::math::VEC3(0.0f, 3.3f, 0.0f),
        };

        f32 moveY = 0.0f;
        for (u32 i = 0; i < 6; i++) {
            nw4r::math::VEC3 outVec;
            nw4r::math::VEC3Transform(&outVec, &outMtx2, &checkVecs[i]);

            if (outVec.y > -radius && outVec.z > PIN_LANE_END_Z + radius) {
                f32 diff = -radius - outVec.y;
                if (moveY > diff) {
                    moveY = diff;
                }
            }
        }
        outMtx2._13 += moveY;
    }

    if (!IsPinInView(pClipper, outMtx2)) {
        mMatrices[index][1] = nw4r::math::MTX34(
            0.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 0.0f, PIN_HIDDEN_Z
        );
    } else {
        mMatrices[index][1] = outMtx2;
    }
}

/**
 * @brief Hides the pins that are not in use
 *
 * @param count Number of pins in use
 */
void RPBowPinModel::hideExcessPins(int count) {
    f32 x = (count == 0) ? 0.0f : mMatrices[0][0]._03;

    for (int i = count; i < 10; i++) {
        nw4r::math::MTX34 mtx1(0.0f, 0.0f, 0.0f, x,
                               0.0f, 0.0f, 0.0f, 0.0f,
                               0.0f, 0.0f, 0.0f, PIN_HIDDEN_Z);
        mMatrices[i][0] = mtx1;

        nw4r::math::MTX34 mtx2(0.0f, 0.0f, 0.0f, x,
                               0.0f, 0.0f, 0.0f, 0.0f,
                               0.0f, 0.0f, 0.0f, PIN_HIDDEN_Z);
        mMatrices[i][1] = mtx2;
    }
}
