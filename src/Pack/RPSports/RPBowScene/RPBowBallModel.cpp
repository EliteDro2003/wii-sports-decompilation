#include <Pack/RPSports/RPBowScene/RPBowBallModel.h>

// These two are in RPUtlDraw, which declares them with other types.
// Gets a color of a material
extern "C" GXColor RPUtlDrawGetMatColor(RPGrpModel* pModel, int material,
                                        int color);

// Sets a color of a material
extern "C" void RPUtlDrawSetMatColor(RPGrpModel* pModel, int material,
                                     int color, GXColor* pColor);

// The ball is not drawn when it is behind this z. Reset puts it far beyond.
#define BALL_MAX_Z 49.0f
#define BALL_PARKED_Z 9999.0f

/**
 * @brief Destructor
 */
RPBowBallModel::~RPBowBallModel() {}

/**
 * @brief Does nothing. RPBowObjManager calls it after the constructor (name is
 * a guess).
 */
void RPBowBallModel::Init() {
    ;
}

/**
 * @brief Sets the models for one kind of ball
 */
void RPBowBallModel::setModelSet(u32 index, RPGrpModel* realModel,
                                 RPGrpModel* reflectionModel) {
    models[index].pRealModel = realModel;
    models[index].pReflectionModel = reflectionModel;

    realModel->CreateBoundingInfo(1);
}

/**
 * @brief Puts the ball out of view
 */
void RPBowBallModel::Reset() {
    MTX34Identity(&mtx);

    radius = 0.0f;
    index = 0;

    mtx._23 = BALL_PARKED_Z;
    alpha = 1.0f;
}

/**
 * @brief Draws the ball, its reflection in the lane, and its shadow
 */
void RPBowBallModel::Draw(nw4r::math::MTX34* /* pViewMtx */) {
    if (mtx._23 > BALL_MAX_Z) {
        return;
    }

    nw4r::math::MTX34 worldMtx = mtx;

    // The scale has no effect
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

    // Set the opacity
    GXColor color = RPUtlDrawGetMatColor(models[index].pRealModel, 0, 0);
    color.a = (s8) (255.0f * alpha);

    GXColor modelColor = color;

    RPUtlDrawSetMatColor(models[index].pRealModel, 0, 0, &modelColor);

    if (models[index].pRealModel->GetScnObj() != NULL) {
        models[index].pRealModel->GetScnObj()->SetMtx(
            nw4r::g3d::ScnObj::MTX_LOCAL, &worldMtx);
    }

    models[index].pRealModel->UpdateFrame();
    models[index].pRealModel->Calc();
    models[index].pRealModel->Entry();

    // The reflection is the ball mirrored at the lane surface
    nw4r::math::MTX34 reflectionMtx = worldMtx;

    reflectionMtx._10 *= -1.0f;
    reflectionMtx._11 *= -1.0f;
    reflectionMtx._12 *= -1.0f;
    reflectionMtx._13 *= -1.0f;

    // Keep the center of the reflection at least one radius below the surface,
    // unless the ball is past the end of the lane.
    // MATCH: The table of one point and the loop over it are a guess. A plain
    // call sets up the two arguments of PSMTXMultVec in the other order.
    nw4r::math::VEC3 points[] = {nw4r::math::VEC3(0.0f, 0.0f, 0.0f)};

    f32 limit = 1.075f;
    f32 thresholdZ = -192.0f + limit;
    f32 thresholdY = -limit;
    f32 offset = 0.0f;

    for (int i = 0; i < ARRAY_SIZE(points); i++) {
        nw4r::math::VEC3 dst;
        VEC3Transform(&dst, &reflectionMtx, &points[i]);

        if (dst.y > thresholdY && dst.z > thresholdZ) {
            f32 diff = thresholdY - dst.y;

            if (offset > diff) {
                offset = diff;
            }
        }
    }

    reflectionMtx._13 += offset;

    if (models[index].pReflectionModel->GetScnObj() != NULL) {
        models[index].pReflectionModel->GetScnObj()->SetMtx(
            nw4r::g3d::ScnObj::MTX_LOCAL, &reflectionMtx);
    }

    models[index].pReflectionModel->UpdateFrame();
    models[index].pReflectionModel->Calc();
    models[index].pReflectionModel->Entry();

    if (!disableShadow) {
        pShadowTexture->AddModel(models[index].pRealModel, 1.0f);
    }
}

/**
 * @brief Does nothing. The ball needs no update besides Draw.
 */
void RPBowBallModel::Update() {}
