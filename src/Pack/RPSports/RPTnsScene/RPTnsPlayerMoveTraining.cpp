#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveTraining.h>

#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>

#include <cstring>

// For a right-handed player. A left-handed one gets them mirrored. StartReturn
// does not mirror front, but it is in the middle in Returning Balls, the only
// game that uses it.
RPTnsPlayerMoveTraining::Place RPTnsPlayerMoveTraining::sPlaces[EPlace_Max] = {
    {nw4r::math::VEC3(0.0f, 0.0f, 125.0f), nw4r::math::VEC3(0.0f, 0.0f, 50.0f)},
    {nw4r::math::VEC3(-12.0f, 0.0f, 122.0f),
     nw4r::math::VEC3(-10.0f, 0.0f, 25.0f)},
};
const RPTnsPlayerMoveTraining::Place* RPTnsPlayerMoveTraining::spPlace =
    sPlaces;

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

    // Take start, or front for a player at the net
    mPos = (&spPlace->start)[mpPlayer->GetFormation() ? 1 : 0];
    if (mpPlayer->mpData->mHand != 0) {
        mPos.x = -mPos.x;
    }

    mWalkPos = mPos;
    SetTargets(mPos, 0.0f, cNoSide);
    mpTarget = &mTargets[0];
}

/**
 * @brief Copies this whole object to a buffer, before a simulated swing
 */
void RPTnsPlayerMoveTraining::SaveState() {
    std::memcpy(mpState, this, sizeof(RPTnsPlayerMoveTraining));
}

/**
 * @brief Copies this object back from the buffer, after a simulated swing
 */
void RPTnsPlayerMoveTraining::LoadState() {
    std::memcpy(this, mpState, sizeof(RPTnsPlayerMoveTraining));
}

/**
 * @brief Called when the trainer hits a ball
 */
void RPTnsPlayerMoveTraining::OnEnemyShot(RPTnsBall* pBall) {
    if (RPTnsMain::GetInstance()->GetSequenceManager()->GetRule()->mState !=
        RPTnsRuleBase::EState_End) {
        mIsReturn = FALSE;
        UpdateTargets(pBall);
    }
}

/**
 * @brief Updates the walking speed. The player stands still in a swing
 */
void RPTnsPlayerMoveTraining::CalcWalkSpeed() {
    if (mSwingTime <= 0) {
        mWalkSpeed = 0.25f;
    } else {
        mWalkSpeed = 0.0f;
    }
    mWalkSpeed *= mpPlayer->mAbility.walkSpeed;
}

/**
 * @brief Walks back to the waiting position
 */
void RPTnsPlayerMoveTraining::StartReturn() {
    mIsReturn = TRUE;

    nw4r::math::VEC3 pos = spPlace->start;
    if (mpPlayer->mpData->mHand != 0) {
        pos.x = -pos.x;
    }

    // SelectTarget takes the last target for a player at the net
    SetTargets(pos, 0.0f, cNoSide);
    mTargets[cTargetNum - 1].pos = spPlace->front;
    mpTarget = &mTargets[0];
    mStepVelocity *= 0.3f;
}

/**
 * @brief Walks to the waiting position, after a change between the baseline and
 * the net
 */
void RPTnsPlayerMoveTraining::Return() {
    StartReturn();
}
