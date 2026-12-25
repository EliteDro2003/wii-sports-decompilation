#include <Pack/RPSports/RPTnsScene/RPTnsRuleMatch.h>

#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallScore2D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLayoutManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytVsScore.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMiss2D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsReplay.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSound.h>

#include <Pack/RPUtility/RPUtlDirMath.h>

//! Frames without a serve, after which the audience starts to murmur
static const int SERVE_WAIT_TIME = 1800;

//! Sounds of the audience, see rp_Tns_sound.h
static const unsigned int SE_MURMUR = 0x34;    //!< SE_LV_ServeWait_Zawameki
static const unsigned int SE_APPLAUSE = 0x35;  //!< SE_TR_KANSEI_HAKUSHU
static const unsigned int SE_SURPRISE = 0x36;  //!< SE_TR_KANSEI_ODOROKI
static const unsigned int SE_GROAN = 0x38;     //!< SE_TR_KANSEI_RAKUTAN
static const unsigned int SE_MATCH_END = 0x39; //!< SE_TR_KANSEI_GameSet

// MATCH: The functions are in reverse address order (-inline deferred).

RPTnsRuleMatch::~RPTnsRuleMatch() {}

RPTnsRuleMatch::RPTnsRuleMatch() {}

/**
 * @brief Clears the score and the state of the match
 */
void RPTnsRuleMatch::OnReset() {
    for (int i = 0; i < cTeamNum; i++) {
        for (int j = 0; j < cSetNum; j++) {
            mGames[i][j] = 0;
        }
    }

    mSets[0] = 0;
    mSets[1] = 0;
    mScores[0] = mScores[1] = 0;
    mText = EText_None;
    unk74 = 0;
    mSet = 0;
    mGameCount = 0;
    mBallResult = EBallResult_None;
    mFaultNum = -1;
    mResult = EResult_Point;
    mServeSide = 0;
    mDeuceNum = 0;
    mWinner = 0;
    mPointPlayer = 0;
    mLastPlayer = 0;
    mBallPos = RPUtlDirMath::VEC3_ZERO;
    mGameNum = 0;
    mServeTimer = SERVE_WAIT_TIME;
}

/**
 * @brief Makes the audience murmur when nobody serves for a long time
 */
void RPTnsRuleMatch::Calc() {
    if (mState != EState_Ready) {
        return;
    }

    mServeTimer--;
    if (mServeTimer < 0) {
        mServeTimer = 0;
        RPTnsMain::GetInstance()->GetSystemSound()->Play(SE_MURMUR);
    }
}

/**
 * @brief Gives the players their places for the next serve
 *
 * @details The server and the receiver are at the baseline, their partners at
 * the net. After a fault everyone keeps the place, for the second serve.
 */
void RPTnsRuleMatch::OnStartPoint() {
    if (mFaultNum < 0) {
        // The other team serves in the next game. Its first serve is from the
        // right, because the side changes below
        if (mResult == EResult_Game || mResult == EResult_Set) {
            int server = mServerPosition;
            mServeSide = 1;
            mServerPosition = server ^ 1;
            RPTnsMain::GetInstance()
                ->GetLayoutManager()
                ->mpLytVsScore->ClearScore();
        }

        if (mServeSide == 0) {
            mServeSide = 1;
        } else {
            mServeSide = 0;
        }

        // Players 0 and 1 serve in the first two games, their partners 2 and 3
        // in the next two, and so on
        int server = mServerPosition;
        int partner = mServerPosition ^ 2;
        if (mGameCount & 2) {
            int temp = server;
            server = partner;
            partner = temp;
        }

        // The receivers change after each point, like the side of the serve.
        // This way each of them receives on one side for the whole game
        int receiver = mServerPosition ^ 1;
        int receiver2 = mServerPosition ^ 3;
        if ((mScores[0] + mScores[1]) & 1) {
            int temp = receiver;
            receiver = receiver2;
            receiver2 = temp;
        }

        mPositions[server] = mServerPosition;
        mPositions[partner] = mServerPosition ^ 2;
        mPositions[receiver] = mServerPosition ^ 1;
        mPositions[receiver2] = mServerPosition ^ 3;
        UpdatePlayers();
    }

    mBallResult = EBallResult_None;
    mResult = EResult_Point;
    mState = EState_Ready;
    mTurnTeam = mServerPosition;
    mServeTimer = SERVE_WAIT_TIME;
}

