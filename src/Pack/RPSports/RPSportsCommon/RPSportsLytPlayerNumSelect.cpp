#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerNumSelect.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerTag.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerNumSelectMgr.h>

#include <egg/core.h>
#include <egg/gfxe/eggScreen.h>
#include <nw4r/lyt.h>

#include <cstdio>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

// MWCC emits this file's functions in reverse source order, so the
// definitions run from the highest address down.

extern "C" void RPUtlLayoutSimpleBaseMountArchive(
    EGG::Archive* pArchive, const char* pName, RPSysLytResAccessor* pAccessor);

//! Message groups in common_message.bmg
static const int MSG_PLAY = 620;   //!< "Play with this Mii." / "these Miis."
static const int MSG_CHANGE = 650; //!< "Change"
static const int MSG_OK = 651;     //!< "OK"

/**
 * @brief Sets up the state machines and creates a tag for each player
 */
RPSportsLytPlayerNumSelect::RPSportsLytPlayerNumSelect() {
    mpStateMachine = new StateMachine(this, EState_Max);

    StateMachine::StateFunc funcs[EState_Max][2] = {
        {NULL, NULL},
        {&RPSportsLytPlayerNumSelect::EnterIn,
         &RPSportsLytPlayerNumSelect::CalcIn},
        {&RPSportsLytPlayerNumSelect::EnterWait,
         &RPSportsLytPlayerNumSelect::CalcWait},
        {&RPSportsLytPlayerNumSelect::EnterDecide,
         &RPSportsLytPlayerNumSelect::CalcDecide},
        {&RPSportsLytPlayerNumSelect::EnterOut,
         &RPSportsLytPlayerNumSelect::CalcOut},
        {NULL, NULL},
    };

    for (int i = 0; i < EState_Max; i++) {
        mpStateMachine->Regist(funcs[i][0], funcs[i][1], i);
    }

    for (int i = 0; i < EButton_Max; i++) {
        mpButtonStateMachines[i] = new StateMachine(this, EButtonState_Max);

        StateMachine::StateFunc funcs[EButtonState_Max][2] = {
            {&RPSportsLytPlayerNumSelect::EnterButtonOn,
             &RPSportsLytPlayerNumSelect::CalcButtonOn},
            {&RPSportsLytPlayerNumSelect::EnterButtonTurnOn,
             &RPSportsLytPlayerNumSelect::CalcButtonTurnOn},
            {&RPSportsLytPlayerNumSelect::EnterButtonOff,
             &RPSportsLytPlayerNumSelect::CalcButtonOff},
            {&RPSportsLytPlayerNumSelect::EnterButtonTurnOff,
             &RPSportsLytPlayerNumSelect::CalcButtonTurnOff},
            {&RPSportsLytPlayerNumSelect::EnterButtonPush,
             &RPSportsLytPlayerNumSelect::CalcButtonPush},
            {NULL, NULL},
        };

        for (int j = 0; j < EButtonState_Max; j++) {
            mpButtonStateMachines[i]->Regist(funcs[j][0], funcs[j][1], j);
        }
    }

    for (int i = 0; i < PLAYER_MAX; i++) {
        mpTags[i] = new RPSportsLytPlayerTag(i);
    }
}

/**
 * @brief Loads the layout, its animations and the player tags
 *
 * @param pArchive Layout archive
 */
void RPSportsLytPlayerNumSelect::Load(EGG::Archive* pArchive) {
    RPUtlLayoutSimpleBaseMountArchive(pArchive, "playerSelect.arc", mpAccessor);
    mpLayout = RPSysLayout::create(NULL, mpAccessor, "playerSelect_02.brlyt");

    const char* anmNames[EAnm_Max] = {"playerSelect_02_inFrame_00.brlan",
                                      "playerSelect_02_outFrame_00.brlan"};
    const char* buttonAnmNames[EButtonAnm_Max] = {
        "playerSelect_02_activeButton_00.brlan",
        "playerSelect_02_pushButton_00.brlan"};

    for (int i = 0; i < EAnm_Max; i++) {
        mpAnms[i] = mpLayout->createAnmObj(NULL, mpAccessor, anmNames[i]);
    }

    for (int i = 0; i < EButtonAnm_Max; i++) {
        for (int j = 0; j < EButton_Max; j++) {
            mpButtonAnms[i][j] =
                mpLayout->createAnmObj(NULL, mpAccessor, buttonAnmNames[i]);
        }
    }

    char name[32];

    for (int i = 0; i < EButton_Max; i++) {
        std::snprintf(name, sizeof(name), "P_button_%02u", i);
        mpButtonPanes[i] = mpLayout->findPane(name);
    }

    for (int i = 0; i < EButton_Max; i++) {
        std::snprintf(name, sizeof(name), "B_button_%02u", i);
        mpBoundingPanes[i] = mpLayout->findPane(name);
    }

    RPSysMessage* pMessage =
        RP_GET_INSTANCE(RPSportsPlayerNumSelectMgr)->GetMessage();
    mpLayout->findTextBox("T_button_00")
        ->setMessage(pMessage, MSG_CHANGE, 0, 0);
    mpLayout->findTextBox("T_button_01")->setMessage(pMessage, MSG_OK, 0, 0);

    for (int i = 0; i < PLAYER_MAX; i++) {
        mpTags[i]->Load(pArchive);
    }
}

