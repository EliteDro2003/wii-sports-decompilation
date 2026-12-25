#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytBackButton.h>
#include <Pack/RPSystem/RPSysResourceManager.h>

#include <egg/core.h>
#include <egg/gfxe/eggScreen.h>
#include <nw4r/lyt.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

// MATCH: The functions are written in reverse address order (-inline deferred).

//! Mounts an archive inside pArchive (RPUtlLayoutSimpleBase.cpp)
extern "C" void RPUtlLayoutSimpleBaseMountArchive(
    EGG::Archive* pArchive, const char* pName, RPSysLytResAccessor* pAccessor);

namespace {

/**
 * @brief Message group and index pair
 */
struct MsgId {
    u16 group; // at 0x0
    u16 idx;   // at 0x2
};

} // namespace

//! Bounding panes that make up the button
static const char* sBoundingNames[2] = {"B_backButton_00", "B_backButton_01"};
static const char* sArcName = "backCommon.arc";
static const char* sLytName = "backCommon_00.brlyt";

//! Animations by EAnm
static const char* sAnmNames[4] = {
    "backCommon_00_outFrame_00.brlan",
    "backCommon_00_inFrame_00.brlan",
    "backCommon_00_activeBack_00.brlan",
    "backCommon_00_pushBack_00.brlan",
};

static const char* sCaptionName = "T_caption_01";
//! Pane whose position pans the cursor sound
static const char* sCenterName = "B_backButton_00";

//! Captions: "Back" and "Main Menu"
static const MsgId sCaptionMsgs[2] = {{450, 0}, {450, 1}};

/**
 * @brief Constructor
 *
 * @param message Caption: 0 for "Back", 1 for "Main Menu"
 */
RPSportsLytBackButton::RPSportsLytBackButton(int message) {
    mMessageIdx = message;
}

/**
 * @brief Destructor
 */
RPSportsLytBackButton::~RPSportsLytBackButton() {}

/**
 * @brief Loads the layout and sets the caption
 *
 * @param pArchive Archive holding backCommon.arc
 */
void RPSportsLytBackButton::Load(EGG::Archive* pArchive) {
    RPUtlLayoutSimpleBaseMountArchive(pArchive, sArcName, mpAccessor);
    mpLayout = RPSysLayout::create(NULL, mpAccessor, sLytName);

    for (u8 i = 0; i < EAnm_Max; i++) {
        mpAnms[i] = mpLayout->createAnmObj(NULL, mpAccessor, sAnmNames[i]);
    }

    void* pBinary =
        RPSysResourceManager::GetMessageResource("common_message.bmg");
    mpMessage = new RPSysMessage(pBinary);

    RPSysLytTextBox* pCaption = mpLayout->findTextBox(sCaptionName);
    pCaption->setMessage(mpMessage, sCaptionMsgs[mMessageIdx].group,
                         sCaptionMsgs[mMessageIdx].idx);
}

/**
 * @brief Hides the button
 */
void RPSportsLytBackButton::Reset() {
    EnterHidden();
    mNextState = EState_Hidden;
    mController = 0;
}

/**
 * @brief Updates the state and the layout
 */
void RPSportsLytBackButton::Calc() {
    // Enter the state that was asked for
    if (mNextState != mState) {
        switch (mNextState) {
        case EState_Hidden: {
            EnterHidden();
            break;
        }

        case EState_In: {
            EnterIn();
            break;
        }

        case EState_Wait: {
            EnterWait();
            break;
        }

        case EState_Focus: {
            EnterFocus();
            break;
        }

        case EState_Unfocus: {
            EnterUnfocus();
            break;
        }

        case EState_Push: {
            EnterPush();
            break;
        }

        case EState_Out: {
            EnterOut();
            break;
        }
        }
    }

    // Leave the state when its animation ends
    switch (mState) {
    case EState_Hidden: {
        break;
    }

    case EState_In: {
        if (mpAnms[EAnm_In]->isFinished()) {
            mNextState = EState_Wait;
        }
        break;
    }

    case EState_Unfocus: {
        if (mpAnms[EAnm_Active]->isFinished()) {
            mNextState = EState_Wait;
        }
        break;
    }

    case EState_Push: {
        if (mpAnms[EAnm_Push]->isFinished()) {
            mNextState = EState_Wait;
        }
        break;
    }

    case EState_Out: {
        if (mpAnms[EAnm_Out]->isFinished()) {
            mNextState = EState_Hidden;
        }
        break;
    }
    }

    mpLayout->calc();
}

