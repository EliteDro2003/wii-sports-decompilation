#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveTraining.h>

#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>

#include <cstring>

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

    mPos = (&spPlace->start)[mpPlayer->GetFormation() ? 1 : 0];
    if (mpPlayer->mpData->mHand != 0) {
        mPos.x = -mPos.x;
    }

    mWalkPos = mPos;
    SetTargets(mPos, 0.0f, 3);
    mpTarget = &mTargets[0];
}

/**
 * @brief Saves the state of this object
 */
void RPTnsPlayerMoveTraining::SaveState() {
    std::memcpy(mpState, this, sizeof(RPTnsPlayerMoveTraining));
}

/**
 * @brief Loads the state of this object
 */
void RPTnsPlayerMoveTraining::LoadState() {
    std::memcpy(this, mpState, sizeof(RPTnsPlayerMoveTraining));
}

/**
 * @brief Called when a player of the other team hits a ball
 */
void RPTnsPlayerMoveTraining::OnEnemyShot(RPTnsBall* pBall) {
    if (RPTnsMain::GetInstance()->GetSequenceManager()->GetRule()->mState !=
        3) {
        mIsReturn = FALSE;
        UpdateTargets(pBall);
    }
}

/**
 * @brief Updates the walking speed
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
void RPTnsPlayerMoveTraining::VF_0x4C() {
    mIsReturn = TRUE;

    nw4r::math::VEC3 pos = spPlace->start;
    if (mpPlayer->mpData->mHand != 0) {
        pos.x = -pos.x;
    }

    SetTargets(pos, 0.0f, 3);
    mTargets[cTargetNum - 1].pos = spPlace->front;
    mpTarget = &mTargets[0];
    mStepVelocity *= 0.3f;
}

/**
 * @brief Walks back to the waiting position
 */
void RPTnsPlayerMoveTraining::Return() {
    VF_0x4C();
}
