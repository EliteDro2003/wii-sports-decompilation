#include <Pack/RPSports/RPTnsScene/RPTnsAvatarBase.h>

RPTnsAvatarBase::RPTnsAvatarBase() {
    mpPlayer = NULL;
    mPos = RPUtlDirMath::VEC3_ZERO;
    mDir = RPUtlDirMath::DIR_IDENTITY;
    unk3C = RPUtlDirMath::VEC3_ZERO;
    unk8 = 0;
}
