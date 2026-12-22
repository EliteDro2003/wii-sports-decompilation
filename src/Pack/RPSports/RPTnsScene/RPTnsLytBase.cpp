#include <Pack/RPSports/RPTnsScene/RPTnsLytBase.h>

RPTnsLytBase::RPTnsLytBase() {}

void RPTnsLytBase::OnLoadResource() {}

void RPTnsLytBase::LoadResource() {
    OnLoadResource();
}

void RPTnsLytBase::OnReset() {}

void RPTnsLytBase::Reset() {
    mIsReset = TRUE;
    OnReset();
}

void RPTnsLytBase::OnCalculate() {}

void RPTnsLytBase::Calculate() {
    if (mIsReset) {
        OnCalculate();
    }
}

void RPTnsLytBase::OnUpdate() {}

void RPTnsLytBase::Update() {
    if (mIsReset) {
        OnUpdate();
    }
}

void RPTnsLytBase::OnDraw() {}

void RPTnsLytBase::Draw() {
    if (mIsReset) {
        OnDraw();
    }
}
