#include <Pack/RPSports/RPBsbScene/RPBsbVsScore2D.h>

#include <Pack/RPSports/RPBsbScene/RPBsbJudge.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytVsGame.h>

static f32 COUNT_DELAY = 60.0f;

RPBsbVsScore2D::RPBsbVsScore2D(RPBsbScore* pScore)
    : mIsShown(FALSE),
      mScoreStep(0),
      mScoreTeam(0),
      mScore(0),
      unk24(0.0f),
      mpScore(pScore),
      mpLyt(NULL) {
    mpCounts[0] = NULL;
    mpCounts[1] = NULL;
    mpCounts[2] = NULL;
}

RPBsbVsScore2D::~RPBsbVsScore2D() {}

void RPBsbVsScore2D::OnConfigure() {
    for (int i = 0; i < cCountNum; i++) {
        mpCounts[i] = new Count();
        mpCounts[i]->mDelay = COUNT_DELAY;
        mpCounts[i]->mType = i;
    }
}

void RPBsbVsScore2D::OnLoadResource() {}

void RPBsbVsScore2D::OnReset() {
    mIsShown = FALSE;
    mScoreStep = 0;
    mScoreTeam = 0;
    mScore = 0;
    unk24 = 0.0f;

    for (int i = 0; i < cCountNum; i++) {
        mpCounts[i]->OnReset();
        mpCounts[i]->Insert(0x4000, NULL);
    }
}

void RPBsbVsScore2D::SetLyt(RPBsbLytVsGame* pLyt) {
    mpLyt = pLyt;
    mpCounts[0]->mpLyt = pLyt;
    mpCounts[1]->mpLyt = pLyt;
    mpCounts[2]->mpLyt = pLyt;
}

void RPBsbVsScore2D::Show() {
    if (mIsShown == FALSE) {
        mpLyt->StartIn();
        mIsShown = TRUE;
    }
}

void RPBsbVsScore2D::Hide() {
    if (mIsShown == TRUE) {
        mpLyt->StartOut();
        mIsShown = FALSE;
    }
}

BOOL RPBsbVsScore2D::OnCalculate() {
    switch (mScoreStep) {
    case 0: {
        break;
    }

    case 1: {
        mpLyt->PlayScore(mScoreTeam);
        mScoreStep++;
        break;
    }

    case 2: {
        if (mpLyt->IsScoreFinished(mScoreTeam)) {
            mpLyt->SetScore(mScoreTeam, mScore);
            mScoreStep = 0;
        }
        break;
    }
    }

    mpCounts[ECount_Ball]->Start(mpScore->mBallNum);
    mpCounts[ECount_Strike]->Start(mpScore->mStrikeNum);
    mpCounts[ECount_Out]->Start(mpScore->mOutNum);

    mpCounts[ECount_Ball]->mDelay = COUNT_DELAY;
    mpCounts[ECount_Strike]->mDelay = COUNT_DELAY;
    mpCounts[ECount_Out]->mDelay = COUNT_DELAY;

    return FALSE;
}

void RPBsbVsScore2D::StartScore(int team, int score) {
    mScoreTeam = team;
    mScoreStep = 1;
    mScore = score;
}

void RPBsbVsScore2D::UpdateInning() {
    mpLyt->SetInning(mpScore->mInning);
}

BOOL RPBsbVsScore2D::OnUserDraw() {
    return FALSE;
}

void RPBsbVsScore2D::OnExit() {
    Remove();
}

RPBsbVsScore2D::Count::~Count() {}

void RPBsbVsScore2D::Count::OnReset() {
    mStep = 0;
    mNum = 0;
    mTimer = 0.0f;
}

BOOL RPBsbVsScore2D::Count::OnCalculate() {
    switch (mStep) {
    case 0: {
        mTimer = 0.0f;
        break;
    }

    case 1: {
        mTimer += 1.0f;

        if (mTimer > mDelay) {
            switch (mType) {
            case ECount_Ball: {
                mpLyt->SetBallNum(mNum);
                break;
            }

            case ECount_Strike: {
                mpLyt->SetStrikeNum(mNum);
                break;
            }

            case ECount_Out: {
                mpLyt->SetOutNum(mNum);
                break;
            }
            }

            mStep = 0;
        }
        break;
    }
    }

    return FALSE;
}