/**
 * @brief Draws the layout
 */
void RPSportsLytBackButton::Draw() {
    mpLayout->draw();
}

/**
 * @brief Does nothing
 * @details The Golf course select scene calls it in Exit.
 */
void RPSportsLytBackButton::VF_0x18() {}

/**
 * @brief Tests whether the button is shown and idle
 */
bool RPSportsLytBackButton::IsWait() const {
    return mState == EState_Wait;
}

/**
 * @brief Tests whether a position is on the button
 *
 * @param rPos Screen position
 */
bool RPSportsLytBackButton::IsInside(const EGG::Vector2f& rPos) {
    for (u16 i = 0; i < 2; i++) {
        if (mpLayout->isInsideBounding(
                RPSysLayout::castToBounding(
                    mpLayout->findPane(sBoundingNames[i])),
                rPos)) {
            return true;
        }
    }

    return false;
}

/**
 * @brief Tests whether the button accepts input
 * @details After Push, the owners use it to wait for the end of the pressed
 * animation.
 */
bool RPSportsLytBackButton::IsActive() const {
    if (mState == EState_Wait || mState == EState_Focus) {
        return true;
    }

    return false;
}

/**
 * @brief Slides the button in
 */
void RPSportsLytBackButton::Open() {
    if (mState == EState_Hidden) {
        mNextState = EState_In;
    }
}

/**
 * @brief Highlights the button, with a sound and a rumble
 * @details Does nothing unless the button is in EState_Wait.
 *
 * @param controller Index of the remote to rumble
 */
void RPSportsLytBackButton::Focus(int controller) {
    if (mState == EState_Wait) {
        mController = controller;
        mNextState = EState_Focus;
    }
}

/**
 * @brief Removes the highlight
 */
void RPSportsLytBackButton::Unfocus() {
    if (mState == EState_Focus) {
        mNextState = EState_Unfocus;
    }
}

/**
 * @brief Plays the pressed animation
 */
void RPSportsLytBackButton::Push() {
    if (mState != EState_Wait && mState != EState_Focus) {
        return;
    }

    mNextState = EState_Push;
}

static inline void SetXY(nw4r::math::VEC2& rPos, f32 x, f32 y) {
    rPos.y = y;
    rPos.x = x;
}

/**
 * @brief Gets the screen position of a pane, as of the last calculation
 * @details The name is a guess. RPSportsLytMenuFrame uses it too.
 */
extern "C" EGG::Vector2f
RPSportsLytBackButtonGetPanePos(nw4r::lyt::Pane* pPane) {
    EGG::Vector2f pos;
    SetXY(pos, pPane->GetGlobalMtx()._03, pPane->GetGlobalMtx()._13);
    return pos;
}

/**
 * @brief Starts the highlight animation, the cursor sound and the rumble
 */
void RPSportsLytBackButton::EnterFocus() {
    mState = EState_Focus;
    mpLayout->unbindAllAnmObj();

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Active],
                                  mpLayout->findPane("P_captionDown_00"), true);
    mpAnms[EAnm_Active]->setFrame(0.0f);
    mpAnms[EAnm_Active]->play();
    mpAnms[EAnm_Active]->setRate(1.0f);
    mpAnms[EAnm_Active]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Active],
                                  mpLayout->findPane("P_captionDown_01"), true);
    mpAnms[EAnm_Active]->setFrame(0.0f);
    mpAnms[EAnm_Active]->play();
    mpAnms[EAnm_Active]->setRate(1.0f);
    mpAnms[EAnm_Active]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Active],
                                  mpLayout->findPane("T_caption_01"), true);
    mpAnms[EAnm_Active]->setFrame(0.0f);
    mpAnms[EAnm_Active]->play();
    mpAnms[EAnm_Active]->setRate(1.0f);
    mpAnms[EAnm_Active]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Active],
                                  mpLayout->findPane("P_backButton_01"), true);
    mpAnms[EAnm_Active]->setFrame(0.0f);
    mpAnms[EAnm_Active]->play();
    mpAnms[EAnm_Active]->setRate(1.0f);
    mpAnms[EAnm_Active]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Active],
                                  mpLayout->findPane("P_backButton_00"), true);
    mpAnms[EAnm_Active]->setFrame(0.0f);
    mpAnms[EAnm_Active]->play();
    mpAnms[EAnm_Active]->setRate(1.0f);
    mpAnms[EAnm_Active]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Active],
                                  mpLayout->findPane("P_backMark_00"), true);
    mpAnms[EAnm_Active]->setFrame(0.0f);
    mpAnms[EAnm_Active]->play();
    mpAnms[EAnm_Active]->setRate(1.0f);
    mpAnms[EAnm_Active]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);

    // The sound comes from the position of the button on the screen
    RPSndAudioMgr* pAudioMgr = RP_GET_INSTANCE(RPSndAudioMgr);
    EGG::Vector2f pos =
        RPSportsLytBackButtonGetPanePos(mpLayout->findPane(sCenterName));
    pos.x = pos.x / (u16)(EGG::Screen::GetSizeXMax() / 2);
    pos.y = pos.y / (u16)(EGG::Screen::GetSizeYMax() / 2);
    pAudioMgr->startPointCursorSe("RP_COMMON_SE_KEY_CURSOR_01", pos, 0.5f, 0);

    RP_GET_CORE_CTRL(mController)
        ->rumble(RPSysCoreController::cRumblePattern_Cursor);
}

