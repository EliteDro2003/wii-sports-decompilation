#include <Pack/RPSports/RPGolScene/RPGolLytShotInfo.h>

#include <Pack/RPSports/RPGolScene/RPGolLayoutArg.h>

#include <cstdio>

/**
 * @brief Gets the number of balls that the counter shows
 */
static inline int GetBallNum(const RPGolLayoutArg* pArg) {
    int num = 10;
    if (pArg->GetMode() == RPGolLayoutArg::EMode_Onepat) {
        num = 5;
    }

    return num;
}

/**
 * @brief Creates the layout and its animations, and finds its panes
 */
void RPGolLytShotInfo::Init(RPSysLytResAccessor* pAccessor,
                            RPSysMessage* pMessage) {
    mpMessage = pMessage;

    mpLayout = RPSysLayout::create(NULL, pAccessor, "golf_00.brlyt");

    // Animations of the whole layout
    mpAnms[EAnm_In] =
        mpLayout->createAnmObj(NULL, pAccessor, "golf_00_in_00.brlan");
    mpAnms[EAnm_Out] =
        mpLayout->createAnmObj(NULL, pAccessor, "golf_00_out_00.brlan");
    mpAnms[EAnm_OutShot] =
        mpLayout->createAnmObj(NULL, pAccessor, "golf_00_outShot_00.brlan");
    mpAnms[EAnm_InShot] =
        mpLayout->createAnmObj(NULL, pAccessor, "golf_00_inShot_00.brlan");
    mpAnms[EAnm_ChangeText] =
        mpLayout->createAnmObj(NULL, pAccessor, "golf_00_changeText_00.brlan");
    mpAnms[EAnm_TextPin] =
        mpLayout->createAnmObj(NULL, pAccessor, "golf_00_TextPin_00.brlan");
    mpAnms[EAnm_InAButton] =
        mpLayout->createAnmObj(NULL, pAccessor, "golf_00_inAButton_00.brlan");
    mpAnms[EAnm_OutAButton] =
        mpLayout->createAnmObj(NULL, pAccessor, "golf_00_outAButton_00.brlan");
    mpAnms[EAnm_Wind] =
        mpLayout->createAnmObj(NULL, pAccessor, "golf_00_wind_00.brlan");
    mpAnms[EAnm_InContour] =
        mpLayout->createAnmObj(NULL, pAccessor, "golf_00_inContour_00.brlan");
    mpAnms[EAnm_OutContour] =
        mpLayout->createAnmObj(NULL, pAccessor, "golf_00_outContour_00.brlan");

    // Left-handed: the club is on the right and the map on the left
    mSides[0].pClub = mpLayout->findPane("N_club_01");
    mSides[0].pClubIcon = mpLayout->findPane("P_clubIcon_01");
    mSides[0].pClubAnm =
        mpLayout->createAnmObj(NULL, pAccessor, "golf_00_tpaClub_00.brlan");
    mSides[0].pMapWindow = mpLayout->findPane("N_mapWindow_01");
    mSides[0].pClubTexts[0] = mpLayout->findTextBox("T_club_02");
    mSides[0].pClubTexts[1] = mpLayout->findTextBox("T_club_03");
    mSides[0].pMapFrame = mpLayout->findPane("W_mapWiFrame_01");
    mSides[0].pPad = mpLayout->findPane("N_cPad_01");
    mSides[0].pPadAnm =
        mpLayout->createAnmObj(NULL, pAccessor, "golf_00_cPadClub_00.brlan");

    // Right-handed: the club is on the left and the map on the right
    mSides[1].pClub = mpLayout->findPane("N_club_00");
    mSides[1].pClubIcon = mpLayout->findPane("P_clubIcon_00");
    mSides[1].pClubAnm =
        mpLayout->createAnmObj(NULL, pAccessor, "golf_00_tpaClub_00.brlan");
    mSides[1].pMapWindow = mpLayout->findPane("N_mapWindow_00");
    mSides[1].pClubTexts[0] = mpLayout->findTextBox("T_club_00");
    mSides[1].pClubTexts[1] = mpLayout->findTextBox("T_club_01");
    mSides[1].pMapFrame = mpLayout->findPane("W_mapWiFrame_00");
    mSides[1].pPad = mpLayout->findPane("N_cPad_00");
    mSides[1].pPadAnm =
        mpLayout->createAnmObj(NULL, pAccessor, "golf_00_cPadClub_00.brlan");

    // Shot counter
    mpBallsShortPane = mpLayout->findPane("N_ballsTBase_00");
    mpBallsPane = mpLayout->findPane("N_ballsBase_00");
    mpBallsTotalPane = mpLayout->findPane("N_ballsTotal_00");

    for (int i = 0; i < BALL_MAX; i++) {
        char name[64];

        std::sprintf(name, "P_ball_%02d", i);
        mBalls[i].pPanes[EBall_Normal] = mpLayout->findPane(name);
        std::sprintf(name, "P_ballMiss_%02d", i);
        mBalls[i].pPanes[EBall_Miss] = mpLayout->findPane(name);
        std::sprintf(name, "P_ballOff_%02d", i);
        mBalls[i].pPanes[EBall_Off] = mpLayout->findPane(name);
        std::sprintf(name, "P_grade_%02d", i);
        mBalls[i].pPanes[EBall_Grade] = mpLayout->findPane(name);
        std::sprintf(name, "P_gradeH_%02d", i);
        mBalls[i].pPanes[EBall_GradeH] = mpLayout->findPane(name);
        std::sprintf(name, "P_ball_%02d", i);
        mBalls[i].pPanes[EBall_Shot] = mBalls[i].pPanes[EBall_Normal];

        mBalls[i].pAnms[EBall_Normal] =
            mpLayout->createAnmObj(NULL, pAccessor, "golf_00_ball_00.brlan");
        mBalls[i].pAnms[EBall_Miss] =
            mpLayout->createAnmObj(NULL, pAccessor,
                                   "golf_00_ballMiss_00.brlan");
        mBalls[i].pAnms[EBall_Off] =
            mpLayout->createAnmObj(NULL, pAccessor, "golf_00_ballOff_00.brlan");
        mBalls[i].pAnms[EBall_Grade] =
            mpLayout->createAnmObj(NULL, pAccessor,
                                   "golf_00_ballGread_00.brlan");
        mBalls[i].pAnms[EBall_GradeH] =
            mpLayout->createAnmObj(NULL, pAccessor,
                                   "golf_00_ballGradeH_00.brlan");
        mBalls[i].pAnms[EBall_Shot] =
            mpLayout->createAnmObj(NULL, pAccessor,
                                   "golf_00_ballShot_00.brlan");
    }

    // Wind, distance, hole and icons
    mpWindArrowPane = mpLayout->findPane("N_3dWindPo_00");
    mpWindTextPane = mpLayout->findPane("N_tWind_00");
    mpWindLabelPane = mpLayout->findPane("N_windW3d_00");
    mpWindPane = mpLayout->findPane("N_wind_00");
    mpWindTexts[0] = mpLayout->findTextBox("T_nWind_00");
    mpWindTexts[1] = mpLayout->findTextBox("T_nWind_01");
    mpWindUnitTexts[0] = mpLayout->findTextBox("T_uWind_00");
    mpWindUnitTexts[1] = mpLayout->findTextBox("T_uWind_01");
    mpTotalText = mpLayout->findTextBox("T_total_00");
    mpPinTexts[0] = mpLayout->findTextBox("T_pin_00");
    mpPinTexts[1] = mpLayout->findTextBox("T_pin_01");
    mpHoleTexts[0] = mpLayout->findTextBox("T_hole_00");
    mpHoleTexts[1] = mpLayout->findTextBox("T_hole_01");
    mpButtonPane = mpLayout->findPane("N_AButton_00");
    mpTextPanes[0] = mpLayout->findPane("N_tHole_00");
    mpTextPanes[1] = mpLayout->findPane("N_tPin_00");
    mpContourPane = mpLayout->findPane("N_contour_00");

    // Texts that do not change: "Wind", "High" and "Low"
    mpLayout->findTextBox("T_windW3d_00")->setMessage(pMessage, 0x5A5C, 1);
    mpLayout->findTextBox("T_windW3d_01")->setMessage(pMessage, 0x5A5C, 1);
    mpLayout->findTextBox("T_high_00")->setMessage(pMessage, 0x5BCC, 0);
    mpLayout->findTextBox("T_high_01")->setMessage(pMessage, 0x5BCC, 0);
    mpLayout->findTextBox("T_low_00")->setMessage(pMessage, 0x5BCD, 0);
    mpLayout->findTextBox("T_low_01")->setMessage(pMessage, 0x5BCD, 0);
}

