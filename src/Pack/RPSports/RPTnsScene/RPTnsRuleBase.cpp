#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>

#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLayoutManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMiss2D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsReplay.h>

#include <Pack/RPAudio.h>
#include <Pack/RPUtility.h>

RPTnsRuleBase::RPTnsRuleBase() {}

void RPTnsRuleBase::OnReset() {}

/**
 * @brief Resets the rule and puts the players at their first positions
 */
void RPTnsRuleBase::Reset() {
    mState = EState_None;
    mServerPosition = 0;
    mServeSide = 0;
    mTurnTeam = 0;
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

/**
 * @brief Starts a point: resets the players and takes every ball off the court
 */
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

/**
 * @brief Rebuilds mPlayers after a change of mPositions
 */
void RPTnsRuleBase::UpdatePlayers() {
    int i = cPositionNum - 1;
    do {
        mPlayers[mPositions[i]] = i;
    } while (--i >= 0);
}

void RPTnsRuleBase::OnShot(RPTnsPlayer* /* pPlayer */, BOOL /* isAfter */) {}

/**
 * @brief Tells the rule that a player hit a ball
 *
 * @param pPlayer Player
 * @param isAfter FALSE before a serve is reported, TRUE at the end of every
 * shot
 */
void RPTnsRuleBase::NotifyShot(RPTnsPlayer* pPlayer, BOOL isAfter) {
    OnShot(pPlayer, isAfter);
}

void RPTnsRuleBase::OnBallEvent(RPTnsBall* /* pBall */, int /* event */) {}

/**
 * @brief Tells the rule what happened to a ball
 *
 * @details It also marks the frames of the shots for the replay.
 *
 * @param pBall Ball
 * @param event Event, see EEvent
 */
void RPTnsRuleBase::NotifyBallEvent(RPTnsBall* pBall, int event) {
    switch (event) {
    case EEvent_Serve: {
        RPTnsMain::GetInstance()->GetReplay()->AddKey(RPTnsReplay::EKey_Hit,
                                                       NULL, 0);
        break;
    }

    case EEvent_Hit: {
        RPTnsMain::GetInstance()->GetReplay()->AddKey(RPTnsReplay::EKey_Hit,
                                                       NULL, 0);
        break;
    }
    }

    OnBallEvent(pBall, event);
}

void RPTnsRuleBase::PlaySystemSe(u32 id) {
    RP_GET_INSTANCE(RPSndAudioMgr)->playSystemSe(id);
}

/**
 * @brief Gets the player at the same place (baseline or net) of the other end
 */
int RPTnsRuleBase::GetOpponent(int player) const {
    return mPlayers[mPositions[player] ^ 1];
}

/**
 * @brief Points at the bottom of a ball and shows why it was lost
 *
 * @param pBall Ball
 * @param message Message, see RPTnsMiss2D::EMessage
 * @param time Frames to show the message, or -1 to keep it
 */
void RPTnsRuleBase::ShowMiss(RPTnsBall* pBall, int message, int time) {
    nw4r::math::VEC3 pos = pBall->GetPos();
    pos.y -= RPTnsMain::GetInstance()->GetBallManager()->mSize.radius;
    RPTnsMain::GetInstance()->GetLayoutManager()->mpMiss->Show(pos, message,
                                                                time);
}