/**
 * @brief Plays the highlight animation backward
 */
void RPSportsLytBackButton::EnterUnfocus() {
    mState = EState_Unfocus;
    mpLayout->unbindAllAnmObj();

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Active],
                                  mpLayout->findPane("P_captionDown_00"), true);
    mpAnms[EAnm_Active]->setFrame(0.0f);
    mpAnms[EAnm_Active]->playFromEnd();
    mpAnms[EAnm_Active]->setRate(-1.0f);
    mpAnms[EAnm_Active]->setPlayMode(RPSysFrameCtrl::cPlayMode_Rewind);

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Active],
                                  mpLayout->findPane("P_captionDown_01"), true);
    mpAnms[EAnm_Active]->setFrame(0.0f);
    mpAnms[EAnm_Active]->playFromEnd();
    mpAnms[EAnm_Active]->setRate(-1.0f);
    mpAnms[EAnm_Active]->setPlayMode(RPSysFrameCtrl::cPlayMode_Rewind);

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Active],
                                  mpLayout->findPane("T_caption_01"), true);
    mpAnms[EAnm_Active]->setFrame(0.0f);
    mpAnms[EAnm_Active]->playFromEnd();
    mpAnms[EAnm_Active]->setRate(-1.0f);
    mpAnms[EAnm_Active]->setPlayMode(RPSysFrameCtrl::cPlayMode_Rewind);

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Active],
                                  mpLayout->findPane("P_backButton_01"), true);
    mpAnms[EAnm_Active]->setFrame(0.0f);
    mpAnms[EAnm_Active]->playFromEnd();
    mpAnms[EAnm_Active]->setRate(-1.0f);
    mpAnms[EAnm_Active]->setPlayMode(RPSysFrameCtrl::cPlayMode_Rewind);

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Active],
                                  mpLayout->findPane("P_backButton_00"), true);
    mpAnms[EAnm_Active]->setFrame(0.0f);
    mpAnms[EAnm_Active]->playFromEnd();
    mpAnms[EAnm_Active]->setRate(-1.0f);
    mpAnms[EAnm_Active]->setPlayMode(RPSysFrameCtrl::cPlayMode_Rewind);

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Active],
                                  mpLayout->findPane("P_backMark_00"), true);
    mpAnms[EAnm_Active]->setFrame(0.0f);
    mpAnms[EAnm_Active]->playFromEnd();
    mpAnms[EAnm_Active]->setRate(-1.0f);
    mpAnms[EAnm_Active]->setPlayMode(RPSysFrameCtrl::cPlayMode_Rewind);
}

/**
 * @brief Starts the pressed animation and its sound
 * @details The sound for the remote (CTSP) goes to the first remote, whoever
 * pressed the button.
 */
