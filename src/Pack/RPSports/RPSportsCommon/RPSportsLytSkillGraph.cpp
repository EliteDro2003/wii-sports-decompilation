#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytPicture.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPKernel/RPSysStringUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytButton.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytSkillGraph.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSystem/RPSysResourceManager.h>

#include <egg/core.h>
#include <egg/gfxe/eggDrawGX.h>
#include <egg/math.h>
#include <nw4r/lyt.h>
#include <nw4r/math.h>

// NOTE: Only the class name RPSportsLytSkillGraph is official (from upstream's
// unit name). The other names are guesses.

// MATCH: The functions are written in reverse address order (-inline deferred).

static void DrawLine(const nw4r::math::VEC2& rP0, const nw4r::math::VEC2& rP1,
                     f32 width, f32 extend, GXColor color) DECOMP_DONT_INLINE;

inline RPSportsLytSkillGraphPlayer::RPSportsLytSkillGraphPlayer(int player) {
    mPlayer = player;

    const char* effectNames[4] = {
        "Scm_skillgraph_blue",
        "Scm_skillgraph_red",
        "Scm_skillgraph_green",
        "Scm_skillgraph_yellow",
    };
    mpEffect = new RPSysEffect(effectNames[mPlayer], 0, 0);
}

RPSportsLytSkillGraph::RPSportsLytSkillGraph() {
    mFlags = 0;

    for (int i = PLAYER_MAX - 1; i >= 0; i--) {
        mpPlayers[i] = new RPSportsLytSkillGraphPlayer(i);
    }
}

/**
 * @brief Loads the layouts from skill.arc and creates the buttons
 *
 * @param pArchive Archive that holds skill.arc
 * @param pMessage Messages of Wii Sports
 */
void RPSportsLytSkillGraph::Load(EGG::Archive* pArchive,
                                 RPSysMessage* pMessage) {
    mpMessage = pMessage;

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pArchive, "skill.arc"));

    mpLayout = RPSysLayout::create(NULL, pAccessor, "skill_00.brlyt");

    // Find the parts of the layout
    mpInAnm =
        mpLayout->createAnmObj(NULL, pAccessor, "skill_00_inFrame_00.brlan");
    mpOutAnm =
        mpLayout->createAnmObj(NULL, pAccessor, "skill_00_outFrame_00.brlan");
    mpAnms[EAnm_InButton] =
        mpLayout->createAnmObj(NULL, pAccessor, "skill_00_inButton_00.brlan");
    mpAnms[EAnm_1Player] =
        mpLayout->createAnmObj(NULL, pAccessor, "skill_00_1play_00.brlan");
    mpAnms[EAnm_2Player] =
        mpLayout->createAnmObj(NULL, pAccessor, "skill_00_2play_00.brlan");
    mpAnms[EAnm_3Player] =
        mpLayout->createAnmObj(NULL, pAccessor, "skill_00_3play_00.brlan");
    mpAnms[EAnm_4Player] =
        mpLayout->createAnmObj(NULL, pAccessor, "skill_00_4play_00.brlan");

    mpScenePane = mpLayout->findPane("N_scene_00");
    mpButtonPanes[EButtonPane_Again] = mpLayout->findPane("N_button_00");
    mpButtonPanes[EButtonPane_Quit] = mpLayout->findPane("N_button_01");
    mpButtonPanes[EButtonPane_Both] = mpLayout->findPane("N_button_02");
    mpLeftTopPane = mpLayout->findPane("N_LT_00");
    mpRightBottomPane = mpLayout->findPane("N_RB_00");
    mpLeftBottomPane = mpLayout->findPane("N_LB_00");
    mpPlayerPane = mpLayout->findPane("N_player_00");
    mpRankPanes[0] = mpLayout->findPane("N_p1_00");
    mpRankPanes[1] = mpLayout->findPane("N_p2_00");
    mpRankPanes[2] = mpLayout->findPane("N_p3_00");
    mpRankPanes[3] = mpLayout->findPane("N_p4_00");

    mpSkillText = mpLayout->findTextBox("T_skill_00");
    mpProText = mpLayout->findTextBox("T_pro_00");
    mpButtonTexts[EButton_Again] = mpLayout->findTextBox("T_button_00");
    mpButtonTexts[EButton_Quit] = mpLayout->findTextBox("T_button_01");

    // "Skill Level", "PRO", "Play again" and "Quit"
    mpSkillText->setMessage(mpMessage, 0x733C, 0);
    mpProText->setMessage(mpMessage, 0x733D, 0);
    mpButtonTexts[EButton_Again]->setMessage(mpMessage, 0x733E, 0);
    mpButtonTexts[EButton_Quit]->setMessage(mpMessage, 0x733F, 0);

    for (int i = PLAYER_MAX - 1; i >= 0; i--) {
        mpPlayers[i]->Load(pAccessor, mpMessage);
    }

    // Create the buttons. "Play again" is selected first
    RPSportsLytButton::Arg arg;
    arg.id = EButton_Again;
    arg.pLayout = mpLayout;
    arg.pAccessor = pAccessor;
    arg.pPaneName = "P_button_00";
    arg.pBoundingName = "B_button_00";
    arg.pOnAnmName = "skill_00_activeButton_00.brlan";
    arg.pDecideAnmName = "skill_00_pushButton_00.brlan";
    RPSportsLytButton* pButton0 = new RPSportsLytButton(arg);

    arg.id = EButton_Quit;
    arg.pPaneName = "P_button_01";
    arg.pBoundingName = "B_button_01";
    RPSportsLytButton* pButton1 = new RPSportsLytButton(arg);

    pButton0->SetNeighbor(RPSportsLytButton::EDirection_Right, pButton1);
    pButton1->SetNeighbor(RPSportsLytButton::EDirection_Left, pButton0);

    AddButton(pButton1);
    AddButton(pButton0);
    RPSportsLayoutCursorBase::Load(pArchive);
}

