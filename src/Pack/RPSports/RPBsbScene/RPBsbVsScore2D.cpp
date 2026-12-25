#include <Pack/RPSports/RPBsbScene/RPBsbVsScore2D.h>

#include <Pack/RPSports/RPBsbScene/RPBsbJudge.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytVsGame.h>

//! From a change of a count until the lamps change (frames)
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

/**
 * @brief Creates the objects for the three counts
 */
void RPBsbVsScore2D::OnConfigure() {
    for (int i = 0; i < cCountNum; i++) {
        mpCounts[i] = new Count();
        mpCounts[i]->mDelay = COUNT_DELAY;
        mpCounts[i]->mType = i;
    }
}

/**
 * @brief Has nothing to load
 */
void RPBsbVsScore2D::OnLoadResource() {}

/**
 * @brief Goes back to the start of a match and puts the counts into the list
 */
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
    mpCounts[ECount_Ball]->mpLyt = pLyt;
    mpCounts[ECount_Strike]->mpLyt = pLyt;
    mpCounts[ECount_Out]->mpLyt = pLyt;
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

/**
 * @brief Changes the score after its animation, and passes the counts on
 */
BOOL RPBsbVsScore2D::OnCalculate() {
    switch (mScoreStep) {
    case EScoreStep_None: {
        break;
    }

    case EScoreStep_Play: {
        mpLyt->PlayScore(mScoreTeam);
        mScoreStep++;
        break;
    }

    case EScoreStep_Wait: {
        if (mpLyt->IsScoreFinished(mScoreTeam)) {
            mpLyt->SetScore(mScoreTeam, mScore);
            mScoreStep = EScoreStep_None;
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

/**
 * @brief Changes the score of a team, with an animation
 *
 * @param team Team
 * @param score New total of the team
 */
void RPBsbVsScore2D::StartScore(int team, int score) {
    mScoreTeam = team;
    mScoreStep = EScoreStep_Play;
    mScore = score;
}

void RPBsbVsScore2D::UpdateInning() {
    mpLyt->SetInning(mpScore->mInning);
}

/**
 * @brief Has nothing to draw, the layout does it
 */
BOOL RPBsbVsScore2D::OnUserDraw() {
    return FALSE;
}

/**
 * @brief Takes the object out of the list
 */
void RPBsbVsScore2D::OnExit() {
    Remove();
}

RPBsbVsScore2D::Count::~Count() {}

/**
 * @brief Goes back to a count of 0. The lamps do not change.
 */
void RPBsbVsScore2D::Count::OnReset() {
    mStep = 0;
    mNum = 0;
    mTimer = 0.0f;
}

/**
 * @brief Changes the lamps when the delay is over
 */
BOOL RPBsbVsScore2D::Count::OnCalculate() {
    switch (mStep) {
    case EStep_None: {
        mTimer = 0.0f;
        break;
    }

    case EStep_Wait: {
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

            mStep = EStep_None;
        }
        break;
    }
    }

    return FALSE;
}