void RPSportsLytBackButton::EnterPush() {
    mState = EState_Push;
    mpLayout->unbindAllAnmObj();

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Push],
                                  mpLayout->findPane("P_captionDown_00"), true);
    mpAnms[EAnm_Push]->setFrame(0.0f);
    mpAnms[EAnm_Push]->play();
    mpAnms[EAnm_Push]->setRate(1.0f);
    mpAnms[EAnm_Push]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Push],
                                  mpLayout->findPane("P_captionDown_01"), true);
    mpAnms[EAnm_Push]->setFrame(0.0f);
    mpAnms[EAnm_Push]->play();
    mpAnms[EAnm_Push]->setRate(1.0f);
    mpAnms[EAnm_Push]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Push],
                                  mpLayout->findPane("T_caption_01"), true);
    mpAnms[EAnm_Push]->setFrame(0.0f);
    mpAnms[EAnm_Push]->play();
    mpAnms[EAnm_Push]->setRate(1.0f);
    mpAnms[EAnm_Push]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Push],
                                  mpLayout->findPane("P_backButton_01"), true);
    mpAnms[EAnm_Push]->setFrame(0.0f);
    mpAnms[EAnm_Push]->play();
    mpAnms[EAnm_Push]->setRate(1.0f);
    mpAnms[EAnm_Push]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Push],
                                  mpLayout->findPane("P_backButton_00"), true);
    mpAnms[EAnm_Push]->setFrame(0.0f);
    mpAnms[EAnm_Push]->play();
    mpAnms[EAnm_Push]->setRate(1.0f);
    mpAnms[EAnm_Push]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Push],
                                  mpLayout->findPane("P_backMark_00"), true);
    mpAnms[EAnm_Push]->setFrame(0.0f);
    mpAnms[EAnm_Push]->play();
    mpAnms[EAnm_Push]->setRate(1.0f);
    mpAnms[EAnm_Push]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);

    RPSndAudioMgr* pAudioMgr = RP_GET_INSTANCE(RPSndAudioMgr);
    pAudioMgr->startSystemSeWithRemote("RP_COMMON_SE_KEY_BACK_01_TVSP", 1);
    pAudioMgr->startSystemSeWithRemote("RP_COMMON_SE_KEY_BACK_01_CTSP", 1);
}

// MATCH: Calc and Reset inline the next four functions. The linker strips the
// copies below.

/**
 * @brief Starts to slide the bar out
 */
void RPSportsLytBackButton::EnterOut() {
    mState = EState_Out;
    mpLayout->unbindAllAnmObj();

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Out],
                                  mpLayout->findPane("N_frameDown_00"), true);
    mpAnms[EAnm_Out]->setFrame(0.0f);
    mpAnms[EAnm_Out]->play();
    mpAnms[EAnm_Out]->setRate(1.0f);
    mpAnms[EAnm_Out]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
}

/**
 * @brief Holds the first frame of the out animation, with the bar shown
 */
void RPSportsLytBackButton::EnterWait() {
    mState = EState_Wait;
    mpLayout->unbindAllAnmObj();

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_Out],
                                  mpLayout->findPane("N_frameDown_00"), true);
    mpAnms[EAnm_Out]->setFrame(0.0f);
    mpAnms[EAnm_Out]->play();
    mpAnms[EAnm_Out]->setRate(1.0f);
    mpAnms[EAnm_Out]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpAnms[EAnm_Out]->stop();
}

/**
 * @brief Starts to slide the bar in
 */
void RPSportsLytBackButton::EnterIn() {
    mState = EState_In;
    mpLayout->unbindAllAnmObj();

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_In],
                                  mpLayout->findPane("N_frameDown_00"), true);
    mpAnms[EAnm_In]->setFrame(0.0f);
    mpAnms[EAnm_In]->play();
    mpAnms[EAnm_In]->setRate(1.0f);
    mpAnms[EAnm_In]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
}

/**
 * @brief Holds the first frame of the in animation, with the bar off screen
 */
void RPSportsLytBackButton::EnterHidden() {
    mState = EState_Hidden;
    mpLayout->unbindAllAnmObj();

    RPSysLayout::bindAnmObjToPane(mpAnms[EAnm_In],
                                  mpLayout->findPane("N_frameDown_00"), true);
    mpAnms[EAnm_In]->setFrame(0.0f);
    mpAnms[EAnm_In]->play();
    mpAnms[EAnm_In]->setRate(1.0f);
    mpAnms[EAnm_In]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpAnms[EAnm_In]->stop();
}

// MATCH: The linker strips this function from the game. It places -1.0f before
// the integer conversion constant in .sdata2. The name and the body are
// guesses.
void RPSportsLytBackButtonStripped(RPSysLayout* pLayout,
                                   RPSysLytAnmObj* pAnm) {
    RPSysLayout::bindAnmObjToPane(pAnm, pLayout->findPane("N_frameDown_00"),
                                  true);
    pAnm->setFrame(0.0f);
    pAnm->playFromEnd();
    pAnm->setRate(-1.0f);
}
