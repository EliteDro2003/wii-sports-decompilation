#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveFixed.h>

#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>

#include <cstring>

static nw4r::math::VEC3 sStartPos(-5.0f, 0.0f, 100.0f);

/**
 * @brief Constructor
 */
RPTnsPlayerMoveFixed::RPTnsPlayerMoveFixed() {
    mpState = new u8[cStateNum * sizeof(RPTnsPlayerMoveFixed)];
}

/**
 * @brief Resets the position
 */
void RPTnsPlayerMoveFixed::OnReset() {
    mPos = sStartPos;
    mDir = RPUtlDirMath::DIR_IDENTITY;
    mDir.x.x = -1.0f;
    mDir.z.z = -1.0f;
}

/**
 * @brief Puts the player at the start position of a point
 */
void RPTnsPlayerMoveFixed::OnStartPoint() {
    OnReset();

    if (mpPlayer->mpData->mHand != 0) {
        mPos.x = -mPos.x;
    }
}

/**
 * @brief Saves the state of this object
 */
void RPTnsPlayerMoveFixed::SaveState() {
    std::memcpy(mpState, this, sizeof(RPTnsPlayerMoveFixed));
}

/**
 * @brief Loads the state of this object
 */
void RPTnsPlayerMoveFixed::LoadState() {
    std::memcpy(this, mpState, sizeof(RPTnsPlayerMoveFixed));
}

/**
 * @brief Called when a player of the same team hits a ball
 */
void RPTnsPlayerMoveFixed::OnTeamShot(RPTnsBall* pBall) {
    mpPlayer->RemoveBall(pBall, TRUE);
}
