#include <Pack/RPSports/RPGolScene/RPGolLytParts.h>

#include <Pack/RPSports/RPGolScene/RPGolLayoutArg.h>

#include <cstdio>

// The layouts get the common argument type, but golf always passes its own
#define GOL_ARG(p) static_cast<const RPGolLayoutArg*>(p)

/******************************************************************************
 *
 * RPGolLytHoleDemo
 *
 ******************************************************************************/

void RPGolLytHoleDemo::Init(RPSysLytResAccessor* pAccessor,
                            RPSysMessage* pMessage) {
    mpMessage = pMessage;

    mpLayout = RPSysLayout::create(NULL, pAccessor, "glfHoleDemo_00.brlyt");
    mpInAnm = mpLayout->createAnmObj(NULL, pAccessor,
                                     "glfHoleDemo_00_in_00.brlan");
    mpOutAnm = mpLayout->createAnmObj(NULL, pAccessor,
                                      "glfHoleDemo_00_out_00.brlan");

    mpHoleTexts[0] = mpLayout->findTextBox("T_hole_00");
    mpHoleTexts[1] = mpLayout->findTextBox("T_hole_01");

    mState = EState_Closed;
}

/**
 * @brief Closes the layout at once
 */
void RPGolLytHoleDemo::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mState = EState_Closed;
}

/**
 * @brief Opens and closes the layout, and writes the number and the par of the
 * hole
 */
void RPGolLytHoleDemo::Calc(const RPSportsLayoutArg* pBaseArg) {
    const RPGolLayoutArg* pArg = GOL_ARG(pBaseArg);

    if (mState == EState_Closed || mState == EState_Out) {
        if (mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpInAnm);
            mpInAnm->play();
            mState = EState_In;
        }
    }

    if (mState == EState_In || mState == EState_Wait) {
        if (!mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpOutAnm);
            mpOutAnm->play();
            mState = EState_Out;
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

    wchar_t hole[32];
    wchar_t par[32];
    RPSysStringUtility::GetStringHalfSizeNumber(pArg->mHoleNo, hole, 32);
    RPSysStringUtility::GetStringHalfSizeNumber(pArg->mPar, par, 32);

    mpHoleTexts[0]->setMessage(mpMessage, 0x5A46, 0, 2, hole, par);
    mpHoleTexts[1]->setMessage(mpMessage, 0x5A46, 0, 2, hole, par);

    mpLayout->calc();
}

void RPGolLytHoleDemo::Draw() {
    mpLayout->draw();
}

bool RPGolLytHoleDemo::IsClosed() {
    return mState == EState_Closed;
}

/******************************************************************************
 *
 * RPGolLytHoleOutText
 *
 ******************************************************************************/

void RPGolLytHoleOutText::Init(RPSysLytResAccessor* pAccessor,
                               RPSysMessage* pMessage) {
    mpMessage = pMessage;

    for (int i = 0; i < ITEM_MAX; i++) {
        char name[256];
        Item* pItem = &mItems[i];

        std::sprintf(name, "glfHoleOutText_%02d.brlyt", i);
        pItem->pLayout = RPSysLayout::create(NULL, pAccessor, name);

        for (int j = 0; j < 3; j++) {
            std::sprintf(name, "T_holeOut_%02d", j);
            pItem->pTexts[j] = pItem->pLayout->findTextBox(name);
        }

        std::sprintf(name, "glfHoleOutText_%02d_holeOut_00.brlan", i);
        pItem->pAnm = pItem->pLayout->createAnmObj(NULL, pAccessor, name);
    }

    mState = EState_Closed;
}

/**
 * @brief Closes the layout at once
 */
void RPGolLytHoleOutText::Reset() {
    for (int i = 0; i < ITEM_MAX; i++) {
        Item* pItem = &mItems[i];
        pItem->pLayout->reset();
        pItem->pLayout->unbindAllAnmObj();
    }

    mState = EState_Closed;
    mItem = 0;
}

/**
 * @brief Shows the result once, with an effect for a birdie or better
 * @details The layout closes by itself after the animation. It would open again
 * in the next frame, but RPGolLayoutManager::IsFinished drops it first.
 */
