#include <Pack/RPSports/RPTnsScene/RPTnsRuleMatch.h>

#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallScore2D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLayoutManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytVsScore.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsReplay.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSound.h>

#include <Pack/RPUtility/RPUtlDirMath.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

/**
 * @brief Destructor
 */
RPTnsRuleMatch::~RPTnsRuleMatch() {}

/**
 * @brief Constructor
 */
RPTnsRuleMatch::RPTnsRuleMatch() {}

/**
 * @brief Clears the score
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
    unkC = 0;
    mDeuceNum = 0;
    mWinner = 0;
    mPointPlayer = 0;
    mLastPlayer = 0;
    mBallPos = RPUtlDirMath::VEC3_ZERO;
    mGameNum = 0;
    mServeTimer = 1800;
}

/**
 * @brief Calls the server after a long wait
 */
void RPTnsRuleMatch::Calc() {
    if (mState != EState_Ready) {
        return;
    }

    mServeTimer--;
    if (mServeTimer < 0) {
        mServeTimer = 0;
        RPTnsMain::GetInstance()->GetSystemSound()->Play(0x34);
    }
}

/**
 * @brief Puts the players at their positions for the next serve
 */
void RPTnsRuleMatch::OnStartPoint() {
    if (mFaultNum < 0) {
        if (mResult == EResult_Game || mResult == EResult_Set) {
            int server = mServerPosition;
            unkC = 1;
            mServerPosition = server ^ 1;
            RPTnsMain::GetInstance()
                ->GetLayoutManager()
                ->mpLytVsScore->ClearScore();
        }

        if (unkC == 0) {
            unkC = 1;
        } else {
            unkC = 0;
        }

        int server = mServerPosition;
        int partner = mServerPosition ^ 2;
        if (mGameCount & 2) {
            int temp = server;
            server = partner;
            partner = temp;
        }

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
    unk10 = mServerPosition;
    mServeTimer = 1800;
}

void RPTnsRuleMatch::StartMatch() {
    unkC = 1;
    StartPoint();
}

void RPTnsRuleMatch::StartGame() {
    mScores[0] = mScores[1] = 0;
    StartPoint();
}

/**
 * @brief Gives a point to a team and updates the score
 */
// TODO: Eight instructions differ. setNum and the pointer of the first loop have
// swapped registers (r4 and r5).
void RPTnsRuleMatch::AddPoint(RPTnsBall* pBall, int team) {
    int last = mLastPlayer;
    if (team == GetTeam(last)) {
        mPointPlayer = last;
    }

    mBallPos = pBall->GetPos();
    RPTnsMain::GetInstance()->GetPlayerManager()->fn_80220B38(1);
    mWinner = team;

    int other = team ^ 1;
    RPTnsMain* pMain = RPTnsMain::GetInstance();
    RPTnsPlayer* pLoser0 =
        pMain->GetPlayerManager()->GetPlayer(GetPlayerAt(other));
    RPTnsPlayer* pLoser1 = pLoser0->GetPlayerXor2();
    RPTnsPlayer* pWinner0 =
        pMain->GetPlayerManager()->GetPlayer(GetPlayerAt(team));
    RPTnsPlayer* pWinner1 = pWinner0->GetPlayerXor2();
    pLoser0->StartEffect(FALSE);
    pLoser1->StartEffect(FALSE);
    pWinner0->StartEffect(TRUE);
    pWinner1->StartEffect(TRUE);

    int& rPoint = mScores[team];
    int& rOther = mScores[other];
    mFaultNum = -1;
    NotifyBallEvent(pBall, EEvent_End);

    rPoint++;
    if (rPoint == 4) {
        if (rOther == 4) {
            rPoint = 3;
            rOther = 3;
        } else if (rOther < 3) {
            mResult = EResult_Game;
            mGameCount++;
            RPTnsMain::GetInstance()->GetPlayerManager()->fn_80220B38(0);
            AddGame(team);
        }
    } else if (rPoint == 5) {
        mResult = EResult_Game;
        mGameCount++;
        RPTnsMain::GetInstance()->GetPlayerManager()->fn_80220B38(0);
        AddGame(team);
    }

    if (rPoint == 3 && rOther == 3) {
        mDeuceNum++;
    }

    int setNum = RPTnsConfig::GetInstance()->unkC;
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

    i = cTeamNum - 1;
    do {
        int score = mScores[i];
        if (mResult == EResult_Game || mResult == EResult_Set ||
            mResult == EResult_Match) {
            score = 5;
        }

        RPTnsMain::GetInstance()->GetLayoutManager()->mpLytVsScore->SetScore(
            i, score);
    } while (--i >= 0);
}

/**
 * @brief Remembers who hit the ball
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
        unk10 = team ^ 1;
        mLastPlayer = pPlayer->mIndex;
        break;
    }
    }
}

/**
 * @brief Decides who wins the point
 */
void RPTnsRuleMatch::OnBallEvent(RPTnsBall* pBall, int event) {
    switch (event) {
    case EEvent_Out: {
        if (mState == EState_Play) {
            PlaySystemSe(0x36);
            AddPoint(pBall, unk10);
            mBallResult = EBallResult_Out;
            ShowMiss(pBall, 0, -1);
        }
        break;
    }

    case EEvent_Net: {
        if (mState == EState_Play) {
            PlaySystemSe(0x38);
            AddPoint(pBall, unk10);
        }
        break;
    }

    case EEvent_TwoBounce: {
        if (mState == EState_Play) {
            PlaySystemSe(0x35);
            AddPoint(pBall, unk10 ^ 1);
            ShowMiss(pBall, 2, -1);
        }
        break;
    }

    case EEvent_Fault: {
        PlaySystemSe(0x38);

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
            AddPoint(pBall, unk10);
        }
        break;
    }

    case EEvent_Let: {
        PlaySystemSe(0x38);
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
 * @brief Gives a game to a team, and maybe also the set and the match
 */
void RPTnsRuleMatch::AddGame(int team) {
    int setNum = RPTnsConfig::GetInstance()->unkC;
    int gameNum = mGameNum;

    if (mSet < setNum) {
        int& rGames = mGames[team][mSet];
        rGames++;

        if (rGames == gameNum) {
            mSets[team]++;

            if ((setNum + 1) / 2 == mSets[team]) {
                mResult = EResult_Match;
                PlaySystemSe(0x39);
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
