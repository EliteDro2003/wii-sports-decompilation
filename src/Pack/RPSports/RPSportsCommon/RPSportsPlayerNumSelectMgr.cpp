#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytABPress.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayAdvice.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerNumSelect.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerNumSelectMgr.h>
#include <Pack/RPSystem/RPSysPlayerMgr.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPUtility/RPUtlLytFrameCursor.h>

#include <egg/core.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

// MWCC emits this file's functions in reverse source order, so the
// definitions run from the highest address down.

// TODO: These belong to RPSportsLytABPress, RPSportsLytPlayAdvice
// and RPSportsLytMenuFrame. Use the real members once those units are written.
extern "C" bool fn_801D1948(RPSportsLytABPress* pABPress);
extern "C" bool fn_801D1950(RPSportsLytABPress* pABPress, int player);
extern "C" void fn_801D19DC(RPSportsLytABPress* pABPress, int player);
extern "C" void fn_801D1AA8(RPSportsLytABPress* pABPress);
extern "C" void fn_801D1AC0(RPSportsLytABPress* pABPress);
extern "C" void fn_801D21A8(RPSportsLytABPress* pABPress);
extern "C" void fn_801D2204(RPSportsLytABPress* pABPress,
                            EGG::Archive* pArchive, RPSysMessage* pMessage,
                            int arg3);

extern "C" bool fn_801D71E0(RPSportsLytMenuFrame* pFrame);
extern "C" void fn_801D7210(RPSportsLytMenuFrame* pFrame, u32 playerFlag);
extern "C" bool fn_801D7220(RPSportsLytMenuFrame* pFrame, bool on, int player);
extern "C" bool fn_801D72EC(RPSportsLytMenuFrame* pFrame,
                            const EGG::Vector2f& rPos);
extern "C" bool fn_801D7374(RPSportsLytMenuFrame* pFrame);

RPSportsPlayerNumSelectMgr* RPSportsPlayerNumSelectMgr::spInstance;

/**
 * @brief Constructor
 */
RPSportsPlayerNumSelectMgr::Arg::Arg() {
    num = 0;

    for (int i = 0; i < PLAYER_MAX; i++) {
        pAvatars[i] = NULL;
        controllers[i] = -1;
    }

    advice = -1;
    isABPress = false;
}

/**
 * @brief Creates the instance
 *
 * @param mode Player select mode
 */
void RPSportsPlayerNumSelectMgr::CreateInstance(int mode) {
    spInstance = new RPSportsPlayerNumSelectMgr(mode);
}

/**
 * @brief Destructor
 */
RPSportsPlayerNumSelectMgr::~RPSportsPlayerNumSelectMgr() {}

/**
 * @brief Destroys the instance
 */
void RPSportsPlayerNumSelectMgr::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

/**
 * @brief Constructor
 *
 * @param mode Player select mode
 */
RPSportsPlayerNumSelectMgr::RPSportsPlayerNumSelectMgr(int mode) {
    mMode = mode;

    mpStateMachine =
        new RPSportsMgrStateMachine<RPSportsPlayerNumSelectMgr>(this,
                                                                EState_Max);

    RPSportsMgrStateMachine<RPSportsPlayerNumSelectMgr>::StateFunc
        funcs[EState_Max][2] = {
            {NULL, NULL},
            {&RPSportsPlayerNumSelectMgr::EnterIn,
             &RPSportsPlayerNumSelectMgr::CalcIn},
            {&RPSportsPlayerNumSelectMgr::EnterSelect,
             &RPSportsPlayerNumSelectMgr::CalcSelect},
            {&RPSportsPlayerNumSelectMgr::EnterDecide,
             &RPSportsPlayerNumSelectMgr::CalcDecide},
            {&RPSportsPlayerNumSelectMgr::EnterBack,
             &RPSportsPlayerNumSelectMgr::CalcBack},
            {&RPSportsPlayerNumSelectMgr::EnterAdvice,
             &RPSportsPlayerNumSelectMgr::CalcAdvice},
            {&RPSportsPlayerNumSelectMgr::EnterABPress,
             &RPSportsPlayerNumSelectMgr::CalcABPress},
            {&RPSportsPlayerNumSelectMgr::EnterOut,
             &RPSportsPlayerNumSelectMgr::CalcOut},
            {&RPSportsPlayerNumSelectMgr::EnterEnd, NULL},
        };

    for (int i = 0; i < EState_Max; i++) {
        mpStateMachine->Regist(funcs[i][0], funcs[i][1], i);
    }

    mpLayout = new RPSportsLytPlayerNumSelect();
    mpPlayAdvice = new RPSportsLytPlayAdvice();
    mpMenuFrame = NULL;
    mpFrameCursor = new RPUtlLytFrameCursor();

    if (mMode == 0) {
        mpABPress = new RPSportsLytABPress();
    } else {
        mpABPress = NULL;
    }
}

