#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutButtonMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytMenuFrame.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytTrainingExplain.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPUtility/RPUtlLytButton.h>

#include <egg/core.h>
#include <nw4r/lyt.h>
#include <nw4r/math.h>

// NOTE: Only the class name is official (from upstream's unit name). The other
// names are guesses.

//! Gets the flag that sends a sound to a remote (RPSportsLytAButton.cpp)
extern "C" u32 RPSportsLytAButtonGetSpeakerFlag(s32 player);

namespace {

/**
 * @brief Message group and index pair
 */
struct MsgId {
    u32 group; // at 0x0
    u32 idx;   // at 0x4
};

} // namespace

// Cursor position while the pointer is off the screen. Only the first element
// is read, for x and for y.
// MATCH: The type is a guess. The value has its own .sdata2 object, ahead of
// the literals. A scalar const would be folded into the literal pool.
static const f32 sCursorPosNone[2] = {-5000.0f, 0.0f};

// Tables of the games, with three for each sport: Tennis, Baseball, Bowling,
// Golf and Boxing

static const MsgId sTitleMsgs[RPSportsLytTrainingExplain::EVENT_MAX] = {
    {0x514, 0},  {0x51E, 0},  {0x528, 0},  {0x8FC, 0},  {0x906, 0},
    {0x910, 0},  {0x189C, 0}, {0x18B0, 0}, {0x18A6, 0}, {0xCE4, 0},
    {0xCEE, 0},  {0xCF8, 0},  {0x14C8, 0}, {0x14BE, 0}, {0x14B4, 0},
};

static const MsgId sCommentMsgs[RPSportsLytTrainingExplain::EVENT_MAX] = {
    {0x515, 0},  {0x51F, 0},  {0x529, 0},  {0x8FD, 0},  {0x907, 0},
    {0x911, 0},  {0x189D, 0}, {0x18B1, 0}, {0x18A7, 0}, {0xCE5, 0},
    {0xCEF, 0},  {0xCF9, 0},  {0x14C9, 0}, {0x14BF, 0}, {0x14B5, 0},
};

//! "Training", "Main Menu" and "Back". Only the last entry is used
static const MsgId sFrameMsgs[3] = {
    {0x7210, 0},
    {0x1C2, 1},
    {0x1C2, 0},
};

//! Panes and bounding panes. Only the last entry is used
static const char* sPaneNames[3][2] = {
    {"P_ok_00", "B_ok_00"},
    {"??????", "??????"},
    {"P_gameScreen_00", "P_gameScreen_00"},
};

static const char* sPushAnmName = "training_01_pushA_00.brlan";
static const char* sGameScreenAnmName = "training_01_tpaGameScreen_00.brlan";

//! Text boxes: title, comment, A button and number of the event (not used here)
static const char* sTextNames[4] = {
    "T_gameTitle_00",
    "T_comment_00",
    "T_ok_00",
    "T_tairyoku_00",
};

void RPSportsLytTrainingExplain::Create() {
    mpResAccessor = RPSysLytResAccessor::create();
}

/**
 * @brief Loads the layout, animations and messages from training.arc
 *
 * @param pArchive Archive that holds training.arc
 * @param pStaticArchive Not used
 */
void RPSportsLytTrainingExplain::Load(EGG::Archive* pArchive,
                                      EGG::Archive* pStaticArchive) {
#pragma unused(pStaticArchive)

    void* pBinary =
        RPSysResourceManager::GetFileFromArchive(pArchive, "training.arc");
    mpResAccessor->mountArchive(pBinary);

    RPSysLayout* pLayout = mpLayout =
        RPSysLayout::create(NULL, mpResAccessor, "training_01.brlyt");

    mpButtonMgr = new RPSportsLayoutButtonMgr();
    mpOkButton = new RPUtlLytButton();

    mpOkButton->SetAnmObj(
        EAnm_Push, pLayout->createAnmObj(NULL, mpResAccessor, sPushAnmName));
    mpOkButton->SetAnmObj(
        EAnm_None, pLayout->createAnmObj(NULL, mpResAccessor, sPushAnmName));

    mpGameScreenAnm =
        pLayout->createAnmObj(NULL, mpResAccessor, sGameScreenAnmName);

    void* pSportsBinary =
        RPSysResourceManager::GetMessageResource("sports_message.bmg");
    mpSportsMessage = new RPSysMessage(pSportsBinary);

    void* pCommonBinary =
        RPSysResourceManager::GetMessageResource("common_message.bmg");
    mpCommonMessage = new RPSysMessage(pCommonBinary);
}

