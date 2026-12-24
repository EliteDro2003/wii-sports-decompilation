#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLayoutManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLytExplain.h>

#include <egg/gfxe.h>

// NOTE: The names of the static variables are guesses.

// Both lists have the pages for the right main hand, then the same messages
// again for the left one. See EPage for the order.

//! Messages of the explanations in sports_message.bmg
static const u16 TEXT_IDS[] = {0x6339, 0x6343, 0x634D, 0x6357, 0x6361, 0x63CF,
                               0x6339, 0x6343, 0x634D, 0x6357, 0x6361, 0x63CF};

//! Messages of the titles in sports_message.bmg
static const u16 TITLE_IDS[] = {0x6338, 0x6342, 0x634C, 0x6356, 0x6360, 0x63CE,
                                0x6338, 0x6342, 0x634C, 0x6356, 0x6360, 0x63CE};

static const char* ANM_NAMES[] = {
    "boxEx_00_inBelt_00.brlan", "boxEx_00_outBelt_00.brlan",
    "boxEx_00_inPose_00.brlan", "boxEx_00_pose_00.brlan",
    "boxEx_00_pose_01.brlan",   "boxEx_00_pose_02.brlan",
    "boxEx_00_pose_03.brlan",   "boxEx_00_outPose_00.brlan"};

static const char* PANE_NAMES[] = {"N_exBelt_00", "N_exPose_00", "P_pose_00",
                                   "P_pose_00_L", "P_belt_00",   "P_belt_01",
                                   "P_Glove_00",  "T_explain_00"};

static const char* TEXT_BOX_NAMES[] = {"T_explain_00", "T_exTitle_00"};

/**
 * @brief Plays the animations that open or close the page
 */
void RPBoxLytExplain::PlayInOut(BOOL isIn) {
    if (isIn) {
        // Undo what CalcFade and Hide did
        for (u8 i = 0; i < cPaneNum; i++) {
            mppPanes[i]->SetAlpha(255);
        }

        for (u8 i = 0; i < cPane_Text; i++) {
            mppPanes[i]->SetVisible(true);
        }

        PlayAnm(cAnm_BeltIn, cPane_Belt);
        PlayAnm(cAnm_PoseIn, cPane_Pose);
    } else {
        PlayAnm(cAnm_BeltOut, cPane_Belt);
        PlayAnm(cAnm_PoseOut, cPane_Pose);
    }
}

/**
 * @brief Sets the transparency from the timer
 */
// MATCH: Its place here gives the order of the constants.
void RPBoxLytExplain::CalcFade() {
    for (u8 i = 0; i < cPaneNum; i++) {
        mppPanes[i]->SetAlpha(255.0f * mTimer / 20.0f);
    }
}

/**
 * @brief Fades the page out in 20 frames
 *
 * Does nothing when the page already closes with its animation. The parameters
 * are not used.
 */
void RPBoxLytExplain::Close(int /* page */, BOOL /* isOpen */) {
    if (mIsClosing) {
        return;
    }

    mState = cState_Fade;
    mTimer = 20.0f;

    for (u8 i = 0; i < cAnmNum; i++) {
        mpLayout->unbindAnmObj(mppAnms[i]);
    }
}

/**
 * @brief Opens a page, or closes it with an animation
 *
 * @param page Page, see EPage
 * @param isOpen Whether to open the page. Only Calc passes FALSE.
 * @param frame To open: frames that the page stays, with the animation that
 * closes it. A negative number keeps it open until Close. To close: frames
 * until the animation starts, or a negative number to start it now.
 * @param playMode See RPBoxLayoutArg::EPlay, not used to close
 */