/**
 * @brief Loads the layout of the name plate
 *
 * @param pAccessor Layout resource accessor
 */
void RPSportsLytSkillGraphPlayer::Load(RPSysLytResAccessor* pAccessor,
                                       RPSysMessage* /* pMessage */) {
    mpLayout = RPSysLayout::create(NULL, pAccessor, "skill_01.brlyt");

    mpRootPane = mpLayout->findPane("N_player_00");
    mpArrowPane = mpLayout->findPane("P_arrow_00");
    mpIconPane = mpLayout->findPane("N_3Dmodel_00");

    mpUpAnm =
        mpLayout->createAnmObj(NULL, pAccessor, "skill_01_uArrow_00.brlan");
    mpEvenAnm =
        mpLayout->createAnmObj(NULL, pAccessor, "skill_01_rArrow_00.brlan");
    mpDownAnm =
        mpLayout->createAnmObj(NULL, pAccessor, "skill_01_dArrow_00.brlan");

    mpNameText = mpLayout->findTextBox("T_name_00");
    mpScoreText = mpLayout->findTextBox("T_score_00");
    mpDiffText = mpLayout->findTextBox("T_score_01");
    mpBlankText = mpLayout->findTextBox("T_score_02");

    RPSysLytPicture* pNameBg0 = mpLayout->findPicture("P_nameBg_00");
    RPSysLytPicture* pNameBg1 = mpLayout->findPicture("P_nameBg_01");
    pNameBg0->applyPlayerColor(mPlayer);
    pNameBg1->applyPlayerColor(mPlayer);
}

/**
 * @brief Clears the change in skill and hides its text and arrow
 */
void RPSportsLytSkillGraphPlayer::Reset() {
    mSkillDiff = 0;
    mRank = mPlayer;
    mProTimer = 0;
    mIsProUp = FALSE;
    mPointPos.x = mPointPos.y = mPointPos.z = 0.0f;

    mpLayout->unbindAllAnmObj();
    RPSysLayout::bindAnmObjToPane(mpEvenAnm, mpArrowPane);
    mpEvenAnm->play();

    mpDiffText->SetVisible(false);
    mpBlankText->SetVisible(true);
    mpArrowPane->SetVisible(false);
}

/**
 * @brief Closes the graph and gets the number of players
 */
