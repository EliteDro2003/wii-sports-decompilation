#include <Pack/RPSports/RPBowScene/RPBowNPCMove.h>

//! Seats of the three players of each lane
nw4r::math::VEC3 gBowNpcSeatPos[6][3] = {
    {
        nw4r::math::VEC3(-11.8f, 0.0f, 53.0f),
        nw4r::math::VEC3(-15.0f, -1.0f, 63.0f),
        nw4r::math::VEC3(-19.0f, -1.0f, 72.0f),
    },
    {
        nw4r::math::VEC3(22.0f, 0.0f, 53.0f),
        nw4r::math::VEC3(19.0f, -1.0f, 63.0f),
        nw4r::math::VEC3(16.0f, -1.0f, 72.0f),
    },
    {
        nw4r::math::VEC3(-38.0f, 0.0f, 53.0f),
        nw4r::math::VEC3(-35.0f, -1.0f, 63.0f),
        nw4r::math::VEC3(-31.0f, -1.0f, 72.0f),
    },
    {
        nw4r::math::VEC3(29.0f, 0.0f, 53.0f),
        nw4r::math::VEC3(32.0f, -1.0f, 63.0f),
        nw4r::math::VEC3(36.0f, -1.0f, 72.0f),
    },
    {
        nw4r::math::VEC3(-45.3f, 0.0f, 53.0f),
        nw4r::math::VEC3(-48.0f, -1.0f, 63.0f),
        nw4r::math::VEC3(-52.0f, -1.0f, 72.0f),
    },
    {
        nw4r::math::VEC3(55.7f, 0.0f, 53.0f),
        nw4r::math::VEC3(52.0f, -1.0f, 63.0f),
        nw4r::math::VEC3(49.0f, -1.0f, 72.0f),
    },
};

//! Place at the ball return where the players of each lane take a ball
nw4r::math::VEC3 gBowNpcBallReturnPos[6] = {
    nw4r::math::VEC3(-21.0f, 0.0f, 40.0f),
    nw4r::math::VEC3(12.0f, 0.0f, 40.0f),
    nw4r::math::VEC3(-29.0f, 0.0f, 40.0f),
    nw4r::math::VEC3(38.0f, 0.0f, 40.0f),
    nw4r::math::VEC3(-55.0f, 0.0f, 40.0f),
    nw4r::math::VEC3(47.0f, 0.0f, 40.0f),
};

//! X of each lane (about the same as in RPBowLaneManager)
static const f32 LANE_X[6] = {-16.0f, 17.23f,  -33.6f,
                              33.7f,  -49.89f, 51.29f};

//! Frame of CalcWalkOutPos from which the player holds the ball, for each lane.
//! The player stands at the ball return from frame 120 to 140.
f32 gBowNpcTakeBallFrame[6] = {125.0f, 124.0f, 130.0f, 131.0f, 131.0f, 131.0f};

/**
 * @brief Gets the player's seat, relative to the lane
 */
inline nw4r::math::VEC3 RPBowNPCMove::getSeatPos() const {
    return gBowNpcSeatPos[laneIdx][npcIdx] -
           nw4r::math::VEC3(LANE_X[laneIdx], 0.0f, 0.0f);
}

/**
 * @brief Gets the place at the ball return, relative to the lane
 */
inline nw4r::math::VEC3 RPBowNPCMove::getBallReturnPos() const {
    return gBowNpcBallReturnPos[laneIdx] -
           nw4r::math::VEC3(LANE_X[laneIdx], 0.0f, 0.0f);
}

/**
 * @brief Gets the center of the three seats of the lane, in the scene
 */
nw4r::math::VEC3 RPBowNPCMove::calculateLaneSeatCenter() const {
    return (gBowNpcSeatPos[laneIdx][0] + gBowNpcSeatPos[laneIdx][1] +
            gBowNpcSeatPos[laneIdx][2]) / 3.0f;
}

/**
 * @brief Sets the lane and the player
 */
void RPBowNPCMove::initNpcMovementState(int laneIdx, int npcIdx) {
    this->laneIdx = laneIdx;
    this->npcIdx = npcIdx;
}

/**
 * @brief Gets the position on the way to the first throw: from the seat to the
 * ball return (frames 0 to 120), and after a stop to the approach area (frames
 * 140 to 270)
 *
 * @param frame Frames since the player got up
 * @param ballZ Z of the ball to take. If it is not positive, the player goes to
 * the usual place.
 * @param[out] pIsHoldingBall Whether the player has taken the ball
 * @param[out] pRatio Goes from 0 to 1 in the 30 frames after the player has
 * reached the ball return (may be NULL)
 * @return Position in the scene
 */
