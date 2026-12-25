#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytPicture.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPKernel/RPSysTagProcessor.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytMenuFrame.h>
#include <Pack/RPSystem/RPSysResourceManager.h>

#include <egg/core.h>
#include <egg/gfxe/eggScreen.h>
#include <nw4r/lyt.h>

#include <cstdarg>
#include <cwchar>

// NOTE: Only the class name is official (from upstream's unit name). The other
// names are guesses.

// MATCH: The functions are written in reverse address order (-inline deferred).

//! Mounts an archive inside pArchive (RPUtlLayoutSimpleBase.cpp)
extern "C" void RPUtlLayoutSimpleBaseMountArchive(
    EGG::Archive* pArchive, const char* pName, RPSysLytResAccessor* pAccessor);
//! Bends a ratio from 0 to 1. Type 1 is a sine, fast at first
//! (RPUtlMathLib.cpp)
extern "C" f32 RPUtlMathLibEase(int type, f32 t);
//! Gets the screen position of a pane (RPSportsLytBackButton.cpp)
extern "C" EGG::Vector2f
RPSportsLytBackButtonGetPanePos(nw4r::lyt::Pane* pPane);

//! Messages for the back button and for "P1" (followed by "P2")
enum { MSG_BACK = 0x1C2, MSG_PLAYER = 0x1C3 };

static const char* sFramePaneNames[2] = {"N_frameUp_00", "N_frameDown_00"};
//! Distance that the bars move, in layout units
static f32 sFrameMove = 80.0f;
static const char* sBackPaneName = "N_backButton_00";
static const char* sBackTextName = "T_caption_01";
static const char* sCaptionPaneName = "N_caption_00";
static const char* sNamePaneName = "N_name_00";
static const char* sTrainingPaneName = "N_training_00";
static const char* sPtGamePaneName = "N_ptGame_00";

/**
 * @brief Constructor
 *
 * @param type Game that the frame is for (see EType)
 */
RPSportsLytMenuFrame::RPSportsLytMenuFrame(int type) {
    mType = type;

    mpFrameState = new StateMachine(this, EFrameState_Max);
    mpBackState = new StateMachine(this, EBackState_Max);
    mpBackTextState = new StateMachine(this, ETextState_Max);
    mpCaptionState = new StateMachine(this, ETextState_Max);
    mpNameState = new StateMachine(this, ENameState_Max);
    mpTrainingState = new StateMachine(this, EWindowState_Max);
    mpPtGameState = new StateMachine(this, EWindowState_Max);

    StateMachine::StateFunc frameFuncs[EFrameState_Max][2] = {
        {&RPSportsLytMenuFrame::EnterFrameHidden, NULL},
        {&RPSportsLytMenuFrame::EnterFrameIn,
         &RPSportsLytMenuFrame::CalcFrameIn},
        {&RPSportsLytMenuFrame::EnterFrameWait,
         &RPSportsLytMenuFrame::CalcFrameWait},
        {&RPSportsLytMenuFrame::EnterFrameOut,
         &RPSportsLytMenuFrame::CalcFrameOut},
    };
    for (int i = 0; i < EFrameState_Max; i++) {
        mpFrameState->Regist(frameFuncs[i][0], frameFuncs[i][1], i);
    }

    StateMachine::StateFunc backFuncs[EBackState_Max][2] = {
        {NULL, NULL},
        {&RPSportsLytMenuFrame::EnterBackIn, &RPSportsLytMenuFrame::CalcBackIn},
        {&RPSportsLytMenuFrame::EnterBackWait,
         &RPSportsLytMenuFrame::CalcBackWait},
        {&RPSportsLytMenuFrame::EnterBackFocus,
         &RPSportsLytMenuFrame::CalcBackFocus},
        {&RPSportsLytMenuFrame::EnterBackUnfocus,
         &RPSportsLytMenuFrame::CalcBackUnfocus},
        {&RPSportsLytMenuFrame::EnterBackPush,
         &RPSportsLytMenuFrame::CalcBackPush},
        {&RPSportsLytMenuFrame::EnterBackOut,
         &RPSportsLytMenuFrame::CalcBackOut},
    };
    for (int i = 0; i < EBackState_Max; i++) {
        mpBackState->Regist(backFuncs[i][0], backFuncs[i][1], i);
    }

    // MATCH: The table has the size of the one above, but only two states exist
    StateMachine::StateFunc backTextFuncs[EBackState_Max][2] = {
        {&RPSportsLytMenuFrame::EnterBackTextWait,
         &RPSportsLytMenuFrame::CalcBackTextWait},
        {&RPSportsLytMenuFrame::EnterBackTextChange,
         &RPSportsLytMenuFrame::CalcBackTextChange},
    };
    for (int i = 0; i < ETextState_Max; i++) {
        mpBackTextState->Regist(backTextFuncs[i][0], backTextFuncs[i][1], i);
    }

    StateMachine::StateFunc captionFuncs[ETextState_Max][2] = {
        {&RPSportsLytMenuFrame::EnterCaptionWait,
         &RPSportsLytMenuFrame::CalcCaptionWait},
        {&RPSportsLytMenuFrame::EnterCaptionChange,
         &RPSportsLytMenuFrame::CalcCaptionChange},
    };
    for (int i = 0; i < ETextState_Max; i++) {
        mpCaptionState->Regist(captionFuncs[i][0], captionFuncs[i][1], i);
    }

    StateMachine::StateFunc nameFuncs[ENameState_Max][2] = {
        {&RPSportsLytMenuFrame::EnterNameHidden,
         &RPSportsLytMenuFrame::CalcNameHidden},
        {&RPSportsLytMenuFrame::EnterNameIn, &RPSportsLytMenuFrame::CalcNameIn},
        {&RPSportsLytMenuFrame::EnterNameWait,
         &RPSportsLytMenuFrame::CalcNameWait},
        {&RPSportsLytMenuFrame::EnterNameOut,
         &RPSportsLytMenuFrame::CalcNameOut},
    };
    for (int i = 0; i < ENameState_Max; i++) {
        mpNameState->Regist(nameFuncs[i][0], nameFuncs[i][1], i);
    }

    StateMachine::StateFunc trainingFuncs[EWindowState_Max][2] = {
        {&RPSportsLytMenuFrame::EnterTrainingHidden,
         &RPSportsLytMenuFrame::CalcTrainingHidden},
        {&RPSportsLytMenuFrame::EnterTrainingIn,
         &RPSportsLytMenuFrame::CalcTrainingIn},
        {&RPSportsLytMenuFrame::EnterTrainingWait,
         &RPSportsLytMenuFrame::CalcTrainingWait},
        {&RPSportsLytMenuFrame::EnterTrainingChange,
         &RPSportsLytMenuFrame::CalcTrainingChange},
        {&RPSportsLytMenuFrame::EnterTrainingOut,
         &RPSportsLytMenuFrame::CalcTrainingOut},
    };
    for (int i = 0; i < EWindowState_Max; i++) {
        mpTrainingState->Regist(trainingFuncs[i][0], trainingFuncs[i][1], i);
    }

    StateMachine::StateFunc ptGameFuncs[EWindowState_Max][2] = {
        {&RPSportsLytMenuFrame::EnterPtGameHidden,
         &RPSportsLytMenuFrame::CalcPtGameHidden},
        {&RPSportsLytMenuFrame::EnterPtGameIn,
         &RPSportsLytMenuFrame::CalcPtGameIn},
        {&RPSportsLytMenuFrame::EnterPtGameWait,
         &RPSportsLytMenuFrame::CalcPtGameWait},
        {&RPSportsLytMenuFrame::EnterPtGameChange,
         &RPSportsLytMenuFrame::CalcPtGameChange},
        {&RPSportsLytMenuFrame::EnterPtGameOut,
         &RPSportsLytMenuFrame::CalcPtGameOut},
    };
    for (int i = 0; i < EWindowState_Max; i++) {
        mpPtGameState->Regist(ptGameFuncs[i][0], ptGameFuncs[i][1], i);
    }

    mpTagProcessor = RP_GET_INSTANCE(RPSysTagProcessor);
}

