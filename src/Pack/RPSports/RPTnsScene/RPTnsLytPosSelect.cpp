#include <Pack/RPSports/RPTnsScene/RPTnsLytPosSelect.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDrawManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

// TODO: use RPTnsConfig.h. Choices kept from the last match.
struct RPTnsLastSelectView {
    s32 mPlayers[4]; // at 0x0
    s32 mButton;     // at 0x10
    u32 unk14;
};
extern "C" RPTnsLastSelectView lbl_804A6000;

// TODO: use RPTnsPlayerMoveSelect.h
class RPTnsPlayerMoveSelect {
public:
    void SetHover(BOOL isHover);
};

//! Frames without a key press before the pointer takes over
static const int KEY_FRAMES = 90;

RPTnsLytPosSelect::Name::~Name() {}

RPTnsLytPosSelect::Question::~Question() {}

RPTnsLytPosSelect::~RPTnsLytPosSelect() {}

RPTnsLytPosSelect::RPTnsLytPosSelect() : mFlags(0) {
    int i = PLAYER_MAX - 1;
    do {
        mpNames[i] = new Name(i);
        mpQuestions[i] = new Question(i);
    } while (--i >= 0);
}

/**
 * @brief Creates the layout and finds its animations and panes
 */
void RPTnsLytPosSelect::OnLoadResource() {
    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
        RPUtlGameResourceMgr::instance()->GetArchive(
            RPUtlGameResourceMgr::EArchive_GameLocal),
        "tennis.arc"));

    mpLayout = RPSysLayout::create(NULL, pAccessor, "posSelect_00.brlyt");

    const char* const paneNames[EPane_Max] = {
        "N_button_00", "N_button_01", "N_button_02", "N_backButton_00",
        "B_button_00", "B_button_01", "B_button_02", "B_backButton_01"};
    int i = EPane_Max - 1;
    do {
        mpPanes[i] = mpLayout->findPane(paneNames[i]);
    } while (--i >= 0);

    const char* const textNames[EText_Max] = {
        "T_exp_00",    "T_button_00", "T_button_01", "T_button_02",
        "T_button_03", "T_button_04", "T_button_05", "T_button_06",
        "T_button_07", "T_button_08", "T_caption_01"};
    i = EText_Max - 1;
    do {
        mpTexts[i] = mpLayout->findTextBox(textNames[i]);
    } while (--i >= 0);

    RPSysMessage* pMessage = RPSportsBaseScene::GetInstance()->GetMessage();
    RPSysMessage* pCommonMessage =
        RPSportsBaseScene::GetInstance()->GetCommonMessage();

    mpTexts[EText_Exp]->setMessage(pMessage, 0x52D0, 0);
    mpTexts[EText_Button0]->setMessage(pMessage, 0x52DA, 0);
    mpTexts[EText_Button1]->setMessage(pMessage, 0x52DA, 0);
    mpTexts[EText_Button3]->setMessage(pMessage, 0x52DB, 0);
    mpTexts[EText_Button4]->setMessage(pMessage, 0x52DB, 0);
    mpTexts[EText_Button6]->setMessage(pMessage, 0x52DC, 0);
    mpTexts[EText_Button7]->setMessage(pMessage, 0x52DC, 0);
    mpTexts[EText_Button2]->setMessage(pMessage, 0x52E4, 0);
    mpTexts[EText_Button5]->setMessage(pMessage, 0x52E4, 0);
    mpTexts[EText_Button8]->setMessage(pMessage, 0x52E4, 0);
    mpTexts[EText_Caption]->setMessage(pCommonMessage, 0x1C2, 1);

    mButtons[EButton_Player0].mpRight =
        &mButtons[EButton_Player3];
    mButtons[EButton_Player0].mpLeft =
        &mButtons[EButton_Player3];
    mButtons[EButton_Player0].mpUp =
        &mButtons[EButton_Player2];
    mButtons[EButton_Player0].mpDown =
        &mButtons[EButton_Game0];

    mButtons[EButton_Player1].mpRight =
        &mButtons[EButton_Back];
    mButtons[EButton_Player1].mpLeft =
        &mButtons[EButton_Player2];
    mButtons[EButton_Player1].mpUp =
        &mButtons[EButton_Game1];
    mButtons[EButton_Player1].mpDown =
        &mButtons[EButton_Player3];

    mButtons[EButton_Player2].mpRight =
        &mButtons[EButton_Player1];
    mButtons[EButton_Player2].mpLeft =
        &mButtons[EButton_Back];
    mButtons[EButton_Player2].mpUp =
        &mButtons[EButton_Game0];
    mButtons[EButton_Player2].mpDown =
        &mButtons[EButton_Player0];

    mButtons[EButton_Player3].mpRight =
        &mButtons[EButton_Player0];
    mButtons[EButton_Player3].mpLeft =
        &mButtons[EButton_Player0];
    mButtons[EButton_Player3].mpUp =
        &mButtons[EButton_Player1];
    mButtons[EButton_Player3].mpDown =
        &mButtons[EButton_Game1];

    mButtons[EButton_Game0].mpRight =
        &mButtons[EButton_Game1];
    mButtons[EButton_Game0].mpLeft =
        &mButtons[EButton_Game2];
    mButtons[EButton_Game0].mpUp =
        &mButtons[EButton_Player0];
    mButtons[EButton_Game0].mpDown =
        &mButtons[EButton_Player2];

    mButtons[EButton_Game1].mpRight =
        &mButtons[EButton_Game2];
    mButtons[EButton_Game1].mpLeft =
        &mButtons[EButton_Game0];
    mButtons[EButton_Game1].mpUp =
        &mButtons[EButton_Player3];
    mButtons[EButton_Game1].mpDown =
        &mButtons[EButton_Player1];

    mButtons[EButton_Game2].mpRight =
        &mButtons[EButton_Game0];
    mButtons[EButton_Game2].mpLeft =
        &mButtons[EButton_Game1];
    mButtons[EButton_Game2].mpUp =
        &mButtons[EButton_Player3];
    mButtons[EButton_Game2].mpDown =
        &mButtons[EButton_Player1];

    mButtons[EButton_Back].mpRight =
        &mButtons[EButton_Player2];
    mButtons[EButton_Back].mpLeft =
        &mButtons[EButton_Player1];
    mButtons[EButton_Back].mpUp = &mButtons[EButton_Game0];
    mButtons[EButton_Back].mpDown =
        &mButtons[EButton_Game0];

    i = EButton_Game2 - EButton_Game0;
    do {
        const char* pActive = "posSelect_00_activeButton_00.brlan";
        const char* pPush = "posSelect_00_pushButton_00.brlan";
        mButtons[EButton_Game0 + i].mpAnms[Button::EState_Focus] = mpLayout->createAnmObj(NULL, pAccessor, pActive);
        mButtons[EButton_Game0 + i].mpAnms[Button::EState_Off] = mpLayout->createAnmObj(NULL, pAccessor, pActive);
        mButtons[EButton_Game0 + i].mpAnms[Button::EState_Push] = mpLayout->createAnmObj(NULL, pAccessor, pPush);
    } while (--i >= 0);

    const char* pActive2 = "posSelect_00_activeBack_00.brlan";
    const char* pPush2 = "posSelect_00_pushBack_00.brlan";
    mButtons[EButton_Back].mpAnms[Button::EState_Focus] = mpLayout->createAnmObj(NULL, pAccessor, pActive2);
    mButtons[EButton_Back].mpAnms[Button::EState_Off] = mpLayout->createAnmObj(NULL, pAccessor, pActive2);
    mButtons[EButton_Back].mpAnms[Button::EState_Push] = mpLayout->createAnmObj(NULL, pAccessor, pPush2);

    i = PLAYER_MAX - 1;
    do {
        mpNames[i]->LoadResource();
        mpQuestions[i]->LoadResource();
    } while (--i >= 0);
}

