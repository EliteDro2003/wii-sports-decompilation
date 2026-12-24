#include <Pack/RPSports/RPGolScene/RPGolLytScorecard.h>

#include <Pack/RPSports/RPGolScene/RPGolLayoutArg.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

#include <cstdio>

/**
 * @brief Creates the header and a row for each possible player
 */
void RPGolLytScorecard::Init(RPSysLytResAccessor* pAccessor,
                             RPSysMessage* pMessage) {
    char name[64];

    mpMessage = pMessage;

    mpLayout = RPSysLayout::create(NULL, pAccessor, "glfScorecard_00.brlyt");
    mpScorecardPane = mpLayout->findPane("N_scorecard_00");
    mpHeaderPane = mpLayout->findPane("N_scoreBaseH_00");
    mpInAnm =
        mpLayout->createAnmObj(NULL, pAccessor, "glfScorecard_00_in_00.brlan");
    mpOutAnm =
        mpLayout->createAnmObj(NULL, pAccessor, "glfScorecard_00_out_00.brlan");

    for (int i = 0; i < ROW_MAX; i++) {
        Row* pRow = &mRows[i];

        pRow->pLayout =
            RPSysLayout::create(NULL, pAccessor, "glfScorecard_01.brlyt");
        pRow->pRootPane = pRow->pLayout->findPane("RootPane");

        for (int j = 0; j < HOLE_MAX; j++) {
            std::sprintf(name, "T_nScore_%02d", j);
            pRow->pScoreTexts[j] = pRow->pLayout->findTextBox(name);
            pRow->pAnms[j][EScoreAnm_Bogey] = mpLayout->createAnmObj(
                NULL, pAccessor, "glfScorecard_01_scoreBogey_00.brlan");
            pRow->pAnms[j][EScoreAnm_Par] = mpLayout->createAnmObj(
                NULL, pAccessor, "glfScorecard_01_scorePar_00.brlan");
            pRow->pAnms[j][EScoreAnm_Birdie] = mpLayout->createAnmObj(
                NULL, pAccessor, "glfScorecard_01_scorebirdie_00.brlan");
        }

        pRow->pTotalText = pRow->pLayout->findTextBox("T_nTotalScore_00");
        pRow->pBasePictures[0] = pRow->pLayout->findPicture("P_scoreBaseB_00");
        pRow->pBasePictures[1] = pRow->pLayout->findPicture("P_scoreBaseB_04");
        pRow->pNameTexts[0] = pRow->pLayout->findTextBox("T_pName_00");
        pRow->pNameTexts[1] = pRow->pLayout->findTextBox("T_pName_01");

        mpScorecardPane->AppendChild(pRow->pRootPane);
    }

    for (int i = 0; i < HOLE_MAX; i++) {
        std::sprintf(name, "T_nHole_%02d", i);
        mpHoleTexts[i] = mpLayout->findTextBox(name);
        std::sprintf(name, "T_nPar_%02d", i);
        mpParTexts[i] = mpLayout->findTextBox(name);

        mHoleAnms[i][EHoleAnm_NoPlay].pHoleAnm = mpLayout->createAnmObj(
            NULL, pAccessor, "glfScorecard_00_playHole_00.brlan");
        mHoleAnms[i][EHoleAnm_NoPlay].pParAnm = mpLayout->createAnmObj(
            NULL, pAccessor, "glfScorecard_00_playHole_00.brlan");
        mHoleAnms[i][EHoleAnm_Play].pHoleAnm = mpLayout->createAnmObj(
            NULL, pAccessor, "glfScorecard_00_piayHole_01.brlan");
        mHoleAnms[i][EHoleAnm_Play].pParAnm = mpLayout->createAnmObj(
            NULL, pAccessor, "glfScorecard_00_piayHole_01.brlan");
    }

    mpLayout->findTextBox("T_hole_00")->setMessage(pMessage, 0x5A8E, 0);
    mpLayout->findTextBox("T_total_00")->setMessage(pMessage, 0x5A8F, 0);
    mpLayout->findTextBox("T_par_00")->setMessage(pMessage, 0x5A90, 0);
    mpParTotalText = mpLayout->findTextBox("T_parTotal_00");

    mRowHeight = 25.0f;
    mHeaderPos = mpHeaderPane->GetTranslate().y;
}

/**
 * @brief Closes the layout at once
 */
void RPGolLytScorecard::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mState = EState_Closed;
}

/**
 * @brief Opens and closes the layout, and writes the pars and the scores
 * @details It also stores the result of each player, relative to par, in the
 * argument. The scorecard that Bowling and Golf share takes it from there.
 */
