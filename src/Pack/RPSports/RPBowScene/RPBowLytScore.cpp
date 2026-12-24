#include <Pack/RPSports/RPBowScene/RPBowLytScore.h>
#include <Pack/RPSports/RPBowScene/RPBowSceneContext.h>

#include <egg/gfxe.h>

#include <cwchar>

// If set, IsSplit is always true (owned by RPBowScene.cpp)
extern u8 gBowIsAllSplit;

//! Position of the card by TV mode (standard, wide), by card (small, full), by
//! number of players, and by hand (left, right): x, y pairs
f32 gBowScorePos[2][2][4][4] = {
    {
        {
            {-10.0f, 222.0f, 360.0f, 222.0f},
            {-10.0f, 222.0f, 360.0f, 222.0f},
            {-10.0f, 222.0f, 360.0f, 222.0f},
            {-10.0f, 222.0f, 360.0f, 222.0f},
        },
        {
            {0.0f, -50.0f, 0.0f, -50.0f},
            {0.0f, -25.0f, 0.0f, -25.0f},
            {0.0f, 10.0f, 0.0f, 10.0f},
            {0.0f, 45.0f, 0.0f, 45.0f},
        },
    },
    {
        {
            {-25.0f, 222.0f, 550.0f, 222.0f},
            {-25.0f, 222.0f, 550.0f, 222.0f},
            {-25.0f, 222.0f, 550.0f, 222.0f},
            {-25.0f, 222.0f, 550.0f, 222.0f},
        },
        {
            {67.0f, -57.0f, 67.0f, -57.0f},
            {67.0f, -36.0f, 67.0f, -36.0f},
            {67.0f, -10.0f, 67.0f, -10.0f},
            {67.0f, 0.0f, 67.0f, 0.0f},
        },
    },
};

//! Position of the frames from the card by TV mode: x, y
f32 gBowScoreFrameOffset[2][2] = {
    {-227.0f, -43.0f},
    {-311.0f, -43.0f},
};

//! X shift of the small card on the right side by TV mode, for the tenth frame,
//! which is wider
f32 gBowScoreLastFrameShiftX[2] = {-23.0f, -20.0f};

//! Y of the card with four players, on a wide screen at the end of the game
f32 gBowScoreFourPlayersY = 36.0f;

// Gets the current screen of RPGrpRenderer
extern "C" RPGrpScreen* RPSportsLytBwgGlfScorecardGetScreen();

RPBowLytScore::~RPBowLytScore() {}

/**
 * @brief Creates the Mii icons of the players
 */
void RPBowLytScore::Configure() {
    for (int i = 0; i < PLAYER_MAX; i++) {
        RPSysKokeshiGenInfo info;
        GXColor color = {0, 0, 0, 0};

        info.SetGenType(RPSysKokeshiManager::cGenType_Player);
        info.SetPlayerNo(i);
        info.SetWidth(48);
        info.SetHeight(48);
        info.SetIconBGType((RFLIconBGType)1);
        info.SetIconBGColor(color);
        info.SetOverSampling(true);

        mpIcons[i] = new RPSysKokeshiIcon(&info);
    }
    mCaptureFrameY = 50.0f;
    mCaptureShiftY = -50.0f;
}

/**
 * @brief Builds the layouts and finds their panes
 *
 * @param pAcc Layout resource accessor
 * @param pMessage Messages of the Bowling scene
 */
