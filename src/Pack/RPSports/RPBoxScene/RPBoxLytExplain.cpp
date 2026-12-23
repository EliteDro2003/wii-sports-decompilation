#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLayoutManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLytExplain.h>

#include <egg/gfxe.h>

// NOTE: The names of the static variables are guesses.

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

void RPBoxLytExplain::PlayInOut(BOOL isIn) {
    if (isIn) {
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

// Always inlined. Its place here gives the order of the constants.
void RPBoxLytExplain::CalcFade() {
    for (u8 i = 0; i < cPaneNum; i++) {
        mppPanes[i]->SetAlpha(255.0f * mTimer / 20.0f);
    }
}

void RPBoxLytExplain::Close(int /* kind */, BOOL /* isOpen */) {
    if (mIsClosing) {
        return;
    }

    mState = cState_Fade;
    mTimer = 20.0f;

    for (u8 i = 0; i < cAnmNum; i++) {
        mpLayout->unbindAnmObj(mppAnms[i]);
    }
}

void RPBoxLytExplain::Open(int kind, BOOL isOpen, int frame, int unk44) {
    mKind = kind;
    mState = cState_Show;

    if (isOpen) {
        mIsActive = true;
        PlayInOut(TRUE);

        BOOL isLeft = FALSE;

        switch (kind) {
        case 0: {
            StopAnmAt(cAnm_Pose0, cPane_PoseR, 0);
            break;
        }

        case 1: {
            PlayAnmLoopFrom(cAnm_Pose0, cPane_PoseR, 0);
            break;
        }

        case 2: {
            StopAnmAt(cAnm_Pose1, cPane_PoseR, 0);
            break;
        }

        case 3: {
            PlayAnmLoopFrom(cAnm_Pose1, cPane_PoseR, 0);
            break;
        }

        case 4: {
            PlayAnmLoopFrom(cAnm_Pose2, cPane_PoseR, 0);
            break;
        }

        case 5: {
            PlayAnm(cAnm_Pose3, cPane_PoseR);
            break;
        }

        case 6: {
            isLeft = TRUE;
            StopAnmAt(cAnm_Pose0, cPane_PoseL, 0);
            break;
        }

        case 7: {
            isLeft = TRUE;
            PlayAnmLoopFrom(cAnm_Pose0, cPane_PoseL, 0);
            break;
        }

        case 8: {
            isLeft = TRUE;
            StopAnmAt(cAnm_Pose1, cPane_PoseL, 0);
            break;
        }

        case 9: {
            isLeft = TRUE;
            PlayAnmLoopFrom(cAnm_Pose1, cPane_PoseL, 0);
            break;
        }

        case 10: {
            isLeft = TRUE;
            PlayAnmLoopFrom(cAnm_Pose2, cPane_PoseL, 0);
            break;
        }

        case 11: {
            isLeft = TRUE;
            PlayAnm(cAnm_Pose3, cPane_PoseL);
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

        if (unk44 == 2) {
            nw4r::math::VEC3 pos = mppPanes[cPane_Pose]->GetTranslate();
            f32 half = static_cast<u16>(EGG::Screen::GetSizeXMax() / 2);
            nw4r::math::VEC3 trans(0.9f * -half + 123.0f, pos.y, 0.0f);
            mppPanes[cPane_Pose]->SetTranslate(trans);
        } else {
            nw4r::math::VEC3 pos = mppPanes[cPane_Pose]->GetTranslate();
            nw4r::math::VEC3 trans(0.0f, pos.y, 0.0f);
            mppPanes[cPane_Pose]->SetTranslate(trans);
        }

        mppTextBoxes[0]->setMessage(
            RPBoxLayoutManager::GetInstance()->GetMessage(), TEXT_IDS[kind], 0);
        mppTextBoxes[1]->setMessage(
            RPBoxLayoutManager::GetInstance()->GetMessage(), TITLE_IDS[kind],
            0);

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

        int anm;

        switch (kind) {
        case 0:
        case 1:
        case 6:
        case 7: {
            anm = cAnm_Pose0;
            break;
        }

        case 2:
        case 3:
        case 8:
        case 9: {
            anm = cAnm_Pose1;
            break;
        }

        case 4:
        case 10: {
            anm = cAnm_Pose2;
            break;
        }

        case 5:
        case 11: {
            anm = cAnm_Pose3;
            break;
        }
        }

        int start = mppAnms[anm]->getFrame();

        PlayInOut(FALSE);
        mTimer = mLength;

        switch (kind) {
        case 0: {
            StopAnmAt(cAnm_Pose0, cPane_PoseR, 0);
            break;
        }

        case 1: {
            PlayAnmLoopFrom(cAnm_Pose0, cPane_PoseR, start);
            break;
        }

        case 2: {
            StopAnmAt(cAnm_Pose1, cPane_PoseR, 0);
            break;
        }

        case 3: {
            PlayAnmLoopFrom(cAnm_Pose1, cPane_PoseR, start);
            break;
        }

        case 4: {
            PlayAnmLoopFrom(cAnm_Pose2, cPane_PoseR, start);
            break;
        }

        case 5: {
            PlayAnm(cAnm_Pose3, cPane_PoseR);
            break;
        }

        case 6: {
            StopAnmAt(cAnm_Pose0, cPane_PoseL, 0);
            break;
        }

        case 7: {
            PlayAnmLoopFrom(cAnm_Pose0, cPane_PoseL, start);
            break;
        }

        case 8: {
            StopAnmAt(cAnm_Pose1, cPane_PoseL, 0);
            break;
        }

        case 9: {
            PlayAnmLoopFrom(cAnm_Pose1, cPane_PoseL, start);
            break;
        }

        case 10: {
            PlayAnmLoopFrom(cAnm_Pose2, cPane_PoseL, start);
            break;
        }

        case 11: {
            PlayAnm(cAnm_Pose3, cPane_PoseL);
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
                mIsClosing = false;
                mIsActive = false;
                mTimer = -1.0f;
                Hide();
            } else {
                mIsClosing = true;
                Open(mKind, FALSE, -1, 0);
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

void RPBoxLytExplain::Reset() {
    mIsActive = false;
    mTimer = -1.0f;
    Hide();
    mState = cState_Show;
}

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

void RPBoxLytExplain::Create() {
    mppAnms = new RPSysLytAnmObj*[cAnmNum];
    mppPanes = new nw4r::lyt::Pane*[cPaneNum];
    mppTextBoxes = new RPSysLytTextBox*[cTextBoxNum];
}