/**
 * @brief Creates the layout and finds its animations and panes
 */
void RPTnsLytPosSelect::Name::OnLoadResource() {
    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
        RPUtlGameResourceMgr::instance()->GetArchive(
            RPUtlGameResourceMgr::EArchive_GameLocal),
        "tennis.arc"));

    mpLayout = RPSysLayout::create(NULL, pAccessor, "posSelect_01.brlyt");

    const char* const anmNames[EAnm_Max] = {
        "posSelect_01_offIndi_00.brlan", "posSelect_01_onIndi_00.brlan",
        "posSelect_01_out_00.brlan", "posSelect_01_icoCPU_00.brlan",
        "posSelect_01_icoPlayer_00.brlan"};
    int i = EAnm_Max - 1;
    do {
        mpAnms[i] = mpLayout->createAnmObj(NULL, pAccessor, anmNames[i]);
    } while (--i >= 0);

    const char* const paneNames[EPane_Max] = {
        "N_skillRoot_00", "P_indi_00", "P_indi_01",
        "P_indi_02",      "P_indi_03", "N_skill_00",
        "W_name_01",      "W_name_02", "N_indiRoot_00"};
    i = EPane_Max - 1;
    do {
        mpPanes[i] = mpLayout->findPane(paneNames[i]);
    } while (--i >= 0);

    const char* const textNames[EText_Max] = {"T_name_00", "T_name_01"};
    i = EText_Max - 1;
    do {
        mpTexts[i] = mpLayout->findTextBox(textNames[i]);
    } while (--i >= 0);

    mpWindow = mpLayout->findWindow("W_name_03");
}

