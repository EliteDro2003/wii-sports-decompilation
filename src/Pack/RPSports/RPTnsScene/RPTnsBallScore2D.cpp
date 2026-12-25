#include <Pack/RPSports/RPTnsScene/RPTnsBallScore2D.h>

#include <Pack/RPAudio/archive/rp_Tns_sound.h>
#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

/**
 * @brief Shows the new balls. Each team has its own sound
 */
inline void RPTnsBallScore2DItem::UpdateCount() {
    while (mCount > mShownCount) {
        mpAnms[EAnm_BallIn + mCount - 1]->play();
        mShownCount++;
        mFlags |= EFlag_BallIn;

        if (mSide == 0) {
            RPSndAudioMgr::GetInstance()->startSystemSe(
                SE_TR_WinGameDispChange_L);
        } else {
            RPSndAudioMgr::GetInstance()->startSystemSe(
                SE_TR_WinGameDispChange_R);
        }
    }
}

/**
 * @brief Creates the layout and finds its animations and panes
 */
void RPTnsBallScore2DItem::OnLoadResource() {
    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
        RPUtlGameResourceMgr::instance()->GetArchive(
            RPUtlGameResourceMgr::EArchive_GameLocal),
        "ballScore.arc"));

    mpLayout = RPSysLayout::create(NULL, pAccessor,
                                   mSide == 0 ? "ballScore_00.brlyt"
                                              : "ballScore_01.brlyt");

    const char* const anmNames[EAnm_Max][2] = {
        {"ballScore_00_changeWPane_00.brlan",
         "ballScore_01_changeWPane_00.brlan"},
        {"ballScore_00_changeWPane_01.brlan",
         "ballScore_01_changeWPane_01.brlan"},
        {"ballScore_00_changeWPane_02.brlan",
         "ballScore_01_changeWPane_02.brlan"},
        {"ballScore_00_in_00.brlan", "ballScore_01_in_00.brlan"},
        {"ballScore_00_in_00.brlan", "ballScore_01_in_00.brlan"},
        {"ballScore_00_in_00.brlan", "ballScore_01_in_00.brlan"},
    };
    int i = EAnm_Max - 1;
    do {
        mpAnms[i] = mpLayout->createAnmObj(NULL, pAccessor, anmNames[i][mSide]);
    } while (--i >= 0);

    const char* const paneNames[EPane_Max] = {
        "W_window_00", "P_ballOff_00", "P_ballOff_01", "P_ballOff_02",
        "P_ballOn_00", "P_ballOn_01",  "P_ballOn_02"};
    i = EPane_Max - 1;
    do {
        mpPanes[i] = mpLayout->findPane(paneNames[i]);
    } while (--i >= 0);
}

/**
 * @brief Starts hiding the layout and removes the balls
 */
void RPTnsBallScore2DItem::OnReset() {
    mFlags = EFlag_Finished;
    mCount = 0;
    mShownCount = 0;
    mpLayout->startDynAnmOut(0);
}

/**
 * @brief Updates the in/out animation, the places and the balls
 */
void RPTnsBallScore2DItem::OnUpdate() {
    if (mFlags & EFlag_Show) {
        if (!(mFlags & EFlag_Open)) {
            mFlags |= EFlag_Open;
            mFlags &= ~EFlag_Finished;
            mpLayout->startDynAnmIn(0);
        } else if (mpLayout->isFinishedDynAnmIn()) {
            mFlags |= EFlag_Finished;
        } else {
            mFlags &= ~EFlag_Finished;
        }
    } else {
        if (mFlags & EFlag_Open) {
            mFlags &= ~(EFlag_Open | EFlag_Finished);
            mpLayout->startDynAnmOut(0);
        } else if (mpLayout->isFinishedDynAnmOut()) {
            mFlags |= EFlag_Finished;
        } else {
            mFlags &= ~EFlag_Finished;
        }
    }

    mpLayout->unbindAllAnmObj();

    // Window size and empty places
    int num = mpParent->GetBallNum();
    mpLayout->bindAnmObjToPane(*(mpAnms + EAnm_Window + num - 1),
                               mpPanes[EPane_Window]);
    mpPanes[EPane_BallOff + 2]->SetVisible(num >= 3);
    mpPanes[EPane_BallOff + 1]->SetVisible(num >= 2);

    // Balls
    int i = BALL_MAX - 1;
    do {
        if (mShownCount > i) {
            mpPanes[EPane_BallOn + i]->SetVisible(true);
            mpLayout->bindAnmObjToPane(mpAnms[EAnm_BallIn + i],
                                       mpPanes[EPane_BallOn + i]);
        } else {
            mpPanes[EPane_BallOn + i]->SetVisible(false);
        }
    } while (--i >= 0);

    // Without a game won this tests a window animation. That does no harm,
    // because the flag is not set.
    if ((*(mpAnms + EAnm_BallIn + mCount - 1))->isFinished()) {
        mFlags &= ~EFlag_BallIn;
    }

    mpLayout->calc();
}

void RPTnsBallScore2DItem::OnDraw() {
    mpLayout->draw();
}

RPTnsBallScore2D::RPTnsBallScore2D() {
    int i = SIDE_MAX - 1;
    do {
        mpItems[i] = new RPTnsBallScore2DItem(this, i);
    } while (--i >= 0);
}

/**
 * @brief Loads the row of each team
 */
void RPTnsBallScore2D::OnLoadResource() {
    int i = SIDE_MAX - 1;
    do {
        mpItems[i]->LoadResource();
    } while (--i >= 0);
}

/**
 * @brief Resets the row of each team, with one place
 */
void RPTnsBallScore2D::OnReset() {
    mBallNum = 1;

    int i = SIDE_MAX - 1;
    do {
        mpItems[i]->Reset();
    } while (--i >= 0);
}

/**
 * @brief Updates the row of each team
 */
void RPTnsBallScore2D::OnUpdate() {
    int i = SIDE_MAX - 1;
    do {
        mpItems[i]->Update();
    } while (--i >= 0);
}

/**
 * @brief Draws the row of each team
 */
void RPTnsBallScore2D::OnDraw() {
    int i = SIDE_MAX - 1;
    do {
        mpItems[i]->Draw();
    } while (--i >= 0);
}

void RPTnsBallScore2D::Show() {
    int i = SIDE_MAX - 1;
    do {
        mpItems[i]->Show();
    } while (--i >= 0);
}

void RPTnsBallScore2D::Hide() {
    int i = SIDE_MAX - 1;
    do {
        mpItems[i]->Hide();
    } while (--i >= 0);
}

/**
 * @brief Sets the number of games that a team has won
 * @details The new balls appear at the next UpdateCount.
 */
void RPTnsBallScore2D::SetCount(int side, int count) {
    mpItems[side]->SetCount(count);
}

/**
 * @brief Shows the new balls of each team
 */
void RPTnsBallScore2D::UpdateCount() {
    int i = SIDE_MAX - 1;
    do {
        mpItems[i]->UpdateCount();
    } while (--i >= 0);
}

/**
 * @brief Tests whether every new ball has finished appearing
 */
BOOL RPTnsBallScore2D::IsFinished() {
    int i = SIDE_MAX - 1;
    do {
        if (mpItems[i]->IsBallIn()) {
            return FALSE;
        }
    } while (--i >= 0);

    return TRUE;
}