void RPGolLytHoleOutText::Calc(const RPSportsLayoutArg* pBaseArg) {
    const RPGolLayoutArg* pArg = GOL_ARG(pBaseArg);

    // Design for each named result
    const int items[EName_Max] = {0, 0, 0, 0, 1, 2, 2, 2};

    int item;
    if (pArg->mResult >= RPGolLayoutArg::RESULT_NAME) {
        item = items[pArg->mResult - RPGolLayoutArg::RESULT_NAME];
    } else {
        // A number
        item = 3;
    }
    mItem = item;

    Item* pItem = &mItems[mItem];
    bool isStart = false;

    if (mState == EState_Closed || mState == EState_Out) {
        if (mIsOpen) {
            pItem->pLayout->unbindAllAnmObj();
            pItem->pLayout->bindAnmObj(pItem->pAnm);
            pItem->pAnm->play();
            mState = EState_In;
            isStart = true;
        }
    }

    if (mState == EState_In || mState == EState_Wait) {
        if (!mIsOpen) {
            mState = EState_Closed;
        }
    }

    if (mState == EState_In) {
        if (pItem->pAnm->isFinished()) {
            mState = EState_Closed;
        }
    }

    // EName_Max stands for a number
    int message = pArg->mResult >= RPGolLayoutArg::RESULT_NAME
                      ? pArg->mResult - RPGolLayoutArg::RESULT_NAME
                      : EName_Max;

    for (int i = 0; i < 3; i++) {
        if (message == EName_Max) {
            wchar_t score[32];
            RPSysStringUtility::GetStringHalfSizeNumber(pArg->mResult, score,
                                                        32, true);
            pItem->pTexts[i]->setText(score);
        } else {
            pItem->pTexts[i]->setMessage(mpMessage, 0x5A6E, message);
        }
    }

    pItem->pLayout->calc();

    // Particles at the place of the text
    if (isStart) {
        const char* pEffectName = NULL;
        if (pArg->mResult == RPGolLayoutArg::RESULT_NAME + EName_Albatross) {
            pEffectName = "Gol_2d_albat";
        }
        if (pArg->mResult == RPGolLayoutArg::RESULT_NAME + EName_Eagle) {
            pEffectName = "Gol_2d_eagle";
        }
        if (pArg->mResult == RPGolLayoutArg::RESULT_NAME + EName_Birdie) {
            pEffectName = "Gol_2d_birdie";
        }

        if (pEffectName != NULL) {
            nw4r::math::MTX34 mtx = pItem->pTexts[0]->GetGlobalMtx();

            RPSysEffect effect(pEffectName, mEffectScene, 0);
            effect.create();
            effect.setPos(nw4r::math::VEC3(mtx._03, mtx._13, mtx._23));
            effect.update();
        }
    }
}

void RPGolLytHoleOutText::Draw() {}

void RPGolLytHoleOutText::DrawFrontView() {
    mItems[mItem].pLayout->draw();
}

bool RPGolLytHoleOutText::IsClosed() {
    return mState == EState_Closed;
}

/******************************************************************************
 *
 * RPGolLytTargetPoint
 *
 ******************************************************************************/

void RPGolLytTargetPoint::Init(RPSysLytResAccessor* pAccessor,
                               RPSysMessage* pMessage) {
    mpMessage = pMessage;

    mpLayout = RPSysLayout::create(NULL, pAccessor, "glfTargetPoint_00.brlyt");
    mpAnm = mpLayout->createAnmObj(NULL, pAccessor,
                                   "glfTargetPoint_00_point_00.brlan");

    mpShadow = mpLayout->findTextBox("T_point_01");
    mpText = mpLayout->findTextBox("T_point_00");

    mState = EState_Closed;
}

/**
 * @brief Closes the layout at once
 */
void RPGolLytTargetPoint::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mState = EState_Closed;
}

/**
 * @brief Shows the points of the shot once
 * @details The layout closes by itself after the animation. It would open again
 * in the next frame, but RPGolLayoutManager::IsFinished drops it first.
 */
void RPGolLytTargetPoint::Calc(const RPSportsLayoutArg* pBaseArg) {
    const RPGolLayoutArg* pArg = GOL_ARG(pBaseArg);

    if (mState == EState_Closed || mState == EState_Out) {
        if (mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpAnm);
            mpAnm->play();
            mState = EState_In;
        }
    }

    if (mState == EState_In || mState == EState_Wait) {
        if (!mIsOpen) {
            mState = EState_Closed;
        }
    }

    if (mState == EState_In) {
        if (mpAnm->isFinished()) {
            mState = EState_Closed;
        }
    }

    // The messages are not in the order of the points. RPGolTarget gives no
    // other points than these.
    int message = -1;
    if (pArg->mTargetPoint == 0) {
        message = 0;
    }
    if (pArg->mTargetPoint == 10) {
        message = 1;
    }
    if (pArg->mTargetPoint == 25) {
        message = 2;
    }
    if (pArg->mTargetPoint == 50) {
        message = 3;
    }
    if (pArg->mTargetPoint == 100) {
        message = 4;
    }
    if (pArg->mTargetPoint == 75) {
        message = 5;
    }

    // Color for each message: one for a miss, one for most points, one for 100
    const u32 colors[6] = {0, 1, 1, 1, 2, 1};

    mpShadow->setMessage(mpMessage, 0x5B69, message);
    mpText->setMessage(mpMessage, 0x5B69, message);
    mpLayout->changeFontColor(mpText, colors[message]);

    mpLayout->calc();
}