/**
 * @brief Closes the layout at once
 */
void RPGolLytShotInfo::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mState = EState_Closed;

    for (int i = 0; i < BALL_MAX; i++) {
        mBalls[i].type = -1;
    }

    mSide = 0;
    mpLayout->calc();
    mIsWindVisible = true;
}

/**
 * @brief Tests whether the club and the map belong on a side
 */
static inline bool IsShowSide(const RPGolLayoutArg* pArg, int i) {
    if ((pArg->mSide != 0 && i == 1) || (pArg->mSide == 0 && i == 0)) {
        return true;
    }

    return false;
}

/**
 * @brief Opens and closes the layout, and updates each part of it from the
 * argument
 */
void RPGolLytShotInfo::Calc(const RPSportsLayoutArg* pBaseArg) {
    const RPGolLayoutArg* pArg = static_cast<const RPGolLayoutArg*>(pBaseArg);

    // Open the layout
    if (mState == EState_Closed || mState == EState_Out) {
        if (mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpAnms[EAnm_In]);

            if (pArg->mMode == RPGolLayoutArg::EMode_Stroke) {
                RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_ChangeText],
                                              mpTextPanes[0]);
                RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_ChangeText],
                                              mpTextPanes[1]);
                mpAnms[EAnm_ChangeText]->play();
                mpHoleTexts[0]->SetVisible(true);
                mpHoleTexts[1]->SetVisible(true);
            } else {
                RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_TextPin],
                                              mpTextPanes[0]);
                RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_TextPin],
                                              mpTextPanes[1]);
                mpAnms[EAnm_TextPin]->play();
                mpHoleTexts[0]->SetVisible(false);
                mpHoleTexts[1]->SetVisible(false);
            }

            // The frames of these select the pictures, see below
            for (int i = 0; i < SIDE_MAX; i++) {
                RPSysLayout::forceBindAnmObjToPane(mSides[i].pClubAnm,
                                                   mSides[i].pClubIcon);
                mSides[i].pClubAnm->play();
            }

            for (int i = 0; i < SIDE_MAX; i++) {
                RPSysLayout::forceBindAnmObjToPane(mSides[i].pPadAnm,
                                                   mSides[i].pPad);
                mSides[i].pPadAnm->play();
            }

            for (int i = 0; i < BALL_MAX; i++) {
                mBalls[i].type = -1;
            }

            mButtonState = EButtonState_Closed;
            mpAnms[EAnm_In]->play();
            mState = EState_In;
            mIsWindAnm = false;
            mContourState = EContourState_Out;
            RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_OutContour],
                                          mpContourPane);
            mpAnms[EAnm_OutContour]->playFromEnd();
            mIsWindVisible = false;
        }
    }

    // Close the layout
    if (mState == EState_In || mState == EState_Wait) {
        if (!mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpAnms[EAnm_Out]);
            mpAnms[EAnm_Out]->play();
            mState = EState_Out;
        }
    }

    if (mState == EState_In) {
        if (mpAnms[EAnm_In]->isFinished()) {
            mState = EState_Wait;
        }
    }

    if (mState == EState_Out) {
        if (mpAnms[EAnm_Out]->isFinished()) {
            mState = EState_Closed;
        }
    }

    // Not in use, see EState
    if (mState == EState_OutShot) {
        if (mpAnms[EAnm_OutShot]->isFinished()) {
            mState = EState_WaitShot;
        }
    }

    if (mState == EState_InShot) {
        if (mpAnms[EAnm_InShot]->isFinished()) {
            for (int i = 0; i < 2; i++) {
                if (pArg->mMode == RPGolLayoutArg::EMode_Stroke) {
                    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_ChangeText],
                                                    mpTextPanes[i]);
                } else {
                    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_TextPin],
                                                    mpTextPanes[i]);
                }
            }

            mpLayout->unbindAnmObj(mpAnms[EAnm_InShot]);
            mState = EState_Wait;

            for (int i = 0; i < 2; i++) {
                if (pArg->mMode == RPGolLayoutArg::EMode_Stroke) {
                    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_ChangeText],
                                                  mpTextPanes[i]);
                } else {
                    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_TextPin],
                                                  mpTextPanes[i]);
                }
            }
        }
    }

    // Club and map
    for (int i = 0; i < SIDE_MAX; i++) {
        mSides[i].pClubAnm->setFrame(pArg->mClub);
        mSides[i].pPadAnm->setFrame(pArg->mPadFrame);

        bool isShow = IsShowSide(pArg, i);

        if (pArg->mIsHideInfo) {
            isShow = false;
        }

        mSides[i].pClubTexts[0]->setMessage(mpMessage, 0x5A5D, pArg->mClub);
        mSides[i].pClubTexts[1]->setMessage(mpMessage, 0x5A5D, pArg->mClub);

        mSides[i].pClub->SetVisible(isShow);
        mSides[i].pClubIcon->SetVisible(isShow);
        mSides[i].pMapWindow->SetVisible(isShow);

        if (!pArg->mIsMapVisible) {
            mSides[i].pMapWindow->SetVisible(false);
        }
    }

    if (pArg->GetMode() == RPGolLayoutArg::EMode_Target ||
        pArg->GetMode() == RPGolLayoutArg::EMode_Nearpin) {
        // Target practice and nearest to the pin: ten balls
        mpBallsPane->SetVisible(true);
        mpBallsShortPane->SetVisible(false);
        mpBallsTotalPane->SetVisible(true);
    }

    if (pArg->mMode == RPGolLayoutArg::EMode_Onepat) {
        // Putting: five balls
        mpBallsPane->SetVisible(false);
        mpBallsShortPane->SetVisible(true);
        mpBallsTotalPane->SetVisible(true);
    }

    if (pArg->mMode == RPGolLayoutArg::EMode_Stroke) {
        // Stroke play: no counter
        mpBallsPane->SetVisible(false);
        mpBallsShortPane->SetVisible(false);
        mpBallsTotalPane->SetVisible(false);
    }

    if (pArg->GetMode() == RPGolLayoutArg::EMode_Target ||
        pArg->GetMode() == RPGolLayoutArg::EMode_Nearpin ||
        pArg->GetMode() == RPGolLayoutArg::EMode_Onepat) {
        int num = GetBallNum(pArg);

        for (int i = 0; i < num; i++) {
            // The balls are lined up from the right. With ten balls, the lower
            // row comes first
            int idx = 4 - i;
            if (num == BALL_MAX) {
                idx = 9 - i;
            }

            Ball* pBall = &mBalls[idx];
            int type = pArg->mBalls[i];

            if (pBall->type != type) {
                pBall->type = type;

                for (int j = 0; j < EBall_Max; j++) {
                    RPSysLayout::unbindAnmObjToPane(pBall->pAnms[j],
                                                    pBall->pPanes[j]);
                }

                RPSysLayout::forceBindAnmObjToPane(pBall->pAnms[pBall->type],
                                                   pBall->pPanes[pBall->type]);
                pBall->pAnms[pBall->type]->play();

                for (int j = 0; j < EBall_Max; j++) {
                    pBall->pPanes[j]->SetVisible(false);
                }

                pBall->pPanes[pBall->type]->SetVisible(true);
            }
        }

        for (int i = num; i < BALL_MAX; i++) {
            Ball* pBall = &mBalls[i];
            for (int j = 0; j < EBall_Max; j++) {
                pBall->pPanes[j]->SetVisible(false);
            }
        }
    }

    // The animations of the layout also move the panes of the ball 0. Only its
    // own animation counts there.
    for (int i = 0; i < EBall_Max; i++) {
        for (int j = 0; j < EAnm_Max; j++) {
            RPSysLayout::unbindAnmObjToPane(mpAnms[j], mBalls[0].pPanes[i]);
        }
    }

    // Wind speed
    wchar_t text[64];
    RPSysStringUtility::GetStringHalfSizeNumber(
        static_cast<s32>(pArg->GetWindSpeed()), text, 64);
    mpWindTexts[0]->setText(text);
    mpWindTexts[1]->setText(text);
    mpWindUnitTexts[0]->setMessage(mpMessage, 0x5A5C, 2);
    mpWindUnitTexts[1]->setMessage(mpMessage, 0x5A5C, 2);

    // Total points
    if (pArg->mMode == RPGolLayoutArg::EMode_Target) {
        RPSysStringUtility::GetStringHalfSizeNumber(
            static_cast<s32>(pArg->mTrainingTotal), text, 64);
        mpTotalText->setMessage(mpMessage, 0x5B68,
                                !RPSysStringUtility::IsSingular(
                                    static_cast<s32>(pArg->mTrainingTotal)),
                                1, text);
    }

    // Total distance
    if (pArg->mMode == RPGolLayoutArg::EMode_Nearpin) {
        RPSysStringUtility::GetStringHalfSizeNumber(
            pArg->GetTrainingTotal(), 4, 1, text, 64, false,
            RPSysStringUtility::cFillType_HalfWidth);
        mpTotalText->setMessage(
            mpMessage, 0x5B04,
            !RPSysStringUtility::IsSingular(pArg->GetTrainingTotal()), 1, text);
    }

    if (pArg->mMode == RPGolLayoutArg::EMode_Stroke) {
        // Number and par of the hole
        wchar_t par[64];
        RPSysStringUtility::GetStringHalfSizeNumber(pArg->mHoleNo, text, 64);
        RPSysStringUtility::GetStringHalfSizeNumber(pArg->mPar, par, 64);
        mpHoleTexts[0]->setMessage(mpMessage, 0x5A5A, 0, 2, text, par);
        mpHoleTexts[1]->setMessage(mpMessage, 0x5A5A, 0, 2, text, par);
    }

    // Distance to the pin. mIsFeet selects feet in the US version, and meters
    // in the others.
    int plural = !RPSysStringUtility::IsSingular(pArg->GetPinDistance());
    int message;
    if (pArg->mIsFeet) {
        message = 2;
        RPSysStringUtility::GetStringHalfSizeNumber(
            pArg->GetPinDistance(), 2, 1, text, 64, false,
            RPSysStringUtility::cFillType_HalfWidth);
    } else {
        message = 0;
        RPSysStringUtility::GetStringHalfSizeNumber(
            static_cast<s32>(pArg->GetPinDistance()), text, 64);
    }

    mpPinTexts[0]->setMessage(mpMessage, 0x5A5B, message + plural, 1, text);
    mpPinTexts[1]->setMessage(mpMessage, 0x5A5B, message + plural, 1, text);

    // A Button icon
    if (mButtonState == EButtonState_Closed ||
        mButtonState == EButtonState_Out) {
        if (pArg->mIsAButton) {
            mpLayout->unbindAnmObj(mpAnms[EAnm_InAButton]);
            mpLayout->unbindAnmObj(mpAnms[EAnm_OutAButton]);
            RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_InAButton], mpButtonPane);
            mpAnms[EAnm_InAButton]->play();
            mButtonState = EButtonState_In;
        }
    }

    if (mButtonState == EButtonState_In || mButtonState == EButtonState_Wait) {
        if (!pArg->mIsAButton) {
            mpLayout->unbindAnmObj(mpAnms[EAnm_InAButton]);
            mpLayout->unbindAnmObj(mpAnms[EAnm_OutAButton]);

            if (pArg->mIsHideInfo) {
                mButtonState = EButtonState_Closed;
            } else {
                RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_OutAButton],
                                              mpButtonPane);
                mpAnms[EAnm_OutAButton]->play();
                mButtonState = EButtonState_Out;
            }
        }
    }

    if (mButtonState == EButtonState_In) {
        if (mpAnms[EAnm_InAButton]->isFinished()) {
            mButtonState = EButtonState_Wait;
        }
    }

    if (mButtonState == EButtonState_Out) {
        if (mpAnms[EAnm_OutAButton]->isFinished()) {
            mButtonState = EButtonState_Closed;
        }
    }

    // Pulse of the wind text
    if (pArg->mIsWindChanged) {
        if (!mIsWindAnm) {
            RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_Wind], mpWindTextPane);
            RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Wind], mpWindTextPane);
            mpAnms[EAnm_Wind]->play();
            mIsWindAnm = true;
        }
    } else if (mIsWindAnm) {
        RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_Wind], mpWindTextPane);
        mIsWindAnm = false;
    }

    // Legend for the heights of the green
    if (pArg->mIsContour) {
        if (mContourState == EContourState_Out) {
            RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_OutContour],
                                            mpContourPane);
            RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_InContour],
                                          mpContourPane);
            mpAnms[EAnm_InContour]->play();
            mContourState = EContourState_In;
        }
    } else if (mContourState == EContourState_In) {
        RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_InContour], mpContourPane);
        RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_OutContour], mpContourPane);
        mpAnms[EAnm_OutContour]->play();
        mContourState = EContourState_Out;
    }

    bool isWindVisible = pArg->mIsWindVisible;
    mpWindPane->SetVisible(isWindVisible);
    mIsWindVisible = isWindVisible;

    mpLayout->calc();

    // For the draw functions
    mSide = pArg->mSide;
    mIsShowInfo = !pArg->mIsHideInfo;
    mIsMapVisible = pArg->mIsMapVisible;
}