/**
 * @brief Sets up the panes and the button, and hides the layout
 */
void RPSportsLytTrainingExplain::Reset() {
    ResetPanes();

    mIsPointerValid = true;
    mUnk75 = false;

    mpRootPane = mpLayout->findPane("RootPane");
    mpRootPane->SetVisible(false);
    mState = EState_Reset;

    mpOkButton->ResetAnm(mpLayout);
}

/**
 * @brief Moves the whole layout, to slide it in and out
 *
 * @param pos New position of the root pane
 */
void RPSportsLytTrainingExplain::SetPosition(nw4r::math::VEC2 pos) {
    mpRootPane->SetTranslate(pos);
}

/**
 * @brief Shows the explanation of a training game and starts to wait for a
 * button
 *
 * @param event Game: 3 times the sport, plus its number (0 to 2). The sports
 * are in the order of the tables above
 */
void RPSportsLytTrainingExplain::SetEvent(int event) {
    // "(A): Start"
    static const MsgId sOkMsg = {0x7274, 0};

    mpRootPane->SetVisible(true);

    mpTitleText = mpLayout->findTextBox(sTextNames[0]);
    mpTitleText->setMessage(mpSportsMessage, sTitleMsgs[event].group,
                            sTitleMsgs[event].idx);

    mpCommentText = mpLayout->findTextBox(sTextNames[1]);
    mpCommentText->setMessage(mpSportsMessage, sCommentMsgs[event].group,
                              sCommentMsgs[event].idx);

    mpOkText = mpLayout->findTextBox(sTextNames[2]);
    mpOkText->setMessage(mpSportsMessage, sOkMsg.group, sOkMsg.idx);

    StartWait();
    mpMenuFrame->ChangeBackText(0, true, mpCommonMessage, sFrameMsgs[2].group,
                                sFrameMsgs[2].idx, 0);
    mCursorState = ECursorState_None;
    SetGameScreen(event);
}

/**
 * @brief Tests whether the player pressed the A button and its animation has
 * finished
 */
bool RPSportsLytTrainingExplain::IsEnd() const {
    return mState == EState_End;
}

/**
 * @brief Tests whether the player went back and the animation of the back
 * button has finished
 */
bool RPSportsLytTrainingExplain::IsBack() const {
    return mState == EState_Back;
}

/**
 * @brief Hides the layout and undoes the pressed animation
 */
void RPSportsLytTrainingExplain::Hide() {
    mpRootPane->SetVisible(false);
    mpOkButton->ResetAnm(mpLayout);
}

/**
 * @brief Plays a sound effect at the position of a button
 * @details The speaker flag is the one of the active controller.
 */
static inline void PlaySe(const char* pName, RPUtlLytButton* pButton) {
    nw4r::math::VEC2 pos =
        RPSportsLayoutUtility::GetPaneCenter(pButton->GetPane());
    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startPointCursorSe(
            pName, pos, 0.5f,
            RPSportsLytAButtonGetSpeakerFlag(
                RPSysCoreController::getActiveController()->getPlayerNo()));
}

/**
 * @brief Handles the back button and the A button
 * @details The B and - Buttons go back, and so does the A button while the
 * pointer is on the back button. Anywhere else the A button starts the game.
 */