void RPSportsLytSkillGraph::Reset() {
    mPointNum = 30;
    mFlags = cFlag_Finished;

    int i = PLAYER_MAX - 1;
    do {
        mpPlayers[i]->Reset();
    } while (--i >= 0);

    mpLayout->unbindAllAnmObj();

    RPSysLayout::bindAnmObjToPane(mpInAnm, mpScenePane);
    mpInAnm->play(0);
    mpInAnm->stop();

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_InButton],
                                  mpButtonPanes[EButtonPane_Both]);
    mpAnms[EAnm_InButton]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpAnms[EAnm_InButton]->play(0);
    mpAnms[EAnm_InButton]->stop();

    mPlayerNum = RPSportsPlayerMgr::GetInstance()->GetPlayerNum();

    RPSportsLayoutCursorBase::Reset();
    SetEnable(FALSE);
    mTimer = BUTTON_DELAY;
}

/**
 * @brief Runs the steps of the graph and updates the layouts
 * @details The steps are: open the window, wait until the pro marks have
 * changed, fade the buttons in and let the player select one.
 */
void RPSportsLytSkillGraph::Calc() {
    if (mFlags & cFlag_Open) {
        if (!(mFlags & cFlag_Opened)) {
            mFlags |= cFlag_Opened;
            mFlags &= ~(cFlag_Finished | cFlag_Button);

            RPSysLayout::unbindAnmObjToPane(mpInAnm, mpScenePane);
            RPSysLayout::unbindAnmObjToPane(mpOutAnm, mpScenePane);
            RPSysLayout::bindAnmObjToPane(mpInAnm, mpScenePane);
            mpInAnm->play();
        } else if (mpInAnm->isFinished()) {
            // The window has just opened: light up the plates of new pros
            if (!(mFlags & cFlag_Finished)) {
                BOOL isProUp = FALSE;
                int i = mPlayerNum - 1;
                do {
                    if (mpPlayers[i]->mIsProUp) {
                        mpPlayers[i]->CreateLightEffect();
                    }
                    if (mpPlayers[i]->mIsProUp) {
                        isProUp = TRUE;
                    }
                } while (--i >= 0);

                if (isProUp) {
                    RP_GET_INSTANCE(RPSndAudioMgr)
                        ->startSystemSe("SE_TR_COMMON_Jyukurendo_ScoreFlash");
                }
            }

            mFlags |= cFlag_Finished;

            if (mFlags & cFlag_Button) {
                if (mpAnms[EAnm_InButton]->isFinished()) {
                    SetEnable(TRUE);
                }
            } else if (IsProChangeEnd()) {
                if (--mTimer < 0) {
                    mTimer = 0;
                    mFlags |= cFlag_Button;
                    mpAnms[EAnm_InButton]->play();
                    mpAnms[EAnm_InButton]->setPlayMode(
                        RPSysFrameCtrl::cPlayMode_OneTime);
                }
            }
        } else {
            mFlags &= ~cFlag_Finished;
        }
    } else {
        if (IsHidden()) {
            return;
        }

        // Close the graph. This does not happen, because only Reset clears
        // cFlag_Open, and it clears cFlag_Opened too
        if (mFlags & cFlag_Opened) {
            mFlags &= ~(cFlag_Opened | cFlag_Finished);

            RPSysLayout::unbindAnmObjToPane(mpInAnm, mpScenePane);
            RPSysLayout::unbindAnmObjToPane(mpOutAnm, mpScenePane);
            RPSysLayout::bindAnmObjToPane(mpOutAnm, mpScenePane);
            mpOutAnm->play();

            mpAnms[EAnm_InButton]->playFromEnd();
            mpAnms[EAnm_InButton]->setPlayMode(
                RPSysFrameCtrl::cPlayMode_Rewind);
        } else if (mpOutAnm->isFinished()) {
            mFlags |= cFlag_Finished;
        } else {
            mFlags &= ~cFlag_Finished;
        }
    }

    // Set the heights of the name plates for the number of players
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_1Player], mpPlayerPane);
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_2Player], mpPlayerPane);
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_3Player], mpPlayerPane);
    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_4Player], mpPlayerPane);
    RPSysLayout::bindAnmObjToPane(mpAnms[mPlayerNum], mpPlayerPane);
    mpAnms[mPlayerNum]->play();

    RPSysLayout::unbindAnmObjToPane(mpAnms[EAnm_InButton],
                                    mpButtonPanes[EButtonPane_Both]);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_InButton],
                                  mpButtonPanes[EButtonPane_Both]);

    RPSportsLayoutCursorBase::Calc(
        RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPos(), TRUE);

    mpLayout->calc();
    u8 alpha = mpScenePane->GetGlbAlpha();

    // Put each name plate in the place of its rank
    SortRank();

    int i = mPlayerNum - 1;
    do {
        const nw4r::math::MTX34& rMtx =
            mpRankPanes[mpPlayers[i]->mRank]->GetGlobalMtx();
        nw4r::math::VEC3 pos(rMtx._03, rMtx._13, rMtx._23);
        mpPlayers[i]->Calc(alpha, pos);
    } while (--i >= 0);
}

