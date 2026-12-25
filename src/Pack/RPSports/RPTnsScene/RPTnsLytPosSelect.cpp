#include <Pack/RPSports/RPTnsScene/RPTnsLytPosSelect.h>

#include <Pack/RPAudio/archive/rp_Tns_sound.h>
#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDrawManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveSelect.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

//! Frames after the last key before the pointer moves a cursor again
static const int KEY_FRAMES = 90;

//! Index of the chosen game button in RPTnsConfig::sPlayerSelect
static const int SELECT_GAME = 4;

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
 * @brief Creates the layout, and sets the texts and the order of the buttons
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
    s32 i = EPane_Max - 1;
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

    // Each game button has its own text twice, and a text that all three share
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

    // Where the keys go. Every row and column goes around:
    //   characters 2 and 1, back button
    //   characters 0 and 3
    //   game buttons
    mButtons[EButton_Player0].mpRight = &mButtons[EButton_Player3];
    mButtons[EButton_Player0].mpLeft = &mButtons[EButton_Player3];
    mButtons[EButton_Player0].mpUp = &mButtons[EButton_Player2];
    mButtons[EButton_Player0].mpDown = &mButtons[EButton_Game0];

    mButtons[EButton_Player1].mpRight = &mButtons[EButton_Back];
    mButtons[EButton_Player1].mpLeft = &mButtons[EButton_Player2];
    mButtons[EButton_Player1].mpUp = &mButtons[EButton_Game1];
    mButtons[EButton_Player1].mpDown = &mButtons[EButton_Player3];

    mButtons[EButton_Player2].mpRight = &mButtons[EButton_Player1];
    mButtons[EButton_Player2].mpLeft = &mButtons[EButton_Back];
    mButtons[EButton_Player2].mpUp = &mButtons[EButton_Game0];
    mButtons[EButton_Player2].mpDown = &mButtons[EButton_Player0];

    mButtons[EButton_Player3].mpRight = &mButtons[EButton_Player0];
    mButtons[EButton_Player3].mpLeft = &mButtons[EButton_Player0];
    mButtons[EButton_Player3].mpUp = &mButtons[EButton_Player1];
    mButtons[EButton_Player3].mpDown = &mButtons[EButton_Game1];

    mButtons[EButton_Game0].mpRight = &mButtons[EButton_Game1];
    mButtons[EButton_Game0].mpLeft = &mButtons[EButton_Game2];
    mButtons[EButton_Game0].mpUp = &mButtons[EButton_Player0];
    mButtons[EButton_Game0].mpDown = &mButtons[EButton_Player2];

    mButtons[EButton_Game1].mpRight = &mButtons[EButton_Game2];
    mButtons[EButton_Game1].mpLeft = &mButtons[EButton_Game0];
    mButtons[EButton_Game1].mpUp = &mButtons[EButton_Player3];
    mButtons[EButton_Game1].mpDown = &mButtons[EButton_Player1];

    mButtons[EButton_Game2].mpRight = &mButtons[EButton_Game0];
    mButtons[EButton_Game2].mpLeft = &mButtons[EButton_Game1];
    mButtons[EButton_Game2].mpUp = &mButtons[EButton_Player3];
    mButtons[EButton_Game2].mpDown = &mButtons[EButton_Player1];

    mButtons[EButton_Back].mpRight = &mButtons[EButton_Player2];
    mButtons[EButton_Back].mpLeft = &mButtons[EButton_Player1];
    mButtons[EButton_Back].mpUp = &mButtons[EButton_Game0];
    mButtons[EButton_Back].mpDown = &mButtons[EButton_Game0];

    // Animations of the buttons in the layout
    const char* pActive;
    const char* pPush;
    i = EButton_Game2 - EButton_Game0;
    do {
        pActive = "posSelect_00_activeButton_00.brlan";
        pPush = "posSelect_00_pushButton_00.brlan";
        Button* pButton = &mButtons[EButton_Game0 + i];
        pButton->mpAnms[Button::EState_Focus] =
            mpLayout->createAnmObj(NULL, pAccessor, pActive);
        pButton->mpAnms[Button::EState_Off] =
            mpLayout->createAnmObj(NULL, pAccessor, pActive);
        pButton->mpAnms[Button::EState_Push] =
            mpLayout->createAnmObj(NULL, pAccessor, pPush);
    } while (--i >= 0);

    pActive = "posSelect_00_activeBack_00.brlan";
    pPush = "posSelect_00_pushBack_00.brlan";
    mButtons[EButton_Back].mpAnms[Button::EState_Focus] =
        mpLayout->createAnmObj(NULL, pAccessor, pActive);
    mButtons[EButton_Back].mpAnms[Button::EState_Off] =
        mpLayout->createAnmObj(NULL, pAccessor, pActive);
    mButtons[EButton_Back].mpAnms[Button::EState_Push] =
        mpLayout->createAnmObj(NULL, pAccessor, pPush);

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
 * @brief Hides the layout and forgets the choice
 * @details The keys start at the game button that was chosen last. It is the
 * first one, unless Tennis was started again from Tennis (see RPTnsConfig).
 */