/**
 * @brief Hides the layout and stops its animations
 */
void RPSportsLytPlayerNumSelect::Reset() {
    mpStateMachine->Init(EState_Hidden);

    for (int i = 0; i < EButton_Max; i++) {
        mpButtonStateMachines[i]->Init(EButtonState_Off);
    }

    for (int i = 0; i < EAnm_Max; i++) {
        mpAnms[i]->reset();
        mpAnms[i]->stop();
        mpAnms[i]->setFrame(0.0f);
    }

    for (int i = 0; i < EButtonAnm_Max; i++) {
        for (int j = 0; j < EButton_Max; j++) {
            mpButtonAnms[i][j]->reset();
            mpButtonAnms[i][j]->stop();
            mpButtonAnms[i][j]->setFrame(0.0f);
        }
    }

    mpLayout->unbindAllAnmObj();

    for (int i = 0; i < EButton_Max; i++) {
        mpButtonPanes[i]->UnbindAllAnimation(true);
    }

    mDecidedButton = EButton_None;

    for (int i = 0; i < PLAYER_MAX; i++) {
        mpTags[i]->Reset();
    }
}

/**
 * @brief Updates the states, the layout and the player tags
 * @details Moves each tag to its place in the layout.
 */
void RPSportsLytPlayerNumSelect::Calc() {
    mpStateMachine->Calc();

    for (int i = 0; i < EButton_Max; i++) {
        mCurrentButton = i;
        mpButtonStateMachines[i]->Calc();
    }

    if (mpStateMachine->GetState() != EState_Hidden &&
        mpStateMachine->GetState() != EState_End) {
        mpLayout->calc();

        for (int i = 0;
             i < RP_GET_INSTANCE(RPSportsPlayerNumSelectMgr)->GetArg().num;
             i++) {
            const nw4r::math::MTX34& rMtx = mpTagPanes[i]->GetGlobalMtx();
            mpTags[i]->SetPosition(EGG::Vector2f(rMtx._03, rMtx._13));
            mpTags[i]->Calc();
        }
    }
}

void RPSportsLytPlayerNumSelect::EnterIn() {
    mpLayout->unbindAllAnmObj();
    mpLayout->bindAnmObj(mpAnms[EAnm_In]);
    mpAnms[EAnm_In]->play();
}

void RPSportsLytPlayerNumSelect::CalcIn() {
    if (mpAnms[EAnm_In]->isFinished()) {
        mpStateMachine->Change(EState_Wait);
    }
}

void RPSportsLytPlayerNumSelect::EnterWait() {}

void RPSportsLytPlayerNumSelect::CalcWait() {}

void RPSportsLytPlayerNumSelect::EnterDecide() {}

void RPSportsLytPlayerNumSelect::CalcDecide() {
    if (mpButtonStateMachines[mDecidedButton]->GetState() ==
        EButtonState_PushEnd) {
        mpStateMachine->Change(EState_Wait);
    }
}

void RPSportsLytPlayerNumSelect::EnterOut() {
    mpLayout->unbindAllAnmObj();
    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Out],
                                  mpLayout->findPane("N_scene_00"), false);
    mpAnms[EAnm_Out]->play();
}

void RPSportsLytPlayerNumSelect::CalcOut() {
    if (mpAnms[EAnm_Out]->isFinished()) {
        mpStateMachine->Change(EState_End);
    }
}

void RPSportsLytPlayerNumSelect::EnterButtonOn() {}

void RPSportsLytPlayerNumSelect::CalcButtonOn() {}

/**
 * @brief Runs the highlight animation forwards from where it is
 */
void RPSportsLytPlayerNumSelect::EnterButtonTurnOn() {
    mpButtonPanes[mCurrentButton]->UnbindAllAnimation(true);
    RPSysLayout::forceBindAnmObjToPane(
        mpButtonAnms[EButtonAnm_Active][mCurrentButton],
        mpButtonPanes[mCurrentButton], true);
    mpButtonAnms[EButtonAnm_Active][mCurrentButton]->play(
        mpButtonAnms[EButtonAnm_Active][mCurrentButton]->getFrame());
    mpButtonAnms[EButtonAnm_Active][mCurrentButton]->setPlayMode(
        RPSysFrameCtrl::cPlayMode_OneTime);
    mpButtonAnms[EButtonAnm_Active][mCurrentButton]->setRate(1.0f);
}