/**
 * @brief Updates the name plate and the effects for a change of the pro mark
 *
 * @param alpha Alpha of the name plate
 * @param rPos Position of the name plate on the screen
 */
void RPSportsLytSkillGraphPlayer::Calc(u8 alpha,
                                       const nw4r::math::VEC3& rPos) {
    RPSysMessage* pMessage = RPSportsBaseScene::GetInstance()->GetMessage();

    // The layout stretches positions in widescreen mode. rPos is already
    // stretched, so undo it
    nw4r::math::VEC3 rootPos = rPos;
    if (EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_WIDE) {
        rootPos.x *=
            static_cast<f32>(
                EGG::Screen::GetSizeXMax(EGG::Screen::TV_MODE_STD)) /
            static_cast<f32>(
                EGG::Screen::GetSizeXMax(EGG::Screen::TV_MODE_WIDE));
    }
    mpRootPane->SetTranslate(rootPos);
    mpRootPane->SetAlpha(alpha);

    // Point the arrow in the direction of the change
    mpLayout->unbindAllAnmObj();
    if (mSkillDiff > 0) {
        RPSysLayout::bindAnmObjToPane(mpUpAnm, mpArrowPane);
        mpUpAnm->play();
    } else if (mSkillDiff < 0) {
        RPSysLayout::bindAnmObjToPane(mpDownAnm, mpArrowPane);
        mpDownAnm->play();
    } else {
        RPSysLayout::bindAnmObjToPane(mpEvenAnm, mpArrowPane);
        mpEvenAnm->play();
    }

    RPSysStringUtility::GetStringHalfSizeNumber(
        mSkillDiff, mDiffString, ARRAY_SIZE(mDiffString), true);
    mpDiffText->setText(mDiffString);

    RPSysStringUtility::GetStringFullSizeNumber(
        static_cast<int>(GetSkillLevel()), mScoreString,
        ARRAY_SIZE(mScoreString));
    mpScoreText->setMessage(pMessage, 0x7347, 0, 1, mScoreString);

    RPSportsPlayer* pPlayer =
        RPSportsPlayerMgr::GetInstance()->GetPlayer(mPlayer);

    // Pro marks for the levels before and after the change. They are empty
    // below PRO_LEVEL
    const wchar_t* pNewPro;
    const wchar_t* pOldPro;
    pOldPro = RPSportsPlayerMgr::GetInstance()->GetProString(
        GetOldSkillLevel());
    pNewPro = pPlayer->GetProString();

    // The name is followed by the mark (message 0x7346). Use the longer of the
    // two texts to choose the text scale
    f32 scale = 0.6f;
    mpNameText->setMessage(pMessage, 0x7346, 0, 2, pPlayer->GetName(),
                           pNewPro);
    u16 len = mpNameText->GetStringLength();
    mpNameText->setMessage(pMessage, 0x7346, 0, 2, pPlayer->GetName(),
                           pOldPro);
    if (mpNameText->GetStringLength() > len) {
        len = mpNameText->GetStringLength();
    }
    if (len <= 10) {
        scale = 0.75f;
    }

    // Measure the name without and with the mark, to get the center of the mark
    // for the effect
    const wchar_t* pPro = RPSportsPlayerMgr::GetInstance()->GetProString(0.0f);
    mpNameText->setMessage(pMessage, 0x7346, 0, 2, pPlayer->GetName(), pPro);
    mpNameText->setScaleX(scale);
    nw4r::ut::Rect nameRect =
        mpNameText->GetTextDrawRect(*mpLayout->getDrawInfo());

    pPro = RPSportsPlayerMgr::GetInstance()->GetProString(2000.0f);
    mpNameText->setMessage(pMessage, 0x7346, 0, 2, pPlayer->GetName(), pPro);
    mpNameText->setScaleX(scale);
    nw4r::ut::Rect proRect =
        mpNameText->GetTextDrawRect(*mpLayout->getDrawInfo());

    nw4r::math::VEC3 textPos = mpNameText->GetTranslate();
    nw4r::math::VEC3 effectPos;
    effectPos.x = rPos.x + textPos.x + nameRect.right +
                  0.5f * (proRect.right - nameRect.right);
    effectPos.y = rPos.y + textPos.y + 0.5f * (nameRect.top + nameRect.bottom);
    effectPos.z = 0.0f;

    // Show the old mark until the timer runs out, then play the effect. The new
    // mark appears one frame after that
    if (mProTimer > 0) {
        if (--mProTimer == 0) {
            const char* pEffectName;
            if (mIsProUp) {
                pEffectName = "Scm_skillgraph_gokou";
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSe("SE_TR_COMMON_Jyukurendo_NameFlash");
            } else {
                pEffectName = "Scm_skillgraph_demotion";
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSe("SE_TR_COMMON_Jyukurendo_NameSmoke");
            }

            RPSysEffect effect(pEffectName, 0, 0);
            effect.create();
            effect.setPos(effectPos);
            effect.update();
        }
    } else {
        pOldPro = pNewPro;
    }

    mpNameText->setMessage(pMessage, 0x7346, 0, 2, pPlayer->GetName(),
                           pOldPro);
    mpNameText->setScaleX(scale);
    mpLayout->calc();

    // The newest point of a new pro has an effect while the graph is fully open
    if (mIsProUp && alpha == 255) {
        mpEffect->create();
        mpEffect->setPos(mPointPos);
        mpEffect->update();
    } else {
        mpEffect->forceKill();
    }
}