void RPGolLytTargetPoint::Draw() {
    mpLayout->draw();
}

bool RPGolLytTargetPoint::IsClosed() {
    return mState == EState_Closed;
}

/******************************************************************************
 *
 * RPGolLytShotNumber
 *
 ******************************************************************************/

void RPGolLytShotNumber::Init(RPSysLytResAccessor* pAccessor,
                              RPSysMessage* pMessage) {
    mpMessage = pMessage;

    mpLayout = RPSysLayout::create(NULL, pAccessor, "glfShotNumber_00.brlyt");
    mpInAnm = mpLayout->createAnmObj(NULL, pAccessor,
                                     "glfShotNumber_00_in_00.brlan");
    mpOutAnm = mpLayout->createAnmObj(NULL, pAccessor,
                                      "glfShotNumber_00_out_00.brlan");

    mpShotTexts[0] = mpLayout->findTextBox("T_shot_00");
    mpShotTexts[1] = mpLayout->findTextBox("T_shot_01");
    mpShotTexts[2] = mpLayout->findTextBox("T_shot_02");

    mState = EState_Closed;
}

/**
 * @brief Closes the layout at once
 */
void RPGolLytShotNumber::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mState = EState_Closed;
}

/**
 * @brief Opens and closes the layout, and writes the number of the stroke
 */
void RPGolLytShotNumber::Calc(const RPSportsLayoutArg* pBaseArg) {
    const RPGolLayoutArg* pArg = GOL_ARG(pBaseArg);

    if (mState == EState_Closed || mState == EState_Out) {
        if (mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpInAnm);
            mpInAnm->play();
            mState = EState_In;
        }
    }

    if (mState == EState_In || mState == EState_Wait) {
        if (!mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpOutAnm);
            mpOutAnm->play();
            mState = EState_Out;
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

    wchar_t shot[32];
    RPSysStringUtility::GetStringHalfSizeNumber(pArg->mShotNo, shot, 32);

    mpShotTexts[0]->setMessage(mpMessage, 0x5A50, 0, 1, shot);
    mpShotTexts[1]->setMessage(mpMessage, 0x5A50, 0, 1, shot);
    mpShotTexts[2]->setMessage(mpMessage, 0x5A50, 0, 1, shot);

    mpLayout->calc();
}

void RPGolLytShotNumber::Draw() {
    mpLayout->draw();
}

bool RPGolLytShotNumber::IsClosed() {
    return mState == EState_Closed;
}

/******************************************************************************
 *
 * RPGolLytStartPoint
 *
 ******************************************************************************/

void RPGolLytStartPoint::Init(RPSysLytResAccessor* pAccessor,
                              RPSysMessage* pMessage) {
    mpMessage = pMessage;

    mpLayout = RPSysLayout::create(NULL, pAccessor, "glfStartPoint_00.brlyt");
    mpAnm = mpLayout->createAnmObj(NULL, pAccessor,
                                   "glfStartPoint_00_startPoint_00.brlan");

    mpTexts[0] = mpLayout->findTextBox("T_startPoint_00");
    mpTexts[1] = mpLayout->findTextBox("T_startPoint_01");
    mpTexts[2] = mpLayout->findTextBox("T_startPoint_02");

    mState = EState_Closed;
}

/**
 * @brief Closes the layout at once
 */
void RPGolLytStartPoint::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mState = EState_Closed;
}

/**
 * @brief Shows the number of the round once
 * @details The layout closes by itself after the animation. It would open again
 * in the next frame, but RPGolLayoutManager::IsFinished drops it first.
 */