void RPBowLytScore::Init(RPSysLytResAccessor* pAcc, RPSysMessage* pMessage) {
    mpMessage = pMessage;
    mpLayout = RPSysLayout::create(NULL, pAcc, "score_00.brlyt");

    // Frame headers
    char buf[64];
    for (int i = 0; i < FRAME_MAX; i++) {
        sprintf(buf, "P_frameBG%02d_00", i + 1);
        mpFrameBGP[i] = mpLayout->findPane(buf);

        sprintf(buf, "T_frame%02d_00", i + 1);
        mpFrameT[i] = mpLayout->findTextBox(buf);
    }

    mpFrameBGP[FRAME_SMALL_LAST] = mpLayout->findPane("P_frameBG10_01");
    mpFrameT[FRAME_SMALL_LAST] = mpLayout->findTextBox("T_frame10_01");

    // Player rows
    for (int i = 0; i < PLAYER_MAX; i++) {
        sprintf(buf, "P_playerBG_%02d", i);
        mpPlayerBGP[i] = mpLayout->findPicture(buf);
    }

    mpScoreRootP = mpLayout->findPane("N_scoreRoot_00");
    mScoreRoot.x = mpScoreRootP->GetTranslate().x;
    mScoreRoot.y = mpScoreRootP->GetTranslate().y;
    mScoreRoot.z = mpScoreRootP->GetTranslate().z;
    mpRootPane = mpLayout->findPane("RootPane");

    // Frames. The last two are a tenth frame, with three throws.
    for (int p = 0; p < PLAYER_MAX; p++) {
        for (int f = 0; f < FRAME_PANE_NUM; f++) {
            if (f < FRAME_MAX - 1) {
                mFrames[p][f].layout =
                    RPSysLayout::create(NULL, pAcc, "score_01.brlyt");
            } else {
                mFrames[p][f].layout =
                    RPSysLayout::create(NULL, pAcc, "score_02.brlyt");
            }

            mFrames[p][f].scoreBG =
                mFrames[p][f].layout->findPane("P_scoreBG_00");
            mFrames[p][f].rootPane = mFrames[p][f].layout->findPane("RootPane");
            mFrames[p][f].alpha = mFrames[p][f].scoreBG->GetAlpha();

            mFrames[p][f].rootX = mpFrameBGP[f]->GetTranslate().x;
            mFrames[p][f].rootY = mpPlayerBGP[p]->GetTranslate().y;

            for (int t = 0; t < 3; t++) {
                sprintf(buf, "T_throw%d_00", t + 1);
                mFrames[p][f].throwT[t] =
                    mFrames[p][f].layout->findTextBox(buf);

                sprintf(buf, "P_strike%d_00", t + 1);
                mFrames[p][f].strikeP[t] = mFrames[p][f].layout->findPane(buf);

                sprintf(buf, "P_spare%d_00", t + 1);
                mFrames[p][f].spareP[t] = mFrames[p][f].layout->findPane(buf);
            }

            mFrames[p][f].totalT =
                mFrames[p][f].layout->findTextBox("T_total_00");
        }
    }

    // Mii icons
    for (int p = 0; p < PLAYER_MAX; p++) {
        sprintf(buf, "N_playerIcon_%02d", p);
        mpPlayerIconP[p] = mpLayout->findPane(buf);
        mpIcons[p]->LoadResource(NULL);
    }

    mAnimationState = EState_Closed;
}

/**
 * @brief Closes the card without an animation
 *
 * The tenth frames of the small card are not reset.
 */
void RPBowLytScore::Reset() {
    mpLayout->reset();

    for (int p = 0; p < PLAYER_MAX; p++) {
        for (int f = 0; f < FRAME_MAX; f++) {
            mFrames[p][f].layout->reset();
        }
    }

    mFrameNum = 0;
    mFirstFrame = 0;
    mPlayerNum = 0;
    mAnimationState = EState_Closed;
}

/**
 * @brief Gets the score of one frame of a player
 */
static inline const BowlingRoundData* GetRound(const SceneContext* pContext,
                                               int p, int r) {
    return &pContext->mRounds[p][r];
}

/**
 * @brief Tests whether the pins left standing are a split
 *
 * The first pin must be down, and there must be an empty column between two
 * columns with standing pins.
 */
static inline bool IsSplit(const PinStatus* pPins) {
    if (gBowIsAllSplit) {
        return true;
    }

    if (pPins->pinBits[0] & 1) {
        return false;
    }

    // Column of each pin, from left to right
    int columns[10] = {3, 2, 4, 1, 3, 5, 0, 2, 4, 6};
    u32 mask = 0;
    for (int i = 0; i < pPins->pinCount; i++) {
        if (pPins->pinBits[i / 30] & (1 << (i % 30))) {
            mask |= 1 << columns[i];
        }
    }

    for (int c = 0; c < 5; c++) {
        if ((mask & (1 << c)) && !(mask & (1 << (c + 1)))) {
            for (int k = c + 2; k < 7; k++) {
                if (mask & (1 << k)) {
                    return true;
                }
            }
        }
    }

    return false;
}

/**
 * @brief Opens and closes the card as requested, and fills in the score
 *
 * @param pArg Really a SceneContext
 */