/**
 * @brief Draws the window, the lines of all players and the name plates
 */
void RPSportsLytSkillGraph::Draw() {
    if (!IsHidden()) {
        mpLayout->draw();

        // Area for the lines. With the small offsets, level 1000 is on the PRO
        // line of the layout (P_proLine_00)
        u8 alpha = mpScenePane->GetGlbAlpha();
        nw4r::lyt::Pane* pLeftBottom = mpLeftBottomPane;
        nw4r::lyt::Pane* pRightBottom = mpRightBottomPane;
        nw4r::lyt::Pane* pLeftTop = mpLeftTopPane;

        f32 x = pLeftBottom->GetGlobalMtx()._03;
        f32 y = -0.5f + pLeftBottom->GetGlobalMtx()._13;
        f32 width = pRightBottom->GetGlobalMtx()._03 - x;
        f32 height = -1.58f + (pLeftTop->GetGlobalMtx()._13 -
                               pLeftBottom->GetGlobalMtx()._13);

        GXColor black = {0, 0, 0, 255};
        black.a = alpha;

        int i = mPlayerNum - 1;
        do {
            GXColor color;
            color.r = RPSysLayout::getPlayerColor(i).r;
            color.g = RPSysLayout::getPlayerColor(i).g;
            color.b = RPSysLayout::getPlayerColor(i).b;
            color.a = alpha;

            // Half transparent, for the soft edge of a line
            GXColor edgeColor = color;
            edgeColor.a = 127.0f * alpha / 255.0f;

            mpPlayers[i]->DrawGraph(color, x, y, width, height, mPointNum);

            // Connect the newest point to the name plate, with a short level
            // line at the plate
            const nw4r::math::MTX34& rMtx =
                mpRankPanes[mpPlayers[i]->mRank]->GetGlobalMtx();
            nw4r::math::VEC2 right(rMtx._03, rMtx._13);
            right.y -= 2.0f;
            nw4r::math::VEC2 left = right;
            left.x -= 6.0f;
            right.x += 6.0f;

            nw4r::math::VEC2 point;
            point.x = x + width;
            point.y = y + height *
                              RPSportsPlayerMgr::GetInstance()
                                  ->GetPlayer(mpPlayers[i]->mPlayer)
                                  ->GetSkillLevel(0) /
                              1000.0f;
            mpPlayers[i]->SetPointPos(point.x, point.y);

            // Leave a gap of 8 units after the point
            nw4r::math::VEC2 start = point;
            nw4r::math::VEC2 dir;
            dir.x = left.x - start.x;
            dir.y = left.y - start.y;
            f32 rate = 8.0f / nw4r::math::VEC2Len(&dir);
            start.x += dir.x * rate;
            start.y += dir.y * rate;

            DrawLine(start, left, 4.0f, 1.0f, edgeColor);
            DrawLine(left, right, 4.0f, 1.0f, edgeColor);
            DrawLine(start, left, 4.0f, 0.0f, color);
            DrawLine(left, right, 4.0f, 0.0f, color);

            // Mark the newest point
            EGG::DrawGX::BeginDrawCircleZ(EGG::DrawGX::COLORCHAN_COLOR,
                                          EGG::DrawGX::ZMODE_ALWAYS);
            EGG::DrawGX::DrawCircle2D(EGG::DrawGX::CIRCLE_32, point.x, point.y,
                                      4.05f, black);
            EGG::DrawGX::DrawCircle2D(EGG::DrawGX::CIRCLE_32, point.x, point.y,
                                      2.4f, color);
        } while (--i >= 0);

        RPGrpRenderer::BeginDraw2D();

        int j = mPlayerNum - 1;
        do {
            mpPlayers[j]->Draw(alpha);
        } while (--j >= 0);

        RPSportsLayoutCursorBase::Draw();
    }
}