/**
 * @brief Starts the first point of the match
 */
void RPTnsRuleMatch::StartMatch() {
    // OnStartPoint changes this to 0, the right side
    mServeSide = 1;
    StartPoint();
}

/**
 * @brief Starts the first point of the next game
 */
void RPTnsRuleMatch::StartGame() {
    mScores[0] = mScores[1] = 0;
    StartPoint();
}

/**
 * @brief Gives a point to a team, and the game when that was the last one
 *
 * @param pBall Ball that was lost
 * @param team Team that gets the point
 */
void RPTnsRuleMatch::AddPoint(RPTnsBall* pBall, int team) {
    // Otherwise the team won because of a mistake of the last player, and
    // mPointPlayer is the one who hit the ball before (see OnShot)
    int last = mLastPlayer;
    if (team == GetTeam(last)) {
        mPointPlayer = last;
    }

    mBallPos = pBall->GetPos();
    RPTnsMain::GetInstance()->GetPlayerManager()->SetMoveMode(
        RPTnsPlayerMoveBase::EMode_PointEnd);
    mWinner = team;

    // Show the effects of the winners and the losers
    int other = team ^ 1;
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsPlayer* pLoser0 =
        pMain->GetPlayerManager()->GetPlayer(GetPlayerAt(other));
    RPTnsPlayer* pLoser1 = pLoser0->GetPartner();
    RPTnsPlayer* pWinner0 =
        pMain->GetPlayerManager()->GetPlayer(GetPlayerAt(team));
    RPTnsPlayer* pWinner1 = pWinner0->GetPartner();
    pLoser0->StartEffect(FALSE);
    pLoser1->StartEffect(FALSE);
    pWinner0->StartEffect(TRUE);
    pWinner1->StartEffect(TRUE);

    int& rPoint = mScores[team];
    int& rOther = mScores[other];
    mFaultNum = -1;
    NotifyBallEvent(pBall, EEvent_End);

    // The fourth point wins the game, but after a deuce a team needs two more
    // points in a row. When both had the advantage it is a deuce again
    rPoint++;
    if (rPoint == 4) {
        if (rOther == 4) {
            rPoint = 3;
            rOther = 3;
        } else if (rOther < 3) {
            mResult = EResult_Game;
            mGameCount++;
            RPTnsMain::GetInstance()->GetPlayerManager()->SetMoveMode(
                RPTnsPlayerMoveBase::EMode_GameEnd);
            AddGame(team);
        }
    } else if (rPoint == 5) {
        mResult = EResult_Game;
        mGameCount++;
        RPTnsMain::GetInstance()->GetPlayerManager()->SetMoveMode(
            RPTnsPlayerMoveBase::EMode_GameEnd);
        AddGame(team);
    }

    if (rPoint == 3 && rOther == 3) {
        mDeuceNum++;
    }

    // Pick the caption for the next point. After the end of a game no team is
    // one point away from the next one, so there is none
    int setNum = RPTnsConfig::GetInstance()->GetSetNum();
    int gameNum = mGameNum;
    mText = EText_None;

    int i = cTeamNum - 1;
    do {
        int point = mScores[i];
        int otherPoint = mScores[i ^ 1];

        if ((point == 3 && otherPoint < 3) || (point == 4 && otherPoint == 3)) {
            if (gameNum == mGames[i][mSet] + 1 && mSet + 1 == setNum) {
                mText = EText_Match;
            } else {
                mText = i == mServerPosition ? EText_Game : EText_Break;
            }
            break;
        }
    } while (--i >= 0);

    // Give the score to the layout. It changes when RPTnsSequenceVs starts it
    i = cTeamNum - 1;
    do {
        int score = mScores[i];
        if (mResult == EResult_Game || mResult == EResult_Set ||
            mResult == EResult_Match) {
            score = RPTnsLytVsScore::EScore_Game;
        }

        RPTnsMain::GetInstance()->GetLayoutManager()->mpLytVsScore->SetScore(
            i, score);
    } while (--i >= 0);
}

