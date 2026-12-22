#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveTraining.h>

#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>

#include <cstring>

static nw4r::math::VEC3 sPositions[4] = {
    nw4r::math::VEC3(0.0f, 0.0f, 125.0f),
    nw4r::math::VEC3(0.0f, 0.0f, 50.0f),
    nw4r::math::VEC3(-12.0f, 0.0f, 122.0f),
    nw4r::math::VEC3(-10.0f, 0.0f, 25.0f),
};
static nw4r::math::VEC3* spPositions = sPositions;

/**
 * @brief Constructor
 */
RPTnsPlayerMoveTraining::RPTnsPlayerMoveTraining() {
    mpState = new u8[cStateNum * sizeof(RPTnsPlayerMoveTraining)];
}

/**
 * @brief Resets the state
 */
void RPTnsPlayerMoveTraining::OnReset() {
    RPTnsPlayerMoveWalkBase::OnReset();
}

/**
 * @brief Puts the player at the start position of a point
 */
void RPTnsPlayerMoveTraining::OnStartPoint() {
    RPTnsPlayerMoveWalkBase::OnStartPoint();

    mPos = spPositions[mpPlayer->GetFormation() ? 1 : 0];
    if (mpPlayer->mpData->mHand != 0) {
        mPos.x = -mPos.x;
    }

    unk4C = mPos;
    SetTargets(mPos, 0.0f, 3);
}

/**
 * @brief Saves the state of this object
 */
void RPTnsPlayerMoveTraining::VF_0x2C() {
    std::memcpy(mpState, this, sizeof(RPTnsPlayerMoveTraining));
}

/**
 * @brief Loads the state of this object
 */
void RPTnsPlayerMoveTraining::VF_0x30() {
    std::memcpy(this, mpState, sizeof(RPTnsPlayerMoveTraining));
}

/**
 * @brief Called when a player of the other team hits a ball
 */
void RPTnsPlayerMoveTraining::OnEnemyShot(RPTnsBall* pBall) {
    if (RPTnsMain::GetInstance()->GetSequenceManager()->GetRule()->mState !=
        3) {
        unk300 = 0;
        UpdateTargets(pBall);
    }
}

/**
 * @brief Updates the walking speed
 */
void RPTnsPlayerMoveTraining::VF_0x48() {
    if (unk2F8 <= 0) {
        unk2E8 = 0.25f;
    } else {
        unk2E8 = 0.0f;
    }
    unk2E8 *= mpPlayer->mWalkSpeed;
}

/**
 * @brief Walks back to the waiting position
 */
void RPTnsPlayerMoveTraining::VF_0x4C() {
    unk300 = 1;

    nw4r::math::VEC3 pos = spPositions[0];
    if (mpPlayer->mpData->mHand != 0) {
        pos.x = -pos.x;
    }

    SetTargets(pos, 0.0f, 3);
    mTargets[cTargetNum - 1].pos = spPositions[1];
    unk2DC *= 0.3f;
}

/**
 * @brief Walks back to the waiting position
 */
void RPTnsPlayerMoveTraining::Return() {
    VF_0x4C();
}