void RPTnsLytPosSelect::OnReset() {
    mFlags = EFlag_Finished;
    mpLayout->startDynAnmOut(0);
    mpLayout->unbindAllAnmObj();

    Button* pButton =
        &mButtons[EButton_Game0 + RPTnsConfig::sPlayerSelect[SELECT_GAME]];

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
 * @brief Restarts the animations. The out animation waits for StartOut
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
 * @brief Moves the cursors and presses what they select
 * @details A cursor makes a sound and a rumble when it reaches a new button.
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

            // The first sound of each pair goes to the remote of the player,
            // the second one (_TVSP) is for the TV
            RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
                static_cast<unsigned int>(SE_TR_PositionCursol),
                1 << mCursors[i].mChan);
            RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
                static_cast<unsigned int>(SE_TR_PositionCursol_TVSP), 0xF);
        }
    } while (--i >= 0);
}

/**
 * @brief Opens and closes the layout, and updates the places of the buttons
 * @details It is closed when both the out animation and the ones of the names
 * have finished. The names go later, after StartNameOut.
 */
void RPTnsLytPosSelect::OnUpdate() {
    int i;

    // Start the in or out animation, and check whether it has finished
    if (mFlags & EFlag_Show) {
        if (!(mFlags & EFlag_Open)) {
            mFlags |= EFlag_Open | EFlag_NameWait | EFlag_NameShow;
            mFlags &= ~EFlag_Finished;
            mpLayout->startDynAnmIn(0);

            // Places of the characters. A character that comes closer to the
            // camera later keeps its place here
            i = PLAYER_MAX - 1;
            do {
                RPTnsPlayer* pPlayer =
                    RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(i);

                nw4r::math::VEC3 pos = pPlayer->mAvatarPos;
                pos.x += 6.5f * pPlayer->mDir.y.x;
                pos.y += 6.5f * pPlayer->mDir.y.y;
                pos.z += 6.5f * pPlayer->mDir.y.z;

                nw4r::math::VEC3 screenPos;
                RPTnsMain::GetInstance()->GetDrawManager()->WorldToScreen(
                    0, &pos, &screenPos);
                nw4r::math::VEC2 playerPos(screenPos.x, screenPos.y);
                mPlayerPos[i] = playerPos;
            } while (--i >= 0);

            i = PLAYER_MAX - 1;
            do {
                nw4r::math::VEC2 namePos = mPlayerPos[i];
                namePos.y += -40.0f;
                mpNames[i]->SetPos(namePos);

                // A little towards the middle of the screen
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

    // Places of the buttons, for the cursors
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

    // Names and question marks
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
 * @brief Shows the name and skill level in the color of the player
 */
void RPTnsLytPosSelect::Name::OnUpdate() {
    RPTnsPlayer* pPlayer =
        RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(mPlayer);

    // Data 0 means that nobody has the character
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

    s32 chan = pPlayer->mpData->GetChannel();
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

        // Four lamps like on the remote. The one of the controller is on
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
 * @brief Moves the cursors to the pointers when the game continues
 * @details Unlike in UpdateCursors, the position is not scaled to the screen.
 * That does no harm, because UpdateCursors sets it again before its next use.
 *
 * @param enter Whether the game stops
 */
void RPTnsLytPosSelect::OnPause(u32 enter) {
    if (enter != 0) {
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

/**
 * @brief Moves the cursor of each player with the pointer or with the keys
 * @details The + Control Pad or the control stick starts EMode_Key. The pointer
 * takes over again some time after the last key (KEY_FRAMES), as soon as the
 * remote points at the screen.
 */
void RPTnsLytPosSelect::UpdateCursors() {
    int i = mCursorNum - 1;
    do {
        Cursor& rCursor = mCursors[i];

        switch (rCursor.mMode) {
        case Cursor::EMode_Key: {
            // Go to the next button
            if (RP_GET_CORE_CTRL(rCursor.mChan)->getCursorTrig() &
                (EGG::cCORE_BUTTON_RIGHT | EGG::cCORE_FSSTICK_RIGHT)) {
                rCursor.mpButton = rCursor.mpButton->mpRight;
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

            // The control stick does not set the timer again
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
            // The first key only shows the cursor on its last button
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

        // The picture of the cursor slides to the button in five frames. The
        // cursors of several players are drawn next to each other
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

/**
 * @brief Updates the game buttons and the back button
 */
void RPTnsLytPosSelect::UpdateButtons() {
    s32 i = EButton_Back - EButton_Game0;
    do {
        BOOL isBack = i == EButton_Back - EButton_Game0;
        Button* pButton = &mButtons[EButton_Game0 + i];
        RPSysLytBounding* pBounding =
            RPSysLayout::castToBounding(mpPanes[EPane_Bounding0 + i]);

        BOOL isHover = FALSE;
        BOOL isPush = FALSE;

        // Check every cursor. For a forced button, the sound goes to the remote
        // of the last player, whoever caused it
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
                                ->startSystemSeWithRemote(
                                    static_cast<unsigned int>(SE_TR_StartGame),
                                    1 << rCursor.mChan);
                            RPSndAudioMgr::GetInstance()
                                ->startSystemSeWithRemote(
                                    static_cast<unsigned int>(
                                        SE_TR_StartGame_TVSP),
                                    0xF);

                            // UpdatePlayers does not do this any more
                            int k = PLAYER_MAX - 1;
                            do {
                                RPTnsMain::GetInstance()
                                    ->GetPlayerManager()
                                    ->mpMoveSelects[k]
                                    ->SetHover(FALSE);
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

        // Remember the first button that is pressed. The result is the same in
        // every frame of the push animation
        switch (pButton->Update(isHover, isPush)) {
        case Button::EResult_Push: {
            if (isHover && isPush) {
                mFlags |= EFlag_Decided;
            }

            if (mPushButton < 0) {
                mPushButton = EButton_Game0 + i;

                if (!isBack) {
                    RPTnsConfig::sPlayerSelect[SELECT_GAME] = i;
                }
            }
            break;
        }

        case Button::EResult_End: {
            mEndButton = EButton_Game0 + i;
            break;
        }
        }

        // Only the animation of the current state may be bound to the pane
        j = Button::EState_Max - 1;
        do {
            RPSysLayout::unbindAnmObjToPane(pButton->mpAnms[j], mpPanes[i]);
        } while (--j >= 0);

        RPSysLayout::bindAnmObjToPane(pButton->mpAnms[pButton->mState],
                                      mpPanes[i]);
    } while (--i >= 0);
}

/**
 * @brief Presses a button without a cursor, in the next OnCalculate
 *
 * @param button One of EButton_Game0 to EButton_Back
 */
void RPTnsLytPosSelect::ForcePush(int button) {
    mButtons[button].mIsForce = TRUE;
}

/**
 * @brief Lets the players take and release the characters
 * @details The A Button takes a character, also from another player. On a
 * character of the same player, it releases it.
 */
void RPTnsLytPosSelect::UpdatePlayers() {
    if (mFlags & EFlag_Decided) {
        return;
    }

    int i = PLAYER_MAX - 1;
    do {
        Button* pButton = &mButtons[EButton_Player0 + i];

        // The selected character has a larger circle, so that the selection
        // does not flicker at the edge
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

            // Skip a cursor that is already on something else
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
                            pMgr->SetPlayerData(i,
                                                RPTnsPlayerManager::EData_None);
                            pMgr->SetCtrl(i, RPTnsPlayerManager::ECtrl_Cpu);

                            RPSndAudioMgr::GetInstance()
                                ->startSystemSeWithRemote(
                                    static_cast<unsigned int>(
                                        SE_TR_PositionCancel),
                                    1 << rCursor.mChan);
                            RPSndAudioMgr::GetInstance()
                                ->startSystemSeWithRemote(
                                    static_cast<unsigned int>(
                                        SE_TR_PositionCancel_TVSP),
                                    0xF);

                            StartEffect(i, rCursor.mChan, TRUE);
                        } else {
                            pMgr->SetPlayerData(
                                i, RPTnsPlayerManager::EData_Player + j);
                            pMgr->SetCtrl(i, RPTnsPlayerManager::ECtrl_Player);

                            RPSndAudioMgr::GetInstance()
                                ->startSystemSeWithRemote(
                                    static_cast<unsigned int>(
                                        SE_TR_PositionSelect),
                                    1 << rCursor.mChan);
                            RPSndAudioMgr::GetInstance()
                                ->startSystemSeWithRemote(
                                    static_cast<unsigned int>(
                                        SE_TR_PositionSelect_TVSP),
                                    0xF);

                            StartEffect(i, rCursor.mChan, FALSE);
                        }
                    }
                }
            }
        } while (--j >= 0);

        // This brings the character closer to the camera
        RPTnsMain::GetInstance()
            ->GetPlayerManager()
            ->mpMoveSelects[i]
            ->SetHover(isHover);

        if (isHover) {
            pButton->mState = Button::EState_Focus;
        } else {
            pButton->mState = Button::EState_Off;
        }
    } while (--i >= 0);
}

/**
 * @brief Starts the effect of taking or releasing a character
 *
 * @param player Character index
 * @param chan Controller of the player, or a negative value for a CPU
 * @param isCancel Whether the character was released
 */
void RPTnsLytPosSelect::StartEffect(int player, int chan, BOOL isCancel) {
    Button* pButton = &mButtons[player];

    // A little towards the middle of the screen
    f32 offset;
    if (RPTnsMain::GetInstance()
            ->GetPlayerManager()
            ->GetPlayer(player)
            ->GetTeam() == 0) {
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
 * @brief Updates the state of a button in the layout
 * @details A pressed button stays pressed until the next reset.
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
 * @brief Draws the layout, the names and the question marks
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

void RPTnsLytPosSelect::Name::OnDraw() {
    mpLayout->draw();
}

void RPTnsLytPosSelect::Question::OnDraw() {
    mpLayout->draw();
}

/**
 * @brief Opens the layout, from the next update on
 */
void RPTnsLytPosSelect::Show() {
    mFlags |= EFlag_Show;
}

/**
 * @brief Closes the layout, from the next update on. The names stay
 */
void RPTnsLytPosSelect::Hide() {
    mFlags &= ~EFlag_Show;
}

/**
 * @brief Closes the names of the characters, from the next update on
 */
void RPTnsLytPosSelect::StartNameOut() {
    mFlags &= ~EFlag_NameWait;
}