/**
 * @brief Creates the layout and finds its animations and panes
 */
void RPTnsLytPosSelect::Question::OnLoadResource() {
    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
        RPUtlGameResourceMgr::instance()->GetArchive(
            RPUtlGameResourceMgr::EArchive_GameLocal),
        "tennis.arc"));

    mpLayout = RPSysLayout::create(NULL, pAccessor, "posSelect_02.brlyt");

    const char* const anmNames[EAnm_Max] = {"posSelect_02_wait_00.brlan",
                                            "posSelect_02_out_00.brlan"};
    int i = EAnm_Max - 1;
    do {
        mpAnms[i] = mpLayout->createAnmObj(NULL, pAccessor, anmNames[i]);
    } while (--i >= 0);

    const char* const paneNames[EPane_Max] = {"N_question_00", "N_question_01"};
    i = EPane_Max - 1;
    do {
        mpPanes[i] = mpLayout->findPane(paneNames[i]);
    } while (--i >= 0);
}

/**
 * @brief Hides the layout and puts the cursors on the last chosen button
 */
void RPTnsLytPosSelect::OnReset() {
    mFlags = EFlag_Finished;
    mpLayout->startDynAnmOut(0);
    mpLayout->unbindAllAnmObj();

    Button* pButton = &mButtons[EButton_Game0 + lbl_804A6000.mButton];

    int i = PLAYER_MAX - 1;
    do {
        mCursors[i].mMode = Cursor::EMode_Pointer;
        mCursors[i].mpButton = pButton;
        mCursors[i].mChan = i;
        mCursors[i].mPos = RPUtlDirMath::VEC2_ZERO;
        mCursors[i].mStartPos = RPUtlDirMath::VEC2_ZERO;
        mCursors[i].mDrawPos = RPUtlDirMath::VEC2_ZERO;
        mCursors[i].mRatio = 1.0f;
        mCursors[i].mTimer = 0;
        mCursors[i].mpHover = NULL;
        mCursors[i].mIsValid = FALSE;
    } while (--i >= 0);

    mCursorNum = RPTnsConfig::GetInstance()->GetPlayerNum();

    i = EButton_Max - 1;
    do {
        mButtons[i].mPos = RPUtlDirMath::VEC2_ZERO;
        mButtons[i].mState = Button::EState_Off;
        mButtons[i].mIsForce = FALSE;
    } while (--i >= 0);

    i = PLAYER_MAX - 1;
    do {
        mPlayerPos[i] = RPUtlDirMath::VEC2_ZERO;
    } while (--i >= 0);

    mEndButton = -1;
    mPushButton = -1;

    i = PLAYER_MAX - 1;
    do {
        mpNames[i]->Reset();
        mpQuestions[i]->Reset();
    } while (--i >= 0);
}

/**
 * @brief Restarts the animations
 */
void RPTnsLytPosSelect::Name::OnReset() {
    mFlags = 0;
    mpLayout->unbindAllAnmObj();

    mpAnms[EAnm_IndiOff]->play();
    mpAnms[EAnm_IndiOn]->play();
    mpAnms[EAnm_Out]->setRate(0.0f);
    mpAnms[EAnm_Out]->play();
    mpAnms[EAnm_IconCpu]->play();
    mpAnms[EAnm_IconPlayer]->play();

    mPos = RPUtlDirMath::VEC2_ZERO;
}

/**
 * @brief Hides the question mark
 */
void RPTnsLytPosSelect::Question::OnReset() {
    mpLayout->unbindAllAnmObj();
    mPos = RPUtlDirMath::VEC2_ZERO;
    mIsShow = FALSE;

    BindAnm(EAnm_Out);
    mpAnms[EAnm_Out]->playFromEnd();
}

/**
 * @brief Updates the cursors and what they select
 */