/**
 * @brief Loads the layout, its animations and the messages
 *
 * @param pArchive Archive that holds menuCommon.arc
 */
void RPSportsLytMenuFrame::Load(EGG::Archive* pArchive) {
    RPUtlLayoutSimpleBaseMountArchive(pArchive, "menuCommon.arc", mpAccessor);
    mpLayout = RPSysLayout::create(NULL, mpAccessor, "menuFrame_00.brlyt");

    const char* anmNames[EAnm_Max] = {
        "menuFrame_00_inFrame_00.brlan",
        "menuFrame_00_outFrame_00.brlan",
        "menuFrame_00_inBackButton_00.brlan",
        "menuFrame_00_outBackButton_00.brlan",
        "menuFrame_00_activeBack_00.brlan",
        "menuFrame_00_pushBack_00.brlan",
        "menuFrame_00_changeBack_00.brlan",
        "menuFrame_00_changeText_00.brlan",
        "menuFrame_00_inName_00.brlan",
        "menuFrame_00_outName_00.brlan",
        "menuFrame_00_inTraining_00.brlan",
        "menuFrame_00_outTraining_00.brlan",
        "menuFrame_00_changeTraining_00.brlan",
        "menuFrame_00_inPtGame_00.brlan",
        "menuFrame_00_outPtGame_00.brlan",
        "menuFrame_00_changePtGame_00.brlan",
        "menuFrame_00_tpaSports_00.brlan",
        "menuFrame_00_tpaHajimete_00.brlan",
    };
    for (int i = 0; i < EAnm_Max; i++) {
        mpAnms[i] = mpLayout->createAnmObj(NULL, mpAccessor, anmNames[i]);
    }

    for (int i = 0; i < EBar_Max; i++) {
        nw4r::lyt::Pane* pPane = mpLayout->findPane(sFramePaneNames[i]);
        mFramePos[i].x = pPane->GetTranslate().x;
        mFramePos[i].y = pPane->GetTranslate().y;
        mFramePos[i].z = pPane->GetTranslate().z;
    }

    for (int i = 0; i < BACK_BOUNDING_MAX; i++) {
        const char* boundingNames[BACK_BOUNDING_MAX] = {"B_backButton_00",
                                                        "B_backButton_01"};
        mpBackBounding[i] = mpLayout->findPane(boundingNames[i]);
    }

    void* pBinary =
        RPSysResourceManager::GetMessageResource("common_message.bmg");
    mpMessage = new RPSysMessage(pBinary);
}

/**
 * @brief Hides everything, clears the texts and labels the back button "Back"
 */
