#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMittPattern.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlDohMath.h>
#include <Pack/RPUtility/RPUtlRandom.h>
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

#include <nw4r/math.h>

//! Point that divides the area of the mitts, each axis is -1 to 1
static const nw4r::math::_VEC2 sCenter = {0.0f, 0.5f};

const s16 RPBoxMittPattern::sHitScore = 1;
const s16 RPBoxMittPattern::sMissScore = 1;
const s16 RPBoxMittPattern::sBadScore = 1;

//! Place of a mitt that is not used: X (above 0 on its own side) and Y. The
//! last two are never read.
static const f32 sBasePos[4] = {-0.1f, -0.5f, 0.0f, 0.0f};

/**
 * @brief Gets a random sign
 */
static f32 GetRandomSign() {
    f32 value = 2.0f * (RPUtlRandom::getF32() - 0.5f);
    return value > 0.0f ? 1.0f : -1.0f;
}

/**
 * @brief Gets a random number from 0 to a limit
 */
static inline f32 RandF(f32 max) { return max * RPUtlRandom::getF32(); }

/**
 * @brief Picks the places and times of the mitts
 *
 * @param kind How the mitts are placed, 0 to 6. The game never uses 6.
 * - 0: one mitt, high and toward the other side of the trainer
 * - 1: one mitt, high on its own side or low toward the other side
 * - 2: one mitt, low on its own side
 * - 3, 4: two mitts at the same side or in the middle, low or high
 * - 5, 6: two mitts at the same side, low or high
 * @param slideX Picks how far the mitts are apart, 0 for not at all, 1 or 2
 * @param slideY 0 for the same height, 1 or 2 (the same) for a small difference
 * @param[out] pX X of both mitts, not set for a mitt that kinds 0 to 2 leave
 * out
 * @param[out] pY Y of both mitts, like pX
 * @param[out] pTimes Time of both mitts, negative for one that is not used
 */
