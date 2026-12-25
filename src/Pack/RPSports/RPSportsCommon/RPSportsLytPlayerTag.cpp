#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerTag.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerNumSelectMgr.h>

#include <egg/core.h>
#include <nw4r/lyt.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

extern "C" void RPUtlLayoutSimpleBaseMountArchive(
    EGG::Archive* pArchive, const char* pName, RPSysLytResAccessor* pAccessor);

//! Message groups in common_message.bmg
static const int MSG_PLAYER = 630; //!< "P1", the next group is "P2"
static const int MSG_NAME = 640;   //!< Name of the player's Mii

/**
 * @brief Sets up the state machine
 *
 * @param player Player index
 */
RPSportsLytPlayerTag::RPSportsLytPlayerTag(int player) {
    mpStateMachine =
        new RPSportsStateMachine<RPSportsLytPlayerTag>(this, EState_Max);

    RPSportsStateMachine<RPSportsLytPlayerTag>::StateFunc
        funcs[EState_Max][2] = {
            {NULL, NULL},
            {&RPSportsLytPlayerTag::EnterShown,
             &RPSportsLytPlayerTag::CalcShown},
        };

    for (int i = 0; i < EState_Max; i++) {
        mpStateMachine->Regist(funcs[i][0], funcs[i][1], i);
    }

    mPlayer = player;
}

/**
 * @brief Loads the layout
 *
 * @param pArchive Layout archive
 */
void RPSportsLytPlayerTag::Load(EGG::Archive* pArchive) {
    RPUtlLayoutSimpleBaseMountArchive(pArchive, "playerSelect.arc", mpAccessor);
    mpLayout = RPSysLayout::create(NULL, mpAccessor, "playerSelect_03.brlyt");

    for (int i = 0; i < LAMP_MAX; i++) {
        mpLampAnms[i] = mpLayout->createAnmObj(
            NULL, mpAccessor, "playerSelect_03_onOffLamp_00.brlan");
    }

    mpNamePane = mpLayout->findPane("N_name_00");
    mp3DPane = mpLayout->findPane("N_3d_00");

    mpLayout->findPicture("P_bg_01")->applyPlayerColor(mPlayer);
    mpLayout->findPicture("P_bgLine_00")->applyPlayerColor(mPlayer);

    int player = mPlayer;
    RPSysMessage* pMessage =
        RPSportsPlayerNumSelectMgr::GetInstance()->GetMessage();
    // Wii Sports does not show this text (see SetShow). There are messages for
    // two players.
    if (player < 2) {
        mpLayout->findTextBox("T_P_00")
            ->setMessage(pMessage, player + MSG_PLAYER, 0, 0);
    }
}

/**
 * @brief Hides the tag and stops the lamp animations
 */
void RPSportsLytPlayerTag::Reset() {
    mpStateMachine->Init(EState_Hidden);

    for (int i = 0; i < LAMP_MAX; i++) {
        mpLampAnms[i]->reset();
        mpLampAnms[i]->stop();
        mpLampAnms[i]->setFrame(0.0f);
    }

    mpLayout->unbindAllAnmObj();
    mPos = EGG::Vector2f::zero;
}

/**
 * @brief Updates the state and the layout
 */
void RPSportsLytPlayerTag::Calc() {
    mpStateMachine->Calc();

    if (mpStateMachine->GetState() != EState_Hidden) {
        mpNamePane->SetTranslate(mPos);
        mpLayout->calc();
    }
}

void RPSportsLytPlayerTag::EnterShown() {}

void RPSportsLytPlayerTag::CalcShown() {}

/**
 * @brief Draws the layout
 */
void RPSportsLytPlayerTag::Draw() {
    if (mpStateMachine->GetState() != EState_Hidden) {
        mpLayout->draw();
    }
}

/**
 * @brief Shows (true) or hides (false) the tag
 * @details The name and the lamps are set when a hidden tag is shown. They do
 * not change while the tag stays shown.
 */
void RPSportsLytPlayerTag::SetShow(bool show) {
    if (!show) {
        mpStateMachine->Change(EState_Hidden);
        return;
    }

    if (mpStateMachine->IsState(EState_Hidden)) {
        const char* lampNames[] = {"P_lamp_00", "P_lamp_01", "P_lamp_02",
                                   "P_lamp_03"};
        RPSportsPlayerNumSelectMgr::Arg& rArg =
            RPSportsPlayerNumSelectMgr::GetInstance()->GetArg();

        // The animation turns a lamp on. It only runs for the lamp of the
        // player's remote, the others stay on the first frame, which is off.
        for (int i = 0; i < LAMP_MAX; i++) {
            nw4r::lyt::Pane* pPane = mpLayout->findPane(lampNames[i]);
            pPane->UnbindAllAnimation(true);
            RPSysLayout::forceBindAnmObjToPane(mpLampAnms[i], pPane, true);
            mpLampAnms[i]->play();

            if (i == EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                         ->getNthController(rArg.controllers[mPlayer])
                         ->getChannelID()) {
                mpLampAnms[i]->setRate(1.0f);
            } else {
                mpLampAnms[i]->setRate(0.0f);
            }
        }

        mpLayout->findTextBox("T_name_00")
            ->setMessage(
                RPSportsPlayerNumSelectMgr::GetInstance()->GetMessage(),
                MSG_NAME, 0, rArg.pAvatars[mPlayer]->GetAdditionalInfo().name);

        // Mode 0 is Wii Sports (RPSysSceneCreator::EPackID_SportsPack)
        if (RPSportsPlayerNumSelectMgr::GetInstance()->GetMode() == 0) {
            mpLayout->findPane("P_bg_00")->SetVisible(true);
            mpLayout->findPane("N_lamp_00")->SetVisible(true);
            mpLayout->findPane("T_P_00")->SetVisible(false);
        } else {
            mpLayout->findPane("P_bg_00")->SetVisible(false);
            mpLayout->findPane("N_lamp_00")->SetVisible(false);
            mpLayout->findPane("T_P_00")->SetVisible(true);
        }

        mpStateMachine->Change(EState_Shown);
    }
}