/**
 * @brief Loads the layouts
 */
void RPSportsPlayerNumSelectMgr::Load() {
    EGG::Archive* pCommon =
        RP_GET_INSTANCE(RPSysResourceManager)->GetStaticLocalArchive();
    EGG::Archive* pArchive = RPSysResourceManager::LoadGameLocalArchive();

    void* pBinary =
        RPSysResourceManager::GetMessageResource("common_message.bmg");
    mpMessage = new RPSysMessage(pBinary);

    mpLayout->Load(pArchive);
    mpPlayAdvice->Load(pArchive);
    mpFrameCursor->Load(pCommon);

    if (mpABPress != NULL) {
        fn_801D2204(mpABPress, pCommon, mpMessage, 0);
    }
}

/**
 * @brief Hides everything
 *
 * @param pMenuFrame Menu frame that owns the back button
 */
void RPSportsPlayerNumSelectMgr::Reset(RPSportsLytMenuFrame* pMenuFrame) {
    mpStateMachine->Init(EState_Hidden);

    mResult = EResult_None;
    mButton = RPSportsLytPlayerNumSelect::EButton_Ok;
    mPrevButton = RPSportsLytPlayerNumSelect::EButton_Ok;
    mCursorPos = EGG::Vector2f::zero;
    mPointedButton = RPSportsLytPlayerNumSelect::EButton_None;
    mPrevPointedButton = RPSportsLytPlayerNumSelect::EButton_None;
    mIsBackPointed = false;
    mpMenuFrame = pMenuFrame;

    mpLayout->Reset();
    mpPlayAdvice->Reset();

    mpFrameCursor->Reset();
    mpFrameCursor->SetFrame(0);
    mpFrameCursor->SetEnable(false);

    if (mpABPress != NULL) {
        fn_801D21A8(mpABPress);
    }
}

/**
 * @brief Updates the state and the layouts
 */
void RPSportsPlayerNumSelectMgr::Calc() {
    mCursorPos = RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPos();

    mPrevPointedButton = mPointedButton;
    mPointedButton = mpLayout->GetPointedButton(mCursorPos);

    mpStateMachine->Calc();

    int state = mpStateMachine->GetState();
    if (state == EState_Hidden ||
        (state == EState_End && mResult != EResult_Decide)) {
        return;
    }

    if (mButton != RPSportsLytPlayerNumSelect::EButton_None) {
        mPrevButton = mButton;
    }

    mpLayout->Calc();
    mpPlayAdvice->Calc();
    mpFrameCursor->Calc();

    if (mpABPress != NULL) {
        fn_801D1AC0(mpABPress);
    }
}

void RPSportsPlayerNumSelectMgr::EnterIn() {
    mpLayout->Show();
    mPointedButton = mButton;
    mIsCursor = true;
}

void RPSportsPlayerNumSelectMgr::CalcIn() {
    if (mpLayout->IsWait()) {
        mpStateMachine->Change(EState_Select);
    }
}

void RPSportsPlayerNumSelectMgr::EnterSelect() {
    mPrevPointedButton = RPSportsLytPlayerNumSelect::EButton_None;
}

/**
 * @brief Moves between the buttons with the pointer or the +Control Pad
 */
