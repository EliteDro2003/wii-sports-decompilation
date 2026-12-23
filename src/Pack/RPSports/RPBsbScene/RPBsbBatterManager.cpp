#include <Pack/RPSports/RPBsbScene/RPBsbBatterManager.h>

#include <Pack/RPSports/RPBsbScene/RPBsbBatter.h>
#include <Pack/RPSports/RPBsbScene/RPBsbField.h>
#include <Pack/RPUtility/RPUtlMath.h>

// The original has an empty static initializer. What it is for is a guess.
static nw4r::math::VEC3 sUnused[2] = {nw4r::math::VEC3(), nw4r::math::VEC3()};

RPBsbBatterManager::RPBsbBatterManager()
    : unk4(0), mTeam(0), unkC(0.0f), mpField(NULL) {
    for (int i = 0; i < cBatterNum; i++) {
        mpBatters[i] = NULL;
    }

    for (int i = 0; i < cTeamNum; i++) {
        mOrder[cTeamNum - 1 - i] = -1;
    }
}

RPBsbBatterManager::~RPBsbBatterManager() {}

void RPBsbBatterManager::SetField(RPBsbField* pField) {
    mpField = pField;
}

void RPBsbBatterManager::SetBatter(int, int no, RPBsbBatter* pBatter) {
    mpBatters[no] = pBatter;
}

void RPBsbBatterManager::Reset() {
    unk4 = 0;
    mOrder[1] = -1;
    mOrder[0] = -1;
}

void RPBsbBatterManager::Calc(f32 /* step */) {}

void RPBsbBatterManager::CalcView() {}

void RPBsbBatterManager::Next() {
    mOrder[mTeam]++;

    if (mOrder[mTeam] >= cBatterNum) {
        mOrder[mTeam] = 0;
    }
}

RPBsbBatter* RPBsbBatterManager::GetCurrent() const {
    return mpBatters[mOrder[mTeam]];
}

RPBsbBatter* RPBsbBatterManager::GetFirst() const {
    return mpBatters[0];
}

void RPBsbBatterManager::ResetPosition() {
    nw4r::math::VEC3 pos = mpField->GetBatterPos(mTeam);

    EGG::Matrix34f mtx;
    RPUtlMath::Identity(&mtx);
    mtx._03 = pos.x;
    mtx._13 = pos.y;
    mtx._23 = pos.z;

    for (int i = 0; i < cBatterNum; i++) {
        mpBatters[i]->SetMtx(mtx);
    }
}

void RPBsbBatterManager::SetSide(int side) {
    for (int i = 0; i < cBatterNum; i++) {
        mpBatters[i]->SetSide(side);
    }
}