void RPSportsLytMenuFrame::Reset() {
    mpFrameState->Init(EFrameState_Hidden);
    mpBackState->Init(EBackState_Hidden);
    mpBackTextState->Init(ETextState_Wait);
    mpCaptionState->Init(ETextState_Wait);
    mpNameState->Init(ENameState_Hidden);
    mpTrainingState->Init(EWindowState_Hidden);
    mpPtGameState->Init(EWindowState_Hidden);

    // Stop and unbind every animation
    for (int i = 0; i < EAnm_Max; i++) {
        mpAnms[i]->reset();
        mpAnms[i]->stop();
        mpAnms[i]->setFrame(0.0f);
    }

    for (int i = 0; i < EBar_Max; i++) {
        mpLayout->findPane(sFramePaneNames[i])->UnbindAllAnimation(true);
    }
    mpLayout->findPane(sBackPaneName)->UnbindAllAnimation(true);
    mpLayout->findPane(sBackTextName)->UnbindAllAnimation(true);
    mpLayout->findPane(sCaptionPaneName)->UnbindAllAnimation(true);
    mpLayout->findPane(sNamePaneName)->UnbindAllAnimation(true);
    mpLayout->findPane(sTrainingPaneName)->UnbindAllAnimation(true);
    mpLayout->findPane(sPtGamePaneName)->UnbindAllAnimation(true);

    mpLayout->unbindAllAnmObj();

    // Choose the design
    if (mType == EType_Sports) {
        mpAnms[EAnm_TpaSports]->play();
    } else {
        mpAnms[EAnm_TpaHajimete]->play();
    }

    for (int i = 0; i < EBar_Max; i++) {
        mpLayout->findPane(sFramePaneNames[i])->SetVisible(true);
    }
    mpLogoPane = mpLayout->findPane("N_3Drogo_00");

    // Back button
    mIsBackFocus = false;

    mIsBackTextChange = false;
    mBackTextId = -1;
    mpBackTextBox = mpLayout->findTextBox(sBackTextName);
    mpBackTextBox->setMessage(mpMessage, MSG_BACK, 0);

    // Caption
    mIsCaptionChange = false;
    mCaptionId = -1;
    mpCaptionBox = mpLayout->findTextBox("T_caption_00");
    mpCaptionBox->setText(L"");

    // Player name
    mIsNameIn = false;
    mIsNameOut = false;
    mIsPlayerChange = false;
    mPlayer = -1;
    mIsNameChange = false;
    mpPlayerBox = mpLayout->findTextBox("T_player_00");
    mpPlayerBox->setText(L"");
    mpPlayerNameBox = mpLayout->findTextBox("T_playerName_00");
    mpPlayerNameBox->setText(L"");
    mpModelPane = mpLayout->findPane("N_3dmodel_00");

    // Training and point game windows
    mIsTrainingIn = false;
    mIsTrainingOut = false;
    mIsTrainingChange = false;
    mTrainingId = -1;
    mpTrainingBox = mpLayout->findTextBox("T_training_00");
    mpTrainingBox->setText(L"");

    mIsPtGameIn = false;
    mIsPtGameOut = false;
    mIsPtGameChange = false;
    mPtGameId = -1;
    mpPtGameBox = mpLayout->findTextBox("T_ptGame_00");
    mpPtGameBox->setText(L"");
}

/**
 * @brief Updates every part and the layout, and hides the closed parts
 */
void RPSportsLytMenuFrame::Calc() {
    mpFrameState->Calc();
    mpBackState->Calc();
    mpBackTextState->Calc();
    mpCaptionState->Calc();
    mpNameState->Calc();
    mpTrainingState->Calc();
    mpPtGameState->Calc();

    mpLayout->unbindAnmObj(mpAnms[EAnm_TpaSports]);
    mpLayout->unbindAnmObj(mpAnms[EAnm_TpaHajimete]);
    if (mType == EType_Sports) {
        mpLayout->bindAnmObj(mpAnms[EAnm_TpaSports]);
    } else {
        mpLayout->bindAnmObj(mpAnms[EAnm_TpaHajimete]);
    }

    if (mpFrameState->GetState() == EFrameState_Hidden) {
        mpLayout->findPane("RootPane")->SetVisible(false);
    } else {
        mpLayout->findPane("RootPane")->SetVisible(true);
    }

    if (mpBackState->GetState() == EBackState_Hidden) {
        mpLayout->findPane(sBackPaneName)->SetVisible(false);
    } else {
        mpLayout->findPane(sBackPaneName)->SetVisible(true);
    }

    if (mpNameState->GetState() == ENameState_Hidden) {
        mpLayout->findPane(sNamePaneName)->SetVisible(false);
    } else {
        mpLayout->findPane(sNamePaneName)->SetVisible(true);
    }

    if (mpTrainingState->GetState() == EWindowState_Hidden) {
        mpLayout->findPane(sTrainingPaneName)->SetVisible(false);
    } else {
        mpLayout->findPane(sTrainingPaneName)->SetVisible(true);
    }

    if (mpPtGameState->GetState() == EWindowState_Hidden) {
        mpLayout->findPane(sPtGamePaneName)->SetVisible(false);
    } else {
        mpLayout->findPane(sPtGamePaneName)->SetVisible(true);
    }

    mpLayout->calc();
}

/**
 * @brief Draws the layout, unless the frame is hidden
 */
void RPSportsLytMenuFrame::Draw() {
    if (mpFrameState->GetState() != EFrameState_Hidden) {
        mpLayout->draw();
    }
}

/**
 * @brief Places the bars off the screen
 */
void RPSportsLytMenuFrame::EnterFrameHidden() {
    for (int i = 0; i < EBar_Max; i++) {
        nw4r::lyt::Pane* pPane = mpLayout->findPane(sFramePaneNames[i]);
        f32 move = sFrameMove;
        move = i == EBar_Up ? move : -move;
        nw4r::math::VEC3 pos(mFramePos[i].x, move + mFramePos[i].y,
                             mFramePos[i].z);
        pPane->SetTranslate(pos);
    }
}

void RPSportsLytMenuFrame::EnterFrameIn() {
    mpAnms[EAnm_InFrame]->play();
}

/**
 * @brief Slides the bars in
 * @details The animation is only a timer here. It is not bound to a pane.
 */
void RPSportsLytMenuFrame::CalcFrameIn() {
    f32 t =
        mpAnms[EAnm_InFrame]->getFrame() / mpAnms[EAnm_InFrame]->getEndFrame();
    if (mpAnms[EAnm_InFrame]->isFinished()) {
        mpFrameState->Change(EFrameState_Wait);
        t = 1.0f;
    }

    for (int i = 0; i < EBar_Max; i++) {
        nw4r::lyt::Pane* pPane = mpLayout->findPane(sFramePaneNames[i]);
        f32 move = sFrameMove * (1.0f - RPUtlMathLibEase(1, t));
        move = i == EBar_Up ? move : -move;
        nw4r::math::VEC3 pos(mFramePos[i].x, move + mFramePos[i].y,
                             mFramePos[i].z);
        pPane->SetTranslate(pos);
    }
}

