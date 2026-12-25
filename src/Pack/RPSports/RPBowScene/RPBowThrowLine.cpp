#include <Pack/RPSports/RPBowScene/RPBowThrowLine.h>

// NOTE: No official symbols exist for this unit. Names are guesses.

RPBowThrowLine::~RPBowThrowLine() {}

void RPBowThrowLine::SetArrowModels(RPGrpModel* pTurnArrow,
                                    RPGrpModel* pMoveArrow) {
    mpTurnArrow = pTurnArrow;
    mpMoveArrow = pMoveArrow;
}

void RPBowThrowLine::SetDotModel(u32 index, RPGrpModel* pDotModel) {
    mpDotModels[index] = pDotModel;
}

/**
 * @brief Hides the line and clears the aim
 */
void RPBowThrowLine::Reset() {
    mActiveModelIndex = 0;
    mIsVisible = 0;
    mStartX = 0.0f;
    mAngle = 0.0f;
    field_0x60 = 0;
    mLimitWidth = 0.0f;
    mLimitCenter = 0.0f;
}

/**
 * @brief Does the same as Reset. The game modes call it before each throw.
 */
void RPBowThrowLine::Clear() {
    mActiveModelIndex = 0;
    mIsVisible = 0;
    mStartX = 0.0f;
    mAngle = 0.0f;
    field_0x60 = 0;
    mLimitWidth = 0.0f;
    mLimitCenter = 0.0f;
}

/**
 * @brief Places the arrow and the dots on the lane and submits them for drawing
 * @details The dots start at the player and lie 6 units apart. The arrow
 * does not turn with the aim.
 */
void RPBowThrowLine::Draw(nw4r::math::MTX34* /* pViewMtx */) {
    if (mIsVisible == 0) return;

    f32 cosAngle = std::cos(mAngle);
    f32 nCosAngle = -cosAngle;
    f32 sinAngle = std::sin(mAngle);

    // Axes of the dots. The throw goes toward -Z
    nw4r::math::VEC3 dir(sinAngle, 0.0f, nCosAngle);
    nw4r::math::VEC3 down(0.0f, -1.0f, 0.0f);
    nw4r::math::VEC3 side;
    nw4r::math::VEC3Cross(&side, &dir, &down);

    // Everything is a little above the lane
    nw4r::math::VEC3 startPos(mStartX, 0.0f, 20.0f);

    nw4r::math::MTX34 arrowMtx(
        1.0f, 0.0f, 0.0f, startPos.x,
        0.0f, 1.0f, 0.0f, startPos.y + 0.03f,
        0.0f, 0.0f, 1.0f, startPos.z
    );

    if (nw4r::g3d::ScnObj* pArrowObj =
            (&mpTurnArrow)[mActiveModelIndex]->GetScnObj()) {
        pArrowObj->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &arrowMtx);
    }

    (&mpTurnArrow)[mActiveModelIndex]->UpdateFrame();
    (&mpTurnArrow)[mActiveModelIndex]->Calc();
    (&mpTurnArrow)[mActiveModelIndex]->Entry();

    nw4r::math::MTX34 dotMtx(
        side.x, down.x, dir.x, 0.0f,
        side.y, down.y, dir.y, 0.0f,
        side.z, down.z, dir.z, 0.0f
    );

    for (int i = 0; i < 16; i++) {
        nw4r::math::VEC3 dotPos =
            startPos + ((dir * 6.0f) * static_cast<f32>(i));

        // Leave out the dots beside the lane
        f32 width = mLimitWidth;
        f32 diffX = dotPos.x - mLimitCenter;

        if (diffX < -width || diffX > width) {
            if (dotPos.z < -6.0f) {
                continue;
            }
        }

        dotMtx._03 = dotPos.x;
        dotMtx._13 = dotPos.y + 0.03f;
        dotMtx._23 = dotPos.z;

        if (nw4r::g3d::ScnObj* pDotObj = mpDotModels[i]->GetScnObj()) {
            pDotObj->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &dotMtx);
        }

        mpDotModels[i]->UpdateFrame();
        mpDotModels[i]->Calc();
        mpDotModels[i]->Entry();
    }
}

void RPBowThrowLine::Update() {
    ;
}