void RPSportsLytTrainingExplain::UpdateButton() {
    if (mState != EState_Wait) {
        return;
    }

    if (mButtonState == EButtonState_Pushed) {
        if (--mTimer < 0) {
            mState = EState_End;
        }
    } else if (mButtonState == EButtonState_Back) {
        if (mpMenuFrame->IsBackNotPushed()) {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_WIN_CLOSE_01");
            mState = EState_Back;
        }
    } else if (RPSysCoreController::getActiveController()->downTrigger(
                   WPAD_BUTTON_B | WPAD_BUTTON_MINUS) &&
               mpMenuFrame->IsBackWait()) {
        mButtonState = EButtonState_Back;
        mpMenuFrame->PushBack(
            RPSportsLytAButtonGetSpeakerFlag(
                RPSysCoreController::getActiveController()->getPlayerNo()));
    } else if (mButtonState == EButtonState_Delay) {
        mButtonState = EButtonState_Ready;
    } else if (mpMenuFrame->IsInsideBack(mCursorPos)) {
        mUnk75 = false;

        if (RPSysCoreController::getActiveController()->downTrigger(
                WPAD_BUTTON_A) &&
            mpMenuFrame->IsBackWait()) {
            mButtonState = EButtonState_Back;
            mpMenuFrame->PushBack(
                RPSportsLytAButtonGetSpeakerFlag(
                    RPSysCoreController::getActiveController()->getPlayerNo()));
        } else if (mCursorState == ECursorState_None) {
            mCursorState = ECursorState_Back;
            RPSysCoreController::getActiveController()->rumble(
                RPSysCoreController::cRumblePattern_Cursor);
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_KEY_CURSOR_02");
            mpMenuFrame->FocusBack(true, -1);
        }
    } else if (RPSysCoreController::getActiveController()->downTrigger(
                   WPAD_BUTTON_A)) {
        PlaySe("RP_COMMON_SE_KEY_A_01_CTSP", mpOkButton);
        PlaySe("RP_COMMON_SE_KEY_A_01_TVSP", mpOkButton);

        mButtonState = EButtonState_Pushed;
        mpButtonMgr->StartAnm(BUTTON_OK, EAnm_Push, mpLayout);
        mTimer = mpButtonMgr->GetAnmFrameNum(BUTTON_OK);
    } else {
        mCursorState = ECursorState_None;
        mpMenuFrame->FocusBack(false, -1);
    }
}

/**
 * @brief Updates the layout and the position of the pointer
 * @details UpdateButton handles the input.
 */
void RPSportsLytTrainingExplain::Calc() {
    mpLayout->calc();

    EGG::CoreStatus status =
        *RPSysCoreController::getActiveController()->getCoreStatus();

    mCursorPos.x = sCursorPosNone[0];
    mCursorPos.y = sCursorPosNone[0];

    bool valid;
    if (status.dpd_valid_fg > 0) {
        const EGG::Vector2f& rPos =
            RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPos();
        valid = true;
        mCursorPos.x = rPos.x;
        mCursorPos.y = rPos.y;
    } else {
        valid = false;
    }

    mIsPointerValid = valid;
}

void RPSportsLytTrainingExplain::Draw() {
    mpLayout->draw();
}

/**
 * @brief Does nothing
 * @details No call is known. RPSportsLytPhysicalExplain has the same function,
 * and its scene calls it in Exit.
 */
void RPSportsLytTrainingExplain::VF_0x1C() {}

// MATCH: The next three functions are inlined into their only callers, and the
// linker strips the copies below. They have to stay at the end of the file for
// the order of the strings and the constants.

/**
 * @brief Starts waiting for a button
 */
void RPSportsLytTrainingExplain::StartWait() {
    mButtonState = EButtonState_Delay;
    mState = EState_Wait;
    mCursorPos.y = -5000.0f;
    mIsPointerValid = false;
    mUnk75 = true;
    mUnk48 = -1;
}

/**
 * @brief Sets the picture of the game
 *
 * @param event Game, which is also the frame of the animation
 */
void RPSportsLytTrainingExplain::SetGameScreen(int event) {
    RPSysLytAnmObj* pAnm = mpGameScreenAnm;

    mpLayout->unbindAnmObj(pAnm);
    pAnm->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    pAnm->play();
    pAnm->setFrame(event);
    pAnm->stop();
    RPSysLayout::bindAnmObjToPane(pAnm, mpGameScreenPane, true);
}

/**
 * @brief Sets up the button and the picture of the game, and hides the number
 * of the event
 * @details The pressed animation runs on the whole screen. The button has no
 * bounding pane, because the A button works everywhere but on the back button.
 */
void RPSportsLytTrainingExplain::ResetPanes() {
    RPSysLayout* pLayout = mpLayout;

    mpOkButton->SetPane(pLayout->findPane("N_scene_00"));
    mpOkButton->SetDefaultAnm(EAnm_None);
    mpOkButton->SetBringToFront(false);
    mpOkButton->SetForceBind(false);
    mpButtonMgr->Add(BUTTON_OK, mpOkButton);

    mpGameScreenPane = pLayout->findPane(sPaneNames[2][0]);
    RPSysLayout::bindAnmObjToPane(mpGameScreenAnm, mpGameScreenPane, true);

    mButtonState = EButtonState_Idle;
    pLayout->findPane("W_tairyoku_00")->SetVisible(false);
}