void RPSportsLytMenuFrame::EnterFrameWait() {}

void RPSportsLytMenuFrame::CalcFrameWait() {}

void RPSportsLytMenuFrame::EnterFrameOut() {
    mpAnms[EAnm_OutFrame]->play();
}

/**
 * @brief Slides the bars out
 * @details Never used, because nothing requests EFrameState_Out.
 */
void RPSportsLytMenuFrame::CalcFrameOut() {
    f32 t =
        mpAnms[EAnm_OutFrame]->getFrame() /
            mpAnms[EAnm_OutFrame]->getEndFrame();
    if (mpAnms[EAnm_OutFrame]->isFinished()) {
        mpFrameState->Change(EFrameState_Hidden);
        t = 1.0f;
    }

    for (int i = 0; i < EBar_Max; i++) {
        nw4r::lyt::Pane* pPane = mpLayout->findPane(sFramePaneNames[i]);
        f32 move = sFrameMove * RPUtlMathLibEase(1, t);
        move = i == EBar_Up ? move : -move;
        nw4r::math::VEC3 pos(mFramePos[i].x, move + mFramePos[i].y,
                             mFramePos[i].z);
        pPane->SetTranslate(pos);
    }
}

/**
 * @brief Slides the bars in
 *
 * @return Whether the bars are shown or on the way in
 */
bool RPSportsLytMenuFrame::OpenFrame() {
    if (mpFrameState->IsState(EFrameState_Wait) ||
        mpFrameState->IsInOrEntering(EFrameState_In)) {
        return true;
    }

    if (mpFrameState->IsState(EFrameState_Hidden)) {
        mpFrameState->Change(EFrameState_In);
        return true;
    }

    return false;
}

/**
 * @brief Gets the screen position for the 3D logo
 * @details While the frame is hidden, it is a position far off the screen.
 */
EGG::Vector2f RPSportsLytMenuFrame::GetLogoPos() {
    if (mpLayout->findPane("RootPane")->IsVisible() &&
        mpLayout->findPane(sFramePaneNames[0])->IsVisible()) {
        return EGG::Vector2f(mpLogoPane->GetGlobalMtx()._03,
                             mpLogoPane->GetGlobalMtx()._13);
    }

    return EGG::Vector2f(4649.0f, 4649.0f);
}

void RPSportsLytMenuFrame::EnterBackIn() {
    nw4r::lyt::Pane* pPane = mpLayout->findPane(sBackPaneName);
    pPane->UnbindAllAnimation(true);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_InBack], pPane, true);
    mpAnms[EAnm_InBack]->play();
    mIsBackFocus = false;
}

void RPSportsLytMenuFrame::CalcBackIn() {
    if (mpAnms[EAnm_InBack]->isFinished()) {
        mpBackState->Change(EBackState_Wait);
    }
}

void RPSportsLytMenuFrame::EnterBackWait() {}

void RPSportsLytMenuFrame::CalcBackWait() {}

/**
 * @brief Starts the highlight, from where the last one stopped
 * @details With a controller from FocusBack, it also plays the cursor sound and
 * rumbles. Most callers do that themselves and pass -1.
 */
void RPSportsLytMenuFrame::EnterBackFocus() {
    nw4r::lyt::Pane* pPane = mpLayout->findPane(sBackPaneName);
    pPane->UnbindAllAnimation(true);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_ActiveBack], pPane, true);
    mpAnms[EAnm_ActiveBack]->play(
        static_cast<s16>(mpAnms[EAnm_ActiveBack]->getFrame()));
    mpAnms[EAnm_ActiveBack]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpAnms[EAnm_ActiveBack]->setRate(1.0f);
    mIsBackFocus = true;

    if (mBackController >= 0 && mBackController < 4) {
        EGG::Vector2f pos = RPSportsLytBackButtonGetPanePos(mpBackBounding[0]);
        pos.x = pos.x / (u16)(EGG::Screen::GetSizeXMax() / 2);
        pos.y = pos.y / (u16)(EGG::Screen::GetSizeYMax() / 2);
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startPointCursorSe("RP_COMMON_SE_KEY_CURSOR_01", pos, 0.5f, 0);

        RP_GET_CORE_CTRL(mBackController)
            ->rumble(RPSysCoreController::cRumblePattern_Cursor);
    }
}

void RPSportsLytMenuFrame::CalcBackFocus() {
    if (mpAnms[EAnm_ActiveBack]->isFinished()) {
        mpBackState->Change(EBackState_Wait);
    }
}

/**
 * @brief Plays the highlight backward, from where it stopped
 */
void RPSportsLytMenuFrame::EnterBackUnfocus() {
    nw4r::lyt::Pane* pPane = mpLayout->findPane(sBackPaneName);
    pPane->UnbindAllAnimation(true);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_ActiveBack], pPane, true);
    mpAnms[EAnm_ActiveBack]->play(
        static_cast<s16>(mpAnms[EAnm_ActiveBack]->getFrame()));
    mpAnms[EAnm_ActiveBack]->setPlayMode(RPSysFrameCtrl::cPlayMode_Rewind);
    mpAnms[EAnm_ActiveBack]->setRate(-1.0f);
    mIsBackFocus = false;
}

void RPSportsLytMenuFrame::CalcBackUnfocus() {
    if (mpAnms[EAnm_ActiveBack]->isFinished()) {
        mpBackState->Change(EBackState_Wait);
    }
}

/**
 * @brief Starts the pressed animation and its sound
 */
