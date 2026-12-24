#include <Pack/RPSports/RPBowScene/RPBowPinsetter.h>

// Both are set when a replay of the normal game starts, and cleared when the
// aim for the next throw starts. gBowHideMainPinsetter is also cleared for the
// results and for the second view of the replay after a strike or a spare.

// Draws the pinsetters also in the first and the last frame of the animation
bool gBowShowRestingPinsetter;
// Hides the pinsetter of the player's lane, but not its reflection
bool gBowHideMainPinsetter;

/**
 * @brief First and last animation frame of a stage
 */
struct StageRange {
    f32 min;
    f32 max;
};

RPBowPinsetter::~RPBowPinsetter() {}

void RPBowPinsetter::SetModels(RPGrpModel* pModel, RPGrpModel* pReflection) {
    mpModel[0] = pModel;
    mpModel[1] = pReflection;
}

/**
 * @brief Goes back to the start of the animation and clears the draw flags
 */
void RPBowPinsetter::Reset() {
    for (int i = 0; i < 2; i++) {
        mpModel[i]->GetModelAnm()->Start(RPGrpModelAnm::Anm_Chr, 0, 0.0f);
        // Draw sets the frame itself
        mpModel[i]->GetModelAnm()->SetUpdateRate(RPGrpModelAnm::Anm_Chr, 0,
                                                 0.0f);
    }

    mStage = EStage_Rest;
    mNextStage = EStage_Rest;
    mAngle = -175.0f;
    mFrame = 0.0f;

    gBowShowRestingPinsetter = false;
    gBowHideMainPinsetter = false;
}

/**
 * @brief Moves the pinsetter to its lane, on the floor
 */
void RPBowPinsetter::SetPos(f32 x, f32 z) {
    nw4r::math::VEC3 trans(x, 0.0f, z);
    MTX34Identity(&mMtx);
    MTX34Trans(&mMtx, &trans, &mMtx);
}

/**
 * @brief Steps the animation by one frame and submits the models for drawing
 */
void RPBowPinsetter::Draw(nw4r::math::MTX34* /* pViewMtx */) {
    const StageRange stageRanges[EStage_Max] = {
        {   0.0f,   0.0f },
        {   0.0f,  51.0f },
        {  75.0f, 250.0f },
        { 250.0f, 505.0f },
    };

    // Stop at the end of the stage until another one is asked for
    bool isStageOver = false;
    if (mFrame < stageRanges[mStage].max) {
        mFrame += 1.0f;
    } else {
        mFrame = stageRanges[mStage].max;
        isStageOver = true;
    }

    if (mStage != mNextStage && isStageOver) {
        mStage = mNextStage;
        mFrame = stageRanges[mNextStage].min;
    }

    if (!gBowShowRestingPinsetter) {
        if (mFrame < 0.1f || mFrame > 504.0f) {
            return;
        }
    }

    for (int i = 0; i < 2; ++i) {
        mpModel[i]->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_Chr, 0, mFrame);
    }

    nw4r::math::MTX34 mtx = mMtx;

    if (mpModel[0]->GetScnObj() != NULL) {
        mpModel[0]->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &mtx);
    }
    mpModel[0]->UpdateFrame();
    mpModel[0]->Calc();

    // The reflection is upside down below the floor
    nw4r::math::MTX34 reflectionMtx = mtx;
    reflectionMtx._10 *= -1.0f;
    reflectionMtx._11 *= -1.0f;
    reflectionMtx._12 *= -1.0f;
    reflectionMtx._13 *= -1.0f;

    if (mpModel[1]->GetScnObj() != NULL) {
        mpModel[1]->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL,
                                        &reflectionMtx);
    }
    mpModel[1]->UpdateFrame();
    mpModel[1]->Calc();
    mpModel[1]->Entry();

    // The player's lane is the one at X 0
    if (!(std::fabs(mMtx._03) < 0.1f && gBowHideMainPinsetter)) {
        mpModel[0]->Entry();
    }
}

void RPBowPinsetter::Update() {}
