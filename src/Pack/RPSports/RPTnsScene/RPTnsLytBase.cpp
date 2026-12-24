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
    mIsReset = TRUE;
    OnReset();
}

void RPTnsLytBase::OnCalculate() {}

/**
 * @brief Runs OnCalculate, unless the layout is disabled
 */
void RPTnsLytBase::Calculate() {
    if (mIsReset) {
        OnCalculate();
    }
}

void RPTnsLytBase::OnUpdate() {}

/**
 * @brief Runs OnUpdate, unless the layout is disabled
 */
void RPTnsLytBase::Update() {
    if (mIsReset) {
        OnUpdate();
    }
}

void RPTnsLytBase::OnDraw() {}

/**
 * @brief Runs OnDraw, unless the layout is disabled
 */
void RPTnsLytBase::Draw() {
    if (mIsReset) {
        OnDraw();
    }
}