/**
 * @brief Draws the parts that lie under the map and the wind arrow
 */
void RPGolLytShotInfo::Draw() {
    if (mIsShowInfo) {
        // DrawFront draws these later
        mSides[mSide].pMapFrame->SetVisible(false);
        mpWindLabelPane->SetVisible(false);
        mpWindTextPane->SetVisible(false);
        mpLayout->draw();
    }
}

/**
 * @brief Draws the parts that lie over the map and the wind arrow
 */
void RPGolLytShotInfo::DrawFront() {
    if (mIsShowInfo) {
        if (mIsMapVisible) {
            mSides[mSide].pMapFrame->SetVisible(true);
            mSides[mSide].pMapFrame->Draw(*mpLayout->getDrawInfo());
        }

        if (mIsWindVisible) {
            mpWindLabelPane->SetVisible(true);
            mpWindLabelPane->Draw(*mpLayout->getDrawInfo());
            mpWindTextPane->SetVisible(true);
            mpWindTextPane->Draw(*mpLayout->getDrawInfo());
        }
    }
}

bool RPGolLytShotInfo::IsClosed() {
    return mState == EState_Closed;
}

/**
 * @brief Gets the matrix of the map window
 *
 * @param side Side of the screen, an index of mSides
 */
nw4r::math::MTX34 RPGolLytShotInfo::GetMapMtx(u8 side) {
    mSides[side].pMapWindow->CalculateMtx(*mpLayout->getDrawInfo());
    return mSides[side].pMapWindow->GetGlobalMtx();
}

/**
 * @brief Gets the matrix of the pane that holds the wind arrow
 */
nw4r::math::MTX34 RPGolLytShotInfo::GetWindMtx() {
    mpWindArrowPane->CalculateMtx(*mpLayout->getDrawInfo());
    return mpWindArrowPane->GetGlobalMtx();
}