void RPBoxMittPattern::MakePlaces(int kind, int slideX, int slideY, f32* pX,
                                  f32* pY, f32* pTimes) {
    // The mitt that is always used, and the other one
    int side = RPUtlRandom::getF32() < 0.5f;
    int other = !side;

    // A random place in each part of the area
    f32 right = sCenter.x + RandF(1.0f - sCenter.x);
    f32 left = sCenter.x - RandF(sCenter.x - -1.0f);
    f32 top = sCenter.y + RandF(1.0f - sCenter.y);
    f32 bottom = sCenter.y - RandF(sCenter.y - -1.0f);

    // Distances between the mitts
    f32 dx = 0.0f;
    f32 dy = 0.0f;

    switch (slideX) {
    case 0: {
        break;
    }
    case 1: {
        dx = RPUtlRandom::getF32() < 0.5f ? -0.6f : -0.2f;
        break;
    }
    case 2: {
        dx = RPUtlRandom::getF32() < 0.5f ? 0.2f : -0.2f;
        break;
    }
    }

    switch (slideY) {
    case 0: {
        break;
    }
    case 1: {
        dy = RPUtlRandom::getF32() < 0.5f ? 0.2f : 0.2f;
        break;
    }
    case 2: {
        dy = RPUtlRandom::getF32() < 0.5f ? 0.2f : 0.2f;
        break;
    }
    }

    dy *= 2.0f * (RPUtlRandom::getF32() - 0.5f);

    // For kinds 3 and 4: in the middle, at the right or at the left
    f32 midX0;
    f32 midX1;
    if (RPUtlRandom::getF32() < 0.333f) {
        midX1 = midX0 = (left + right) / 2.0f;
    } else if (RPUtlRandom::getF32() < 0.5f) {
        midX0 = right;
        midX1 = right;
    } else {
        midX0 = left;
        midX1 = left;
    }

    // For kinds 5 and 6: at the right or at the left
    f32 sideX0;
    f32 sideX1;
    if (RPUtlRandom::getF32() < 0.5f) {
        sideX0 = right;
        sideX1 = right;
    } else {
        sideX0 = left;
        sideX1 = left;
    }

    // Half of the distance for each mitt
    sideX0 += dx / 2.0f;
    sideX1 -= dx / 2.0f;
    midX0 += dx / 2.0f;
    midX1 -= dx / 2.0f;
    f32 dy0 = dy / 2.0f;
    f32 dy1 = -dy / 2.0f;

    pTimes[0] = pTimes[1] = 0.0f;

    switch (kind) {
    case 0: {
        pX[side] = gRPBoxSideSigns[side] * left;
        pY[side] = top;
        pTimes[other] = -1.0f;
        break;
    }

    case 1: {
        if (RPUtlRandom::getF32() < 0.5f) {
            pX[side] = gRPBoxSideSigns[side] * right;
            pY[side] = top;
        } else {
            pX[side] = gRPBoxSideSigns[side] * left;
            pY[side] = bottom;
        }
        pTimes[other] = -1.0f;
        break;
    }

    case 2: {
        pX[side] = gRPBoxSideSigns[side] * right;
        pY[side] = bottom;
        pTimes[other] = -1.0f;
        break;
    }

    case 3: {
        pX[0] = midX0;
        pX[1] = midX1;
        pY[side] = bottom + dy0;
        pY[other] = bottom + dy1;
        break;
    }

    case 4: {
        pX[0] = midX0;
        pX[1] = midX1;
        pY[side] = top + dy0;
        pY[other] = top + dy1;
        break;
    }

    case 5: {
        pX[0] = sideX0;
        pX[1] = sideX1;
        pY[side] = bottom + dy0;
        pY[other] = bottom + dy1;
        break;
    }

    case 6: {
        pX[0] = sideX0;
        pX[1] = sideX1;
        pY[side] = top + dy0;
        pY[other] = top + dy1;
        break;
    }
    }

    // Leave out the second mitt with a chance of 40%
    pTimes[side] = 1.0f;
    if (RPUtlRandom::getF32() < 0.4f) {
        pTimes[other] = -1.0f;
    }

    // The second mitt comes later. The offset of 2 makes the length at least
    // 1.8, so it is always 4 frames later
    if (-1.0f != pTimes[other]) {
        f32 diffX = pX[0] - (2.0f + pX[1]);
        f32 diffY = pY[0] - pY[1];
        f32 len = nw4r::math::FSqrt(diffX * diffX + diffY * diffY);
        pTimes[other] =
            pTimes[side] +
            RPBoxLerp(RPBoxGetRatio(len, 0.1f, 0.6f), 2.0f, 4.0f);
    }
}

/**
 * @brief Gets how a mitt swings from side to side
 *
 * @param[out] pSwing Direction and size of the swing
 * @param[out] pSpeed Speed of the swing, for RPBoxMitt::mPhaseSpeed
 * @param swing Index of the size, 0 to 3
 * @param speed Index of the speed, 0 to 3
 * @param sign Side where the swing starts, 1 or -1
 * @param dir Direction of the X axis, 1 or -1
 */
static inline void GetSwing(nw4r::math::VEC3* pSwing, f32* pSpeed, int swing,
                            int speed, f32 sign, f32 dir) {
    f32 speeds[4] = {0.02f, 0.02f, 0.04f, 0.06f};
    f32 sizes[4] = {0.1f, 0.5f, 0.5f, 0.5f};

    f32 size = sign * sizes[swing];
    pSwing->x = size * dir;
    pSwing->y = 0.0f;
    pSwing->z = 0.0f;
    *pSpeed = speeds[speed];
}

/**
 * @brief Picks a pattern for the level and sends the mitts to their places
 */