void RPTnsLytPosSelect::OnCalculate() {
    if (IsClosed()) {
        return;
    }

    Button* pLastHover[PLAYER_MAX];
    int i = mCursorNum - 1;
    do {
        pLastHover[i] = mCursors[i].mpHover;
        mCursors[i].mpHover = NULL;
    } while (--i >= 0);

    UpdateCursors();
    UpdateButtons();
    UpdatePlayers();

    if (mFlags & EFlag_Decided) {
        return;
    }

    i = mCursorNum - 1;
    do {
        if (mCursors[i].mpHover != NULL &&
            mCursors[i].mpHover != pLastHover[i]) {
            RP_GET_CORE_CTRL(mCursors[i].mChan)
                ->rumble(RPSysCoreController::cRumblePattern_Cursor);

            RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
                0x11u, 1 << mCursors[i].mChan);
            RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(0x12u, 0xF);
        }
    } while (--i >= 0);
}

/**
 * @brief Updates the in/out animation, and moves the names to the characters
 */
void RPTnsLytPosSelect::OnUpdate() {
    int i;

    if (mFlags & EFlag_Show) {
        if (!(mFlags & EFlag_Open)) {
            mFlags |= EFlag_Open | EFlag_NameWait | EFlag_NameShow;
            mFlags &= ~EFlag_Finished;
            mpLayout->startDynAnmIn(0);

            i = PLAYER_MAX - 1;
            do {
                RPTnsPlayer* pPlayer =
                    RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(i);

                nw4r::math::VEC3 pos = pPlayer->unk74;
                pos.x += 6.5f * pPlayer->mDir.y.x;
                pos.y += 6.5f * pPlayer->mDir.y.y;
                pos.z += 6.5f * pPlayer->mDir.y.z;

                nw4r::math::VEC3 screenPos;
                RPTnsMain::GetInstance()->GetDrawManager()->WorldToScreen(0, &pos, &screenPos);
                nw4r::math::VEC2 playerPos(screenPos.x, screenPos.y);
                mPlayerPos[i] = playerPos;
            } while (--i >= 0);

            i = PLAYER_MAX - 1;
            do {
                nw4r::math::VEC2 namePos = mPlayerPos[i];
                namePos.y += -40.0f;
                mpNames[i]->SetPos(namePos);

                nw4r::math::VEC2 questionPos = mPlayerPos[i];
                questionPos.x += (i & 1) == 0 ? 10.0f : -10.0f;
                questionPos.y += -35.0f;
                mpQuestions[i]->SetPos(questionPos);
            } while (--i >= 0);
        } else if (mpLayout->isFinishedDynAnmIn()) {
            mFlags |= EFlag_Finished;
        } else {
            mFlags &= ~EFlag_Finished;
        }
    } else {
        if (IsClosed()) {
            return;
        }

        if (mFlags & EFlag_Open) {
            mFlags &= ~(EFlag_Open | EFlag_Finished);
            mpLayout->startDynAnmOut(0);
        } else if (mpLayout->isFinishedDynAnmOut()) {
            mFlags |= EFlag_Finished;
        } else {
            mFlags &= ~EFlag_Finished;
        }
    }

    mpLayout->calc();

    for (i = 0; i < 3; i++) {
        const nw4r::math::MTX34& rMtx = mpPanes[i]->GetGlobalMtx();
        mButtons[EButton_Game0 + i].mPos.x = rMtx._03;
        mButtons[EButton_Game0 + i].mPos.y = rMtx._13;
    }

    for (i = 0; i < PLAYER_MAX; i++) {
        mButtons[i].mPos = mPlayerPos[i];
    }

    const nw4r::math::MTX34& rMtx = mpPanes[EPane_Back]->GetGlobalMtx();
    mButtons[EButton_Back].mPos.x = rMtx._03;
    mButtons[EButton_Back].mPos.y = rMtx._13;

    i = PLAYER_MAX - 1;
    do {
        if (!(mFlags & EFlag_NameWait)) {
            mpNames[i]->StartOut();
        }

        mpNames[i]->Update();
        mpQuestions[i]->Update();

        if (mpNames[i]->IsFinishedOut()) {
            mFlags &= ~EFlag_NameShow;
        }
    } while (--i >= 0);
}

/**
 * @brief Writes the name and skill level, and colors them for the player
 */
