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
// unit name). The other names are guesses. MWCC emits this file's functions in
// reverse source order, so the definitions run from the highest address down.

/**
 * @brief RPSportsBaseScene
 * @details Only the field this unit reads is known.
 */
struct UnkSceneObj {
    u8 _00[0x60];
    RPSysMessage* pMessage; // at 0x60
};

extern "C" UnkSceneObj* lbl_804BF730;

// Resets the GX state for layout drawing (RPGrpRenderer.cpp)
extern "C" void fn_801AF40C();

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

void RPSportsLytSkillGraph::Load(EGG::Archive* pArchive,
                                 RPSysMessage* pMessage) {
    mpMessage = pMessage;

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pArchive, "skill.arc"));

    mpLayout = RPSysLayout::create(NULL, pAccessor, "skill_00.brlyt");

    mpInAnm =
        mpLayout->createAnmObj(NULL, pAccessor, "skill_00_inFrame_00.brlan");
    mpOutAnm =
        mpLayout->createAnmObj(NULL, pAccessor, "skill_00_outFrame_00.brlan");
    mpButtonAnms[0] =
        mpLayout->createAnmObj(NULL, pAccessor, "skill_00_inButton_00.brlan");
    mpButtonAnms[1] =
        mpLayout->createAnmObj(NULL, pAccessor, "skill_00_1play_00.brlan");
    mpButtonAnms[2] =
        mpLayout->createAnmObj(NULL, pAccessor, "skill_00_2play_00.brlan");
    mpButtonAnms[3] =
        mpLayout->createAnmObj(NULL, pAccessor, "skill_00_3play_00.brlan");
    mpButtonAnms[4] =
        mpLayout->createAnmObj(NULL, pAccessor, "skill_00_4play_00.brlan");

    mpScenePane = mpLayout->findPane("N_scene_00");
    mpButtonPanes[0] = mpLayout->findPane("N_button_00");
    mpButtonPanes[1] = mpLayout->findPane("N_button_01");
    mpButtonPanes[2] = mpLayout->findPane("N_button_02");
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
    mpButtonTexts[0] = mpLayout->findTextBox("T_button_00");
    mpButtonTexts[1] = mpLayout->findTextBox("T_button_01");

    mpSkillText->setMessage(mpMessage, 0x733C, 0);
    mpProText->setMessage(mpMessage, 0x733D, 0);
    mpButtonTexts[0]->setMessage(mpMessage, 0x733E, 0);
    mpButtonTexts[1]->setMessage(mpMessage, 0x733F, 0);

    for (int i = PLAYER_MAX - 1; i >= 0; i--) {
        mpPlayers[i]->Load(pAccessor, mpMessage);
    }

    RPSportsLytButton::Arg arg;
    arg.id = 0;
    arg.pLayout = mpLayout;
    arg.pAccessor = pAccessor;
    arg.pPaneName = "P_button_00";
    arg.pBoundingName = "B_button_00";
    arg.pOnAnmName = "skill_00_activeButton_00.brlan";
    arg.pDecideAnmName = "skill_00_pushButton_00.brlan";
    RPSportsLytButton* pButton0 = new RPSportsLytButton(arg);

    arg.id = 1;
    arg.pPaneName = "P_button_01";
    arg.pBoundingName = "B_button_01";
    RPSportsLytButton* pButton1 = new RPSportsLytButton(arg);

    pButton0->SetNeighbor(RPSportsLytButton::EDirection_Right, pButton1);
    pButton1->SetNeighbor(RPSportsLytButton::EDirection_Left, pButton0);

    AddButton(pButton1);
    AddButton(pButton0);
    RPSportsLayoutCursorBase::Load(pArchive);
}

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

    RPSysLayout::bindAnmObjToPane(mpButtonAnms[0], mpButtonPanes[2]);
    mpButtonAnms[0]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpButtonAnms[0]->play(0);
    mpButtonAnms[0]->stop();

    mPlayerNum = RPSportsPlayerMgr::GetInstance()->GetPlayerNum();

    RPSportsLayoutCursorBase::Reset();
    SetEnable(FALSE);
    mTimer = 60;
}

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
                if (mpButtonAnms[0]->isFinished()) {
                    SetEnable(TRUE);
                }
            } else if (IsProChangeEnd()) {
                if (--mTimer < 0) {
                    mTimer = 0;
                    mFlags |= cFlag_Button;
                    mpButtonAnms[0]->play();
                    mpButtonAnms[0]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
                }
            }
        } else {
            mFlags &= ~cFlag_Finished;
        }
    } else {
        if (IsHidden()) {
            return;
        }

        if (mFlags & cFlag_Opened) {
            mFlags &= ~(cFlag_Opened | cFlag_Finished);

            RPSysLayout::unbindAnmObjToPane(mpInAnm, mpScenePane);
            RPSysLayout::unbindAnmObjToPane(mpOutAnm, mpScenePane);
            RPSysLayout::bindAnmObjToPane(mpOutAnm, mpScenePane);
            mpOutAnm->play();

            mpButtonAnms[0]->playFromEnd();
            mpButtonAnms[0]->setPlayMode(RPSysFrameCtrl::cPlayMode_Rewind);
        } else if (mpOutAnm->isFinished()) {
            mFlags |= cFlag_Finished;
        } else {
            mFlags &= ~cFlag_Finished;
        }
    }

    RPSysLayout::unbindAnmObjToPane(mpButtonAnms[1], mpPlayerPane);
    RPSysLayout::unbindAnmObjToPane(mpButtonAnms[2], mpPlayerPane);
    RPSysLayout::unbindAnmObjToPane(mpButtonAnms[3], mpPlayerPane);
    RPSysLayout::unbindAnmObjToPane(mpButtonAnms[4], mpPlayerPane);
    RPSysLayout::bindAnmObjToPane(mpButtonAnms[mPlayerNum], mpPlayerPane);
    mpButtonAnms[mPlayerNum]->play();

    RPSysLayout::unbindAnmObjToPane(mpButtonAnms[0], mpButtonPanes[2]);
    RPSysLayout::bindAnmObjToPane(mpButtonAnms[0], mpButtonPanes[2]);

    RPSportsLayoutCursorBase::Calc(
        RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPos(), TRUE);

    mpLayout->calc();
    u8 alpha = mpScenePane->GetGlbAlpha();

    SortRank();

    int i = mPlayerNum - 1;
    do {
        const nw4r::math::MTX34& rMtx =
            mpRankPanes[mpPlayers[i]->mRank]->GetGlobalMtx();
        nw4r::math::VEC3 pos(rMtx._03, rMtx._13, rMtx._23);
        mpPlayers[i]->Calc(alpha, pos);
    } while (--i >= 0);
}

