#include <Pack/RPSports/RPBoxScene/RPBoxPosition.h>

#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMain.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPSports/RPBoxScene/RPBoxWeave.h>
#include <Pack/RPUtility/RPUtlDohMath.h>

//! Side of the center where each boxer stands, on the Z axis of the pair
static s8 sSides[RPBoxPosition::BOXER_MAX] = {1, -1};

/**
 * @brief Gets the frames since the state of the main class started
 */
static inline int GetStateFrame() {
    return RPBoxScene::GetInstance()->GetMain()->mState.GetFrame();
}

void RPBoxPosition::Stub_802E7B88() {}

void RPBoxPosition::Stub_802E7B8C() {}

void RPBoxPosition::Stub_802E7B90() {}

/**
 * @brief Places the boxers in the first frame of a training
 */
void RPBoxPosition::SetTraining() {
    if (GetStateFrame() == 0) {
        switch (RPBoxScene::GetInstance()->GetMain()->GetMode()) {
        case RPBoxMain::EMode_Mitt: {
            mBoxers[0].place = mTrainingPlaces[0][0];
            mBoxers[1].place = mTrainingPlaces[1][0];
            break;
        }
        case RPBoxMain::EMode_Ball: {
            mBoxers[0].place = mTrainingPlaces[0][1];
            mBoxers[1].place = mTrainingPlaces[1][1];
            break;
        }
        case RPBoxMain::EMode_Sandbag: {
            mBoxers[0].place = mTrainingPlaces[0][2];
            mBoxers[1].place = mTrainingPlaces[1][2];
            break;
        }
        }

        ClearRatio();
        mFlags |= EFlag_Set;
    }
}

/**
 * @brief Turns the pair by the lean of the boxers and moves its center by their
 * push
 */
void RPBoxPosition::CalcMove() {
    f32 step = RPUtlDohObjMgrBase::GetFrameStep();
    f32 lean = 0.0f;
    f32 push = 0.0f;
    f32 condition = 1.0f;

    for (int i = 0; i < BOXER_MAX; i++) {
        lean += sSides[i] * mBoxers[i].pBoxer->mpWeave->GetLean().x;
        push += sSides[i] * mBoxers[i].pBoxer->GetPush();
        condition *= mBoxers[i].pBoxer->GetMoveRate();
    }

    // MATCH: The second read leaves no load, but it decides the order and the
    // registers
    f32 rate = 0.1f * RPUtlDohObjMgrBase::GetFrameStep();
    mCondition = RPBoxLerp(rate, mCondition, condition);

    f32 angleRate = mAngleRatio * mAngleRate;
    mState.angle = RPBoxLerp(angleRate * mCondition, mState.angle,
                             lean * mLeanAngle);

    // Move toward the boxer that is pushed back, twice as fast at the edge as
    // in the middle
    f32 dist = nw4r::math::VEC3Len(&mState.pos) / mRadius;
    if (dist > 1.0f) {
        dist = 1.0f;
    }

    f32 distRate = RPBoxLerp(dist, 0.5f, 1.0f);
    f32 speed = mMoveSpeed * (distRate * push);
    f32 moveRate = mCondition * mMoveRate;
    mSpeed = RPBoxLerp(moveRate, mSpeed, speed);

    f32 move = mMoveRatio * (step * mSpeed);
    mState.pos.x += mDir.x * move;
    mState.pos.y += mDir.y * move;
    mState.pos.z += mDir.z * move;

    // Stay inside of the circle
    f32 length = nw4r::math::VEC3Len(&mState.pos);
    if (length >= mRadius) {
        nw4r::math::VEC3Scale(&mState.pos, &mState.pos, mRadius / length);
    }

    mState.dist = RPBoxLerp(mDistRatio, mState.dist, mFightState.dist);
}

/**
 * @brief Remembers who won, for Calc
 * @details Like all Set functions of this class, it only works in the first
 * frame of a state of RPBoxMain.
 *
 * @param winner Boxer that won, or -1 for a draw
 */
void RPBoxPosition::SetResult(s8 winner) {
    if (GetStateFrame() == 0) {
        ClearRatio();
        mFlags |= EFlag_Set;

        if (winner != -1) {
            mBoxers[winner].isWin = true;
            mBoxers[1 - winner].isWin = false;
        } else {
            mBoxers[0].isWin = mBoxers[1].isWin = false;
        }

        mFlags |= EFlag_Set;
    }
}

