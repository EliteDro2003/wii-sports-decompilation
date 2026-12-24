#include <Pack/RPSports/RPBowScene/RPBowNPCBall.h>
#include <Pack/RPUtility/RPUtlRandom.h>

// Functions of RPUtility
extern "C" {
// Tests whether a sphere is in view
int RPUtlDrawIsInView(nw4r::math::MTX34* pViewMtx, float radius, void* pPos);
// Gets and sets a color of a material
GXColor RPUtlDrawGetMatColor(RPGrpModel* pModel, int arg1, int arg2);
void RPUtlDrawSetMatColor(RPGrpModel* pModel, int arg1, int arg2,
                          GXColor* pColor);
}

BallReturnRackConstants gBallReturnRackConstants;

RPBowNPCBall::~RPBowNPCBall() {}

/**
 * @brief Sets the index of the ball return, and the constants of all four
 *
 * @param index Index of the ball return
 */
void RPBowNPCBall::initBallReturnRack(s32 index) {
    mRackIndex = index;

    gBallReturnRackConstants.mPositionOffsets[0] =
        nw4r::math::VEC3(-25.0f, 3.5f, 33.3f);
    gBallReturnRackConstants.mPositionOffsets[1] =
        nw4r::math::VEC3(8.8f, 3.5f, 33.3f);
    gBallReturnRackConstants.mPositionOffsets[2] =
        nw4r::math::VEC3(-58.5f, 3.5f, 33.3f);
    gBallReturnRackConstants.mPositionOffsets[3] =
        nw4r::math::VEC3(42.4f, 3.5f, 33.3f);

    gBallReturnRackConstants.mEndZ = 11.700001f;
    gBallReturnRackConstants.mBallRadius = 1.075f;
    gBallReturnRackConstants.mAcceleration = 0.0012f;
}

/**
 * @brief Sets the models of a ball
 *
 * @param index Ball index
 * @param pRealModel Model of the ball
 * @param pReflectionModel Model of its reflection in the floor
 * @param color Kind of ball, 0 to 3
 */
void RPBowNPCBall::initBall(s32 index, RPGrpModel* pRealModel,
                            RPGrpModel* pReflectionModel, s32 color) {
    mModels[index].pRealModel = pRealModel;
    mModels[index].pReflectionModel = pReflectionModel;

    mColors[index] = color;
}

/**
 * @brief Puts all balls on the return, in a row that ends one ball before the
 * end
 */
void RPBowNPCBall::Reset() {
    BallReturnBall* pBall;
    BallReturnRackConstants* pConstants = &gBallReturnRackConstants;

    pBall = mBalls;
    for (int i = 0; i < BALL_NUM; i++, pBall++) {
        memset(pBall, 0, sizeof(BallReturnBall));

        pBall->mIsOnRack = true;

        pBall->mPos.z =
            pConstants->mEndZ -
            (2.0f * ((float)(i + 1) * pConstants->mBallRadius));
    }
}

/**
 * @brief Chooses a ball for a player and claims it
 *
 * It is one of the three balls nearest to the end, at random. If that one is
 * not free, it is the free ball nearest to the end.
 *
 * @return Ball index, or -1 if no ball is free
 */
int RPBowNPCBall::selectBallForNPC() {
    int indices[BALL_NUM];
    indices[0] = 0;
    indices[1] = 1;
    indices[2] = 2;
    indices[3] = 3;

    // Sort the balls by Z, the nearest to the end first
    for (int i = 0; i < BALL_NUM - 1; i++) {
        for (int j = i + 1; j < BALL_NUM; j++) {
            if (mBalls[indices[i]].mPos.z < mBalls[indices[j]].mPos.z) {
                int temp = indices[i];
                indices[i] = indices[j];
                indices[j] = temp;
            }
        }
    }

    u32 randVal = (u32)(RPUtlRandom::getF32() * 3.0f);
    int result = indices[randVal];

    if (mBalls[result].mClaimedByNPC != 0 || mBalls[result].mIsOnRack == 0) {
        result = -1;
    }

    int* pIndex = indices;
    int i = 0;

    while (i < BALL_NUM && result == -1) {
        if (mBalls[*pIndex].mClaimedByNPC == 0 &&
            mBalls[*pIndex].mIsOnRack != 0) {
            result = indices[i];
            break;
        }
        pIndex++;
        i++;
    }

    if (result != -1) {
        mBalls[result].mClaimedByNPC = 1;
        return result;
    }
    return -1;
}

/**
 * @brief Takes a ball off the return, because a player picks it up
 *
 * @param index Ball index
 */
void RPBowNPCBall::removeBallFromRack(s32 index) {
    mBalls[index].mIsOnRack = 0;
}

/**
 * @brief Tests whether a ball is on the return
 *
 * @param index Ball index
 */
bool RPBowNPCBall::isBallOnRack(s32 index) {
    return mBalls[index].mIsOnRack;
}

/**
 * @brief Puts a ball back at the start of the return, free for all players
 *
 * @param index Ball index
 */
void RPBowNPCBall::spawnBallOnRack(s32 index) {
    mBalls[index].mPos.z = 0.0f;
    mBalls[index].mClaimedByNPC = 0;
    mBalls[index].mIsOnRack = 1;
    mBalls[index].mAngle = 0.0f;
}

/**
 * @brief Frees a ball that a player has claimed
 *
 * @param index Ball index
 */