void RPSportsLytSkillGraphPlayer::Calc(u8 alpha,
                                       const nw4r::math::VEC3& rPos) {
    RPSysMessage* pMessage = lbl_804BF730->pMessage;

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
        static_cast<int>(GetSkillLevel()), mScoreString, ARRAY_SIZE(mScoreString));
    mpScoreText->setMessage(pMessage, 0x7347, 0, 1, mScoreString);

    RPSportsPlayer* pPlayer =
        RPSportsPlayerMgr::GetInstance()->GetPlayer(mPlayer);

    const wchar_t* pNewPro;
    const wchar_t* pOldPro;
    pOldPro = RPSportsPlayerMgr::GetInstance()->GetProString(
        GetOldSkillLevel());
    pNewPro = pPlayer->GetProString();

    // Use the longer of the two names to choose the text scale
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

    // Measure the name without and with the "Pro" title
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

    if (mIsProUp && alpha == 255) {
        mpEffect->create();
        mpEffect->setPos(mPointPos);
        mpEffect->update();
    } else {
        mpEffect->forceKill();
    }
}

void RPSportsLytSkillGraph::Draw() {
    if (!IsHidden()) {
        mpLayout->draw();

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

            GXColor shadow = color;
            shadow.a = 127.0f * alpha / 255.0f;

            mpPlayers[i]->DrawGraph(color, x, y, width, height, mPointNum);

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

            // Leave a gap between the point and the line to the name plate
            nw4r::math::VEC2 start = point;
            nw4r::math::VEC2 dir;
            dir.x = left.x - start.x;
            dir.y = left.y - start.y;
            f32 rate = 8.0f / nw4r::math::VEC2Len(&dir);
            start.x += dir.x * rate;
            start.y += dir.y * rate;

            DrawLine(start, left, 4.0f, 1.0f, shadow);
            DrawLine(left, right, 4.0f, 1.0f, shadow);
            DrawLine(start, left, 4.0f, 0.0f, color);
            DrawLine(left, right, 4.0f, 0.0f, color);

            EGG::DrawGX::BeginDrawCircleZ(EGG::DrawGX::COLORCHAN_COLOR,
                                          EGG::DrawGX::ZMODE_ALWAYS);
            EGG::DrawGX::DrawCircle2D(EGG::DrawGX::CIRCLE_32, point.x, point.y,
                                      4.05f, black);
            EGG::DrawGX::DrawCircle2D(EGG::DrawGX::CIRCLE_32, point.x, point.y,
                                      2.4f, color);
        } while (--i >= 0);

        fn_801AF40C();

        int j = mPlayerNum - 1;
        do {
            mpPlayers[j]->Draw(alpha);
        } while (--j >= 0);

        RPSportsLayoutCursorBase::Draw();
    }
}