void RPBoxPosition::SetJudge() {
    if (GetStateFrame() == 0) {
        SetState(mEndState);
        mFlags |= EFlag_Set;
    }
}

void RPBoxPosition::SetRoundStart() {
    if (GetStateFrame() == 0) {
        SetState(mIntroState);
        mFlags |= EFlag_Set;
    }
}

void RPBoxPosition::Stub_802E8098() {}

/**
 * @brief Moves the pair during the fight, with a smooth start
 */
void RPBoxPosition::CalcFight() {
    mAngleRatio += mAngleRatioStep;
    if (mAngleRatio >= 1.0f) {
        mAngleRatio = 1.0f;
    }

    mMoveRatio += mMoveRatioStep;
    if (mMoveRatio >= 1.0f) {
        mMoveRatio = 1.0f;
    }

    mDistRatio += mDistRatioStep;
    if (mDistRatio >= 1.0f) {
        mDistRatio = 1.0f;
    }

    CalcMove();
}

/**
 * @brief Lets the boxers walk to the center after a while
 */
void RPBoxPosition::CalcIntro() {
    int frame = GetStateFrame();

    if (frame < mIntroWait) {
        // Not used
        f32 ratio = RPBoxGetRatio(frame, 0.0f, mIntroWait);
    } else if (frame <= mIntroWait + mIntroWalk) {
        f32 ratio = RPBoxGetRatio(frame, mIntroWait, mIntroWait + mIntroWalk);

        if (frame == mIntroWait) {
            mFlags |= EFlag_IntroStart;
        }
        if (ratio >= 0.9f) {
            mFlags |= EFlag_IntroLate;
        }

        f32 dist = RPBoxLerp(ratio, mIntroState.dist, mFightState.dist);
        mAngleRatio = ratio * ratio;
        mState.dist = dist;
    } else {
        mFlags |= EFlag_IntroEnd;
    }

    CalcMove();
}

void RPBoxPosition::SetIntro() {
    if (GetStateFrame() == 0) {
        SetState(mIntroState);
        mFlags |= EFlag_Set;
    }
}

/**
 * @brief Makes the matrix of each boxer from its place, and keeps the flags for
 * the readers
 */
void RPBoxPosition::Calc() {
    RPBoxMain* pMain = RPBoxScene::GetInstance()->GetMain();

    switch (pMain->GetMode()) {
    case RPBoxMain::EMode_Single:
    case RPBoxMain::EMode_Versus:
    case RPBoxMain::EMode_Demo: {
        BOOL isPair = TRUE;

        // The winner and the loser of the match have their own places
        if (pMain->mState.GetState() == RPBoxMain::EMatchState_Result) {
            if (mBoxers[0].isWin || mBoxers[1].isWin) {
                for (int i = 0; i < BOXER_MAX; i++) {
                    f32 side = i == 0 ? -1.0f : 1.0f;
                    nw4r::math::MTX34 rot;
                    nw4r::math::MTX34 trans;

                    if (mBoxers[i].isWin) {
                        PSMTXRotRad(rot, 'y',
                                    NW4R_MATH_DEG_TO_RAD(
                                        180.0f * mWinPlace.angle +
                                        (i == 1 ? 180.0f : 0.0f)));
                        PSMTXTrans(trans, mWinPlace.pos.x, mWinPlace.pos.y,
                                   side * mWinPlace.pos.z);
                    } else {
                        PSMTXRotRad(rot, 'y',
                                    NW4R_MATH_DEG_TO_RAD(
                                        180.0f * -mLosePlace.angle +
                                        180.0f * (i == 0 ? 0.0f : 1.0f)));
                        PSMTXTrans(trans, mLosePlace.pos.x * side,
                                   mLosePlace.pos.y, mLosePlace.pos.z * side);
                    }

                    PSMTXConcat(trans, rot, mBoxers[i].mtx);
                }
                isPair = FALSE;
            } else {
                isPair = TRUE;
                SetState(mEndState);
            }
        }

        // Else the boxers face each other as a pair
        if (isPair) {
            nw4r::math::MTX34 rot;
            PSMTXRotRad(rot, 'y', NW4R_MATH_DEG_TO_RAD(180.0f * mState.angle));
            PSMTXMultVec(rot, RPUtlDohMath::AXIS_ZP, mDir);

            for (int i = 0; i < BOXER_MAX; i++) {
                nw4r::math::MTX34 mtx;

                PSMTXTrans(mBoxers[i].mtx, 0.0f, 0.0f,
                           sSides[i] * mState.dist);
                PSMTXRotRad(mtx, 'y',
                            NW4R_MATH_DEG_TO_RAD(180.0f * mState.angles[i]));
                nw4r::math::MTX34Mult(&mBoxers[i].mtx, &mBoxers[i].mtx, &mtx);
                nw4r::math::MTX34Mult(&mBoxers[i].mtx, &rot, &mBoxers[i].mtx);
                PSMTXTrans(mtx, mState.pos.x, mState.pos.y, mState.pos.z);
                nw4r::math::MTX34Mult(&mBoxers[i].mtx, &mtx, &mBoxers[i].mtx);
            }
        }
        break;
    }

    case RPBoxMain::EMode_Mitt:
    case RPBoxMain::EMode_Ball:
    case RPBoxMain::EMode_Sandbag: {
        // Fixed places
        for (int i = 0; i < BOXER_MAX; i++) {
            nw4r::math::MTX34 rot;
            nw4r::math::MTX34 trans;

            PSMTXRotRad(rot, 'y',
                        NW4R_MATH_DEG_TO_RAD(180.0f * mBoxers[i].place.angle));
            PSMTXTrans(trans, mBoxers[i].place.pos.x, mBoxers[i].place.pos.y,
                       mBoxers[i].place.pos.z);
            PSMTXConcat(trans, rot, mBoxers[i].mtx);
        }
        break;
    }
    }

    mLastFlags = mFlags;
    mFlags = 0;
}