void RPTnsLytPosSelect::Name::OnUpdate() {
    RPTnsPlayer* pPlayer =
        RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(mPlayer);

    BOOL isVisible = pPlayer->mDataIndex != 0;
    mpPanes[EPane_Root]->SetVisible(isVisible);

    nw4r::math::VEC3 pos;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = 0.0f;
    RPTnsMain::GetInstance()->GetDrawManager()->AdjustAspect(&pos, &pos);
    mpPanes[EPane_Root]->SetTranslate(pos);

    RPSysStringUtility::GetStringHalfSizeNumber(
        pPlayer->mpData->GetSkillInt(pPlayer->mpData->mSkill), mSkillStr,
        ARRAY_SIZE(mSkillStr), false);

    RPSysMessage* pMessage = RPTnsMain::GetInstance()->GetMessage();
    const wchar_t* pName = pPlayer->mpData->mpName;
    mpTexts[EText_Name0]->setMessage(pMessage, 0x52EE, 0, 3, pName,
                                     pPlayer->mpData->GetProString(),
                                     mSkillStr);
    pName = pPlayer->mpData->mpName;
    mpTexts[EText_Name1]->setMessage(pMessage, 0x52EE, 0, 3, pName,
                                     pPlayer->mpData->GetProString(),
                                     mSkillStr);

    int chan = pPlayer->mpData->GetChannel();
    mpLayout->unbindAllAnmObj();
    BindAnm(EAnm_Out, EPane_Skill);

    if (chan < 0) {
        BindAnm(EAnm_IconCpu, EPane_Name1);
        BindAnm(EAnm_IconCpu, EPane_Name2);
        BindAnm(EAnm_IconCpu, EPane_IndiRoot);
    } else {
        BindAnm(EAnm_IconPlayer, EPane_Name1);
        BindAnm(EAnm_IconPlayer, EPane_Name2);
        BindAnm(EAnm_IconPlayer, EPane_IndiRoot);

        int i = 3;
        do {
            if (i == RP_GET_CORE_CTRL(chan)->getChannelID()) {
                BindAnm(EAnm_IndiOn, EPane_Indi0 + i);
            } else {
                BindAnm(EAnm_IndiOff, EPane_Indi0 + i);
            }
        } while (--i >= 0);
    }

    if (chan >= 0) {
        mpWindow->applyPlayerColor(chan, true);
    } else {
        mpWindow->applyCpuColor(true);
    }

    mpLayout->calc();
}

/**
 * @brief Shows the question mark while nobody controls the character
 */
void RPTnsLytPosSelect::Question::OnUpdate() {
    RPTnsPlayer* pPlayer =
        RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(mPlayer);

    BOOL isShow = pPlayer->mDataIndex == 0;

    if (!mIsShow && isShow) {
        BindAnm(EAnm_Wait);
        mpAnms[EAnm_Wait]->play();
    } else if (mIsShow && !isShow) {
        BindAnm(EAnm_Out);
        mpAnms[EAnm_Out]->play();
    }

    mIsShow = isShow;

    nw4r::math::VEC3 pos;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = 0.0f;
    RPTnsMain::GetInstance()->GetDrawManager()->AdjustAspect(&pos, &pos);
    mpPanes[EPane_Root]->SetTranslate(pos);

    mpLayout->calc();
}

/**
 * @brief Moves the cursors to the pointers
 */
void RPTnsLytPosSelect::OnDebugDraw(u32 arg) {
    if (arg != 0) {
        return;
    }

    int i = mCursorNum - 1;
    do {
        Cursor& rCursor = mCursors[i];

        if (RP_GET_CORE_CTRL(rCursor.mChan)
                ->getCoreStatus()
                ->getDPDValidFlag() > 0) {
            rCursor.mMode = Cursor::EMode_Pointer;
            rCursor.mStartPos =
                RP_GET_CORE_CTRL(rCursor.mChan)->getCoreStatus()->getDpdPos();
            rCursor.mPos = rCursor.mStartPos;
            rCursor.mRatio = 1.0f;
        }
    } while (--i >= 0);
}