void RPSportsLytMenuFrame::EnterBackPush() {
    nw4r::lyt::Pane* pPane = mpLayout->findPane(sBackPaneName);
    pPane->UnbindAllAnimation(true);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_PushBack], pPane, true);
    mpAnms[EAnm_PushBack]->play();

    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startSystemSeWithRemote("RP_COMMON_SE_KEY_BACK_01_CTSP",
                                  mBackPlayerFlag);
    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startSystemSeWithRemote("RP_COMMON_SE_KEY_BACK_01_TVSP",
                                  mBackPlayerFlag);
}

/**
 * @brief Waits for the pressed animation, then resets the highlight
 */
void RPSportsLytMenuFrame::CalcBackPush() {
    if (mpAnms[EAnm_PushBack]->isFinished()) {
        mpBackState->Change(EBackState_Wait);
        mpAnms[EAnm_ActiveBack]->play(0);
        mpAnms[EAnm_ActiveBack]->setPlayMode(RPSysFrameCtrl::cPlayMode_Rewind);
        mpAnms[EAnm_ActiveBack]->setRate(-1.0f);
        mIsBackFocus = false;
    }
}

void RPSportsLytMenuFrame::EnterBackOut() {
    nw4r::lyt::Pane* pPane = mpLayout->findPane(sBackPaneName);
    pPane->UnbindAllAnimation(true);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_OutBack], pPane, true);
    mpAnms[EAnm_OutBack]->play();
}

void RPSportsLytMenuFrame::CalcBackOut() {
    if (mpAnms[EAnm_OutBack]->isFinished()) {
        mpBackState->Change(EBackState_Hidden);
    }
}

/**
 * @brief Tests whether the back button is idle and can be pushed
 */
bool RPSportsLytMenuFrame::IsBackWait() const {
    return mpBackState->GetState() == EBackState_Wait &&
           !mpBackState->IsChanging();
}

/**
 * @brief Tests whether a position is on the back button
 *
 * @param rPos Screen position
 */
bool RPSportsLytMenuFrame::IsInsideBack(const EGG::Vector2f& rPos) {
    for (int i = 0; i < BACK_BOUNDING_MAX; i++) {
        if (mpLayout->isInsideBounding(
                RPSysLayout::castToBounding(mpBackBounding[i]), rPos)) {
            return true;
        }
    }

    return false;
}

/**
 * @brief Turns the highlight of the back button on or off
 * @details Nothing happens if the highlight is already so. Menus call it in
 * each frame.
 *
 * @param focus Whether the pointer is on the button
 * @param controller Remote for the cursor sound and the rumble, or -1 for none
 * @return False if the state of the button does not allow a change now, for
 * example while it is pushed
 */
bool RPSportsLytMenuFrame::FocusBack(bool focus, int controller) {
    if (mpBackState->IsState(EBackState_Wait) ||
        (focus && mpBackState->IsState(EBackState_Unfocus)) ||
        (!focus && mpBackState->IsState(EBackState_Focus))) {
        if (focus != mIsBackFocus) {
            if (focus) {
                mBackController = controller;
                mpBackState->Change(EBackState_Focus);
            } else {
                mpBackState->Change(EBackState_Unfocus);
            }
        }

        return true;
    }

    return false;
}

/**
 * @brief Plays the pressed animation of the back button
 * @details It works in any state, so the callers check IsBackWait first. They
 * wait for the end with IsBackNotPushed.
 *
 * @param playerFlag Remotes that play the sound, one bit for each
 */
void RPSportsLytMenuFrame::PushBack(u32 playerFlag) {
    mBackPlayerFlag = playerFlag;
    mpBackState->Change(EBackState_Push);
}

/**
 * @brief Tests whether the pressed animation is over (or was not started)
 */
bool RPSportsLytMenuFrame::IsBackNotPushed() const {
    return !mpBackState->IsInOrEntering(EBackState_Push);
}

/**
 * @brief Slides the back button in
 *
 * @return False while the button still slides out. Then call it again. A second
 * call before the next Calc returns false too
 */
bool RPSportsLytMenuFrame::OpenBack() {
    if (!mpBackState->IsInOrEntering(EBackState_Out) &&
        !mpBackState->IsInOrEntering(EBackState_Hidden)) {
        return true;
    }

    if (mpBackState->IsState(EBackState_Hidden)) {
        mpBackState->Change(EBackState_In);
        return true;
    }

    return false;
}

/**
 * @brief Slides the back button out
 *
 * @return False if the button is not idle, for example during the highlight.
 * Then nothing happens
 */
bool RPSportsLytMenuFrame::CloseBack() {
    if (mpBackState->IsState(EBackState_Hidden) ||
        mpBackState->IsInOrEntering(EBackState_Out)) {
        return true;
    }

    if (mpBackState->IsState(EBackState_Wait)) {
        mpBackState->Change(EBackState_Out);
        return true;
    }

    return false;
}

void RPSportsLytMenuFrame::EnterBackTextWait() {}

void RPSportsLytMenuFrame::CalcBackTextWait() {
    if (mIsBackTextChange) {
        mpBackTextState->Change(ETextState_Change);
    }
}

void RPSportsLytMenuFrame::EnterBackTextChange() {
    nw4r::lyt::Pane* pPane = mpLayout->findPane(sBackTextName);
    pPane->UnbindAllAnimation(true);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_ChangeBack], pPane, true);
    mpAnms[EAnm_ChangeBack]->play();
}

/**
 * @brief Replaces the text in the middle of the animation
 */
void RPSportsLytMenuFrame::CalcBackTextChange() {
    if (mpAnms[EAnm_ChangeBack]->getFrame() ==
        mpAnms[EAnm_ChangeBack]->getEndFrame() / 2) {
        mpBackTextBox->setMessage(mpBackTextMsg, mBackTextGroup, mBackTextIdx,
                                  mBackText);
        mBackTextId = mNextBackTextId;
        mIsBackTextChange = false;
    }

    if (mpAnms[EAnm_ChangeBack]->isFinished()) {
        mpBackTextState->Change(ETextState_Wait);
    }
}

