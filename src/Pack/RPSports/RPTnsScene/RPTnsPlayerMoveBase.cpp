#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveBase.h>

RPTnsPlayerMoveBase::RPTnsPlayerMoveBase() {}

void RPTnsPlayerMoveBase::OnReset() {}

void RPTnsPlayerMoveBase::Reset() {
    mpPlayer = NULL;
    mPos = RPUtlDirMath::VEC3_ZERO;
    mVelocity = RPUtlDirMath::VEC3_ZERO;
    mDir = RPUtlDirMath::DIR_IDENTITY;
    unk44 = 0.0f;
    unk48 = 1.0f;
    OnReset();
}