/**
 * @brief Starts the timers for the pro marks that change
 * @details The marks change one after the other, in the order of the ranks.
 */
inline void RPSportsLytSkillGraph::StartProChange() {
    int delay = PRO_CHANGE_DELAY;
    int rank = 0;
    do {
        int i = 0;
        do {
            if (rank == mpPlayers[i]->mRank) {
                if (mpPlayers[i]->StartProChange(delay)) {
                    delay += PRO_CHANGE_DELAY;
                }
            }
        } while (++i < mPlayerNum);
    } while (++rank < mPlayerNum);
}

/**
 * @brief Opens the graph and starts the timers for changed pro marks
 */
void RPSportsLytSkillGraph::Open() {
    mFlags |= cFlag_Open;
    SetEnable(FALSE);
    mTimer = BUTTON_DELAY;
    SortRank();
    StartProChange();
}

f32 RPSportsLytSkillGraph::GetSkillLevel(int player) {
    return RPSportsPlayerMgr::GetInstance()
        ->GetPlayer(mpPlayers[player]->mPlayer)
        ->GetSkillLevel(0);
}

/**
 * @brief Changes the skill level of a player
 * @details It goes into the player's data as the newest point of the history.
 */
void RPSportsLytSkillGraph::SetSkillLevel(int player, f32 level) {
    mpPlayers[player]->SetSkillLevel(level);
}

/**
 * @brief Draws a thin line for the soft edge of the graph line
 *
 * @param rP0 Start position
 * @param rP1 End position
 * @param x X offset
 * @param y Y offset
 * @param color Line color
 */
static inline void DrawEdgeLine(const nw4r::math::VEC2& rP0,
                                const nw4r::math::VEC2& rP1, f32 x, f32 y,
                                GXColor color) {
    EGG::DrawGX::BeginDrawLine(EGG::DrawGX::COLORCHAN_COLOR,
                               EGG::DrawGX::ZMODE_ALWAYS);
    nw4r::math::VEC3 points[2];
    points[0].x = rP0.x + x;
    points[0].y = rP0.y + y;
    points[0].z = 0.0f;
    points[1].x = rP1.x + x;
    points[1].y = rP1.y + y;
    points[1].z = 0.0f;
    EGG::DrawGX::DrawLine(points, 2, color, 12);
}