/**
 * @brief Changes the text of the back button with an animation
 * @details Nothing happens if the ID is the one of the pending text or, when no
 * change is pending, of the current text.
 *
 * @param id ID of the text, chosen by the caller
 * @param force Whether to change it even if the ID stays the same
 * @param pMessage Message file
 * @param group Message group
 * @param idx Message index in the group
 * @param argc Number of strings that follow, for the tags of the message
 */
void RPSportsLytMenuFrame::ChangeBackText(u32 id, bool force,
                                          RPSysMessage* pMessage, u32 group,
                                          u32 idx, int argc, ...) {
    std::va_list argv;
    bool change = false;

    if (mIsBackTextChange && (force || id != mNextBackTextId)) {
        change = true;
    }
    if (!mIsBackTextChange && (force || id != mBackTextId)) {
        change = true;
    }

    if (change) {
        va_start(argv, argc);
        mpTagProcessor->PreProcessEx(pMessage->GetMsg(group, idx), mBackText,
                                     TEXT_MAX, NULL, argc, argv);
        va_end(argv);

        mNextBackTextId = id;
        mIsBackTextChange = true;
        mpBackTextMsg = pMessage;
        mBackTextGroup = group;
        mBackTextIdx = idx;
    }
}

void RPSportsLytMenuFrame::EnterCaptionWait() {}

void RPSportsLytMenuFrame::CalcCaptionWait() {
    if (mIsCaptionChange) {
        mpCaptionState->Change(ETextState_Change);
    }
}

void RPSportsLytMenuFrame::EnterCaptionChange() {
    nw4r::lyt::Pane* pPane = mpLayout->findPane(sCaptionPaneName);
    pPane->UnbindAllAnimation(true);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_ChangeText], pPane, true);
    mpAnms[EAnm_ChangeText]->play();
}

/**
 * @brief Replaces the caption in the middle of the animation
 */
void RPSportsLytMenuFrame::CalcCaptionChange() {
    if (mpAnms[EAnm_ChangeText]->getFrame() ==
        mpAnms[EAnm_ChangeText]->getEndFrame() / 2) {
        mpCaptionBox->setMessage(mpCaptionMsg, mCaptionGroup, mCaptionIdx,
                                 mCaption);
        mCaptionId = mNextCaptionId;
        mIsCaptionChange = false;
    }

    if (mpAnms[EAnm_ChangeText]->isFinished()) {
        mpCaptionState->Change(ETextState_Wait);
    }
}

/**
 * @brief Changes the caption with an animation
 * @details Nothing happens if the ID is the one of the pending text or, when no
 * change is pending, of the current text.
 *
 * @param id ID of the text, chosen by the caller
 * @param force Whether to change it even if the ID stays the same
 * @param pMessage Message file
 * @param group Message group
 * @param idx Message index in the group
 * @param argc Number of strings that follow, for the tags of the message
 */
void RPSportsLytMenuFrame::ChangeCaption(u32 id, bool force,
                                         RPSysMessage* pMessage, u32 group,
                                         u32 idx, int argc, ...) {
    std::va_list argv;
    bool change = false;

    if (mIsCaptionChange && (force || id != mNextCaptionId)) {
        change = true;
    }
    if (!mIsCaptionChange && (force || id != mCaptionId)) {
        change = true;
    }

    if (change) {
        va_start(argv, argc);
        mpTagProcessor->PreProcessEx(pMessage->GetMsg(group, idx), mCaption,
                                     TEXT_MAX, NULL, argc, argv);
        va_end(argv);

        mNextCaptionId = id;
        mIsCaptionChange = true;
        mpCaptionMsg = pMessage;
        mCaptionGroup = group;
        mCaptionIdx = idx;
    }
}

/**
 * @brief Changes the caption at once
 *
 * @param id ID of the text, chosen by the caller
 * @param pMessage Message file
 * @param group Message group
 * @param idx Message index in the group
 * @param argc Number of strings that follow, for the tags of the message
 */
void RPSportsLytMenuFrame::SetCaption(u32 id, RPSysMessage* pMessage, u32 group,
                                      u32 idx, int argc, ...) {
    std::va_list argv;

    mCaptionId = id;
    mNextCaptionId = id;
    mIsCaptionChange = false;

    va_start(argv, argc);
    mpCaptionBox->setMessage(pMessage, group, idx, argc, argv);
    va_end(argv);
}

void RPSportsLytMenuFrame::EnterNameHidden() {}

/**
 * @brief Shows the name when asked to
 * @details Changes of the player or the name that waited for the old name to
 * disappear are made here.
 */
void RPSportsLytMenuFrame::CalcNameHidden() {
    if (mIsNameIn) {
        mpNameState->Change(ENameState_In);
    }

    if (mIsPlayerChange) {
        mPlayer = mNextPlayer;
        SetPlayer(mPlayer);
        mIsPlayerChange = false;
    }

    if (mIsNameChange) {
        mpPlayerNameBox->setMessage(mpNameMsg, mNameGroup, mNameIdx, mName);
        mIsNameChange = false;
    }
}

/**
 * @brief Slides the name in, in the color of the player
 * @details Only Wii Play shows "P1" or "P2" next to it.
 */