void RPBoxMittPattern::MakePattern() {
    f32 x[SIDE_MAX];
    f32 y[SIDE_MAX];
    f32 times[SIDE_MAX];
    nw4r::math::VEC3 swings[SIDE_MAX];
    f32 phaseSpeeds[SIDE_MAX];
    bool isUsed[SIDE_MAX];

    int kind;
    int slideX = 0;
    int slideY = 0;
    int swing = 0;
    int phaseSpeed = 0;

    for (int i = 0; i < SIDE_MAX; i++) {
        x[i] = gRPBoxSideSigns[i] * sBasePos[0];
        y[i] = sBasePos[1];
        times[i] = 0.0f;
        swings[i] = RPUtlDohMath::VEC3_ZERO;
        phaseSpeeds[i] = 0.0f;
    }

    // See MakePlaces for the kinds
    switch (mLevel) {
    case 0: {
        kind = 0;
        break;
    }

    case 1: {
        if (RPUtlRandom::getF32() < 0.5f) {
            kind = 0;
        } else {
            kind = 1;
        }
        break;
    }

    case 2: {
        if (RPUtlRandom::getF32() < 0.5f) {
            kind = 1;
        } else {
            kind = 4;
        }
        slideX = 1;
        slideY = 1;
        break;
    }

    case 3: {
        switch (static_cast<int>(4.0f * RPUtlRandom::getF32())) {
        case 0: {
            kind = 2;
            break;
        }
        case 1: {
            kind = 4;
            slideX = 2;
            slideY = 2;
            break;
        }
        case 2: {
            kind = 3;
            slideX = 1;
            slideY = 1;
            break;
        }
        case 3: {
            kind = 4;
            slideX = 1;
            slideY = 1;
            swing = 1;
            phaseSpeed = 1;
            break;
        }
        }
        break;
    }

    case 4: {
        switch (static_cast<int>(2.0f * RPUtlRandom::getF32())) {
        case 0: {
            kind = 5;
            slideY = 2;
            slideX = 2;
            break;
        }
        case 1: {
            kind = 3;
            slideY = 2;
            slideX = 2;
            swing = 3;
            phaseSpeed = RPUtlRandom::getF32() > 0.5f ? 3 : 1;
            break;
        }
        }
        break;
    }
    }

    MakePlaces(kind, slideX, slideY, x, y, times);

    isUsed[0] = !(times[0] < 0.0f);
    isUsed[1] = !(times[1] < 0.0f);

    // Both mitts swing in the same direction, at least a little
    f32 sign = GetRandomSign();
    f32 dir = -1.0f;

    for (int i = 0; i < SIDE_MAX; i++) {
        if (isUsed[i]) {
            GetSwing(&swings[i], &phaseSpeeds[i], swing, phaseSpeed, sign, dir);
        }
    }

    // Move for 20 frames from the place of the last pattern
    for (int i = 0; i < SIDE_MAX; i++) {
        RPBoxMitt& rMitt = mMitts[i];
        rMitt.mStartPos = rMitt.mPos;
        rMitt.mEndPos.x = x[i];
        rMitt.mEndPos.y = y[i];
        rMitt.mEndPos.z = 0.0f;
        rMitt.mTime = times[i];
        rMitt.mSwing = swings[i];
        rMitt.mFlags = 0;
        rMitt.mRatio = 0.0f;
        rMitt.mSpeed = 0.05f;
        rMitt.mPhase = 0.0f;
        rMitt.mPhaseSpeed = phaseSpeeds[i];
        rMitt.mStateMgr.ChangeState(RPBoxMitt::EState_Move);
        if (!isUsed[i]) {
            rMitt.mFlags |= RPBoxMitt::EFlag_Close;
        }
    }

    mWaitFrame = 0;
}

/**
 * @brief Runs the pattern and moves the mitts
 *
 * @param score Score of the player, for the level
 */