void RPBowNPCBall::releaseBallFromNPC(s32 index) {
    mBalls[index].mClaimedByNPC = 0;
}

/**
 * @brief Gets the kind of a ball
 *
 * @param index Ball index
 * @return Kind as in RPBowBallModel::models, 0 to 3
 */
s32 RPBowNPCBall::getBallColor(s32 index) {
    return mColors[index];
}

// MATCH: __fabs returns a double, and this rounds it to a float once
static inline f32 AbsF(f32 x) {
    return __fabs(x);
}

/**
 * @brief Moves the balls on the rack, then draws the ones in view
 *
 * @param pViewMtx Really an RPUtlLytClipper, for the test whether a ball is in
 * view
 */
void RPBowNPCBall::Draw(nw4r::math::MTX34* pViewMtx) {
    BallReturnRackConstants* pConstants = &gBallReturnRackConstants;

    // Push balls that overlap apart: the one behind goes back by the overlap
    // and stops
    for (int i = 0; i < BALL_NUM; i++) {
        mBalls[i].mPushZ = 0.0f;
    }

    for (int i = 0; i < BALL_NUM - 1; i++) {
        if (!mBalls[i].mIsOnRack) continue;

        for (int j = i + 1; j < BALL_NUM; j++) {
            if (!mBalls[j].mIsOnRack) continue;

            f32 distDiff = AbsF(mBalls[i].mPos.z - mBalls[j].mPos.z);
            if (distDiff < pConstants->mBallRadius * 2.0f) {
                f32 overlap = (pConstants->mBallRadius * 2.0f) - distDiff;
                if (mBalls[i].mPos.z < mBalls[j].mPos.z) {
                    mBalls[i].mPushZ += -overlap;
                    mBalls[i].mSpeed = 0.0f;
                } else {
                    mBalls[j].mPushZ += -overlap;
                    mBalls[j].mSpeed = 0.0f;
                }
            }
        }
    }

    // Move and draw the balls
    for (int i = 0; i < BALL_NUM; i++) {
        BallReturnBall* pBall = &mBalls[i];
        if (!pBall->mIsOnRack) continue;

        f32 oldZ = pBall->mPos.z;
        pBall->mSpeed += pConstants->mAcceleration;
        pBall->mPos.z += pBall->mSpeed + pBall->mPushZ;

        if (pBall->mPos.z > pConstants->mEndZ) {
            pBall->mPos.z = pConstants->mEndZ;
            pBall->mSpeed = 0.0f;
        }

        // Roll: a whole turn for each circumference
        f32 circumference = 6.28318f * pConstants->mBallRadius;
        f32 diff = pBall->mPos.z - oldZ;
        f32 turns = diff / circumference;

        pBall->mAngle += 6.28318f * turns;

        nw4r::math::VEC3 worldPos =
            pBall->mPos + pConstants->mPositionOffsets[mRackIndex];

        nw4r::math::MTX34 ballMtx, rotMtx;
        MTX34Identity(&ballMtx);
        MTX34Trans(&ballMtx, &worldPos, &ballMtx);

        // 256 / 6.28318, from radians to the angle unit of the function
        nw4r::math::MTX34RotXYZFIdx(&rotMtx, 40.743664f * pBall->mAngle, 0.0f,
                                    0.0f);
        PSMTXConcat(ballMtx, rotMtx, ballMtx);

        nw4r::g3d::ScnObj* pRealScnObj = mModels[i].pRealModel->GetScnObj();
        if (pRealScnObj != NULL) {
            pRealScnObj->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &ballMtx);
        }

        mModels[i].pRealModel->UpdateFrame();
        mModels[i].pRealModel->Calc();

        // Draw the ball opaque
        if (RPUtlDrawIsInView(pViewMtx, pConstants->mBallRadius,
                              &worldPos) != 0) {
            GXColor temp = RPUtlDrawGetMatColor(mModels[i].pRealModel, 0, 0);
            temp.a = 255;
            GXColor color = temp;

            RPUtlDrawSetMatColor(mModels[i].pRealModel, 0, 0, &color);
            mModels[i].pRealModel->Entry();
        }

        // Draw the reflection, mirrored at the floor
        nw4r::math::MTX34 reflectionMtx = ballMtx;
        reflectionMtx.m[1][0] *= -1.0f;
        reflectionMtx.m[1][1] *= -1.0f;
        reflectionMtx.m[1][2] *= -1.0f;
        reflectionMtx.m[1][3] *= -1.0f;

        nw4r::g3d::ScnObj* pReflScnObj =
            mModels[i].pReflectionModel->GetScnObj();
        if (pReflScnObj != NULL) {
            pReflScnObj->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &reflectionMtx);
        }

        mModels[i].pReflectionModel->UpdateFrame();
        mModels[i].pReflectionModel->Calc();

        nw4r::math::VEC3 reflPosFinal(reflectionMtx.m[0][3],
                                      reflectionMtx.m[1][3],
                                      reflectionMtx.m[2][3]);

        if (RPUtlDrawIsInView(pViewMtx, pConstants->mBallRadius,
                              &reflPosFinal) !=
            0) {
            mModels[i].pReflectionModel->Entry();
        }
    }
}

/**
 * @brief Does nothing. Draw moves the balls.
 */
void RPBowNPCBall::Update() {
    ;
}