// TODO: Saved registers only (r24-r29 are assigned in another order)
void RPSportsLytSkillGraph::Open() {
    mFlags |= cFlag_Open;
    SetEnable(FALSE);
    mTimer = 60;
    SortRank();

    int delay = 60;
    int rank = 0;
    do {
        int i = 0;
        do {
            RPSportsLytSkillGraphPlayer* pPlayer = mpPlayers[i];
            if (rank == pPlayer->mRank) {
                if (pPlayer->StartProChange(delay)) {
                    delay += 60;
                }
            }
        } while (++i < mPlayerNum);
    } while (++rank < mPlayerNum);
}

f32 RPSportsLytSkillGraph::GetSkillLevel(int player) {
    return RPSportsPlayerMgr::GetInstance()
        ->GetPlayer(mpPlayers[player]->mPlayer)
        ->GetSkillLevel(0);
}

void RPSportsLytSkillGraph::SetSkillLevel(int player, f32 level) {
    mpPlayers[player]->SetSkillLevel(level);
}

/**
 * @brief Draws one segment of a drop shadow
 *
 * @param rP0 Start position
 * @param rP1 End position
 * @param x X offset
 * @param y Y offset
 * @param color Shadow color
 */
static inline void DrawShadow(const nw4r::math::VEC2& rP0,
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

void RPSportsLytSkillGraphPlayer::DrawGraph(GXColor color, f32 x, f32 y,
                                            f32 width, f32 height, int num) {
    RPSportsPlayer* pPlayer =
        RPSportsPlayerMgr::GetInstance()->GetPlayer(mPlayer);

    GXColor shadow = color;
    shadow.a = 127.0f * color.a / 255.0f;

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

        DrawShadow(prev, cur, 0.5f, 0.5f, shadow);
        DrawShadow(prev, cur, 0.5f, -0.5f, shadow);
        DrawShadow(prev, cur, -0.5f, -0.5f, shadow);
        DrawShadow(prev, cur, -0.5f, 0.5f, shadow);

        prev.x = cur.x;
        prev.y = cur.y;
    } while (i <= num - 1);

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
 * @param extend Length and width to add
 * @param color Line color
 */
static void DrawLine(const nw4r::math::VEC2& rP0, const nw4r::math::VEC2& rP1,
                     f32 width, f32 extend, GXColor color) {
    EGG::DrawGX::BeginDrawQuad(EGG::DrawGX::COLORCHAN_COLOR,
                               EGG::DrawGX::ZMODE_ALWAYS,
                               EGG::DrawGX::BLEND_NORMAL, false, false);

    nw4r::math::VEC3 center;
    nw4r::math::VEC2 dir;
    center.x = 0.5f * (rP0.x + rP1.x);
    center.y = 0.5f * (rP0.y + rP1.y);
    center.z = 0.0f;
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

// The original has the members below inlined into their callers. The linker
// drops the out-of-line copies, but the string pool shows that
// CreateLightEffect is defined after every other function.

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

void RPSportsLytSkillGraphPlayer::Draw(u8 alpha) {
    mpLayout->draw();

    RPSportsPlayer* pPlayer =
        RPSportsPlayerMgr::GetInstance()->GetPlayer(mPlayer);
    GXColor white = {255, 255, 255};
    white.a = alpha;
    RPSysLayout::drawKokeshiIcon(RPGrpRenderer::GetCurrentScreen(), mpIconPane,
                                 pPlayer->GetIcon(), white);
    fn_801AF40C();
}

BOOL RPSportsLytSkillGraphPlayer::StartProChange(int delay) {
    RPSportsPlayer* pPlayer =
        RPSportsPlayerMgr::GetInstance()->GetPlayer(mPlayer);
#pragma unused(pPlayer)

    int level = GetSkillLevel();
    int oldLevel = GetOldSkillLevel();

    if ((level >= 1000 && oldLevel < 1000) ||
        (level < 1000 && oldLevel >= 1000)) {
        mProTimer = delay;
        if (level >= 1000) {
            mIsProUp = TRUE;
        }
        return TRUE;
    }

    mProTimer = 0;
    return FALSE;
}

void RPSportsLytSkillGraphPlayer::SetSkillLevel(f32 level) {
    mSkillDiff = static_cast<int>(level) -
                 static_cast<int>(GetSkillLevel());
    RPSportsPlayerMgr::GetInstance()->GetPlayer(mPlayer)->SetSkillLevel(level);

    mpDiffText->SetVisible(true);
    mpBlankText->SetVisible(false);
    mpArrowPane->SetVisible(true);
}

void RPSportsLytSkillGraphPlayer::CreateLightEffect() {
    nw4r::math::VEC3 pos = mpRootPane->GetTranslate();

    RPSysEffect effect("Scm_skillgraph_light", 0, 0);
    effect.create();
    effect.setPos(pos);
    effect.update();
}