void RPBoxMittPattern::Calc(u16 score) {
    // Raise the level, by one at most. It does not fall with the score
    if (mLevel == 3 && score > 40) {
        mLevel = 4;
    }
    if (mLevel == 2 && score > 30) {
        mLevel = 3;
    }
    if (mLevel == 1 && score > 20) {
        mLevel = 2;
    }
    if (mLevel == 0 && score > 10) {
        mLevel = 1;
    }

    mStateMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());
    f32 frame = mStateMgr.GetFrame();

    switch (mStateMgr.GetState()) {
    case EState_Stop: {
        break;
    }

    case EState_Wait: {
        if (frame >= mWaitFrame) {
            mStateMgr.ChangeState(EState_Hold);
        }
        break;
    }

    case EState_Hold: {
        if (frame == 0.0f) {
            MakePattern();
        }
        // Go on when both mitts are hit or not used
        if ((mMitts[0].mFlags & RPBoxMitt::EFlag_Close) &&
            (mMitts[1].mFlags & RPBoxMitt::EFlag_Close)) {
            mStateMgr.ChangeState(EState_Wait);
        }
        break;
    }
    }

    for (int i = 0; i < SIDE_MAX; i++) {
        RPBoxMitt& rMitt = mMitts[i];
        rMitt.mStateMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());

        switch (rMitt.mStateMgr.GetState()) {
        case RPBoxMitt::EState_Hold: {
            // Hold the mitt out when its time is over
            if (rMitt.mTime > 0.0f) {
                rMitt.mTime -= RPUtlDohObjMgrBase::GetFrameStep();
                if (rMitt.mTime <= 0.0f) {
                    rMitt.mTime = 0.0f;
                    rMitt.mFlags |= RPBoxMitt::EFlag_Ready;
                }
            }

            // Swing around the place
            f32 swing = nw4r::math::SinRad(NW4R_MATH_PI * rMitt.mPhase);
            rMitt.mPos.x = rMitt.mSwing.x * swing + rMitt.mEndPos.x;
            rMitt.mPos.y = rMitt.mSwing.y * swing + rMitt.mEndPos.y;
            rMitt.mPos.z = rMitt.mSwing.z * swing + rMitt.mEndPos.z;

            f32 phase = rMitt.mPhase + rMitt.mPhaseSpeed;
            while (phase > 1.0f) {
                phase -= 2.0f;
            }
            while (phase < -1.0f) {
                phase += 2.0f;
            }
            rMitt.mPhase = phase;
            break;
        }

        case RPBoxMitt::EState_Move: {
            if (!(rMitt.mFlags & RPBoxMitt::EFlag_Arrive)) {
                rMitt.mRatio +=
                    rMitt.mSpeed * RPUtlDohObjMgrBase::GetFrameStep();
                if (rMitt.mRatio >= 1.0f) {
                    rMitt.mRatio = 1.0f;
                    rMitt.mFlags |= RPBoxMitt::EFlag_Arrive;
                    rMitt.mStateMgr.ChangeState(RPBoxMitt::EState_Hold);
                }
            }
            RPBoxVec3Lerp(&rMitt.mPos, rMitt.mRatio, rMitt.mStartPos,
                          rMitt.mEndPos);
            break;
        }
        }

        rMitt.mFlags &= ~RPBoxMitt::EFlag_Hit;
    }
}

/**
 * @brief Goes back to the first level, with both mitts in the middle
 */
void RPBoxMittPattern::Reset() {
    mStateMgr.Reset(EState_Stop);
    mWaitFrame = 0;

    for (int i = 0; i < SIDE_MAX; i++) {
        RPBoxMitt& rMitt = mMitts[i];
        rMitt.mStateMgr.Reset(RPBoxMitt::EState_Hold);
        rMitt.mFlags = 0;
        rMitt.mPos = rMitt.mStartPos = rMitt.mEndPos = rMitt.mSwing =
            RPUtlDohMath::VEC3_ZERO;
        rMitt.mSpeed = 0.0f;
        rMitt.mTime = 0.0f;
        rMitt.mRatio = 0.0f;
        rMitt.mPhaseSpeed = 0.0f;
        rMitt.mPhase = 0.0f;
    }

    mLevel = 0;
    mFlags = 0;
}

RPBoxMittPattern::RPBoxMittPattern() {}