void RPSportsLytPlayerNumSelect::CalcButtonTurnOn() {
    if (mpButtonAnms[EButtonAnm_Active][mCurrentButton]->isFinished()) {
        mpButtonStateMachines[mCurrentButton]->Change(EButtonState_On);
    }
}

void RPSportsLytPlayerNumSelect::EnterButtonOff() {}

void RPSportsLytPlayerNumSelect::CalcButtonOff() {}

/**
 * @brief Runs the highlight animation backwards from where it is
 */
void RPSportsLytPlayerNumSelect::EnterButtonTurnOff() {
    mpButtonPanes[mCurrentButton]->UnbindAllAnimation(true);
    RPSysLayout::forceBindAnmObjToPane(
        mpButtonAnms[EButtonAnm_Active][mCurrentButton],
        mpButtonPanes[mCurrentButton], true);
    mpButtonAnms[EButtonAnm_Active][mCurrentButton]->play(
        mpButtonAnms[EButtonAnm_Active][mCurrentButton]->getFrame());
    mpButtonAnms[EButtonAnm_Active][mCurrentButton]->setPlayMode(
        RPSysFrameCtrl::cPlayMode_Rewind);
    mpButtonAnms[EButtonAnm_Active][mCurrentButton]->setRate(-1.0f);
}

void RPSportsLytPlayerNumSelect::CalcButtonTurnOff() {
    if (mpButtonAnms[EButtonAnm_Active][mCurrentButton]->isFinished()) {
        mpButtonStateMachines[mCurrentButton]->Change(EButtonState_Off);
    }
}

/**
 * @brief Starts the push animation and its sound
 * @details By their names, one sound is for the remote speaker (CTSP) and one
 * for the TV (TVSP).
 */
void RPSportsLytPlayerNumSelect::EnterButtonPush() {
    mpButtonPanes[mCurrentButton]->UnbindAllAnimation(true);
    RPSysLayout::forceBindAnmObjToPane(
        mpButtonAnms[EButtonAnm_Push][mCurrentButton],
        mpButtonPanes[mCurrentButton], true);
    mpButtonAnms[EButtonAnm_Push][mCurrentButton]->play();

    if (mDecidedButton == EButton_Cancel) {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSeWithRemote("RP_COMMON_SE_KEY_BACK_01_CTSP",
                                      mPlayerFlag);
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSeWithRemote("RP_COMMON_SE_KEY_BACK_01_TVSP",
                                      mPlayerFlag);
    } else {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSeWithRemote("RP_COMMON_SE_KEY_A_02_CTSP",
                                      mPlayerFlag);
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSeWithRemote("RP_COMMON_SE_KEY_A_02_TVSP",
                                      mPlayerFlag);
    }
}

void RPSportsLytPlayerNumSelect::CalcButtonPush() {
    if (mpButtonAnms[EButtonAnm_Push][mCurrentButton]->isFinished()) {
        mpButtonStateMachines[mCurrentButton]->Change(EButtonState_PushEnd);
    }
}

/**
 * @brief Draws the layout and the player tags
 */
void RPSportsLytPlayerNumSelect::Draw() {
    if (mpStateMachine->GetState() != EState_Hidden &&
        mpStateMachine->GetState() != EState_End) {
        mpLayout->draw();

        for (int i = 0;
             i < RP_GET_INSTANCE(RPSportsPlayerNumSelectMgr)->GetArg().num;
             i++) {
            mpTags[i]->Draw();
        }
    }
}

/**
 * @brief Shows the layout for the players in the arguments of the manager
 * @details Does nothing while the layout is already shown.
 */
