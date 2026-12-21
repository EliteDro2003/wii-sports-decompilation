#include <Pack/RPAudio.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutButtonMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPhysicalExplain.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPUtility/RPUtlLytButton.h>

#include <egg/core.h>
#include <nw4r/lyt.h>
#include <nw4r/math.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

extern "C" u32 fn_801D0120(s32 player);
extern "C" nw4r::math::VEC2 fn_801D01F0(nw4r::lyt::Pane* pPane);

namespace {

/**
 * @brief Message group and index pair
 */
struct MsgId {
    u32 group; // at 0x0
    u32 idx;   // at 0x4
};

} // namespace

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

static const MsgId sLevelMsgs[3] = {
    {0x72D8, 0},
    {0x72D8, 1},
    {0x72D8, 2},
};

static const char* sPaneNames[3][2] = {
    {"P_ok_00", "B_ok_00"},
    {"??????", "??????"},
    {"P_gameScreen_00", "P_gameScreen_00"},
};

static const char* sTextNames[4] = {
    "T_gameTitle_00",
    "T_comment_00",
    "T_ok_00",
    "T_tairyoku_00",
};

static const char* sPushAnmName = "training_01_pushA_00.brlan";
static const char* sGameScreenAnmName = "training_01_tpaGameScreen_00.brlan";

/**
 * @brief Creates the resource accessor
 */
void RPSportsLytPhysicalExplain::Create() {
    mpResAccessor = RPSysLytResAccessor::create();
}

/**
 * @brief Loads the layout, animations and messages from training.arc
 *
 * @param pArchive Archive that holds training.arc
 */
void RPSportsLytPhysicalExplain::Load(EGG::Archive* pArchive) {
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

    mpSportsMessage = new RPSysMessage(
        RPSysResourceManager::GetMessageResource("sports_message.bmg"));
    mpCommonMessage = new RPSysMessage(
        RPSysResourceManager::GetMessageResource("common_message.bmg"));

    mpInAlphaAnm = mpLayout->createAnmObj(
        NULL, mpResAccessor, "training_01_inAlphaFrame_00.brlan");
}

void RPSportsLytPhysicalExplain::Reset() {
    RPSysLayout* pLayout = mpLayout;

    mpOkButton->SetPane(pLayout->findPane("N_scene_00"));
    mpOkButton->SetDefaultAnm(0);
    mpOkButton->SetBringToFront(false);
    mpOkButton->SetForceBind(false);
    mpButtonMgr->Add(0, mpOkButton);

    mpGameScreenPane = pLayout->findPane(sPaneNames[2][0]);
    RPSysLayout::bindAnmObjToPane(mpGameScreenAnm, mpGameScreenPane, true);

    mButtonState = EButtonState_Idle;
    mIsPointerValid = true;
    mUnk4D = false;

    mpRootPane = mpLayout->findPane("RootPane");
    mState = EState_Reset;

    mpOkButton->ResetAnm(mpLayout);
}

/**
 * @brief Sets the level text
 *
 * @param level Level index
 */
void RPSportsLytPhysicalExplain::SetLevel(int level) {
    mpLevelText = mpLayout->findTextBox(sTextNames[3]);
    mpLevelText->setMessage(mpSportsMessage, sLevelMsgs[level].group,
                            sLevelMsgs[level].idx);
}

/**
 * @brief Sets the title and comment for a fitness test event
 *
 * @param event Event index
 */
void RPSportsLytPhysicalExplain::SetEvent(int event) {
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

    mButtonState = EButtonState_Delay;
    mState = EState_Wait;
    mCursorPos.y = -5000.0f;
    mIsPointerValid = false;
    mUnk4D = true;
    mUnk24 = -1;
    mUnk8 = 2;

    RPSysLytAnmObj* pAnm = mpGameScreenAnm;
    mpLayout->unbindAnmObj(pAnm);
    pAnm->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    pAnm->setFrame(pAnm->getStartFrame());
    pAnm->setFlags(0);
    pAnm->setEnabled(0);
    pAnm->setFrame(event);
    RPSysLayout::bindAnmObjToPane(pAnm, mpGameScreenPane, true);
}

/**
 * @brief Tests whether the explanation has finished
 */
bool RPSportsLytPhysicalExplain::IsEnd() const {
    return mState == EState_End;
}

/**
 * @brief Waits for the A button and plays its animation
 */
void RPSportsLytPhysicalExplain::UpdateButton() {
    if (mState != EState_Wait) {
        return;
    }

    if (mButtonState == EButtonState_Pushed) {
        if (--mTimer < 0) {
            mState = EState_End;
        }
    } else if (mButtonState == EButtonState_Delay) {
        if (mTimer < 0) {
            mButtonState = EButtonState_Ready;
        } else {
            mTimer--;
        }
    } else if (RPSysCoreController::getActiveController()->downTrigger(
                   WPAD_BUTTON_A)) {
        {
            nw4r::math::VEC2 pos = fn_801D01F0(mpOkButton->GetPane());
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startPointCursorSe(
                    "RP_COMMON_SE_KEY_A_01_CTSP", pos, 0.5f,
                    fn_801D0120(RPSysCoreController::getActiveController()
                                    ->getPlayerNo()));
        }
        {
            nw4r::math::VEC2 pos = fn_801D01F0(mpOkButton->GetPane());
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startPointCursorSe(
                    "RP_COMMON_SE_KEY_A_01_TVSP", pos, 0.5f,
                    fn_801D0120(RPSysCoreController::getActiveController()
                                    ->getPlayerNo()));
        }

        mButtonState = EButtonState_Pushed;
        mpButtonMgr->StartAnm(0, 3, mpLayout);
        mTimer = mpButtonMgr->GetAnmFrameNum(0);
    }
}

void RPSportsLytPhysicalExplain::Calc() {
    mpLayout->calc();

    EGG::CoreStatus status =
        *RPSysCoreController::getActiveController()->getCoreStatus();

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

void RPSportsLytPhysicalExplain::Draw() {
    mpLayout->draw();
}

void RPSportsLytPhysicalExplain::VF_0x1C() {}