void RPSportsPlayerNumSelectMgr::CalcSelect() {
    int button = mButton;

    if (mPointedButton != RPSportsLytPlayerNumSelect::EButton_None) {
        mButton = mPointedButton;
        mIsCursor = false;

        if (!fn_801D72EC(mpMenuFrame, mCursorPos) &&
            (mPointedButton != mPrevPointedButton || mIsBackPointed)) {
            RPSysCoreController::getActiveController()->rumble(
                RPSysCoreController::cRumblePattern_Cursor);
            mpLayout->PlayCursorSe(mButton);
        }
    } else if (!mIsCursor) {
        if (RPSysCoreController::getActiveController()->downTrigger(
                RPSysCoreController::cCursorButtons)) {
            mIsCursor = true;
            mButton = mPrevButton;
            mpLayout->PlayCursorSe(mButton);
        } else {
            mButton = RPSportsLytPlayerNumSelect::EButton_None;
        }
    } else {
        u32 trig = RPSysCoreController::getActiveController()->getCursorTrig();

        if (trig & (EGG::cCORE_BUTTON_LEFT | EGG::cCORE_FSSTICK_LEFT)) {
            mButton = RPSportsLytPlayerNumSelect::EButton_Cancel;
        } else if (trig & (EGG::cCORE_BUTTON_RIGHT |
                           EGG::cCORE_FSSTICK_RIGHT)) {
            mButton = RPSportsLytPlayerNumSelect::EButton_Ok;
        }

        if (mButton != button) {
            mpLayout->PlayCursorSe(mButton);
        }
    }

    if (fn_801D72EC(mpMenuFrame, mCursorPos)) {
        fn_801D7220(mpMenuFrame, true,
                    RPSysCoreController::getActiveController()->getPlayerNo());
        mButton = RPSportsLytPlayerNumSelect::EButton_None;
        mIsCursor = false;
        mIsBackPointed = true;
    } else {
        fn_801D7220(mpMenuFrame, false, -1);
        mIsBackPointed = false;
    }

    if (mButton != RPSportsLytPlayerNumSelect::EButton_None) {
        mpLayout->Select(mButton);
    } else {
        mpLayout->DeselectAll();
    }

    if (mButton != RPSportsLytPlayerNumSelect::EButton_None &&
        RPSysCoreController::getActiveController()->downTrigger(
            WPAD_BUTTON_A)) {
        mpStateMachine->Change(EState_Decide);
    } else if (fn_801D7374(mpMenuFrame) &&
               (RPSysCoreController::getActiveController()->downTrigger(
                    WPAD_BUTTON_B | WPAD_BUTTON_MINUS) ||
                (fn_801D72EC(mpMenuFrame, mCursorPos) &&
                 RPSysCoreController::getActiveController()->downTrigger(
                     WPAD_BUTTON_A)))) {
        mpStateMachine->Change(EState_Back);
        mButton = RPSportsLytPlayerNumSelect::EButton_None;
        mIsCursor = false;
    }

    if (mIsCursor) {
        mpFrameCursor->SetEnable(true);
        mpFrameCursor->SetTarget(mpLayout->GetBoundingPane(mButton));
    } else {
        mpFrameCursor->SetEnable(false);
    }
}

void RPSportsPlayerNumSelectMgr::EnterDecide() {
    mpLayout->Decide(mButton,
                     RP_GET_INSTANCE(RPSysPlayerMgr)->getSpeakerFlag(-1));
    mIsCursor = false;
    mpFrameCursor->SetEnable(false);

    switch (mButton) {
    case RPSportsLytPlayerNumSelect::EButton_Ok: {
        mResult = EResult_Decide;
        break;
    }

    case RPSportsLytPlayerNumSelect::EButton_Cancel: {
        mResult = EResult_Cancel;
        break;
    }

    case RPSportsLytPlayerNumSelect::EButton_None: {
        break;
    }
    }
}

void RPSportsPlayerNumSelectMgr::CalcDecide() {
    if (mButton != RPSportsLytPlayerNumSelect::EButton_None) {
        mpLayout->Select(mButton);
    } else {
        mpLayout->DeselectAll();
    }

    if (mpLayout->IsDecided()) {
        if (mButton == RPSportsLytPlayerNumSelect::EButton_Ok) {
            if (mArg.advice == -1) {
                mpStateMachine->Change(EState_End);
            } else {
                mpStateMachine->Change(EState_Advice);
            }
        } else {
            mpStateMachine->Change(EState_Out);
        }
    }
}