void RPBoxLytExplain::Open(int page, BOOL isOpen, int frame, int playMode) {
    mPage = page;
    mState = cState_Show;

    if (isOpen) {
        mIsActive = true;
        PlayInOut(TRUE);

        BOOL isLeft = FALSE;

        // Choose the pictures. The pages to punch and to dodge are loops, the
        // others show one picture.
        switch (page) {
        case cPage_GuardFace: {
            StopAnmAt(cAnm_PoseFace, cPane_PoseR, 0);
            break;
        }

        case cPage_PunchFace: {
            PlayAnmLoopFrom(cAnm_PoseFace, cPane_PoseR, 0);
            break;
        }

        case cPage_GuardBody: {
            StopAnmAt(cAnm_PoseBody, cPane_PoseR, 0);
            break;
        }

        case cPage_PunchBody: {
            PlayAnmLoopFrom(cAnm_PoseBody, cPane_PoseR, 0);
            break;
        }

        case cPage_Dodge: {
            PlayAnmLoopFrom(cAnm_PoseDodge, cPane_PoseR, 0);
            break;
        }

        case cPage_Stance: {
            PlayAnm(cAnm_PoseStance, cPane_PoseR);
            break;
        }

        case cPage_Left + cPage_GuardFace: {
            isLeft = TRUE;
            StopAnmAt(cAnm_PoseFace, cPane_PoseL, 0);
            break;
        }

        case cPage_Left + cPage_PunchFace: {
            isLeft = TRUE;
            PlayAnmLoopFrom(cAnm_PoseFace, cPane_PoseL, 0);
            break;
        }

        case cPage_Left + cPage_GuardBody: {
            isLeft = TRUE;
            StopAnmAt(cAnm_PoseBody, cPane_PoseL, 0);
            break;
        }

        case cPage_Left + cPage_PunchBody: {
            isLeft = TRUE;
            PlayAnmLoopFrom(cAnm_PoseBody, cPane_PoseL, 0);
            break;
        }

        case cPage_Left + cPage_Dodge: {
            isLeft = TRUE;
            PlayAnmLoopFrom(cAnm_PoseDodge, cPane_PoseL, 0);
            break;
        }

        case cPage_Left + cPage_Stance: {
            isLeft = TRUE;
            PlayAnm(cAnm_PoseStance, cPane_PoseL);
            break;
        }
        }

        if (isLeft) {
            mppPanes[cPane_PoseR]->SetVisible(false);
            mppPanes[cPane_PoseL]->SetVisible(true);
        } else {
            mppPanes[cPane_PoseR]->SetVisible(true);
            mppPanes[cPane_PoseL]->SetVisible(false);
        }

        // One player: put the window at the left edge of the screen. Two
        // players: put it in the center, between their views.
        if (playMode == RPBoxLayoutArg::EPlay_Single) {
            nw4r::math::VEC3 pos = mppPanes[cPane_Pose]->GetTranslate();
            f32 half = static_cast<u16>(EGG::Screen::GetSizeXMax() / 2);
            nw4r::math::VEC3 trans(0.9f * -half + 123.0f, pos.y, 0.0f);
            mppPanes[cPane_Pose]->SetTranslate(trans);
        } else {
            nw4r::math::VEC3 pos = mppPanes[cPane_Pose]->GetTranslate();
            nw4r::math::VEC3 trans(0.0f, pos.y, 0.0f);
            mppPanes[cPane_Pose]->SetTranslate(trans);
        }

        mppTextBoxes[cText_Explain]->setMessage(
            RPBoxLayoutManager::GetInstance()->GetMessage(), TEXT_IDS[page], 0);
        mppTextBoxes[cText_Title]->setMessage(
            RPBoxLayoutManager::GetInstance()->GetMessage(), TITLE_IDS[page],
            0);

        // Start to close early enough for the animation
        if (frame >= 0) {
            u16 length = GetAnmLength(cAnm_BeltOut);

            if (frame > length) {
                mTimer = frame - length;
                mIsClosing = false;
            } else {
                mIsClosing = false;
                mTimer = 0.0f;
            }
        }
    } else {
        if (frame >= 0) {
            mIsClosing = false;
            mTimer = frame;
            return;
        }

        // The animation of the pictures goes on from its current frame
        int anm;

        switch (page) {
        case cPage_GuardFace:
        case cPage_PunchFace:
        case cPage_Left + cPage_GuardFace:
        case cPage_Left + cPage_PunchFace: {
            anm = cAnm_PoseFace;
            break;
        }

        case cPage_GuardBody:
        case cPage_PunchBody:
        case cPage_Left + cPage_GuardBody:
        case cPage_Left + cPage_PunchBody: {
            anm = cAnm_PoseBody;
            break;
        }

        case cPage_Dodge:
        case cPage_Left + cPage_Dodge: {
            anm = cAnm_PoseDodge;
            break;
        }

        case cPage_Stance:
        case cPage_Left + cPage_Stance: {
            anm = cAnm_PoseStance;
            break;
        }
        }

        int start = mppAnms[anm]->getFrame();

        PlayInOut(FALSE);
        mTimer = mLength;

        switch (page) {
        case cPage_GuardFace: {
            StopAnmAt(cAnm_PoseFace, cPane_PoseR, 0);
            break;
        }

        case cPage_PunchFace: {
            PlayAnmLoopFrom(cAnm_PoseFace, cPane_PoseR, start);
            break;
        }

        case cPage_GuardBody: {
            StopAnmAt(cAnm_PoseBody, cPane_PoseR, 0);
            break;
        }

        case cPage_PunchBody: {
            PlayAnmLoopFrom(cAnm_PoseBody, cPane_PoseR, start);
            break;
        }

        case cPage_Dodge: {
            PlayAnmLoopFrom(cAnm_PoseDodge, cPane_PoseR, start);
            break;
        }

        case cPage_Stance: {
            PlayAnm(cAnm_PoseStance, cPane_PoseR);
            break;
        }

        case cPage_Left + cPage_GuardFace: {
            StopAnmAt(cAnm_PoseFace, cPane_PoseL, 0);
            break;
        }

        case cPage_Left + cPage_PunchFace: {
            PlayAnmLoopFrom(cAnm_PoseFace, cPane_PoseL, start);
            break;
        }

        case cPage_Left + cPage_GuardBody: {
            StopAnmAt(cAnm_PoseBody, cPane_PoseL, 0);
            break;
        }

        case cPage_Left + cPage_PunchBody: {
            PlayAnmLoopFrom(cAnm_PoseBody, cPane_PoseL, start);
            break;
        }

        case cPage_Left + cPage_Dodge: {
            PlayAnmLoopFrom(cAnm_PoseDodge, cPane_PoseL, start);
            break;
        }

        case cPage_Left + cPage_Stance: {
            PlayAnm(cAnm_PoseStance, cPane_PoseL);
            break;
        }
        }

        mIsClosing = true;
    }
}

