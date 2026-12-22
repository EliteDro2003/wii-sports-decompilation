#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveKabeuchi.h>

#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>

#include <cstring>

static nw4r::math::VEC3 sStartPos(-5.0f, 0.0f, 125.0f);

/**
 * @brief Constructor
 */
RPTnsPlayerMoveKabeuchi::RPTnsPlayerMoveKabeuchi() {
    mpState = new u8[cStateNum * sizeof(RPTnsPlayerMoveKabeuchi)];
}

/**
 * @brief Resets the state
 */
void RPTnsPlayerMoveKabeuchi::OnReset() {
    RPTnsPlayerMoveWalkBase::OnReset();
}

/**
 * @brief Puts the player at the start position of a point
 */
void RPTnsPlayerMoveKabeuchi::OnStartPoint() {
    RPTnsPlayerMoveWalkBase::OnStartPoint();

    mPos = sStartPos;
    if (mpPlayer->mpData->mHand != 0) {
        mPos.x = -mPos.x;
    }

    mWalkPos = mPos;
    SetTargets(mPos, 0.0f, 3);
    mpTarget = &mTargets[0];
}

/**
 * @brief Updates the movement for one ball step
 */
void RPTnsPlayerMoveKabeuchi::SubCalc() {
    VF_0x24(1);
}

/**
 * @brief Saves the state of this object
 */
void RPTnsPlayerMoveKabeuchi::SaveState() {
    std::memcpy(mpState, this, sizeof(RPTnsPlayerMoveKabeuchi));
}

/**
 * @brief Loads the state of this object
 */
void RPTnsPlayerMoveKabeuchi::LoadState() {
    std::memcpy(this, mpState, sizeof(RPTnsPlayerMoveKabeuchi));
}

/**
 * @brief Called when a player of the same team hits a ball
 */
void RPTnsPlayerMoveKabeuchi::OnTeamShot(RPTnsBall* pBall) {
    UpdateTargets(pBall);
}

/**
 * @brief Called when the path of a ball of the same team changes
 */
void RPTnsPlayerMoveKabeuchi::OnTeamBallPath(RPTnsBall* pBall) {
    UpdateTargets(pBall);
}

/**
 * @brief Updates the walking speed
 */
void RPTnsPlayerMoveKabeuchi::VF_0x48() {
    if (mSwingTime <= 0) {
        mWalkSpeed = 0.5f;
    } else {
        mWalkSpeed = 0.0f;
    }
    mWalkSpeed *= mpPlayer->mAbility.walkSpeed;
}

/**
 * @brief Tests which side of a point the player walks from
 */
BOOL RPTnsPlayerMoveKabeuchi::VF_0x50(const nw4r::math::VEC3* pPos) {
    return mWalkPos.x > pPos->x;
}
