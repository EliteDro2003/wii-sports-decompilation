#include <Pack/RPSports/RPTnsScene/RPTnsObjBase.h>

RPTnsObjBase::RPTnsObjBase() : mIsEnable(FALSE) {}

void RPTnsObjBase::OnReset() {}

void RPTnsObjBase::Reset() {
    OnReset();
}