/**
 * @brief Draws the skill history as a line with a soft edge
 *
 * @param color Line color
 * @param x X position of the oldest point
 * @param y Y position of skill level 0
 * @param width Width of the graph
 * @param height Height of skill level 1000
 * @param num Number of points
 */
void RPSportsLytSkillGraphPlayer::DrawGraph(GXColor color, f32 x, f32 y,
                                            f32 width, f32 height, int num) {
    RPSportsPlayer* pPlayer =
        RPSportsPlayerMgr::GetInstance()->GetPlayer(mPlayer);

    // Edge: four half transparent lines, moved in the diagonal directions
    GXColor edgeColor = color;
    edgeColor.a = 127.0f * color.a / 255.0f;

    nw4r::math::VEC2 prev;
    nw4r::math::VEC2 cur;

    int i = 0;
    prev.x = x + width * i / (num - 1);
    prev.y = y + height * pPlayer->GetSkillLevel(num - 1 - i) / 1000.0f;

    i++;
    do {
        cur.x = x + width * i / (num - 1);
        cur.y = y + height * pPlayer->GetSkillLevel(num - 1 - i) / 1000.0f;
        i++;

        DrawEdgeLine(prev, cur, 0.5f, 0.5f, edgeColor);
        DrawEdgeLine(prev, cur, 0.5f, -0.5f, edgeColor);
        DrawEdgeLine(prev, cur, -0.5f, -0.5f, edgeColor);
        DrawEdgeLine(prev, cur, -0.5f, 0.5f, edgeColor);

        prev.x = cur.x;
        prev.y = cur.y;
    } while (i <= num - 1);

    // The line itself
    i = 0;
    prev.x = x + width * i / (num - 1);
    prev.y = y + height * pPlayer->GetSkillLevel(num - 1 - i) / 1000.0f;

    i++;
    do {
        cur.x = x + width * i / (num - 1);
        cur.y = y + height * pPlayer->GetSkillLevel(num - 1 - i) / 1000.0f;
        i++;

        DrawLine(prev, cur, 2.0f, 0.0f, color);

        prev.x = cur.x;
        prev.y = cur.y;
    } while (i <= num - 1);
}

/**
 * @brief Draws a line as a quad
 *
 * @param rP0 Start position
 * @param rP1 End position
 * @param width Line width
 * @param extend Added to the length and to the width
 * @param color Line color
 */
static void DrawLine(const nw4r::math::VEC2& rP0, const nw4r::math::VEC2& rP1,
                     f32 width, f32 extend, GXColor color) {
    EGG::DrawGX::BeginDrawQuad(EGG::DrawGX::COLORCHAN_COLOR,
                               EGG::DrawGX::ZMODE_ALWAYS,
                               EGG::DrawGX::BLEND_NORMAL, false, false);

    nw4r::math::VEC3 center;
    nw4r::math::VEC2 dir;
    center.z = 0.0f;
    center.x = 0.5f * (rP0.x + rP1.x);
    center.y = 0.5f * (rP0.y + rP1.y);
    dir.x = rP1.x - rP0.x;
    dir.y = rP1.y - rP0.y;

    f32 len = nw4r::math::VEC2Len(&dir);
    if (len > 0.0f) {
        nw4r::math::VEC2 normal;
        f32 widthScale = (width + extend) / len;
        f32 lenScale = (len + extend) / len;
        normal.x = -dir.y * widthScale;
        normal.y = dir.x * widthScale;
        dir.x *= lenScale;
        dir.y *= lenScale;

        nw4r::math::MTX34 mtx;
        mtx._00 = dir.x;
        mtx._01 = normal.x;
        mtx._02 = 0.0f;
        mtx._03 = center.x;
        mtx._10 = dir.y;
        mtx._11 = normal.y;
        mtx._12 = 0.0f;
        mtx._13 = center.y;
        mtx._20 = 0.0f;
        mtx._21 = 0.0f;
        mtx._22 = 1.0f;
        mtx._23 = 0.0f;
        EGG::DrawGX::DrawDLWorld(EGG::DrawGX::DL_QUAD, mtx, color);
    }
}