void RPGolLytStartPoint::Calc(const RPSportsLayoutArg* pBaseArg) {
    const RPGolLayoutArg* pArg = GOL_ARG(pBaseArg);

    if (mState == EState_Closed || mState == EState_Out) {
        if (mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpAnm);
            mpAnm->play();
            mState = EState_In;
        }
    }

    if (mState == EState_In || mState == EState_Wait) {
        if (!mIsOpen) {
            mState = EState_Closed;
        }
    }

    if (mState == EState_In) {
        if (mpAnm->isFinished()) {
            mState = EState_Closed;
            mpLayout->unbindAllAnmObj();
        }
    }

    wchar_t point[32];
    RPSysStringUtility::GetStringHalfSizeNumber(pArg->mStartPoint, point, 32);

    mpTexts[0]->setMessage(mpMessage, 0x5AA0, 0, 1, point);
    mpTexts[1]->setMessage(mpMessage, 0x5AA0, 0, 1, point);
    mpTexts[2]->setMessage(mpMessage, 0x5AA0, 0, 1, point);

    mpLayout->calc();
}

void RPGolLytStartPoint::Draw() {
    mpLayout->draw();
}

bool RPGolLytStartPoint::IsClosed() {
    return mState == EState_Closed;
}

/******************************************************************************
 *
 * RPGolLytGiveUp
 *
 ******************************************************************************/

void RPGolLytGiveUp::Init(RPSysLytResAccessor* pAccessor,
                          RPSysMessage* pMessage) {
    mpMessage = pMessage;

    mpLayout = RPSysLayout::create(NULL, pAccessor, "glfGiveUp_00.brlyt");
    mpAnm = mpLayout->createAnmObj(NULL, pAccessor,
                                   "glfGiveUp_00_giveUp_00.brlan");

    mpGiveUpTexts[0] = mpLayout->findTextBox("T_giveUp_00");
    mpGiveUpTexts[1] = mpLayout->findTextBox("T_giveUp_01");
    mpGiveUpTexts[2] = mpLayout->findTextBox("T_giveUp_02");
    mpScoreTexts[0] = mpLayout->findTextBox("T_score_00");
    mpScoreTexts[1] = mpLayout->findTextBox("T_score_01");
    mpScoreTexts[2] = mpLayout->findTextBox("T_score_02");

    mState = EState_Closed;
}

/**
 * @brief Closes the layout at once
 */
void RPGolLytGiveUp::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mState = EState_Closed;
}

/**
 * @brief Shows "Give up" and the score, relative to par, once
 * @details The layout closes by itself after the animation. It would open again
 * in the next frame, but RPGolLayoutManager::IsFinished drops it first.
 */
void RPGolLytGiveUp::Calc(const RPSportsLayoutArg* pBaseArg) {
    const RPGolLayoutArg* pArg = GOL_ARG(pBaseArg);

    if (mState == EState_Closed || mState == EState_Out) {
        if (mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpAnm);
            mpAnm->play();
            mState = EState_In;
        }
    }

    if (mState == EState_In || mState == EState_Wait) {
        if (!mIsOpen) {
            mState = EState_Closed;
        }
    }

    if (mState == EState_In) {
        if (mpAnm->isFinished()) {
            mState = EState_Closed;
            mpLayout->unbindAllAnmObj();
        }
    }

    wchar_t score[32];
    RPSysStringUtility::GetStringHalfSizeNumber(pArg->mGiveUpScore, score, 32,
                                                true);

    mpGiveUpTexts[0]->setMessage(mpMessage, 0x5A78, 0);
    mpGiveUpTexts[1]->setMessage(mpMessage, 0x5A78, 0);
    mpGiveUpTexts[2]->setMessage(mpMessage, 0x5A78, 0);

    mpScoreTexts[0]->setText(score);
    mpScoreTexts[1]->setText(score);
    mpScoreTexts[2]->setText(score);

    mpLayout->calc();
}

void RPGolLytGiveUp::Draw() {
    mpLayout->draw();
}

bool RPGolLytGiveUp::IsClosed() {
    return mState == EState_Closed;
}

/******************************************************************************
 *
 * RPGolLytLiePinTA
 *
 ******************************************************************************/

void RPGolLytLiePinTA::Init(RPSysLytResAccessor* pAccessor,
                            RPSysMessage* pMessage) {
    mpMessage = pMessage;

    mpLayout = RPSysLayout::create(NULL, pAccessor, "glfLiePinTA_00.brlyt");
    mpAnms[EAnm_In] = mpLayout->createAnmObj(NULL, pAccessor,
                                             "glfLiePinTA_00_in_00.brlan");
    mpAnms[EAnm_Out] = mpLayout->createAnmObj(NULL, pAccessor,
                                              "glfLiePinTA_00_out_00.brlan");
    mpAnms[EAnm_TryAgain] = mpLayout->createAnmObj(
        NULL, pAccessor, "glfLiePinTA_00_tryAgain_00.brlan");

    mpTryAgainPane = mpLayout->findPane("N_tTryAgain_00");
    mpLieTexts[0] = mpLayout->findTextBox("T_lie_00");
    mpLieTexts[1] = mpLayout->findTextBox("T_lie_01");
    mpPinTexts[0] = mpLayout->findTextBox("T_pin_00");
    mpPinTexts[1] = mpLayout->findTextBox("T_pin_01");

    mpLayout->findTextBox("T_tryAgain_00")->setMessage(pMessage, 0x5AB4, 0);
    mpLayout->findTextBox("T_tryAgain_01")->setMessage(pMessage, 0x5AB4, 0);
    mpLayout->findTextBox("T_tryAgain_02")->setMessage(pMessage, 0x5AB4, 0);

    mState = EState_Closed;
}

