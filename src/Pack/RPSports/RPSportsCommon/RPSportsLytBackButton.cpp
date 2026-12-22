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
// other names are guesses. MWCC emits this file's functions in reverse source
// order, so the definitions run from the highest address down.

extern "C" void fn_801C4034(EGG::Archive* pArchive, const char* pName,
                            RPSysLytResAccessor* pAccessor);

namespace {

/**
 * @brief Message group and index pair
 */
struct MsgId {
    u16 group; // at 0x0
    u16 idx;   // at 0x2
};

} // namespace

static const char* sBoundingNames[2] = {"B_backButton_00", "B_backButton_01"};
static const char* sArcName = "backCommon.arc";
static const char* sLytName = "backCommon_00.brlyt";

static const char* sAnmNames[4] = {
    "backCommon_00_outFrame_00.brlan",
    "backCommon_00_inFrame_00.brlan",
    "backCommon_00_activeBack_00.brlan",
    "backCommon_00_pushBack_00.brlan",
};

static const char* sCaptionName = "T_caption_01";
static const char* sCenterName = "B_backButton_00";

static const MsgId sCaptionMsgs[2] = {{0x1C2, 0}, {0x1C2, 1}};

/**
 * @brief Constructor
 *
 * @param message Caption message index (0 or 1)
 */
RPSportsLytBackButton::RPSportsLytBackButton(int message) {
    mMessageIdx = message;
}

/**
 * @brief Destructor
 */
RPSportsLytBackButton::~RPSportsLytBackButton() {}

/**
 * @brief Loads the layout
 *
 * @param pArchive Archive holding backCommon.arc
 */
void RPSportsLytBackButton::Load(EGG::Archive* pArchive) {
    fn_801C4034(pArchive, sArcName, mpAccessor);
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
 * @brief Highlights the button
 *
 * @param controller Index of the controller to rumble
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
 * @brief Gets the screen position of a pane
 *
 * @param pPane Pane
 */
extern "C" EGG::Vector2f fn_801D0D10(nw4r::lyt::Pane* pPane) {
    EGG::Vector2f pos;
    SetXY(pos, pPane->GetGlobalMtx()._03, pPane->GetGlobalMtx()._13);
    return pos;
}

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

    RPSndAudioMgr* pAudioMgr = RP_GET_INSTANCE(RPSndAudioMgr);
    EGG::Vector2f pos = fn_801D0D10(mpLayout->findPane(sCenterName));
    pos.x = pos.x / (u16)(EGG::Screen::GetSizeXMax() / 2);
    pos.y = pos.y / (u16)(EGG::Screen::GetSizeYMax() / 2);
    pAudioMgr->startPointCursorSe("RP_COMMON_SE_KEY_CURSOR_01", pos, 0.5f, 0);

    RP_GET_CORE_CTRL(mController)
        ->rumble(RPSysCoreController::cRumblePattern_Cursor);
}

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

// Calc and Reset inline the next four. The linker strips the copies below.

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

// Not in the final game (stripped by the linker), but needed to place -1.0f
// before the integer conversion constant in .sdata2. The name and body are
// guesses.
void RPSportsLytBackButtonStripped(RPSysLayout* pLayout,
                                   RPSysLytAnmObj* pAnm) {
    RPSysLayout::bindAnmObjToPane(pAnm, pLayout->findPane("N_frameDown_00"),
                                  true);
    pAnm->setFrame(0.0f);
    pAnm->playFromEnd();
    pAnm->setRate(-1.0f);
}