void RPTnsLytPosSelect::UpdateCursors() {
    int i = mCursorNum - 1;
    do {
        Cursor& rCursor = mCursors[i];

        switch (rCursor.mMode) {
        case Cursor::EMode_Key: {
            if (RP_GET_CORE_CTRL(rCursor.mChan)->getCursorTrig() &
                (EGG::cCORE_BUTTON_RIGHT | EGG::cCORE_FSSTICK_RIGHT)) {
                rCursor.mpButton =
                    rCursor.mpButton->mpRight;
                rCursor.mStartPos = rCursor.mDrawPos;
                rCursor.mRatio = 0.0f;
            } else if (RP_GET_CORE_CTRL(rCursor.mChan)->getCursorTrig() &
                       (EGG::cCORE_BUTTON_LEFT | EGG::cCORE_FSSTICK_LEFT)) {
                rCursor.mpButton = rCursor.mpButton->mpLeft;
                rCursor.mStartPos = rCursor.mDrawPos;
                rCursor.mRatio = 0.0f;
            }

            if (RP_GET_CORE_CTRL(rCursor.mChan)->getCursorTrig() &
                (EGG::cCORE_BUTTON_UP | EGG::cCORE_FSSTICK_UP)) {
                rCursor.mpButton = rCursor.mpButton->mpUp;
                rCursor.mStartPos = rCursor.mDrawPos;
                rCursor.mRatio = 0.0f;
            } else if (RP_GET_CORE_CTRL(rCursor.mChan)->getCursorTrig() &
                       (EGG::cCORE_BUTTON_DOWN | EGG::cCORE_FSSTICK_DOWN)) {
                rCursor.mpButton = rCursor.mpButton->mpDown;
                rCursor.mStartPos = rCursor.mDrawPos;
                rCursor.mRatio = 0.0f;
            }

            if (RP_GET_CORE_CTRL(rCursor.mChan)
                    ->down(EGG::cCORE_BUTTON_UP | EGG::cCORE_BUTTON_DOWN |
                           EGG::cCORE_BUTTON_LEFT | EGG::cCORE_BUTTON_RIGHT |
                           EGG::cCORE_BUTTON_1 | EGG::cCORE_BUTTON_2 |
                           EGG::cCORE_BUTTON_A | EGG::cCORE_BUTTON_B)) {
                rCursor.mTimer = KEY_FRAMES;
            }

            rCursor.mPos = rCursor.mpButton->mPos;

            if (--rCursor.mTimer <= 0) {
                rCursor.mTimer = 0;

                if (RP_GET_CORE_CTRL(rCursor.mChan)
                        ->getCoreStatus()
                        ->getDPDValidFlag() > 0) {
                    rCursor.mMode = Cursor::EMode_Pointer;
                    rCursor.mStartPos = RP_GET_CORE_CTRL(rCursor.mChan)
                                            ->getCoreStatus()
                                            ->getDpdPos();
                    rCursor.mStartPos.x *= 0.5f * EGG::Screen::GetSizeXMax();
                    rCursor.mStartPos.y *= 0.5f * -EGG::Screen::GetSizeYMax();
                    rCursor.mPos = rCursor.mStartPos;
                    rCursor.mRatio = 0.0f;
                }
            }
            break;
        }

        case Cursor::EMode_Pointer: {
            if ((RP_GET_CORE_CTRL(rCursor.mChan)->getCursorTrig() &
                 (EGG::cCORE_BUTTON_RIGHT | EGG::cCORE_FSSTICK_RIGHT)) ||
                (RP_GET_CORE_CTRL(rCursor.mChan)->getCursorTrig() &
                 (EGG::cCORE_BUTTON_LEFT | EGG::cCORE_FSSTICK_LEFT)) ||
                (RP_GET_CORE_CTRL(rCursor.mChan)->getCursorTrig() &
                 (EGG::cCORE_BUTTON_UP | EGG::cCORE_FSSTICK_UP)) ||
                (RP_GET_CORE_CTRL(rCursor.mChan)->getCursorTrig() &
                 (EGG::cCORE_BUTTON_DOWN | EGG::cCORE_FSSTICK_DOWN))) {
                rCursor.mMode = Cursor::EMode_Key;
                rCursor.mTimer = KEY_FRAMES;
                rCursor.mStartPos = rCursor.mpButton->mPos;
                rCursor.mRatio = 0.0f;
                rCursor.mPos = rCursor.mpButton->mPos;
            } else {
                rCursor.mPos = RP_GET_CORE_CTRL(rCursor.mChan)
                                   ->getCoreStatus()
                                   ->getDpdPos();
                rCursor.mPos.x *= 0.5f * EGG::Screen::GetSizeXMax();
                rCursor.mPos.y *= 0.5f * -EGG::Screen::GetSizeYMax();
            }
            break;
        }
        }

        if (rCursor.mMode == Cursor::EMode_Key) {
            nw4r::math::VEC2 target = rCursor.mPos;
            target.x += 10.0f * rCursor.mChan;

            rCursor.mRatio += 0.2f;
            if (rCursor.mRatio > 1.0f) {
                rCursor.mRatio = 1.0f;
            }

            rCursor.mDrawPos.x =
                rCursor.mStartPos.x +
                rCursor.mRatio * (target.x - rCursor.mStartPos.x);
            rCursor.mDrawPos.y =
                rCursor.mStartPos.y +
                rCursor.mRatio * (target.y - rCursor.mStartPos.y);

            EGG::Vector2f drawPos(rCursor.mDrawPos.x, rCursor.mDrawPos.y);
            RPSysCursorDrawMgr::GetInstance()->setPlayerCursorPos(
                drawPos,
                static_cast<RPSysCursorDrawMgr::EPlayer>(rCursor.mChan), true);
            rCursor.mIsValid = TRUE;
        } else {
            rCursor.mIsValid = RP_GET_CORE_CTRL(rCursor.mChan)
                                   ->getCoreStatus()
                                   ->getDPDValidFlag() > 0;
        }
    } while (--i >= 0);
}

