#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveBase.h>

RPTnsPlayerMoveBase::RPTnsPlayerMoveBase() {}

/**
 * @brief Resets the state of the derived class
 */
void RPTnsPlayerMoveBase::OnReset() {}

/**
 * @brief Moves the player to the center of the net and makes it fresh again
 *
 * @details It also forgets the player. RPTnsPlayer::SetMove sets it again.
 */
void RPTnsPlayerMoveBase::Reset() {
    mpPlayer = NULL;
    mPos = RPUtlDirMath::VEC3_ZERO;
    mVelocity = RPUtlDirMath::VEC3_ZERO;
    mDir = RPUtlDirMath::DIR_IDENTITY;
    mSwingDistRate = 0.0f;
    mStamina = 1.0f;
    OnReset();
}