nw4r::math::VEC3 RPBowNPCMove::CalcWalkOutPos(f32 frame, f32 ballZ,
                                              bool* pIsHoldingBall,
                                              f32* pRatio) {
    nw4r::math::VEC3 seat = getSeatPos();
    nw4r::math::VEC3 spot = getBallReturnPos();
    nw4r::math::VEC3 target(0.0f, 0.0f, 24.0f);
    nw4r::math::VEC3 pos;

    isMovementComplete = false;

    if (ballZ > 0.0f) {
        spot.z = ballZ;
    }

    if (frame < 120.0f) {
        f32 t = frame / 120.0f;
        pos = seat + (spot - seat) * t;
    } else if (frame < 140.0f) {
        pos = spot;
    } else if (frame < 270.0f) {
        f32 t = (frame - 140.0f) / 130.0f;
        pos = (target - spot) * t + spot;
    } else {
        pos = target;
        isMovementComplete = true;
    }

    if (frame < gBowNpcTakeBallFrame[laneIdx]) {
        *pIsHoldingBall = false;
    } else {
        *pIsHoldingBall = true;
    }

    if (pRatio != NULL) {
        *pRatio = (frame - 120.0f) / 30.0f;
        if (*pRatio < 0.0f) {
            *pRatio = 0.0f;
        }
        if (*pRatio > 1.0f) {
            *pRatio = 1.0f;
        }
    }

    pos.x += LANE_X[laneIdx];
    return pos;
}

/**
 * @brief Gets the position on the way to the second throw: from returnStartPos
 * to the ball return (frames 0 to 120), and after a stop to the approach area
 * (frames 130 to 250)
 *
 * @param frame Frames since the player started to walk
 * @param ballZ Z of the ball to take. If it is not positive, the player goes to
 * the usual place.
 * @param[out] pIsHoldingBall Whether the player has taken the ball, from frame
 * 130 on
 * @return Position in the scene
 */
nw4r::math::VEC3 RPBowNPCMove::CalcWalkPos(f32 frame, f32 ballZ,
                                           bool* pIsHoldingBall) {
    nw4r::math::VEC3 start = returnStartPos;
    nw4r::math::VEC3 spot = getBallReturnPos();
    nw4r::math::VEC3 target(0.0f, 0.0f, 24.0f);
    nw4r::math::VEC3 pos;

    isMovementComplete = false;

    if (ballZ > 0.0f) {
        spot.z = ballZ;
    }

    if (frame < 120.0f) {
        f32 t = frame / 120.0f;
        pos = start + (spot - start) * t;
    } else if (frame < 130.0f) {
        pos = spot;
    } else if (frame < 250.0f) {
        f32 t = (frame - 130.0f) / 120.0f;
        pos = (target - spot) * t + spot;
    } else {
        pos = target;
        isMovementComplete = true;
    }

    if (frame < 130.0f) {
        *pIsHoldingBall = false;
    } else {
        *pIsHoldingBall = true;
    }

    pos.x += LANE_X[laneIdx];
    return pos;
}

/**
 * @brief Sets the start of CalcReturnPos and CalcWalkPos
 *
 * @param pos Position in the scene
 */
void RPBowNPCMove::setNpcReturnStartPos(nw4r::math::VEC3 pos) {
    returnStartPos = pos;
    returnStartPos.x -= LANE_X[laneIdx];
}

/**
 * @brief Gets the position on the way from returnStartPos back to the seat, in
 * 180 frames
 *
 * @param frame Frames since the player started to walk
 * @return Position in the scene
 */
nw4r::math::VEC3 RPBowNPCMove::CalcReturnPos(f32 frame) {
    nw4r::math::VEC3 target(0.0f, 0.0f, 20.0f); // Not used
    nw4r::math::VEC3 pos;

    f32 t = frame / 3.0f / 60.0f;
    isMovementComplete = false;

    nw4r::math::VEC3 seat = getSeatPos();
    pos = seat;

    if (t > 1.0f) {
        t = 1.0f;
        isMovementComplete = true;
    }

    pos = (pos - returnStartPos) * t + returnStartPos;
    pos.x += LANE_X[laneIdx];
    return pos;
}

/**
 * @brief Does nothing. RPBowNPCPlayer::Update calls it. The purpose is unknown.
 */
void RPBowNPCMove::fn_80346568() {}
