#include <Pack/RPSports/RPTnsScene/RPTnsCameraGameSet.h>

// Poses for the near end of the court, by EPose
static const RPUtlDir sDirs[RPTnsCameraGameSet::cPoseNum] = {
    {nw4r::math::VEC3(-0.945519f, 0.0f, -0.325568f),
     nw4r::math::VEC3(0.042495f, 0.991445f, -0.123415f),
     nw4r::math::VEC3(0.322783f, -0.130526f, -0.937429f)},
    {nw4r::math::VEC3(-0.94552f, 0.0f, -0.325563f),
     nw4r::math::VEC3(-0.050929f, 0.987688f, 0.147912f),
     nw4r::math::VEC3(0.321555f, 0.156434f, -0.933879f)}};

static const nw4r::math::VEC3 sPositions[RPTnsCameraGameSet::cPoseNum] = {
    nw4r::math::VEC3(36.25948f, 3.086317f, -13.562006f),
    nw4r::math::VEC3(38.321556f, 15.156434f, -18.933878f)};

RPTnsCameraGameSet::RPTnsCameraGameSet() {}

/**
 * @brief Goes back to the winners at the near end
 */
void RPTnsCameraGameSet::OnReset() {
    mPose = EPose_Win;
    mPos = sPositions[mPose];
    mDir = sDirs[mPose];
    mIsMirrored = FALSE;
    mFovy = 30.0f;
}

/**
 * @brief Applies the pose, mirrored for the far end of the court
 */
void RPTnsCameraGameSet::OnEnter() {
    mPos = sPositions[mPose];
    mDir = sDirs[mPose];
    RPUtlDirMath::Orthonormalize(&mDir, mDir);

    if (mIsMirrored == TRUE) {
        mPos.z = -mPos.z;
        mDir.x.x = -mDir.x.x;
        mDir.y.z = -mDir.y.z;

        // Reflect the Y axis along the X axis. The axes are at a right angle,
        // so this changes nothing.
        f32 dot = mDir.y.x * mDir.x.x + mDir.y.z * mDir.x.z;
        mDir.y.x -= 2.0f * (mDir.x.x * dot);
        mDir.y.z -= 2.0f * (mDir.x.z * dot);

        mDir.z.z = -mDir.z.z;
    }
}

void RPTnsCameraGameSet::SetPose(int pose) {
    mPose = pose;
}

void RPTnsCameraGameSet::OnCalcView() {}