void RPTnsLytPosSelect::UpdateButtons() {
    int i = EButton_Back - EButton_Game0;
    do {
        Button* pButton = &mButtons[EButton_Game0 + i];
        BOOL isBack = i == EButton_Back - EButton_Game0;
        RPSysLytBounding* pBounding =
            RPSysLayout::castToBounding(mpPanes[EPane_Bounding0 + i]);

        BOOL isHover = FALSE;
        BOOL isPush = FALSE;

        int j = mCursorNum - 1;
        do {
            Cursor& rCursor = mCursors[j];
            EGG::Vector2f point;
            point.x = rCursor.mPos.x;
            point.y = rCursor.mPos.y;

            if (pButton->mIsForce ||
                (mpLayout->isInsideBounding(pBounding, point) &&
                 rCursor.mIsValid)) {
                rCursor.mpHover = pButton;
                isHover = TRUE;

                EGG::CoreController* pController =
                    RP_GET_CORE_CTRL(rCursor.mChan);

                if (pButton->mIsForce ||
                    pController->downTrigger(EGG::cCORE_BUTTON_A)) {
                    if (!isPush && !(mFlags & EFlag_Decided)) {
                        if (isBack) {
                            RPSndAudioMgr::GetInstance()
                                ->startSystemSeWithRemote(
                                    "SE_TR_Common_Sports_Cancel",
                                    1 << rCursor.mChan);
                            RPSndAudioMgr::GetInstance()
                                ->startSystemSeWithRemote(
                                    "SE_TR_Common_Sports_Cancel_TVSP", 0xF);
                        } else {
                            RPSndAudioMgr::GetInstance()
                                ->startSystemSeWithRemote(0x17u,
                                                          1 << rCursor.mChan);
                            RPSndAudioMgr::GetInstance()
                                ->startSystemSeWithRemote(0x18u, 0xF);

                            int k = PLAYER_MAX - 1;
                            do {
                                RPTnsMain::GetInstance()->GetPlayerManager()
                                                ->mpMoveSelects[k]->SetHover(FALSE);
                            } while (--k >= 0);
                        }
                    }

                    isPush = TRUE;
                }
            }
        } while (--j >= 0);

        if (mFlags & EFlag_Decided) {
            isPush = FALSE;
            isHover = FALSE;
        }

        switch (pButton->Update(isHover, isPush)) {
        case Button::EResult_Push: {
            if (isHover && isPush) {
                mFlags |= EFlag_Decided;
            }

            if (mPushButton < 0) {
                mPushButton = EButton_Game0 + i;

                if (!isBack) {
                    lbl_804A6000.mButton = i;
                }
            }
            break;
        }

        case Button::EResult_End: {
            mEndButton = EButton_Game0 + i;
            break;
        }
        }

        j = Button::EState_Max - 1;
        do {
            RPSysLayout::unbindAnmObjToPane(pButton->mpAnms[j], mpPanes[i]);
        } while (--j >= 0);

        RPSysLayout::bindAnmObjToPane(pButton->mpAnms[pButton->mState],
                                      mpPanes[i]);
    } while (--i >= 0);
}

void RPTnsLytPosSelect::ForcePush(int button) {
    mButtons[button].mIsForce = TRUE;
}

