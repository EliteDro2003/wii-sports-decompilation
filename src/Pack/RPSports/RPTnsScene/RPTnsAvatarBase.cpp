#include <Pack/RPSports/RPTnsScene/RPTnsAvatarBase.h>

RPTnsAvatarBase::RPTnsAvatarBase() {
    mpPlayer = NULL;
    mPos = RPUtlDirMath::VEC3_ZERO;
    mDir = RPUtlDirMath::DIR_IDENTITY;
    mViewPos = RPUtlDirMath::VEC3_ZERO;
    mpRacket = NULL;
}
