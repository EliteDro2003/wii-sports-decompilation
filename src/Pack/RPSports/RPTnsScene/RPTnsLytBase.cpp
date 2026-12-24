#include <Pack/RPSports/RPTnsScene/RPTnsLytBase.h>

RPTnsLytBase::RPTnsLytBase() {}

void RPTnsLytBase::OnLoadResource() {}

void RPTnsLytBase::LoadResource() {
    OnLoadResource();
}

void RPTnsLytBase::OnReset() {}

/**
 * @brief Resets the layout and enables it
 */
void RPTnsLytBase::Reset() {
    mIsEnable = TRUE;
    OnReset();
}

void RPTnsLytBase::OnCalculate() {}

/**
 * @brief Runs OnCalculate, unless the layout is disabled
 */
void RPTnsLytBase::Calculate() {
    if (mIsEnable) {
        OnCalculate();
    }
}

void RPTnsLytBase::OnUpdate() {}

/**
 * @brief Runs OnUpdate, unless the layout is disabled
 */
void RPTnsLytBase::Update() {
    if (mIsEnable) {
        OnUpdate();
    }
}

void RPTnsLytBase::OnDraw() {}

/**
 * @brief Runs OnDraw, unless the layout is disabled
 */
void RPTnsLytBase::Draw() {
    if (mIsEnable) {
        OnDraw();
    }
}