/**
 * @brief Closes the layout at once
 */
void RPGolLytLiePinTA::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mState = EState_Closed;
}

/**
 * @brief Opens and closes the layout, and writes the lie and the distance to
 * the pin
 */
void RPGolLytLiePinTA::Calc(const RPSportsLayoutArg* pBaseArg) {
    int anm = EAnm_In;

    // Not const, because mIsFeet changes for a moment, see below
    RPGolLayoutArg* pArg = const_cast<RPGolLayoutArg*>(GOL_ARG(pBaseArg));

    if (pArg->mIsTryAgain) {
        anm = EAnm_TryAgain;
    }

    if (mState == EState_Closed || mState == EState_Out) {
        if (mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpAnms[anm]);
            mpAnms[anm]->play();
            mState = EState_In;

            if (anm == EAnm_TryAgain) {
                mpTryAgainPane->SetVisible(true);
            } else {
                mpTryAgainPane->SetVisible(false);
            }
        }
    }

    if (mState == EState_In || mState == EState_Wait) {
        if (!mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpAnms[EAnm_Out]);
            mpAnms[EAnm_Out]->play();
            mState = EState_Out;
        }
    }

    if (mState == EState_In) {
        if (mpAnms[anm]->isFinished()) {
            mState = EState_Wait;
        }
    }

    if (mState == EState_Out) {
        if (mpAnms[EAnm_Out]->isFinished()) {
            mState = EState_Closed;
        }
    }

    mpLieTexts[0]->setMessage(mpMessage, 0x5A64, pArg->mLie);
    mpLieTexts[1]->setMessage(mpMessage, 0x5A64, pArg->mLie);

    // mIsFeet selects the short unit with a decimal: feet in the US version,
    // and meters in the others. The training games use it for every distance.
    u32 group;
    bool isFeet = pArg->mIsFeet;
    if (pArg->GetMode() == RPGolLayoutArg::EMode_Target ||
        pArg->GetMode() == RPGolLayoutArg::EMode_Nearpin ||
        pArg->GetMode() == RPGolLayoutArg::EMode_Onepat) {
        pArg->mIsFeet = true;
    }

    f32 distance = pArg->GetPinDistance();

    wchar_t text[64];
    RPSysStringUtility::GetStringHalfSizeNumber(
        distance, 2, 1, text, 64, false,
        RPSysStringUtility::cFillType_HalfWidth);
    u32 message = !RPSysStringUtility::IsSingular(
        RPSysStringUtility::GetFloat(text));

    if (pArg->mIsOutOfRange) {
        // Off the green in the training: the distance is a fixed penalty
        group = 0x5B0F;
        message = 1;
    } else if (pArg->mIsFeet) {
        group = 0x5A66;
    } else {
        // Yards, as a whole number
        group = 0x5A65;
        RPSysStringUtility::GetStringHalfSizeNumber(static_cast<s32>(distance),
                                                    text, 64);
    }

    mpPinTexts[0]->setMessage(mpMessage, group, message, 1, text);
    mpPinTexts[1]->setMessage(mpMessage, group, message, 1, text);

    pArg->mIsFeet = isFeet;

    // The ball goes back from there, so its distance does not matter
    if (pArg->GetLie() == RPGolLayoutArg::ELie_OB ||
        pArg->GetLie() == RPGolLayoutArg::ELie_Water) {
        mpPinTexts[0]->SetVisible(false);
        mpPinTexts[1]->SetVisible(false);
    } else {
        mpPinTexts[0]->SetVisible(true);
        mpPinTexts[1]->SetVisible(true);
    }

    mpLayout->calc();
}

void RPGolLytLiePinTA::Draw() {
    mpLayout->draw();
}

bool RPGolLytLiePinTA::IsClosed() {
    return mState == EState_Closed;
}