void RPSportsLytMenuFrame::EnterNameIn() {
    mIsNameIn = false;

    nw4r::lyt::Pane* pPane = mpLayout->findPane(sNamePaneName);
    pPane->UnbindAllAnimation(true);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_InName], pPane, true);
    mpAnms[EAnm_InName]->play();

    mpLayout->findPicture("P_nameBg_01")->applyPlayerColor(mPlayer);
    mpLayout->findPicture("P_nameBg_02")->applyPlayerColor(mPlayer);

    if (mType == EType_Party) {
        if (mPlayer < 2) {
            mpPlayerBox->setMessage(mpMessage, mPlayer + MSG_PLAYER, 0);
        }
    } else {
        mpPlayerBox->SetVisible(false);
    }
}

void RPSportsLytMenuFrame::CalcNameIn() {
    if (mpAnms[EAnm_InName]->isFinished()) {
        mpNameState->Change(ENameState_Wait);
    }
}

void RPSportsLytMenuFrame::EnterNameWait() {}

void RPSportsLytMenuFrame::CalcNameWait() {
    if (mIsNameOut) {
        mpNameState->Change(ENameState_Out);
    }
}

void RPSportsLytMenuFrame::EnterNameOut() {
    mIsNameOut = false;

    nw4r::lyt::Pane* pPane = mpLayout->findPane(sNamePaneName);
    pPane->UnbindAllAnimation(true);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_OutName], pPane, true);
    mpAnms[EAnm_OutName]->play();
}

void RPSportsLytMenuFrame::CalcNameOut() {
    if (mpAnms[EAnm_OutName]->isFinished()) {
        mpNameState->Change(ENameState_Hidden);
    }
}

/**
 * @brief Shows the name of a player
 * @details When another player is shown, that name goes out first. This does
 * not change the text: see SetPlayerName.
 *
 * @param player Player index
 */
void RPSportsLytMenuFrame::SetPlayer(int player) {
    if (mpNameState->GetState() == ENameState_Hidden) {
        mPlayer = player;
        mIsNameIn = true;
        mIsNameOut = false;
    } else if (mPlayer != player) {
        mIsPlayerChange = true;
        mNextPlayer = player;
        mIsNameOut = true;
        mIsNameIn = false;
    }
}

/**
 * @brief Hides the name of the player
 */
void RPSportsLytMenuFrame::HidePlayer() {
    mIsNameOut = true;
    mIsNameIn = false;
}

/**
 * @brief Sets the text of the name
 * @details While the old name goes out, the new one waits until it is gone.
 * @bug In that case the name is used as a format string. A percent sign in the
 * name of a Mii would be read as the start of a format.
 *
 * @param pMessage Message file
 * @param group Group of the message with the size and spacing of the text
 * @param idx Index of that message
 * @param pName Name. The text of the message is not used
 */
void RPSportsLytMenuFrame::SetPlayerName(RPSysMessage* pMessage, u32 group,
                                         u32 idx, const wchar_t* pName) {
    if (mpNameState->IsInOrEntering(ENameState_Out)) {
        std::swprintf(mName, TEXT_MAX, pName);
        mIsNameChange = true;
        mpNameMsg = pMessage;
        mNameGroup = group;
        mNameIdx = idx;
    } else {
        mpPlayerNameBox->setMessage(pMessage, group, idx, pName);
    }
}

/**
 * @brief Gets the pane that marks the place of the player's Mii
 */
nw4r::lyt::Pane* RPSportsLytMenuFrame::GetModelPane() {
    return mpModelPane;
}

void RPSportsLytMenuFrame::EnterTrainingHidden() {}

/**
 * @brief Shows the window when asked to
 * @details A change of the text also opens it.
 */
void RPSportsLytMenuFrame::CalcTrainingHidden() {
    if (mIsTrainingIn) {
        mpTrainingState->Change(EWindowState_In);
    }

    if (mIsTrainingChange) {
        mpTrainingBox->setMessage(mpTrainingMsg, mTrainingGroup, mTrainingIdx,
                                  mTraining);
        OpenTraining();
        mTrainingId = mNextTrainingId;
        mIsTrainingChange = false;
    }
}

void RPSportsLytMenuFrame::EnterTrainingIn() {
    mIsTrainingIn = false;

    nw4r::lyt::Pane* pPane = mpLayout->findPane(sTrainingPaneName);
    pPane->UnbindAllAnimation(true);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_InTraining], pPane, true);
    mpAnms[EAnm_InTraining]->play();
}

void RPSportsLytMenuFrame::CalcTrainingIn() {
    if (mpAnms[EAnm_InTraining]->isFinished()) {
        mpTrainingState->Change(EWindowState_Wait);
    }
}

void RPSportsLytMenuFrame::EnterTrainingWait() {}

void RPSportsLytMenuFrame::CalcTrainingWait() {
    if (mIsTrainingOut) {
        mpTrainingState->Change(EWindowState_Out);
    } else if (mIsTrainingChange) {
        mpTrainingState->Change(EWindowState_Change);
    }
}

void RPSportsLytMenuFrame::EnterTrainingChange() {
    nw4r::lyt::Pane* pPane = mpLayout->findPane(sTrainingPaneName);
    pPane->UnbindAllAnimation(true);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_ChangeTraining], pPane, true);
    mpAnms[EAnm_ChangeTraining]->play();
}

/**
 * @brief Replaces the text in the middle of the animation
 */
void RPSportsLytMenuFrame::CalcTrainingChange() {
    if (mpAnms[EAnm_ChangeTraining]->getFrame() ==
        mpAnms[EAnm_ChangeTraining]->getEndFrame() / 2) {
        mpTrainingBox->setMessage(mpTrainingMsg, mTrainingGroup, mTrainingIdx,
                                  mTraining);
        mTrainingId = mNextTrainingId;
        mIsTrainingChange = false;
    }

    if (mpAnms[EAnm_ChangeTraining]->isFinished()) {
        mpTrainingState->Change(EWindowState_Wait);
    }
}

void RPSportsLytMenuFrame::EnterTrainingOut() {
    mIsTrainingOut = false;

    nw4r::lyt::Pane* pPane = mpLayout->findPane(sTrainingPaneName);
    pPane->UnbindAllAnimation(true);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_OutTraining], pPane, true);
    mpAnms[EAnm_OutTraining]->play();
}