/**
 * @brief Remembers who hit the last two balls, and starts the point at a serve
 *
 * @details mPointPlayer gets the player of the shot before this one. A serve
 * calls this twice, so there mPointPlayer is the server too.
 *
 * @param pPlayer Player
 * @param isAfter See NotifyShot. FALSE is only sent for a serve
 */
void RPTnsRuleMatch::OnShot(RPTnsPlayer* pPlayer, BOOL isAfter) {
    switch (isAfter) {
    case FALSE: {
        pPlayer->mState = RPTnsPlayer::EState_Rally;
        mState = EState_Play;
        mLastPlayer = pPlayer->mIndex;
        break;
    }

    case TRUE: {
        int team = GetTeam(pPlayer->mIndex);
        mPointPlayer = mLastPlayer;
        mTurnTeam = team ^ 1;
        mLastPlayer = pPlayer->mIndex;
        break;
    }
    }
}

/**
 * @brief Decides who wins the point
 *
 * @details The team that has to hit next (mTurnTeam) wins when the last shot
 * was bad. It loses when it does not get the ball. A first fault only ends the
 * ball.
 *
 * @param pBall Ball
 * @param event Event, see EEvent
 */
void RPTnsRuleMatch::OnBallEvent(RPTnsBall* pBall, int event) {
    switch (event) {
    case EEvent_Out: {
        if (mState == EState_Play) {
            PlaySystemSe(SE_SURPRISE);
            AddPoint(pBall, mTurnTeam);
            mBallResult = EBallResult_Out;
            ShowMiss(pBall, RPTnsMiss2D::EMessage_Out, -1);
        }
        break;
    }

    case EEvent_Net: {
        if (mState == EState_Play) {
            PlaySystemSe(SE_GROAN);
            AddPoint(pBall, mTurnTeam);
        }
        break;
    }

    case EEvent_TwoBounce: {
        if (mState == EState_Play) {
            PlaySystemSe(SE_APPLAUSE);
            AddPoint(pBall, mTurnTeam ^ 1);
            ShowMiss(pBall, RPTnsMiss2D::EMessage_TwoBounce, -1);
        }
        break;
    }

    case EEvent_Fault: {
        // The first fault only ends the ball, the second one is a point
        PlaySystemSe(SE_GROAN);

        if (mFaultNum == -1) {
            mFaultNum = 1;
        } else {
            mFaultNum++;
        }

        if (mFaultNum == 1) {
            mBallResult = EBallResult_Fault;
            NotifyBallEvent(pBall, EEvent_End);
        } else {
            mBallResult = EBallResult_DoubleFault;
            AddPoint(pBall, mTurnTeam);
        }
        break;
    }

    case EEvent_Let: {
        // Never sent. The serve would be repeated without a fault
        PlaySystemSe(SE_GROAN);
        NotifyBallEvent(pBall, EEvent_End);
        mBallResult = EBallResult_Let;

        if (mFaultNum == -1) {
            mFaultNum = 0;
        }
        break;
    }

    case EEvent_End: {
        if (mState != EState_End) {
            mState = EState_End;
        }
        break;
    }

    case EEvent_Toss: {
        RPTnsMain::GetInstance()->GetReplay()->StartRecord();
        break;
    }
    }
}

/**
 * @brief Gives a game to a team, and also the set and the match when that was
 * the last one
 */
void RPTnsRuleMatch::AddGame(int team) {
    int setNum = RPTnsConfig::GetInstance()->GetSetNum();
    int gameNum = mGameNum;

    if (mSet < setNum) {
        int& rGames = mGames[team][mSet];
        rGames++;

        if (rGames == gameNum) {
            mSets[team]++;

            if ((setNum + 1) / 2 == mSets[team]) {
                mResult = EResult_Match;
                PlaySystemSe(SE_MATCH_END);
            } else {
                mResult = EResult_Set;
                mSet++;
                mGames[0][mSet] = 0;
                mGames[1][mSet] = 0;
            }
        }

        RPTnsMain::GetInstance()->GetLayoutManager()->mpBallScore->SetCount(
            team, rGames);
    }
}