void RPBowLytScore::Calc(const RPSportsLayoutArg* pArg) {
    const SceneContext* pContext = reinterpret_cast<const SceneContext*>(pArg);

    int playerNum = pContext->playerNum;
    int hand = pContext->isRightHand;
    mPlayerNum = playerNum;
    int allFrames = pContext->showAllFrames;
    int tvIdx = EGG::Screen::GetTVMode() != EGG::Screen::TV_MODE_STD;

    // Place the card. The small one is on the side of the player's hand.
    f32* pPosTable = gBowScorePos[tvIdx][allFrames][playerNum - 1];
    nw4r::math::VEC2 pos;
    pos.x = pPosTable[hand * 2];
    pos.y = pPosTable[hand * 2 + 1];

    if (tvIdx && pContext->showScorecard) {
        if (playerNum == 4) {
            pos.y = gBowScoreFourPlayersY;
        }
        if (playerNum == 3) {
            pos.y = 0.0f;
        }
    }

    if (allFrames == 0 && hand != 0 &&
        pContext->mCurrentRound - 2 >= FRAME_MAX - SMALL_FRAME_NUM) {
        pos.x += gBowScoreLastFrameShiftX[tvIdx];
    }

    // The small card slides the other way on the right side
    bool reverse = hand != 0 && allFrames == 0;

    // -1 starts at the last frame, so there is no animation
    int startFrame = pContext->skipAnm ? -1 : 0;
    mpLayout->reverseDynAnmHDirection(reverse);

    if (mAnimationState == EState_Closed || mAnimationState == EState_Out) {
        if (mIsOpen) {
            mpLayout->startDynAnmIn(startFrame);
            for (int p = 0; p < PLAYER_MAX; p++) {
                for (int f = 0; f < FRAME_PANE_NUM; f++) {
                    mFrames[p][f].layout->startDynAnmIn(startFrame);
                    mFrames[p][f].layout->reverseDynAnmHDirection(reverse);
                }
            }
            mAnimationState = EState_In;
        }
    }

    if (mAnimationState == EState_In || mAnimationState == EState_Wait) {
        if (!mIsOpen) {
            mpLayout->startDynAnmOut(startFrame);
            for (int p = 0; p < PLAYER_MAX; p++) {
                for (int f = 0; f < FRAME_PANE_NUM; f++) {
                    mFrames[p][f].layout->startDynAnmOut(startFrame);
                    mFrames[p][f].layout->reverseDynAnmHDirection(reverse);
                }
            }
            mAnimationState = EState_Out;
        }
    }

    if (mAnimationState == EState_In) {
        if (mpLayout->isFinishedDynAnmIn()) {
            mAnimationState = EState_Wait;
        }
    }

    if (mAnimationState == EState_Out) {
        if (mpLayout->isFinishedDynAnmOut()) {
            mAnimationState = EState_Closed;
        }
    }

    const wchar_t* numbers[] = {L"0", L"1", L"2", L"3", L"4", L"5",
                                L"6", L"7", L"8", L"9", L"10"};
    // Circled digits, for a throw that leaves a split
    const wchar_t* splits[] = {L"\x2460", L"\x2461", L"\x2462",
                               L"\x2463", L"\x2464", L"\x2465",
                               L"\x2466", L"\x2467", L"\x2468"};

    // Choose the frames, and number the headers. The small card shows the
    // current frame and the two before it, or the first three.
    if (pContext->showAllFrames) {
        mFirstFrame = 0;
        mFrameNum = FRAME_MAX;
        for (int i = 0; i < FRAME_MAX; i++) {
            mpFrameBGP[i]->SetVisible(true);
            mpFrameT[i]->setText(numbers[i + 1], 0);
        }
        mpFrameBGP[FRAME_SMALL_LAST]->SetVisible(false);
    } else {
        mFirstFrame = pContext->mCurrentRound - 2;
        if (mFirstFrame < 0) {
            mFirstFrame = 0;
        }
        if (mFirstFrame >= FRAME_MAX - SMALL_FRAME_NUM) {
            mFirstFrame = FRAME_MAX - SMALL_FRAME_NUM;
        }
        mFrameNum = SMALL_FRAME_NUM;

        for (int i = 0; i < FRAME_PANE_NUM; i++) {
            mpFrameBGP[i]->SetVisible(false);
        }

        for (int i = 0; i < SMALL_FRAME_NUM; i++) {
            int idx = i;
            if (mFirstFrame + i == FRAME_MAX - 1) {
                idx = FRAME_SMALL_LAST;
            }
            mpFrameBGP[idx]->SetVisible(true);
            mpFrameT[idx]->setText(numbers[mFirstFrame + i + 1], 0);
        }
    }

    // Show a row for each player
    for (int i = 0; i < PLAYER_MAX; i++) {
        if (i < mPlayerNum) {
            mpPlayerBGP[i]->SetVisible(true);
            mpPlayerBGP[i]->applyPlayerColor(i);
        } else {
            mpPlayerBGP[i]->SetVisible(false);
        }
    }

    mpRootPane->SetTranslate(pos);
    mpLayout->calc();

    // Place and fill in the frames
    const BowlingRoundData* pRound;
    for (int p = 0; p < mPlayerNum; p++) {
        for (int f = 0; f < mFrameNum; f++) {
            int idx = f;
            if (mFrameNum == SMALL_FRAME_NUM &&
                mFirstFrame + f == FRAME_MAX - 1) {
                idx = FRAME_SMALL_LAST;
            }

            PlayerFrame* pFrame = &mFrames[p][idx];
            if (pContext->showAllFrames == 0) {
                pFrame->rootPane->SetTranslate(
                    nw4r::math::VEC2(gBowScoreFrameOffset[tvIdx][0] +
                                         mFrames[p][idx].rootX,
                                     gBowScoreFrameOffset[tvIdx][1] +
                                         mFrames[p][idx].rootY) +
                    pos);
            } else {
                pFrame->rootPane->SetTranslate(
                    nw4r::math::VEC2(gBowScoreFrameOffset[tvIdx][0] +
                                         mFrames[p][idx].rootX,
                                     mCaptureFrameY + mFrames[p][idx].rootY) +
                    pos);
                mCaptureY = mCaptureShiftY + gBowScoreFrameOffset[tvIdx][1];
            }

            pRound = GetRound(pContext, p, mFirstFrame + f);
            int throwNum = 2;
            if (idx >= FRAME_MAX - 1) {
                throwNum = 3;
            }

            // Whether the throw starts with all pins
            bool first = true;
            for (int t = 0; t < throwNum; t++) {
                if (pRound->throws[t]) {
                    // No pin is left: a strike or a spare. The next throw
                    // starts with all pins.
                    if (pRound->pins[t].getStandingPinCount() == 0) {
                        if (first) {
                            if (pFrame->spareP[t] != NULL) {
                                pFrame->spareP[t]->SetVisible(false);
                            }
                            if (pFrame->strikeP[t] != NULL) {
                                pFrame->strikeP[t]->SetVisible(true);
                            }
                            pFrame->throwT[t]->SetVisible(false);
                        } else {
                            if (pFrame->spareP[t] != NULL) {
                                pFrame->spareP[t]->SetVisible(true);
                            }
                            if (pFrame->strikeP[t] != NULL) {
                                pFrame->strikeP[t]->SetVisible(false);
                            }
                            pFrame->throwT[t]->SetVisible(false);
                        }
                        first = true;
                    } else {
                        // Else show the number of pins hit
                        int knocked;
                        if (first) {
                            knocked = pRound->pins[t].pinCount -
                                      pRound->pins[t].getStandingPinCount();
                        } else {
                            knocked =
                                pRound->pins[t - 1].getStandingPinCount() -
                                pRound->pins[t].getStandingPinCount();
                        }

                        if (pFrame->spareP[t] != NULL) {
                            pFrame->spareP[t]->SetVisible(false);
                        }
                        if (pFrame->strikeP[t] != NULL) {
                            pFrame->strikeP[t]->SetVisible(false);
                        }
                        pFrame->throwT[t]->SetVisible(true);

                        if (knocked == 0) {
                            if (first) {
                                pFrame->throwT[t]->setMessage(mpMessage, 0x65A6,
                                                              0, 0);
                            } else {
                                pFrame->throwT[t]->setText(L"-", 0);
                            }
                        } else if (IsSplit(&pRound->pins[t]) && first) {
                            pFrame->throwT[t]->setText(splits[knocked - 1], 0);
                        } else {
                            pFrame->throwT[t]->setText(numbers[knocked], 0);
                        }

                        first = !first;
                    }
                } else {
                    // Not thrown yet
                    if (pFrame->spareP[t] != NULL) {
                        pFrame->spareP[t]->SetVisible(false);
                    }
                    if (pFrame->strikeP[t] != NULL) {
                        pFrame->strikeP[t]->SetVisible(false);
                    }
                    pFrame->throwT[t]->SetVisible(false);
                }
            }

            // The total is empty until it is known
            if (pRound->hasScore) {
                wchar_t buf[32];
                std::swprintf(buf, 32, L"%d", pRound->totalScore);
                pFrame->totalT->setText(buf, 0);
                pFrame->totalT->SetVisible(true);
            } else {
                pFrame->totalT->SetVisible(false);
            }

            mFrames[p][idx].layout->calc();
        }
    }
}

/**
 * @brief Draws the card and the Mii icons of the players
 */
void RPBowLytScore::Draw() {
    mpLayout->draw();

    for (int i = 0; i < mPlayerNum; i++) {
        GXColor color = {255, 255, 255, mpPlayerIconP[i]->GetGlbAlpha()};
        RPSysLayout::drawKokeshiIcon(RPSportsLytBwgGlfScorecardGetScreen(),
                                     mpPlayerIconP[i], mpIcons[i], color);
    }
}

/**
 * @brief Draws the frames that are shown, for every player
 */
void RPBowLytScore::DrawOver() {
    for (int row = 0; row < mPlayerNum; row++) {
        for (int col = 0; col < mFrameNum; col++) {
            int idx = col;
            if (mFrameNum == SMALL_FRAME_NUM &&
                mFirstFrame + col == FRAME_MAX - 1) {
                idx = FRAME_SMALL_LAST;
            }

            mFrames[row][idx].layout->draw();
        }
    }
}

/**
 * @brief Tests whether the card is closed
 */
bool RPBowLytScore::IsClosed() {
    return mAnimationState == EState_Closed;
}
