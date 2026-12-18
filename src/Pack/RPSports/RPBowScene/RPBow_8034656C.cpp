#include <Pack/RPSports/RPBowScene/bowling.h>

// TODO: fn_803466E4 and fn_803468FC are not decompiled.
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