void RPSportsLytPlayerNumSelect::Show() {
    if (!mpStateMachine->IsState(EState_Hidden) &&
        !mpStateMachine->IsInOrEntering(EState_End)) {
        return;
    }

    // Places of the tags, by number of players
    const char* paneNames[PLAYER_MAX][PLAYER_MAX] = {
        {"N_1p_01", NULL, NULL, NULL},
        {"N_2p_01", "N_2p_02", NULL, NULL},
        {"N_3p_01", "N_3p_02", "N_3p_03", NULL},
        {"N_4p_01", "N_4p_02", "N_4p_03", "N_4p_04"},
    };

    mPlayerNum = RP_GET_INSTANCE(RPSportsPlayerNumSelectMgr)->GetArg().num;

    for (int i = 0; i < PLAYER_MAX; i++) {
        const char* pName = paneNames[mPlayerNum - 1][i];
        if (pName != NULL) {
            mpTagPanes[i] = mpLayout->findPane(pName);
        } else {
            mpTagPanes[i] = NULL;
        }
    }

    mpStateMachine->Change(EState_In);

    for (int i = 0; i < PLAYER_MAX; i++) {
        if (i < mPlayerNum) {
            mpTags[i]->SetShow(true);
        } else {
            mpTags[i]->SetShow(false);
        }
    }

    mDecidedButton = EButton_None;

    RPSysMessage* pMessage =
        RP_GET_INSTANCE(RPSportsPlayerNumSelectMgr)->GetMessage();
    if (mPlayerNum == 1) {
        mpLayout->findTextBox("T_playerAll_00")
            ->setMessage(pMessage, MSG_PLAY, 0, 0);
    } else {
        mpLayout->findTextBox("T_playerAll_00")
            ->setMessage(pMessage, MSG_PLAY, 1, 0);
    }
}

/**
 * @brief Finds the button under the pointer
 *
 * @param rPos Pointer position
 * @return Button index, or -1 if there is none
 */
int RPSportsLytPlayerNumSelect::GetPointedButton(const EGG::Vector2f& rPos) {
    for (int i = 0; i < EButton_Max; i++) {
        if (mpLayout->isInsideBounding(
                RPSysLayout::castToBounding(mpBoundingPanes[i]), rPos)) {
            return i;
        }
    }

    return EButton_None;
}

/**
 * @brief Highlights one button and no other
 *
 * @param button Button index
 * @return Whether the layout accepts input
 */
bool RPSportsLytPlayerNumSelect::Select(int button) {
    DeselectOthers(button);

    if (!mpStateMachine->IsState(EState_Wait)) {
        return false;
    }

    if (!mpButtonStateMachines[button]->IsInOrEntering(EButtonState_On) &&
        !mpButtonStateMachines[button]->IsInOrEntering(EButtonState_TurnOn)) {
        mpButtonStateMachines[button]->Change(EButtonState_TurnOn);
    }

    return true;
}

/**
 * @brief Removes the highlight from every button
 */
void RPSportsLytPlayerNumSelect::DeselectAll() {
    for (int i = 0; i < EButton_Max; i++) {
        Deselect(i);
    }
}

/**
 * @brief Pushes a button
 *
 * @param button Button index
 * @param playerFlag Remotes that play the sound effect
 * @return Whether the layout accepts input
 */
bool RPSportsLytPlayerNumSelect::Decide(int button, u32 playerFlag) {
    if (!mpStateMachine->IsState(EState_Wait)) {
        return false;
    }

    DeselectOthers(button);

    // Not possible here, because the machine is in the wait state
    if (mpStateMachine->IsInOrEntering(EState_Decide) ||
        mpStateMachine->IsInOrEntering(EState_End)) {
        return true;
    }

    mDecidedButton = button;
    mPlayerFlag = playerFlag;
    mpStateMachine->Change(EState_Decide);
    mpButtonStateMachines[button]->Change(EButtonState_Push);
    return true;
}

/**
 * @brief Starts to fade out the layout
 */
void RPSportsLytPlayerNumSelect::Hide() {
    if (mpStateMachine->IsState(EState_Out) ||
        mpStateMachine->IsInOrEntering(EState_End)) {
        return;
    }

    mpStateMachine->Change(EState_Out);
}

/**
 * @brief Gets the pane that marks where a player's Mii is drawn
 *
 * @param player Player index
 * @return Pane, or NULL when there is no such player
 */
nw4r::lyt::Pane* RPSportsLytPlayerNumSelect::Get3DPane(int player) {
    if (player < RP_GET_INSTANCE(RPSportsPlayerNumSelectMgr)->GetArg().num) {
        return mpTags[player]->Get3DPane();
    }

    return NULL;
}

/**
 * @brief Plays the cursor sound effect, panned to a button's position
 *
 * @param button Button index
 */
void RPSportsLytPlayerNumSelect::PlayCursorSe(int button) {
    const nw4r::math::MTX34& rMtx = mpBoundingPanes[button]->GetGlobalMtx();
    nw4r::math::VEC2 pos(rMtx._03, rMtx._13);
    // -1 to 1 across the screen
    pos.x /= static_cast<u16>(EGG::Screen::GetSizeXMax() / 2);
    pos.y /= static_cast<u16>(EGG::Screen::GetSizeYMax() / 2);

    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startPointCursorSe("RP_COMMON_SE_KEY_CURSOR_01", pos, 0.5f, 0);
}