void RPSportsPlayerNumSelectMgr::EnterBack() {
    fn_801D7210(mpMenuFrame,
                RP_GET_INSTANCE(RPSysPlayerMgr)->getSpeakerFlag(-1));
    mpFrameCursor->SetEnable(false);
    mResult = EResult_MenuBack;
}

void RPSportsPlayerNumSelectMgr::CalcBack() {
    mpLayout->DeselectAll();

    if (fn_801D71E0(mpMenuFrame)) {
        mpStateMachine->Change(EState_Out);
    }
}

void RPSportsPlayerNumSelectMgr::EnterAdvice() {
    bool isABPress = false;
    if (mArg.isABPress && mpABPress != NULL && fn_801D1950(mpABPress, -1)) {
        isABPress = true;
    }

    mpPlayAdvice->Open(mArg.advice, isABPress);
    mpFrameCursor->SetEnable(false);
}

void RPSportsPlayerNumSelectMgr::CalcAdvice() {
    if (mpPlayAdvice->IsState(RPSportsLytPlayAdvice::EState_Wait) &&
        RPSysCoreController::getActiveController()->downTrigger(
            WPAD_BUTTON_A)) {
        mpPlayAdvice->Decide(
            RP_GET_INSTANCE(RPSysPlayerMgr)->getSpeakerFlag(-1));
    }

    if (mpPlayAdvice->IsState(RPSportsLytPlayAdvice::EState_End)) {
        if (mArg.isABPress && mpABPress != NULL &&
            fn_801D1950(mpABPress, -1)) {
            mpStateMachine->Change(EState_ABPress);
        } else {
            mpStateMachine->Change(EState_End);
        }
    }
}

void RPSportsPlayerNumSelectMgr::EnterABPress() {
    for (int i = 0; i < PLAYER_MAX; i++) {
        mpABPress->SetAvatar(i, mArg.pAvatars[i]);
    }

    fn_801D19DC(mpABPress, -1);
}

void RPSportsPlayerNumSelectMgr::CalcABPress() {
    if (fn_801D1948(mpABPress)) {
        mpStateMachine->Change(EState_End);
    }
}

void RPSportsPlayerNumSelectMgr::EnterOut() {
    mpLayout->Hide();
}

void RPSportsPlayerNumSelectMgr::CalcOut() {
    if (mpLayout->IsEnd()) {
        mpStateMachine->Change(EState_End);
    }
}

void RPSportsPlayerNumSelectMgr::EnterEnd() {}

/**
 * @brief Draws the player list
 */
void RPSportsPlayerNumSelectMgr::Draw() {
    int state = mpStateMachine->GetState();
    if (state == EState_Hidden ||
        (state == EState_End && mResult != EResult_Decide)) {
        return;
    }

    mpLayout->Draw();
}

/**
 * @brief Draws the frame cursor
 */
void RPSportsPlayerNumSelectMgr::DrawCursor() {
    int state = mpStateMachine->GetState();
    if (state == EState_Hidden ||
        (state == EState_End && mResult != EResult_Decide)) {
        return;
    }

    mpFrameCursor->Draw();
}

/**
 * @brief Draws the play advice and the A and B Button check
 */
void RPSportsPlayerNumSelectMgr::DrawFront() {
    int state = mpStateMachine->GetState();
    if (state == EState_Hidden ||
        (state == EState_End && mResult != EResult_Decide)) {
        return;
    }

    mpPlayAdvice->Draw();

    if (mpABPress != NULL) {
        fn_801D1AA8(mpABPress);
    }
}

/**
 * @brief Starts the selection
 *
 * @param rArg Start arguments
 */
void RPSportsPlayerNumSelectMgr::Start(const Arg& rArg) {
    Reset(mpMenuFrame);

    mArg = rArg;
    mResult = EResult_None;
    mpStateMachine->Change(EState_In);
}

/**
 * @brief Gets the pane that marks where a player's Mii is drawn
 *
 * @param player Player index
 */
nw4r::lyt::Pane* RPSportsPlayerNumSelectMgr::Get3DPane(int player) {
    return mpLayout->Get3DPane(player);
}