void RPSportsLytMenuFrame::CalcTrainingOut() {
    if (mpAnms[EAnm_OutTraining]->isFinished()) {
        mpTrainingState->Change(EWindowState_Hidden);
    }
}

/**
 * @brief Slides in the window with the name of a training game
 */
void RPSportsLytMenuFrame::OpenTraining() {
    mIsTrainingIn = true;
    mIsTrainingOut = false;
}

/**
 * @brief Slides out the window with the name of a training game
 */
void RPSportsLytMenuFrame::CloseTraining() {
    mIsTrainingOut = true;
    mIsTrainingIn = false;
}

/**
 * @brief Changes the name of the training game with an animation
 * @details Nothing happens if the ID is the one of the pending text or, when no
 * change is pending, of the current text.
 *
 * @param id ID of the text, chosen by the caller
 * @param force Whether to change it even if the ID stays the same
 * @param pMessage Message file
 * @param group Message group
 * @param idx Message index in the group
 * @param argc Number of strings that follow, for the tags of the message
 */
void RPSportsLytMenuFrame::ChangeTraining(u32 id, bool force,
                                          RPSysMessage* pMessage, u32 group,
                                          u32 idx, int argc, ...) {
    std::va_list argv;
    bool change = false;

    if (mIsTrainingChange && (force || id != mNextTrainingId)) {
        change = true;
    }
    if (!mIsTrainingChange && (force || id != mTrainingId)) {
        change = true;
    }

    if (change) {
        va_start(argv, argc);
        mpTagProcessor->PreProcessEx(pMessage->GetMsg(group, idx), mTraining,
                                     TEXT_MAX, NULL, argc, argv);
        va_end(argv);

        mNextTrainingId = id;
        mIsTrainingChange = true;
        mpTrainingMsg = pMessage;
        mTrainingGroup = group;
        mTrainingIdx = idx;
    }
}

/**
 * @brief Changes the name of the training game at once
 *
 * @param id ID of the text, chosen by the caller
 * @param pMessage Message file
 * @param group Message group
 * @param idx Message index in the group
 * @param argc Number of strings that follow, for the tags of the message
 */
void RPSportsLytMenuFrame::SetTraining(u32 id, RPSysMessage* pMessage,
                                       u32 group, u32 idx, int argc, ...) {
    std::va_list argv;

    mTrainingId = id;
    mNextTrainingId = id;
    mIsTrainingChange = false;

    va_start(argv, argc);
    mpTrainingBox->setMessage(pMessage, group, idx, argc, argv);
    va_end(argv);
}

// The point game window works like the training window, but no function opens
// it. It stays hidden in this game.

void RPSportsLytMenuFrame::EnterPtGameHidden() {}

/**
 * @brief Shows the window when asked to
 * @details A change of the text also opens it.
 */
void RPSportsLytMenuFrame::CalcPtGameHidden() {
    if (mIsPtGameIn) {
        mpPtGameState->Change(EWindowState_In);
    }

    if (mIsPtGameChange) {
        mpPtGameBox->setMessage(mpPtGameMsg, mPtGameGroup, mPtGameIdx,
                                mPtGame);
        mIsPtGameIn = true;
        mPtGameId = mNextPtGameId;
        mIsPtGameChange = false;
    }
}

void RPSportsLytMenuFrame::EnterPtGameIn() {
    mIsPtGameIn = false;

    nw4r::lyt::Pane* pPane = mpLayout->findPane(sPtGamePaneName);
    pPane->UnbindAllAnimation(true);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_InPtGame], pPane, true);
    mpAnms[EAnm_InPtGame]->play();
}

void RPSportsLytMenuFrame::CalcPtGameIn() {
    if (mpAnms[EAnm_InPtGame]->isFinished()) {
        mpPtGameState->Change(EWindowState_Wait);
    }
}

void RPSportsLytMenuFrame::EnterPtGameWait() {}

void RPSportsLytMenuFrame::CalcPtGameWait() {
    if (mIsPtGameOut) {
        mpPtGameState->Change(EWindowState_Out);
    } else if (mIsPtGameChange) {
        mpPtGameState->Change(EWindowState_Change);
    }
}

void RPSportsLytMenuFrame::EnterPtGameChange() {
    nw4r::lyt::Pane* pPane = mpLayout->findPane(sPtGamePaneName);
    pPane->UnbindAllAnimation(true);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_ChangePtGame], pPane, true);
    mpAnms[EAnm_ChangePtGame]->play();
}

/**
 * @brief Replaces the text in the middle of the animation
 */
void RPSportsLytMenuFrame::CalcPtGameChange() {
    if (mpAnms[EAnm_ChangePtGame]->getFrame() ==
        mpAnms[EAnm_ChangePtGame]->getEndFrame() / 2) {
        mpPtGameBox->setMessage(mpPtGameMsg, mPtGameGroup, mPtGameIdx,
                                mPtGame);
        mPtGameId = mNextPtGameId;
        mIsPtGameChange = false;
    }

    if (mpAnms[EAnm_ChangePtGame]->isFinished()) {
        mpPtGameState->Change(EWindowState_Wait);
    }
}

void RPSportsLytMenuFrame::EnterPtGameOut() {
    mIsPtGameOut = false;

    nw4r::lyt::Pane* pPane = mpLayout->findPane(sPtGamePaneName);
    pPane->UnbindAllAnimation(true);
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_OutPtGame], pPane, true);
    mpAnms[EAnm_OutPtGame]->play();
}

void RPSportsLytMenuFrame::CalcPtGameOut() {
    if (mpAnms[EAnm_OutPtGame]->isFinished()) {
        mpPtGameState->Change(EWindowState_Hidden);
    }
}