void RPBoxLytExplain::Exit() {}

inline void RPBoxLytExplain::Hide() {
    for (u8 i = 0; i < cPane_Text; i++) {
        mppPanes[i]->SetVisible(false);
    }
}

/**
 * @brief Closes the page when its time is over, and updates the layout
 */
void RPBoxLytExplain::Calc() {
    if (mTimer > 0.0f) {
        mTimer -= 1.0f;

        if (mState == cState_Fade) {
            CalcFade();
        }
    }

    if (mTimer == 0.0f) {
        if (mState == cState_Show) {
            if (mIsClosing) {
                // The closing animation is over
                mIsClosing = false;
                mIsActive = false;
                mTimer = -1.0f;
                Hide();
            } else {
                // The time of the page is over
                mIsClosing = true;
                Open(mPage, FALSE, -1, 0);
            }
        }

        if (mState == cState_Fade) {
            mIsClosing = false;
            mIsActive = false;
            mTimer = -1.0f;
            Hide();
        }
    }

    mpLayout->calc();
}

void RPBoxLytExplain::Draw() {
    mpLayout->draw();
}

/**
 * @brief Hides the layout
 */
void RPBoxLytExplain::Reset() {
    mIsActive = false;
    mTimer = -1.0f;
    Hide();
    mState = cState_Show;
}

/**
 * @brief Loads the layout and its animations, and finds the panes
 *
 * @param pName Name of the layout file
 */
void RPBoxLytExplain::LoadResource(const char* pName) {
    mpLayout = RPSysLayout::create(
        NULL, RPBoxLayoutManager::GetInstance()->GetAccessor(), pName);

    u16 i;

    for (i = 0; i < cAnmNum; i++) {
        mppAnms[i] = mpLayout->createAnmObj(
            NULL, RPBoxLayoutManager::GetInstance()->GetAccessor(),
            ANM_NAMES[i]);
    }

    for (i = 0; i < cPaneNum; i++) {
        mppPanes[i] = mpLayout->findPane(PANE_NAMES[i]);
    }

    for (i = 0; i < cTextBoxNum; i++) {
        mppTextBoxes[i] = mpLayout->findTextBox(TEXT_BOX_NAMES[i]);
        mppTextBoxes[i]->setText(L"");
    }
}

/**
 * @brief Creates the tables that LoadResource fills
 */
void RPBoxLytExplain::Create() {
    mppAnms = new RPSysLytAnmObj*[cAnmNum];
    mppPanes = new nw4r::lyt::Pane*[cPaneNum];
    mppTextBoxes = new RPSysLytTextBox*[cTextBoxNum];
}
