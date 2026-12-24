#include <Pack/RPSports/RPBowScene/RPBowLytScore.h>
#include <Pack/RPSports/RPBowScene/RPBowSceneContext.h>

#include <egg/gfxe.h>

#include <cwchar>

// Set when every throw counts as a split (read from the scene)
extern u8 gBowIsAllSplit;

// Score card position: [TV mode][all frames][player count - 1][type][x, y]
f32 lbl_803CAA30[2][2][4][4] = {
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

// Frame offset from the card, per TV mode
f32 lbl_803CAB30[2][2] = {
    {-227.0f, -43.0f},
    {-311.0f, -43.0f},
};

// X shift of the three-frame card in the late frames, per TV mode
f32 lbl_804BE968[2] = {-23.0f, -20.0f};

// Card Y for four players in wide mode with showScorecard set
f32 lbl_804BE970 = 36.0f;

// Gets RPGrpRenderer's current screen (out-of-line, in RPSportsKokeshiLyt)
extern "C" RPGrpScreen* RPSportsLytBwgGlfScorecardGetScreen();

/**
 * @brief Destructor
 */
RPBowLytScore::~RPBowLytScore() {}

/**
 * @brief Creates the player icons for the score layout
 */
void RPBowLytScore::Configure() {
    for (int i = 0; i < 4; i++) {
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
    unkBC0 = 50.0f;
    unkBC4 = -50.0f;
}

/**
 * @brief Initializes the main scoring layout elements
 *
 * @param pAcc Layout resource accessor
 * @param pMessage Message resource
 */
void RPBowLytScore::Init(RPSysLytResAccessor* pAcc, RPSysMessage* pMessage) {
    mpMessage = pMessage;
    mpLayout = RPSysLayout::create(NULL, pAcc, "score_00.brlyt");

    char buf[64];
    for (int i = 0; i < 10; i++) {
        sprintf(buf, "P_frameBG%02d_00", i + 1);
        mpFrameBGP[i] = mpLayout->findPane(buf);

        sprintf(buf, "T_frame%02d_00", i + 1);
        mpFrameT[i] = mpLayout->findTextBox(buf);
    }

    mpFrameBGP[10] = mpLayout->findPane("P_frameBG10_01");
    mpFrameT[10] = mpLayout->findTextBox("T_frame10_01");

    for (int i = 0; i < 4; i++) {
        sprintf(buf, "P_playerBG_%02d", i);
        mpPlayerBGP[i] = mpLayout->findPicture(buf);
    }

    mpScoreRootP = mpLayout->findPane("N_scoreRoot_00");
    mScoreRoot.x = mpScoreRootP->GetTranslate().x;
    mScoreRoot.y = mpScoreRootP->GetTranslate().y;
    mScoreRoot.z = mpScoreRootP->GetTranslate().z;
    mpRootPane = mpLayout->findPane("RootPane");

    for (int p = 0; p < 4; p++) {
        for (int f = 0; f < 11; f++) {
            if (f < 9) {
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

    for (int p = 0; p < 4; p++) {
        sprintf(buf, "N_playerIcon_%02d", p);
        mpPlayerIconP[p] = mpLayout->findPane(buf);
        mpIcons[p]->LoadResource(NULL);
    }

    unkBCC = 0;
}

/**
 * @brief Resets the layout components and state tracking variables
 */
void RPBowLytScore::Reset() {
    mpLayout->reset();

    for (int p = 0; p < 4; p++) {
        for (int f = 0; f < 10; f++) {
            mFrames[p][f].layout->reset();
        }
    }

    unkBA4 = 0;
    unkBA0 = 0;
    unkBA8 = 0;
    unkBCC = 0;
}

/**
 * @brief Gets a player's data for one round
 */
static inline const BowlingRoundData* GetRound(const SceneContext* pContext, int p, int r) {
    return &pContext->mRounds[p][r];
}

/**
 * @brief Tells whether the pins left standing are a split
 * @details Each pin maps to a column. It is a split when a standing column
 * has an empty column right of it and another standing column further on.
 */
static inline bool IsSplit(const PinStatus* pPins) {
    if (gBowIsAllSplit) {
        return true;
    }

    if (pPins->pinBits[0] & 1) {
        return false;
    }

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
 * @brief Updates the score card: animation state, visible frames, marks and
 * totals
 *
 * @param pArg Bowling scene context
 */
void RPBowLytScore::Calc(const RPSportsLayoutArg* pArg) {
    const SceneContext* pContext = reinterpret_cast<const SceneContext*>(pArg);

    int playerNum = pContext->playerNum;
    int type = pContext->isRightHand;
    unkBA8 = playerNum;
    int allFrames = pContext->showAllFrames;
    int tvIdx = EGG::Screen::GetTVMode() != EGG::Screen::TV_MODE_STD;

    f32* pPosTable = lbl_803CAA30[tvIdx][allFrames][playerNum - 1];
    nw4r::math::VEC2 pos;
    pos.x = pPosTable[type * 2];
    pos.y = pPosTable[type * 2 + 1];

    if (tvIdx && pContext->showScorecard) {
        if (playerNum == 4) {
            pos.y = lbl_804BE970;
        }
        if (playerNum == 3) {
            pos.y = 0.0f;
        }
    }

    if (allFrames == 0 && type != 0 && pContext->mCurrentRound - 2 >= 7) {
        pos.x += lbl_804BE968[tvIdx];
    }

    bool reverse = type != 0 && allFrames == 0;

    int playerIdx = pContext->skipAnm ? -1 : 0;
    mpLayout->reverseDynAnmHDirection(reverse);

    if (unkBCC == 0 || unkBCC == 3) {
        if (mIsOpen) {
            mpLayout->startDynAnmIn(playerIdx);
            for (int p = 0; p < 4; p++) {
                for (int f = 0; f < 11; f++) {
                    mFrames[p][f].layout->startDynAnmIn(playerIdx);
                    mFrames[p][f].layout->reverseDynAnmHDirection(reverse);
                }
            }
            unkBCC = 1;
        }
    }

    if (unkBCC == 1 || unkBCC == 2) {
        if (!mIsOpen) {
            mpLayout->startDynAnmOut(playerIdx);
            for (int p = 0; p < 4; p++) {
                for (int f = 0; f < 11; f++) {
                    mFrames[p][f].layout->startDynAnmOut(playerIdx);
                    mFrames[p][f].layout->reverseDynAnmHDirection(reverse);
                }
            }
            unkBCC = 3;
        }
    }

    if (unkBCC == 1) {
        if (mpLayout->isFinishedDynAnmIn()) {
            unkBCC = 2;
        }
    }

    if (unkBCC == 3) {
        if (mpLayout->isFinishedDynAnmOut()) {
            unkBCC = 0;
        }
    }

    const wchar_t* numbers[] = {L"0", L"1", L"2", L"3", L"4", L"5",
                                L"6", L"7", L"8", L"9", L"10"};
    const wchar_t* splits[] = {L"\x2460", L"\x2461", L"\x2462",
                               L"\x2463", L"\x2464", L"\x2465",
                               L"\x2466", L"\x2467", L"\x2468"};

    if (pContext->showAllFrames) {
        unkBA0 = 0;
        unkBA4 = 10;
        for (int i = 0; i < 10; i++) {
            mpFrameBGP[i]->SetVisible(true);
            mpFrameT[i]->setText(numbers[i + 1], 0);
        }
        mpFrameBGP[10]->SetVisible(false);
    } else {
        unkBA0 = pContext->mCurrentRound - 2;
        if (unkBA0 < 0) {
            unkBA0 = 0;
        }
        if (unkBA0 >= 7) {
            unkBA0 = 7;
        }
        unkBA4 = 3;

        for (int i = 0; i < 11; i++) {
            mpFrameBGP[i]->SetVisible(false);
        }

        for (int i = 0; i < 3; i++) {
            int idx = i;
            if (unkBA0 + i == 9) {
                idx = 10;
            }
            mpFrameBGP[idx]->SetVisible(true);
            mpFrameT[idx]->setText(numbers[unkBA0 + i + 1], 0);
        }
    }

    for (int i = 0; i < 4; i++) {
        if (i < unkBA8) {
            mpPlayerBGP[i]->SetVisible(true);
            mpPlayerBGP[i]->applyPlayerColor(i);
        } else {
            mpPlayerBGP[i]->SetVisible(false);
        }
    }

    mpRootPane->SetTranslate(pos);
    mpLayout->calc();

    const BowlingRoundData* pRound;
    for (int p = 0; p < unkBA8; p++) {
        for (int f = 0; f < unkBA4; f++) {
            int idx = f;
            if (unkBA4 == 3 && unkBA0 + f == 9) {
                idx = 10;
            }

            PlayerFrame* pFrame = &mFrames[p][idx];
            if (pContext->showAllFrames == 0) {
                pFrame->rootPane->SetTranslate(
                    nw4r::math::VEC2(lbl_803CAB30[tvIdx][0] + mFrames[p][idx].rootX,
                                     lbl_803CAB30[tvIdx][1] + mFrames[p][idx].rootY) +
                    pos);
            } else {
                pFrame->rootPane->SetTranslate(
                    nw4r::math::VEC2(lbl_803CAB30[tvIdx][0] + mFrames[p][idx].rootX,
                                     unkBC0 + mFrames[p][idx].rootY) +
                    pos);
                mDepth = unkBC4 + lbl_803CAB30[tvIdx][1];
            }

            pRound = GetRound(pContext, p, unkBA0 + f);
            int throwNum = 2;
            if (idx >= 9) {
                throwNum = 3;
            }

            bool first = true;
            for (int t = 0; t < throwNum; t++) {
                if (pRound->throws[t]) {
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
                        int knocked;
                        if (first) {
                            knocked = pRound->pins[t].pinCount -
                                      pRound->pins[t].getStandingPinCount();
                        } else {
                            knocked = pRound->pins[t - 1].getStandingPinCount() -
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
                                pFrame->throwT[t]->setMessage(mpMessage, 0x65A6, 0, 0);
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
                    if (pFrame->spareP[t] != NULL) {
                        pFrame->spareP[t]->SetVisible(false);
                    }
                    if (pFrame->strikeP[t] != NULL) {
                        pFrame->strikeP[t]->SetVisible(false);
                    }
                    pFrame->throwT[t]->SetVisible(false);
                }
            }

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
 * @brief Draws every player's Mii icon
 */
void RPBowLytScore::Draw() {
    mpLayout->draw();

    for (int i = 0; i < unkBA8; i++) {
        GXColor color = {255, 255, 255, mpPlayerIconP[i]->GetGlbAlpha()};
        RPSysLayout::drawKokeshiIcon(RPSportsLytBwgGlfScorecardGetScreen(),
                                     mpPlayerIconP[i], mpIcons[i], color);
    }
}

/**
 * @brief Draws the visible frames for every player
 * @details With three frames shown, the tenth frame uses its own layout.
 */
void RPBowLytScore::DrawOver() {
    for (int row = 0; row < unkBA8; row++) {
        for (int col = 0; col < unkBA4; col++) {
            int idx = col;
            if (unkBA4 == 3 && unkBA0 + col == 9) {
                idx = 10;
            }

            mFrames[row][idx].layout->draw();
        }
    }
}

/**
 * @brief Tells whether the layout is idle
 */
bool RPBowLytScore::IsClosed() {
    return unkBCC == 0;
}