void RPGolLytScorecard::Calc(const RPSportsLayoutArg* pBaseArg) {
    // The layout stores the results in its argument
    RPGolLayoutArg* pArg = const_cast<RPGolLayoutArg*>(
        static_cast<const RPGolLayoutArg*>(pBaseArg));
    int playerNum = pArg->GetPlayerNum();

    if (mState == EState_Closed || mState == EState_Out) {
        if (mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpInAnm);
            mpInAnm->play();
            mState = EState_In;

            // Bind the animations of the texts again below
            for (int i = 0; i < HOLE_MAX; i++) {
                mHoleStates[i] = -1;

                for (int j = 0; j < ROW_MAX; j++) {
                    mRows[j].anms[i] = -1;
                }
            }
        }
    }

    if (mState == EState_In || mState == EState_Wait) {
        if (!mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpOutAnm);
            mpOutAnm->play();
            mState = EState_Out;

            for (int i = 0; i < HOLE_MAX; i++) {
                mHoleStates[i] = -1;
            }
        }
    }

    if (mState == EState_In) {
        if (mpInAnm->isFinished()) {
            mState = EState_Wait;
        }
    }

    if (mState == EState_Out) {
        if (mpOutAnm->isFinished()) {
            mState = EState_Closed;
        }
    }

    // Stack the rows, with the header on top
    f32 y = 0.0f;
    for (int i = 0; i < ROW_MAX; i++) {
        Row* pRow = &mRows[i];

        pRow->pRootPane->SetTranslate(
            nw4r::math::VEC2(pRow->pRootPane->GetTranslate().x, y));
        y += mRowHeight;

        if (i < playerNum) {
            pRow->pRootPane->SetVisible(true);
        } else {
            pRow->pRootPane->SetVisible(false);
        }
    }

    mpHeaderPane->SetTranslate(
        nw4r::math::VEC2(mpHeaderPane->GetTranslate().x,
                         mHeaderPos + mRowHeight * (playerNum - 1)));

    // Numbers and pars of the holes
    wchar_t text[64];
    int parTotal = 0;

    for (int i = 0; i < HOLE_MAX; i++) {
        RPSysStringUtility::GetStringHalfSizeNumber(i + 1, text, 64);
        mpHoleTexts[i]->setText(text);
        RPSysStringUtility::GetStringHalfSizeNumber(pArg->mPars[i], text, 64);
        mpParTexts[i]->setText(text);

        int state;
        if (i >= pArg->mStartHole && i < pArg->mStartHole + pArg->mHoleNum) {
            state = EHoleAnm_Play;
        } else {
            state = EHoleAnm_NoPlay;
        }

        if (state != mHoleStates[i]) {
            mpLayout->unbindAnmObj(mHoleAnms[i][1 - state].pHoleAnm);
            mpLayout->unbindAnmObj(mHoleAnms[i][1 - state].pParAnm);
            RPSysLayout::forceBindAnmObjToPane(mHoleAnms[i][state].pHoleAnm,
                                               mpHoleTexts[i]);
            RPSysLayout::forceBindAnmObjToPane(mHoleAnms[i][state].pParAnm,
                                               mpParTexts[i]);
            mHoleAnms[i][state].pHoleAnm->play();
            mHoleAnms[i][state].pParAnm->play();
            mHoleStates[i] = state;
        }

        if (state == EHoleAnm_Play) {
            parTotal += pArg->mPars[i];
        }
    }

    RPSysStringUtility::GetStringHalfSizeNumber(parTotal, text, 64);
    mpParTotalText->setText(text);

    // Scores of the players
    for (int i = 0; i < playerNum; i++) {
        // The first player has the top row
        Row* pRow = &mRows[playerNum - i - 1];
        int total = 0;

        for (int j = 0; j < HOLE_MAX; j++) {
            if (j >= pArg->mStartHole &&
                j < pArg->mStartHole + pArg->mHoleNum) {
                RPSysStringUtility::GetStringHalfSizeNumber(
                    pArg->mScores[i][j], text, 64);
                pRow->pScoreTexts[j]->setText(text);
                pRow->pScoreTexts[j]->SetVisible(true);
                total += pArg->mScores[i][j];
            } else {
                pRow->pScoreTexts[j]->SetVisible(false);
            }

            // NOTE: The names of the files are the wrong way around. Fewer
            // strokes than par use the bogey animation.
            int anm;
            if (pArg->mScores[i][j] < pArg->mPars[j]) {
                anm = EScoreAnm_Bogey;
            } else if (pArg->mScores[i][j] > pArg->mPars[j]) {
                anm = EScoreAnm_Birdie;
            } else {
                anm = EScoreAnm_Par;
            }

            if (anm != pRow->anms[j]) {
                for (int k = 0; k < EScoreAnm_Max; k++) {
                    pRow->pLayout->unbindAnmObj(pRow->pAnms[j][k]);
                }

                RPSysLayout::forceBindAnmObjToPane(pRow->pAnms[j][anm],
                                                   pRow->pScoreTexts[j]);
                pRow->pAnms[j][anm]->play();
                pRow->anms[j] = anm;
            }
        }

        RPSysStringUtility::GetStringHalfSizeNumber(total, text, 64);
        pRow->pTotalText->setText(text);

        pRow->pBasePictures[0]->applyPlayerColor(i);
        pRow->pBasePictures[1]->applyPlayerColor(i);

        RPSportsPlayer* pPlayer =
            RPSportsPlayerMgr::GetInstance()->GetPlayer(i);
        pRow->pNameTexts[0]->setMessage(mpMessage, 0x5A91, 0, 1,
                                        pPlayer->GetName());
        pRow->pNameTexts[1]->setMessage(mpMessage, 0x5A91, 0, 1,
                                        pPlayer->GetName());

        pArg->totals[i] = total - parTotal;
    }

    mpLayout->calc();
}

void RPGolLytScorecard::Draw() {
    mpLayout->draw();
}

bool RPGolLytScorecard::IsClosed() {
    return mState == EState_Closed;
}
