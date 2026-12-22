#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>

#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLayoutManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsReplay.h>

#include <Pack/RPAudio.h>
#include <Pack/RPUtility.h>

// TODO: Member of RPTnsMiss2D, which has no header yet
extern "C" void fn_80241FD4(RPTnsMiss2D* pMiss, const nw4r::math::VEC3* pPos,
                            int type, int time);

RPTnsRuleBase::RPTnsRuleBase() {}

void RPTnsRuleBase::OnReset() {}

void RPTnsRuleBase::Reset() {
    mState = 0;
    mServerPosition = 0;
    unkC = 0;
    unk10 = 0;
    mIsCourtChanged = 0;

    mPositions[0] = 0;
    mPositions[1] = 1;
    mPositions[2] = 2;
    mPositions[3] = 3;

    OnReset();
    UpdatePlayers();
}

void RPTnsRuleBase::Calc() {}

void RPTnsRuleBase::Update() {
    Calc();
}

void RPTnsRuleBase::OnStartPoint() {}

void RPTnsRuleBase::StartPoint() {
    OnStartPoint();
    RPTnsMain::GetInstance()->GetPlayerManager()->StartPoint();
    RPTnsMain::GetInstance()->GetBallManager()->ReleaseAll();
}

BOOL RPTnsRuleBase::IsServer(int player) const {
    return player == mPlayers[mServerPosition];
}

int RPTnsRuleBase::GetServer() const {
    return mPlayers[mServerPosition];
}

void RPTnsRuleBase::UpdatePlayers() {
    int i = cPositionNum - 1;
    do {
        mPlayers[mPositions[i]] = i;
    } while (--i >= 0);
}

void RPTnsRuleBase::OnShot(RPTnsPlayer* /* pPlayer */, BOOL /* isAfter */) {}

void RPTnsRuleBase::NotifyShot(RPTnsPlayer* pPlayer, BOOL isAfter) {
    OnShot(pPlayer, isAfter);
}

void RPTnsRuleBase::OnBallEvent(RPTnsBall* /* pBall */, int /* event */) {}

void RPTnsRuleBase::NotifyBallEvent(RPTnsBall* pBall, int event) {
    switch (event) {
    case EEvent_Serve: {
        RPTnsMain::GetInstance()->GetReplay()->AddKey(0, NULL, 0);
        break;
    }

    case EEvent_Hit: {
        RPTnsMain::GetInstance()->GetReplay()->AddKey(0, NULL, 0);
        break;
    }
    }

    OnBallEvent(pBall, event);
}

void RPTnsRuleBase::PlaySystemSe(u32 id) {
    RP_GET_INSTANCE(RPSndAudioMgr)->playSystemSe(id);
}

int RPTnsRuleBase::GetOpponent(int player) const {
    return mPlayers[mPositions[player] ^ 1];
}

void RPTnsRuleBase::ShowMiss(RPTnsBall* pBall, int type, int time) {
    nw4r::math::VEC3 pos = pBall->GetPos();
    pos.y -= RPTnsMain::GetInstance()->GetBallManager()->mRadius;
    fn_80241FD4(RPTnsMain::GetInstance()->GetLayoutManager()->mpMiss, &pos, type,
                time);
}
