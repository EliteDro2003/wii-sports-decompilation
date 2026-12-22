#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayAdvice.h>
#include <Pack/RPSystem/RPSysSaveDataMgr.h>

#include <egg/core.h>
#include <nw4r/lyt.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

extern "C" void fn_801C4034(EGG::Archive* pArchive, const char* pName,
                            RPSysLytResAccessor* pAccessor);

/**
 * @brief Player number select manager (RPSportsPlayerNumSelectMgr.cpp)
 * @details Only the field this unit reads is known.
 */
struct UnkPlayerSelectMgr {
    u8 _00[0x74];
    RPSysMessage* pMessage; // at 0x74
};

extern "C" UnkPlayerSelectMgr* lbl_804BF710;

/**
 * @brief Constructor
 */
RPSportsLytPlayAdvice::RPSportsLytPlayAdvice() {
    mpStateMachine =
        new RPSportsStateMachine<RPSportsLytPlayAdvice>(this, EState_Max);

    RPSportsStateMachine<RPSportsLytPlayAdvice>::StateFunc
        funcs[EState_Max][2] = {
            {NULL, NULL},
            {&RPSportsLytPlayAdvice::EnterIn, &RPSportsLytPlayAdvice::CalcIn},
            {&RPSportsLytPlayAdvice::EnterInAButton,
             &RPSportsLytPlayAdvice::CalcInAButton},
            {&RPSportsLytPlayAdvice::EnterWait,
             &RPSportsLytPlayAdvice::CalcWait},
            {&RPSportsLytPlayAdvice::EnterDecide,
             &RPSportsLytPlayAdvice::CalcDecide},
            {&RPSportsLytPlayAdvice::EnterOut, &RPSportsLytPlayAdvice::CalcOut},
            {NULL, NULL},
        };

    for (int i = 0; i < EState_Max; i++) {
        mpStateMachine->Regist(funcs[i][0], funcs[i][1], i);
    }
}

/**
 * @brief Loads the layout
 *
 * @param pArchive Layout archive
 */
void RPSportsLytPlayAdvice::Load(EGG::Archive* pArchive) {
    fn_801C4034(pArchive, "playAdvice.arc", mpAccessor);
    mpLayout = RPSysLayout::create(NULL, mpAccessor, "playAdvice_00.brlyt");

    const char* anmNames[EAnm_Max] = {
        "playAdvice_00_in_00.brlan",
        "playAdvice_00_inAButton_00.brlan",
        "playAdvice_00_blinkAButton_00.brlan",
        "playAdvice_00_out_00.brlan",
    };

    for (int i = 0; i < EAnm_Max; i++) {
        mpAnms[i] = mpLayout->createAnmObj(NULL, mpAccessor, anmNames[i]);
    }
}

/**
 * @brief Hides the window and stops the animations
 */
void RPSportsLytPlayAdvice::Reset() {
    mpStateMachine->Init(EState_Hidden);

    for (int i = 0; i < EAnm_Max; i++) {
        mpAnms[i]->reset();
        mpAnms[i]->stop();
        mpAnms[i]->setFrame(0.0f);
    }

    mpLayout->unbindAllAnmObj();
    mpAnms[EAnm_BlinkAButton]->setPlayMode(RPSysFrameCtrl::cPlayMode_Loop);
}

/**
 * @brief Updates the state and the layout
 */
void RPSportsLytPlayAdvice::Calc() {
    mpStateMachine->Calc();

    if (mpStateMachine->GetState() != EState_Hidden) {
        mpLayout->calc();
    }
}

void RPSportsLytPlayAdvice::EnterIn() {
    mpLayout->unbindAllAnmObj();
    mpLayout->bindAnmObj(mpAnms[EAnm_In]);
    mpAnms[EAnm_In]->play();
}

void RPSportsLytPlayAdvice::CalcIn() {
    if (mpAnms[EAnm_In]->isFinished() &&
        RP_GET_INSTANCE(RPSysSaveDataMgr)->isAsyncFinish()) {
        mpStateMachine->Change(EState_InAButton);
    }
}

void RPSportsLytPlayAdvice::EnterInAButton() {
    mpLayout->unbindAllAnmObj();
    mpLayout->bindAnmObj(mpAnms[EAnm_InAButton]);
    mpAnms[EAnm_InAButton]->play();
}

void RPSportsLytPlayAdvice::CalcInAButton() {
    if (mpAnms[EAnm_InAButton]->isFinished()) {
        mpStateMachine->Change(EState_Wait);
    }
}

void RPSportsLytPlayAdvice::EnterWait() {
    mpLayout->unbindAllAnmObj();
    mpLayout->bindAnmObj(mpAnms[EAnm_BlinkAButton]);
    mpAnms[EAnm_BlinkAButton]->play();
}

void RPSportsLytPlayAdvice::CalcWait() {}

void RPSportsLytPlayAdvice::EnterDecide() {
    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startSystemSeWithRemote("RP_COMMON_SE_KEY_A_04_CTSP", mPlayerFlag);
    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startSystemSeWithRemote("RP_COMMON_SE_KEY_A_04_TVSP", mPlayerFlag);

    mpAnms[EAnm_BlinkAButton]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
}

void RPSportsLytPlayAdvice::CalcDecide() {
    if (mpAnms[EAnm_BlinkAButton]->isFinished()) {
        if (mIsOut) {
            mpStateMachine->Change(EState_Out);
        } else {
            mpStateMachine->Change(EState_End);
        }
    }
}

void RPSportsLytPlayAdvice::EnterOut() {
    mpLayout->unbindAllAnmObj();
    mpLayout->bindAnmObj(mpAnms[EAnm_Out]);
    mpAnms[EAnm_Out]->play();
}

void RPSportsLytPlayAdvice::CalcOut() {
    if (mpAnms[EAnm_Out]->isFinished()) {
        mpStateMachine->Change(EState_End);
    }
}

/**
 * @brief Draws the layout
 */
void RPSportsLytPlayAdvice::Draw() {
    if (mpStateMachine->GetState() != EState_Hidden) {
        mpLayout->draw();
    }
}

/**
 * @brief Opens the window if it is hidden
 *
 * @param advice Advice to show (see EAdvice)
 * @param isOut Whether to play the out animation at the end
 */
void RPSportsLytPlayAdvice::Open(int advice, bool isOut) {
    if (mpStateMachine->IsState(EState_Hidden)) {
        RPSysMessage* pMessage = lbl_804BF710->pMessage;
        RPSysLytTextBox* pText = mpLayout->findTextBox("T_advice_00");
        RPSysLytPicture* pBreak = mpLayout->findPicture("P_break_00");
        RPSysLytPicture* pRange = mpLayout->findPicture("P_range_00");

        if (advice == EAdvice_Break) {
            pText->setMessage(pMessage, 0x385, 0);
            pBreak->SetVisible(true);
            pRange->SetVisible(false);
        } else {
            pText->setMessage(pMessage, 0x384, 0);
            pBreak->SetVisible(false);
            pRange->SetVisible(true);
        }

        mIsOut = isOut;
        mpStateMachine->Change(EState_In);
    }
}

/**
 * @brief Reacts to the A button if the window is waiting for it
 *
 * @param playerFlag Remotes that play the sound effect
 * @return Whether the window was waiting
 */
bool RPSportsLytPlayAdvice::Decide(u32 playerFlag) {
    if (!mpStateMachine->IsState(EState_Wait)) {
        return false;
    }

    mPlayerFlag = playerFlag;
    mpStateMachine->Change(EState_Decide);
    return true;
}