void RPTnsLytPosSelect::UpdatePlayers() {
    if (mFlags & EFlag_Decided) {
        return;
    }

    int i = PLAYER_MAX - 1;
    do {
        Button* pButton = &mButtons[EButton_Player0 + i];

        f32 radius;
        if (pButton->mState == Button::EState_Focus) {
            radius = 85.0f;
        } else {
            radius = 75.0f;
        }
        radius *= radius;

        BOOL isHover = FALSE;

        int j = mCursorNum - 1;
        do {
            Cursor& rCursor = mCursors[j];

            if (rCursor.mpHover == NULL && rCursor.mIsValid) {
                nw4r::math::VEC2 diff;
                diff.x = rCursor.mPos.x - pButton->mPos.x;
                diff.y = rCursor.mPos.y - pButton->mPos.y;

                if (diff.x * diff.x + diff.y * diff.y <= radius) {
                    rCursor.mpHover = pButton;
                    isHover = TRUE;

                    RPTnsPlayerManager* pMgr =
                        RPTnsMain::GetInstance()->GetPlayerManager();
                    RPTnsPlayerData* pData = pMgr->mpPlayers[i]->mpData;

                    if (RP_GET_CORE_CTRL(rCursor.mChan)
                            ->downTrigger(EGG::cCORE_BUTTON_A)) {
                        if (rCursor.mChan == pData->GetChannel()) {
                            pMgr->SetPlayerData(i, 0);
                            pMgr->SetCtrl(i, 0);

                            RPSndAudioMgr::GetInstance()
                                ->startSystemSeWithRemote(0x15u,
                                                          1 << rCursor.mChan);
                            RPSndAudioMgr::GetInstance()
                                ->startSystemSeWithRemote(0x16u, 0xF);

                            StartEffect(i, rCursor.mChan, TRUE);
                        } else {
                            pMgr->SetPlayerData(i, j + 1);
                            pMgr->SetCtrl(i, 1);

                            RPSndAudioMgr::GetInstance()
                                ->startSystemSeWithRemote(0x13u,
                                                          1 << rCursor.mChan);
                            RPSndAudioMgr::GetInstance()
                                ->startSystemSeWithRemote(0x14u, 0xF);

                            StartEffect(i, rCursor.mChan, FALSE);
                        }
                    }
                }
            }
        } while (--j >= 0);

        RPTnsMain::GetInstance()->GetPlayerManager()->mpMoveSelects[i]->SetHover(isHover);

        if (isHover) {
            pButton->mState = Button::EState_Focus;
        } else {
            pButton->mState = Button::EState_Off;
        }
    } while (--i >= 0);
}

void RPTnsLytPosSelect::StartEffect(int player, int chan, BOOL isCancel) {
    Button* pButton = &mButtons[player];

    f32 offset;
    if (RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(player)->GetTeam() == 0) {
        offset = 10.0f;
    } else {
        offset = -10.0f;
    }

    nw4r::math::VEC3 pos;
    pos.x = pButton->mPos.x + offset;
    pos.y = pButton->mPos.y;
    pos.z = 0.0f;

    const char* const names[2][4] = {
        {"Tns_choice_blue", "Tns_choice_red", "Tns_choice_green",
         "Tns_choice_yellow"},
        {"Tns_ply_cancel_blue", "Tns_ply_cancel_red", "Tns_ply_cancel_green",
         "Tns_ply_cancel_yellow"}};
    const char* const cpuNames[2] = {"Tns_choice_cpu", "Tns_choice_cpu"};

    const char* pName;
    if (chan >= 0) {
        pName = names[isCancel][chan];
    } else {
        pName = cpuNames[isCancel];
    }

    RPSysEffect effect(pName, 0, 0);
    effect.create();
    effect.setPos(pos);
    effect.update();
}

/**
 * @brief Updates the state of the button
 *
 * @param isHover Whether a cursor points at the button
 * @param isPush Whether the button was pressed
 * @return Result (see EResult)
 */
int RPTnsLytPosSelect::Button::Update(BOOL isHover, BOOL isPush) {
    int result = EResult_None;

    switch (mState) {
    case EState_Off: {
        if (isHover) {
            if (isPush) {
                mState = EState_Push;
                StartAnm();
                result = EResult_Push;
            } else {
                mState = EState_Focus;
                StartAnm();
            }
        }
        break;
    }

    case EState_Focus: {
        if (isHover) {
            if (isPush) {
                mState = EState_Push;
                StartAnm();
                result = EResult_Push;
            }
        } else {
            mState = EState_Off;
            StartAnm();
        }
        break;
    }

    case EState_Push: {
        result = EResult_Push + mpAnms[EState_Push]->isFinished();
        break;
    }
    }

    return result;
}

/**
 * @brief Draws the layout
 */
void RPTnsLytPosSelect::OnDraw() {
    if (IsClosed()) {
        return;
    }

    mpLayout->draw();

    int i = PLAYER_MAX - 1;
    do {
        mpNames[i]->Draw();
        mpQuestions[i]->Draw();
    } while (--i >= 0);
}

/**
 * @brief Draws the layout
 */
void RPTnsLytPosSelect::Name::OnDraw() {
    mpLayout->draw();
}

/**
 * @brief Draws the layout
 */
void RPTnsLytPosSelect::Question::OnDraw() {
    mpLayout->draw();
}

void RPTnsLytPosSelect::Show() {
    mFlags |= EFlag_Show;
}

void RPTnsLytPosSelect::Hide() {
    mFlags &= ~EFlag_Show;
}

void RPTnsLytPosSelect::StartNameOut() {
    mFlags &= ~EFlag_NameWait;
}
