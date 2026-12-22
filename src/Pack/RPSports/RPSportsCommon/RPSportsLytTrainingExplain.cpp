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
#include <Pack/RPSports/RPSportsCommon/RPSportsLytTrainingExplain.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPUtility/RPUtlLytButton.h>

#include <egg/core.h>
#include <nw4r/lyt.h>
#include <nw4r/math.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

extern "C" u32 fn_801D0120(s32 player);

// TODO: These belong to RPSportsLytMenuFrame. Use the real members once that
// unit is written.
extern "C" void fn_801D6E40(RPSportsLytMenuFrame* pFrame, u32 id, int force,
                            RPSysMessage* pMessage, u32 group, u32 idx, int num,
                            ...);
extern "C" bool fn_801D71E0(RPSportsLytMenuFrame* pFrame);
extern "C" void fn_801D7210(RPSportsLytMenuFrame* pFrame, u32 playerFlag);
extern "C" bool fn_801D7220(RPSportsLytMenuFrame* pFrame, bool on, int player);
extern "C" bool fn_801D72EC(RPSportsLytMenuFrame* pFrame,
                            const EGG::Vector2f& rPos);
extern "C" bool fn_801D7374(RPSportsLytMenuFrame* pFrame);

namespace {

/**
 * @brief Message group and index pair
 */
struct MsgId {
    u32 group; // at 0x0
    u32 idx;   // at 0x4
};

} // namespace

// Cursor position while the pointer is off the screen.
// TODO: The type is a guess. The original loads one -5000.0f from
// its own .sdata2 object, ahead of the literals. A scalar const gets folded
// into the literal pool, and only element 0 is ever read.
static const f32 sCursorPosNone[2] = {-5000.0f, 0.0f};

static const MsgId sTitleMsgs[15] = {
    {0x514, 0},  {0x51E, 0},  {0x528, 0},  {0x8FC, 0},  {0x906, 0},
    {0x910, 0},  {0x189C, 0}, {0x18B0, 0}, {0x18A6, 0}, {0xCE4, 0},
    {0xCEE, 0},  {0xCF8, 0},  {0x14C8, 0}, {0x14BE, 0}, {0x14B4, 0},
};

static const MsgId sCommentMsgs[15] = {
    {0x515, 0},  {0x51F, 0},  {0x529, 0},  {0x8FD, 0},  {0x907, 0},
    {0x911, 0},  {0x189D, 0}, {0x18B1, 0}, {0x18A7, 0}, {0xCE5, 0},
    {0xCEF, 0},  {0xCF9, 0},  {0x14C9, 0}, {0x14BF, 0}, {0x14B5, 0},
};

static const MsgId sFrameMsgs[3] = {
    {0x7210, 0},
    {0x1C2, 1},
    {0x1C2, 0},
};

static const char* sPaneNames[3][2] = {
    {"P_ok_00", "B_ok_00"},
    {"??????", "??????"},
    {"P_gameScreen_00", "P_gameScreen_00"},
};

static const char* sPushAnmName = "training_01_pushA_00.brlan";
static const char* sGameScreenAnmName = "training_01_tpaGameScreen_00.brlan";

static const char* sTextNames[4] = {
    "T_gameTitle_00",
    "T_comment_00",
    "T_ok_00",
    "T_tairyoku_00",
};

/**
 * @brief Creates the resource accessor
 */
void RPSportsLytTrainingExplain::Create() {
    mpResAccessor = RPSysLytResAccessor::create();
}

/**
 * @brief Loads the layout, animations and messages from training.arc
 *
 * @param pArchive Archive that holds training.arc
 */
void RPSportsLytTrainingExplain::Load(EGG::Archive* pArchive) {
    void* pBinary =
        RPSysResourceManager::GetFileFromArchive(pArchive, "training.arc");
    mpResAccessor->mountArchive(pBinary);

    RPSysLayout* pLayout = mpLayout =
        RPSysLayout::create(NULL, mpResAccessor, "training_01.brlyt");

    mpButtonMgr = new RPSportsLayoutButtonMgr();
    mpOkButton = new RPUtlLytButton();

    mpOkButton->SetAnmObj(
        3, pLayout->createAnmObj(NULL, mpResAccessor, sPushAnmName));
    mpOkButton->SetAnmObj(
        0, pLayout->createAnmObj(NULL, mpResAccessor, sPushAnmName));

    mpGameScreenAnm =
        pLayout->createAnmObj(NULL, mpResAccessor, sGameScreenAnmName);

    void* pSportsBinary =
        RPSysResourceManager::GetMessageResource("sports_message.bmg");
    mpSportsMessage = new RPSysMessage(pSportsBinary);

    void* pCommonBinary =
        RPSysResourceManager::GetMessageResource("common_message.bmg");
    mpCommonMessage = new RPSysMessage(pCommonBinary);
}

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
 * @brief Moves the whole layout
 *
 * @param pos New position of the root pane
 */
