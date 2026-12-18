#include <Pack/RPSports/RPBowScene/bowling.h>

// TODO: fn_8034656C, fn_803466E4 and fn_803468FC are not decompiled.
// TODO: The static initializer (fn_80346C18) fills the seat table below,
// which lives in .bss outside this unit's split.

// Three seat positions for each of the six lanes
extern nw4r::math::VEC3 lbl_804BD150[6][3];

// Sideways offset from each lane to its ball return
static const f32 sBallReturnOffsetX[6] = {-16.0f, 17.23f, -33.6f,
                                          33.7f,  -49.89f, 51.29f};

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