/**
 * @brief Puts the pair to its place for the fight
 */
void RPBoxPosition::Reset() {
    mFlags = mLastFlags = 0;

    for (int i = 0; i < BOXER_MAX; i++) {
        mBoxers[i].pBoxer =
            RPBoxScene::GetInstance()->GetObjManager()->GetBoxer(i);
        PSMTXIdentity(mBoxers[i].mtx);
        mBoxers[i].place = mTrainingPlaces[0][0];
        mBoxers[i].isWin = false;
    }

    mSpeed = 0.0f;
    mDir = RPUtlDohMath::AXIS_ZP;
    ClearRatio();
    mCondition = 1.0f;
    mState = mFightState;
}

RPBoxPosition::~RPBoxPosition() {}

/**
 * @brief Sets the tables and the speeds
 */
RPBoxPosition::RPBoxPosition() {
    mLeanAngle = -0.5f;
    mAngleRate = 0.005f;
    mMoveSpeed = -0.1f;
    mMoveRate = 0.1f;
    mRadius = 16.0f;
    mAngleRatioStep = 0.01f;
    mMoveRatioStep = 0.01f;
    mDistRatioStep = 0.01f;

    State fight = {
        (nw4r::math::_VEC3){0.0f, 0.0f, 0.0f}, 10.0f, 0.0f, {1.0f, 0.0f}};
    mFightState = fight;
    State intro = {
        (nw4r::math::_VEC3){0.0f, 0.0f, 0.0f}, 32.0f, -0.25f, {1.0f, 0.0f}};
    mIntroState = intro;
    State end = {(nw4r::math::_VEC3){0.0f, 0.0f, -6.0f},
                 10.0f,
                 -0.5f,
                 {0.6f, 0.4f}};
    mEndState = end;

    Place win = {{0.0f, 0.0f, -4.0f}, 0.0f};
    mWinPlace = win;
    Place lose = {{19.0f, 0.0f, -19.0f}, -0.9f};
    mLosePlace = lose;

    Place mitt0 = {{75.0f, 4.0f, -45.0f}, 1.0f};
    mTrainingPlaces[0][0] = mitt0;
    Place mitt1 = {{75.0f, 4.0f, -65.0f}, 0.0f};
    mTrainingPlaces[1][0] = mitt1;
    Place ball0 = {{-85.0f, 0.0f, -30.0f}, 1.0f};
    mTrainingPlaces[0][1] = ball0;
    Place ball1 = {{-85.0f, 0.0f, -70.0f}, 0.0f};
    mTrainingPlaces[1][1] = ball1;
    Place sandbag0 = {{0.0f, 0.0f, 0.0f}, 1.0f};
    mTrainingPlaces[0][2] = sandbag0;
    Place sandbag1 = {{-16.0f, 0.0f, -45.0f}, 0.13f};
    mTrainingPlaces[1][2] = sandbag1;

    mIntroWait = 250;
    mIntroWalk = 60;
}