void RPSportsLytTrainingExplain::SetPosition(nw4r::math::VEC2 pos) {
    mpRootPane->SetTranslate(pos);
}

/**
 * @brief Sets the title and comment for a training event
 *
 * @param event Event index
 */
void RPSportsLytTrainingExplain::SetEvent(int event) {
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
    fn_801D6E40(mpMenuFrame, 0, 1, mpCommonMessage, sFrameMsgs[2].group,
                sFrameMsgs[2].idx, 0);
    mCursorState = 2;
    SetGameScreen(event);
}

/**
 * @brief Tests whether the explanation has finished
 */
bool RPSportsLytTrainingExplain::IsEnd() const {
    return mState == EState_End;
}

/**
 * @brief Tests whether the player went back to the training menu
 */
bool RPSportsLytTrainingExplain::IsBack() const {
    return mState == EState_Back;
}

/**
 * @brief Hides the layout
 */
void RPSportsLytTrainingExplain::Hide() {
    mpRootPane->SetVisible(false);
    mpOkButton->ResetAnm(mpLayout);
}

/**
 * @brief Plays a sound effect at a button's position
 */
static inline void PlaySe(const char* pName, RPUtlLytButton* pButton) {
    nw4r::math::VEC2 pos =
        RPSportsLayoutUtility::GetPaneCenter(pButton->GetPane());
    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startPointCursorSe(
            pName, pos, 0.5f,
            fn_801D0120(
                RPSysCoreController::getActiveController()->getPlayerNo()));
}

/**
 * @brief Handles the back button and the A button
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
        if (fn_801D71E0(mpMenuFrame)) {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_WIN_CLOSE_01");
            mState = EState_Back;
        }
    } else if (RPSysCoreController::getActiveController()->downTrigger(
                   WPAD_BUTTON_B | WPAD_BUTTON_MINUS) &&
               fn_801D7374(mpMenuFrame)) {
        mButtonState = EButtonState_Back;
        fn_801D7210(
            mpMenuFrame,
            fn_801D0120(
                RPSysCoreController::getActiveController()->getPlayerNo()));
    } else if (mButtonState == EButtonState_Delay) {
        mButtonState = EButtonState_Ready;
    } else if (fn_801D72EC(mpMenuFrame, mCursorPos)) {
        mUnk75 = false;

        if (RPSysCoreController::getActiveController()->downTrigger(
                WPAD_BUTTON_A) &&
            fn_801D7374(mpMenuFrame)) {
            mButtonState = EButtonState_Back;
            fn_801D7210(
                mpMenuFrame,
                fn_801D0120(
                    RPSysCoreController::getActiveController()->getPlayerNo()));
        } else if (mCursorState == 2) {
            mCursorState = 0;
            RPSysCoreController::getActiveController()->rumble(
                RPSysCoreController::cRumblePattern_Cursor);
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_KEY_CURSOR_02");
            fn_801D7220(mpMenuFrame, true, -1);
        }
    } else if (RPSysCoreController::getActiveController()->downTrigger(
                   WPAD_BUTTON_A)) {
        PlaySe("RP_COMMON_SE_KEY_A_01_CTSP", mpOkButton);
        PlaySe("RP_COMMON_SE_KEY_A_01_TVSP", mpOkButton);

        mButtonState = EButtonState_Pushed;
        mpButtonMgr->StartAnm(0, 3, mpLayout);
        mTimer = mpButtonMgr->GetAnmFrameNum(0);
    } else {
        mCursorState = 2;
        fn_801D7220(mpMenuFrame, false, -1);
    }
}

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

void RPSportsLytTrainingExplain::VF_0x1C() {}

// The original has these three inlined into their only callers. The linker drops
// the out-of-line copies, but the string pool and .sdata2 order show that they
// are defined after every other function.

/**
 * @brief Starts waiting for the A button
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
 * @brief Sets the game screen picture for a training event
 *
 * @param event Event index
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
 * @brief Sets up the OK button and the panes
 */
void RPSportsLytTrainingExplain::ResetPanes() {
    RPSysLayout* pLayout = mpLayout;

    mpOkButton->SetPane(pLayout->findPane("N_scene_00"));
    mpOkButton->SetDefaultAnm(0);
    mpOkButton->SetBringToFront(false);
    mpOkButton->SetForceBind(false);
    mpButtonMgr->Add(0, mpOkButton);

    mpGameScreenPane = pLayout->findPane(sPaneNames[2][0]);
    RPSysLayout::bindAnmObjToPane(mpGameScreenAnm, mpGameScreenPane, true);

    mButtonState = EButtonState_Idle;
    pLayout->findPane("W_tairyoku_00")->SetVisible(false);
}
