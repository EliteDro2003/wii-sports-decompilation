#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveKabeuchi.h>

#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>

#include <cstring>

//! Start position of a right-handed player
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
 * @brief Puts the player near the baseline, a little to one side
 * @details The side depends on the hand.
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
 * @details The base class also updates the targets from the ball here. This
 * class does that in OnTeamShot and OnTeamBallPath.
 */
void RPTnsPlayerMoveKabeuchi::SubCalc() {
    Step(TRUE);
}

/**
 * @brief Saves the movement before a swing is simulated
 */
void RPTnsPlayerMoveKabeuchi::SaveState() {
    std::memcpy(mpState, this, sizeof(RPTnsPlayerMoveKabeuchi));
}

/**
 * @brief Goes back to the movement of SaveState
 */
void RPTnsPlayerMoveKabeuchi::LoadState() {
    std::memcpy(this, mpState, sizeof(RPTnsPlayerMoveKabeuchi));
}

/**
 * @brief Goes on to the ball that the wall will send back
 */
void RPTnsPlayerMoveKabeuchi::OnTeamShot(RPTnsBall* pBall) {
    UpdateTargets(pBall);
}

/**
 * @brief Follows the ball when its spin changes the path
 */
void RPTnsPlayerMoveKabeuchi::OnTeamBallPath(RPTnsBall* pBall) {
    UpdateTargets(pBall);
}

/**
 * @brief Updates the walking speed. It is 0 for a time after a swing starts
 */
void RPTnsPlayerMoveKabeuchi::CalcWalkSpeed() {
    if (mSwingTime <= 0) {
        mWalkSpeed = 0.5f;
    } else {
        mWalkSpeed = 0.0f;
    }
    mWalkSpeed *= mpPlayer->mAbility.walkSpeed;
}

/**
 * @brief Tests whether a point is on the left of mWalkPos, which the player
 * follows
 */
BOOL RPTnsPlayerMoveKabeuchi::IsLeftSide(const nw4r::math::VEC3* pPos) {
    return mWalkPos.x > pPos->x;
}
