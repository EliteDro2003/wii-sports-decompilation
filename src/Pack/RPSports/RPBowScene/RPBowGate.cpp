#include <Pack/RPSports/RPBowScene/RPBowGate.h>

// Tests whether a sphere is at least partly inside the four side planes of the
// view
extern "C" bool fn_801C3490(void* pCullingCtx, const nw4r::math::VEC3* pos,
                            f32 radius);

/**
 * @brief Destructor
 */
RPBowGate::~RPBowGate() {}

/**
 * @brief Sets the models of the gate and of its reflection
 */
void RPBowGate::SetModels(RPGrpModel* pLeftPost, RPGrpModel* pBar,
                          RPGrpModel* pRightPost, RPGrpModel* pLeftPostRefl,
                          RPGrpModel* pBarRefl, RPGrpModel* pRightPostRefl) {
    models[0].pRealModel = pLeftPost;
    models[0].pReflectionModel = pLeftPostRefl;
    models[1].pRealModel = pBar;
    models[1].pReflectionModel = pBarRefl;
    models[2].pRealModel = pRightPost;
    models[2].pReflectionModel = pRightPostRefl;
}

/**
 * @brief Hides the gate until the next call of SetTransform
 */
void RPBowGate::Reset() {
    isVisible = false;
}

/**
 * @brief Places the gate: the posts at both ends, the bar stretched between
 * them
 *
 * @param pBaseMtx Center of the gate. Its X axis runs along the bar
 * @param newHalfWidth Distance from the center to each post. A width of 0.001
 * or less hides the gate
 */
void RPBowGate::SetTransform(const nw4r::math::MTX34* pBaseMtx,
                             f32 newHalfWidth) {
    if (newHalfWidth > 0.001f) {
        isVisible = true;
    } else {
        isVisible = false;
        return;
    }

    // The bar has its original size when the posts are 5.267 apart
    f32 stretchFactor = (newHalfWidth * 2.0f) / 5.267f;

    mtxs[2] = *pBaseMtx;
    mtxs[1] = *pBaseMtx;
    mtxs[0] = *pBaseMtx;

    mtxs[0]._03 -= pBaseMtx->_00 * newHalfWidth;
    mtxs[0]._13 -= pBaseMtx->_10 * newHalfWidth;
    mtxs[0]._23 -= pBaseMtx->_20 * newHalfWidth;

    mtxs[2]._03 += pBaseMtx->_00 * newHalfWidth;
    mtxs[2]._13 += pBaseMtx->_10 * newHalfWidth;
    mtxs[2]._23 += pBaseMtx->_20 * newHalfWidth;

    mtxs[1]._00 *= stretchFactor;
    mtxs[1]._10 *= stretchFactor;
    mtxs[1]._20 *= stretchFactor;

    halfWidth = newHalfWidth;
}

/**
 * @brief Draws the gate and its reflection if it is in view
 *
 * @param pViewMtx Really the clipper of the view. Only the view test uses it
 */
void RPBowGate::Draw(nw4r::math::MTX34* pViewMtx) {
    if (!isVisible) {
        return;
    }

    nw4r::math::VEC3 pos(mtxs[1]._03, mtxs[1]._13, mtxs[1]._23);
    if (!fn_801C3490(pViewMtx, &pos, halfWidth * 2.0f)) {
        return;
    }

    for (int i = 0; i < 3; i++) {
        if (models[i].pRealModel->GetScnObj() != NULL) {
            models[i].pRealModel->GetScnObj()->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL, &mtxs[i]);
        }
        models[i].pRealModel->Calc();
        models[i].pRealModel->Entry();

        // Mirrored at the floor (y = 0)
        nw4r::math::MTX34 reflectionMtx = mtxs[i];
        reflectionMtx._10 *= -1.0f;
        reflectionMtx._11 *= -1.0f;
        reflectionMtx._12 *= -1.0f;
        reflectionMtx._13 *= -1.0f;

        if (models[i].pReflectionModel->GetScnObj() != NULL) {
            models[i].pReflectionModel->GetScnObj()->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL, &reflectionMtx);
        }
        models[i].pReflectionModel->Calc();
        models[i].pReflectionModel->Entry();
    }
}

void RPBowGate::Update() {
    ;
}
