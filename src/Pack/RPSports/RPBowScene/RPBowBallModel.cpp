#include <Pack/RPSports/RPBowScene/RPBowBallModel.h>

// Returns a model color. A 4-byte struct comes back in r3, which the caller
// splits into bytes.
extern "C" GXColor fn_801C389C(RPGrpModel* pModel, int unk1, int unk2);

// Applies the given color to the model
extern "C" void fn_801C37EC(RPGrpModel* pModel, int unk1, int unk2, GXColor* pColor);

/**
 * @brief Destructor
 */
RPBowBallModel::~RPBowBallModel() {}

/**
 * @brief Unknown stub
 */
void RPBowBallModel::fn_8032ADF4(void) {
    ;
}

/**
 * @brief Sets the real and reflection models for a model set
 */
void RPBowBallModel::setModelSet(u32 index, RPGrpModel* realModel, RPGrpModel* reflectionModel) {
    models[index].pRealModel = realModel;
    models[index].pReflectionModel = reflectionModel;

    realModel->CreateBoundingInfo(1);
}

/**
 * @brief Initializes the render object to its default state
 */
void RPBowBallModel::Reset() {
    MTX34Identity(&mtx);

    field_0x74 = 0.0f;
    index = 0;

    mtx._23 = 9999.0f;
    alpha = 1.0f;
}

/**
 * @brief Renders the currently selected model set
 *
 * Updates the main model's transform and color, renders a mirrored version used
 * for reflections, and optionally submits the model to the shadow texture renderer.
 */
// NOTE: 4 lines differ: the original sets up r4 (&src) before r3 (the matrix)
// ahead of PSMTXMultVec, ours r3 first. With `#pragma scheduling off` every form
// below gives addi r3, r4, r5 next to the call, so the order of the source does
// not reach it. Tried (2026-12-23, about 40 forms): PSMTXMultVec called directly
// with each mix of conversion operators, casts and `.m`; inline wrappers with
// pointer, reference, by-value and returned vectors, also with a temporary
// VEC3(0, 0, 0); src as const, static, assigned, filled through a pointer, a
// reference or an inline setter; a pointer or reference local for each argument;
// declaration orders. `compiler_sweep.py --flags` shows no lead (the other
// compilers do not read our precompiled header, so they are untested).
void RPBowBallModel::Draw(nw4r::math::MTX34* /* pViewMtx */) {
    if (mtx._23 > 49.0f) {
        return;
    }

    nw4r::math::MTX34 worldMtx = mtx;

    f32 scale = 1.0f;
    worldMtx._00 *= scale;
    worldMtx._01 *= scale;
    worldMtx._02 *= scale;

    worldMtx._10 *= scale;
    worldMtx._11 *= scale;
    worldMtx._12 *= scale;

    worldMtx._20 *= scale;
    worldMtx._21 *= scale;
    worldMtx._22 *= scale;

    GXColor color = fn_801C389C(models[index].pRealModel, 0, 0);
    color.a = (s8) (255.0f * alpha);

    GXColor modelColor = color;

    fn_801C37EC(models[index].pRealModel, 0, 0, &modelColor);

    if (models[index].pRealModel->GetScnObj() != NULL) {
        models[index].pRealModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &worldMtx);
    }

    models[index].pRealModel->UpdateFrame();
    models[index].pRealModel->Calc();
    models[index].pRealModel->Entry();

    nw4r::math::MTX34 reflectionMtx = worldMtx;

    reflectionMtx._10 *= -1.0f;
    reflectionMtx._11 *= -1.0f;
    reflectionMtx._12 *= -1.0f;
    reflectionMtx._13 *= -1.0f;

    nw4r::math::VEC3 src(0.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 dst;

    f32 limit = 1.075f;
    f32 thresholdZ = -192.0f + limit;
    f32 thresholdY = -limit;
    f32 offset = 0.0f;

    VEC3Transform(&dst, &reflectionMtx, &src);

    if (dst.y > thresholdY && dst.z > thresholdZ) {
        f32 diff = thresholdY - dst.y;

        if (offset > diff) {
            offset = diff;
        }
    }

    reflectionMtx._13 += offset;

    if (models[index].pReflectionModel->GetScnObj() != NULL) {
        models[index].pReflectionModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &reflectionMtx);
    }

    models[index].pReflectionModel->UpdateFrame();
    models[index].pReflectionModel->Calc();
    models[index].pReflectionModel->Entry();

    if (!disableShadow) {
        pShadowTexture->AddModel(models[index].pRealModel, 1.0f);
    }
}

/**
 * @brief Empty function (padding after the pin code)
 */
void RPBowBallModel::Update() {}
