#include <Pack/RPSports/RPBowScene/bowling.h>

// TODO: The two seat tables below live in .bss outside this unit's split, so
// they keep their lbl_ names.

// Three seat positions for each of the six lanes
nw4r::math::VEC3 lbl_804BD150[6][3] = {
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

// One more position for each of the six lanes
nw4r::math::VEC3 lbl_804BD228[6] = {
    nw4r::math::VEC3(-21.0f, 0.0f, 40.0f),
    nw4r::math::VEC3(12.0f, 0.0f, 40.0f),
    nw4r::math::VEC3(-29.0f, 0.0f, 40.0f),
    nw4r::math::VEC3(38.0f, 0.0f, 40.0f),
    nw4r::math::VEC3(-55.0f, 0.0f, 40.0f),
    nw4r::math::VEC3(47.0f, 0.0f, 40.0f),
};

// Sideways offset from each lane to its ball return
static const f32 sBallReturnOffsetX[6] = {-16.0f, 17.23f, -33.6f,
                                          33.7f,  -49.89f, 51.29f};

static inline nw4r::math::VEC3 GetSeatPos(int laneIdx, int npcIdx) {
    return lbl_804BD150[laneIdx][npcIdx] -
           nw4r::math::VEC3(sBallReturnOffsetX[laneIdx], 0.0f, 0.0f);
}

// Frame at which each lane's NPC is ready to bowl
extern f32 lbl_803CA898[6];

// The original builds the walk target in an inline function: its temporary
// takes the lowest stack slot.
static inline nw4r::math::VEC3 GetWalkSeatPos(int laneIdx) {
    return lbl_804BD228[laneIdx] -
           nw4r::math::VEC3(sBallReturnOffsetX[laneIdx], 0.0f, 0.0f);
}

/**
 * @brief Moves the NPC from where it started back to its seat over three
 * seconds, and flags the move as complete when the time is up
 */
nw4r::math::VEC3 RPBowNpcMovementState::CalcReturnPos(f32 frame) {
    f32 t = frame / 3.0f / 60.0f;
    isMovementComplete = false;

    nw4r::math::VEC3 pos = lbl_804BD150[laneIdx][npcIdx] -
                           nw4r::math::VEC3(sBallReturnOffsetX[laneIdx], 0.0f, 0.0f);

    if (t > 1.0f) {
        t = 1.0f;
        isMovementComplete = true;
    }

    pos = returnStartPos + (pos - returnStartPos) * t;
    pos.x += sBallReturnOffsetX[laneIdx];
    return pos;
}

/**
 * @brief Walks the NPC from where it started to its spot, waits, then walks
 * it to the front of the lane. Sets pSeated once the wait has ended.
 */
nw4r::math::VEC3 RPBowNpcMovementState::CalcWalkPos(f32 frame, f32 seatZ,
                                                    bool* pSeated) {
    nw4r::math::VEC3 start = returnStartPos;
    nw4r::math::VEC3 seat = GetWalkSeatPos(laneIdx);
    nw4r::math::VEC3 target(0.0f, 0.0f, 24.0f);
    nw4r::math::VEC3 pos;

    isMovementComplete = false;

    if (seatZ > 0.0f) {
        seat.z = seatZ;
    }

    if (frame < 120.0f) {
        f32 t = frame / 120.0f;
        pos = start + (seat - start) * t;
    } else if (frame < 130.0f) {
        pos = seat;
    } else if (frame < 250.0f) {
        f32 t = (frame - 130.0f) / 120.0f;
        pos = (target - seat) * t + seat;
    } else {
        pos = target;
        isMovementComplete = true;
    }

    if (frame < 130.0f) {
        *pSeated = false;
    } else {
        *pSeated = true;
    }

    pos.x += sBallReturnOffsetX[laneIdx];
    return pos;
}

/**
 * @brief Walks the NPC from its seat to its spot, waits, then walks it to the
 * front of the lane. pReady is set once the lane's start frame has passed, and
 * pRatio, if given, gets the progress of a 30-frame fade after the first walk.
 */
nw4r::math::VEC3 RPBowNpcMovementState::CalcWalkOutPos(f32 frame, f32 spotZ,
                                                       bool* pReady,
                                                       f32* pRatio) {
    int lane = laneIdx;
    nw4r::math::VEC3 seat = GetSeatPos(lane, npcIdx);
    nw4r::math::VEC3 spot = GetWalkSeatPos(laneIdx);
    nw4r::math::VEC3 target(0.0f, 0.0f, 24.0f);
    nw4r::math::VEC3 pos;

    isMovementComplete = false;

    if (spotZ > 0.0f) {
        spot.z = spotZ;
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

    if (frame < lbl_803CA898[laneIdx]) {
        *pReady = false;
    } else {
        *pReady = true;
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

    pos.x += sBallReturnOffsetX[laneIdx];
    return pos;
}

void RPBowNpcMovementState::fn_80346E5C() {}

/**
 * @brief Gets the center of the lane's three seats
 */
nw4r::math::VEC3 RPBowNpcMovementState::CalculateLaneSeatCenter() const {
    return (lbl_804BD150[laneIdx][0] + lbl_804BD150[laneIdx][1] +
            lbl_804BD150[laneIdx][2]) / 3.0f;
}

/**
 * @brief Stores which lane and NPC this state belongs to
 */
void RPBowNpcMovementState::InitNpcMovementState(int laneIdx, int npcIdx) {
    this->laneIdx = laneIdx;
    this->npcIdx = npcIdx;
}

/**
 * @brief Stores where the NPC starts walking back from the ball return
 */
void RPBowNpcMovementState::SetNpcReturnStartPos(
    const nw4r::math::VEC3* pCurrentPos) {
    returnStartPos = *pCurrentPos;
    returnStartPos.x -= sBallReturnOffsetX[laneIdx];
}
