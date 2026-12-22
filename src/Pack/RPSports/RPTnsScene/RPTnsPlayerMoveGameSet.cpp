#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveGameSet.h>

#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>

// Position and angle for each court position
static nw4r::math::VEC3 sPositions[4] = {
    nw4r::math::VEC3(-25.0f, 0.0f, 125.0f),
    nw4r::math::VEC3(25.0f, 0.0f, 125.0f),
    nw4r::math::VEC3(25.0f, 0.0f, 25.0f),
    nw4r::math::VEC3(-25.0f, 0.0f, 25.0f),
};
static const f32 sAngles[4] = {-18.0f, 18.0f, 0.0f, 0.0f};

/**
 * @brief Constructor
 */
RPTnsPlayerMoveGameSet::RPTnsPlayerMoveGameSet() {}

/**
 * @brief Resets the state (does nothing)
 */
void RPTnsPlayerMoveGameSet::OnReset() {}

/**
 * @brief Starts a point (does nothing)
 */
void RPTnsPlayerMoveGameSet::OnStartPoint() {}

/**
 * @brief Puts the player at its position
 */
void RPTnsPlayerMoveGameSet::Calc() {
    int position = 0;
    if (mpPlayer->GetFormation()) {
        position |= 2;
    }
    if (mpPlayer->GetCourtEnd()) {
        position |= 1;
    }

    mPos = sPositions[position];

    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34RotXYZDeg(&mtx, 0.0f, 180.0f + sAngles[position], 0.0f);
    RPUtlDirMath::MultLocal(&mDir, RPUtlDirMath::DIR_IDENTITY, mtx);
}