void RPSportsLytSkillGraph::OnDecide(RPSportsLytButton* /* pButton */) {}

/**
 * @brief Sorts the ranks of the players by skill level
 * @details With 4 players, the first call does not always finish the order.
 * Calc repeats it in each frame.
 */
void RPSportsLytSkillGraph::SortRank() {
    int i = mPlayerNum - 1;
    do {
        RPSportsLytSkillGraphPlayer* pA = mpPlayers[i];
        f32 skill = RPSportsPlayerMgr::GetInstance()
                        ->GetPlayer(pA->mPlayer)
                        ->GetSkillLevel(0);

        int j = mPlayerNum - 1;
        do {
            if (i != j) {
                RPSportsLytSkillGraphPlayer* pB = mpPlayers[j];

                if (skill > RPSportsPlayerMgr::GetInstance()
                                ->GetPlayer(pB->mPlayer)
                                ->GetSkillLevel(0)) {
                    if (pA->mRank > pB->mRank) {
                        int rank = pA->mRank;
                        pA->mRank = pB->mRank;
                        pB->mRank = rank;
                    }
                }
            }
        } while (--j >= 0);
    } while (--i >= 0);
}

// MATCH: The functions below are inlined into their callers, and the linker
// strips the copies here. They have to stay at the end of the file for the
// order of the strings.

/**
 * @brief Draws the name plate and the player's Mii icon
 *
 * @param alpha Alpha of the icon
 */
void RPSportsLytSkillGraphPlayer::Draw(u8 alpha) {
    mpLayout->draw();

    RPSportsPlayer* pPlayer =
        RPSportsPlayerMgr::GetInstance()->GetPlayer(mPlayer);
    GXColor white = {255, 255, 255};
    white.a = alpha;
    RPSysLayout::drawKokeshiIcon(RPGrpRenderer::GetCurrentScreen(), mpIconPane,
                                 pPlayer->GetIcon(), white);
    RPGrpRenderer::BeginDraw2D();
}

/**
 * @brief Starts the timer for the pro mark, if the player became a pro or
 * stopped being one
 *
 * @param delay Frames until the mark changes
 * @return Whether the mark changes
 */
BOOL RPSportsLytSkillGraphPlayer::StartProChange(int delay) {
    RPSportsPlayer* pPlayer =
        RPSportsPlayerMgr::GetInstance()->GetPlayer(mPlayer);
#pragma unused(pPlayer)

    int level = GetSkillLevel();
    int oldLevel = GetOldSkillLevel();

    if ((level >= PRO_LEVEL && oldLevel < PRO_LEVEL) ||
        (level < PRO_LEVEL && oldLevel >= PRO_LEVEL)) {
        mProTimer = delay;
        if (level >= PRO_LEVEL) {
            mIsProUp = TRUE;
        }
        return TRUE;
    }

    mProTimer = 0;
    return FALSE;
}

/**
 * @brief Changes the skill level and shows the difference
 *
 * @param level New skill level
 */
void RPSportsLytSkillGraphPlayer::SetSkillLevel(f32 level) {
    mSkillDiff = static_cast<int>(level) -
                 static_cast<int>(GetSkillLevel());
    RPSportsPlayerMgr::GetInstance()->GetPlayer(mPlayer)->SetSkillLevel(level);

    mpDiffText->SetVisible(true);
    mpBlankText->SetVisible(false);
    mpArrowPane->SetVisible(true);
}

/**
 * @brief Creates the light effect at the name plate
 */
void RPSportsLytSkillGraphPlayer::CreateLightEffect() {
    nw4r::math::VEC3 pos = mpRootPane->GetTranslate();

    RPSysEffect effect("Scm_skillgraph_light", 0, 0);
    effect.create();
    effect.setPos(pos);
    effect.update();
}
