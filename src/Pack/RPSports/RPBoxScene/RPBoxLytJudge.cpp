#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLayoutManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLytJudge.h>

// NOTE: The names of the static variables are guesses.

//! Group and index of the messages in sports_message.bmg
static const u32 MESSAGES[][2] = {
    {0x61B2, 0}, {0x61B3, 0}, {0x61C6, 0}, {0x61C6, 1}, {0x61C6, 2}};

static const char* ANM_NAMES[] = {
    "boxJudge_00_inJudge_00.brlan", "boxJudge_00_inPoint_00.brlan",
    "boxJudge_00_inPoint_00.brlan", "boxJudge_00_b_00.brlan",
    "boxJudge_00_b_00.brlan",       "boxJudge_00_b_00.brlan",
    "boxJudge_00_r_00.brlan",       "boxJudge_00_r_00.brlan",
    "boxJudge_00_r_00.brlan",       "boxJudge_00_g_00.brlan",
    "boxJudge_00_g_00.brlan",       "boxJudge_00_g_00.brlan",
    "boxJudge_00_g_00.brlan",       "boxJudge_00_g_00.brlan",
    "boxJudge_00_g_00.brlan",       "boxJudge_00_outJudge_00.brlan"};

static const char* PANE_NAMES[] = {
    "N_PJudge_00", "N_tPoint_00", "N_tPoint_01", "P_light_00", "P_light_02",
    "P_light_04",  "P_light_01",  "P_light_03",  "P_light_05"};

//! Text boxes with a fixed message, see MESSAGES
static const char* MESSAGE_NAMES[] = {"T_judgeBnr_00", "T_judgeBnr_01",
                                      "T_round_00", "T_round_01", "T_round_02"};

static const char* TEXT_BOX_NAMES[] = {"T_pointL_00", "T_pointL_01",
                                       "T_pointR_00", "T_pointR_01"};

void RPBoxLytJudge::SetNumber(int pane, int number) {
    int anm;

    RPSysStringUtility::GetStringHalfSizeNumber(number, mText,
                                                ARRAY_SIZE(mText));
    mppPanes[pane]->SetVisible(true);

    switch (pane) {
    case cPane_Point0: {
        anm = cAnm_Point0;
        mppTextBoxes[0]->setText(mText);
        mppTextBoxes[1]->setText(mText);
        break;
    }

    case cPane_Point1: {
        anm = cAnm_Point1;
        mppTextBoxes[2]->setText(mText);
        mppTextBoxes[3]->setText(mText);
        break;
    }
    }

    PlayAnmForce(anm, pane);
}

void RPBoxLytJudge::StopLamp(int pane, int anm) {
    StopAnm(anm, pane);
}

void RPBoxLytJudge::End() {
    PlayAnm(cAnm_Out, cPane_Judge);
    mState = cState_Out;
    mTimer = mLength;

    if (mIsFirstWon) {
        StopAnm(cAnm_LampB0, cPane_Lamp00);
    }
}

void RPBoxLytJudge::SetResult(RPBoxLayoutArg arg) {
    mState = cState_Round0;
    mArg = arg;
    mRound = 0;
    mPoint0 = 0;
    mPoint1 = 0;
    mTimer = 60;
}

void RPBoxLytJudge::Start() {
    mppPanes[cPane_Judge]->SetVisible(true);
    mpLayout->unbindAllAnmObj();

    StopAnm(cAnm_LampOff0, cPane_Lamp00);
    StopAnm(cAnm_LampOff1, cPane_Lamp01);
    StopAnm(cAnm_LampOff2, cPane_Lamp02);
    StopAnm(cAnm_LampOff3, cPane_Lamp10);
    StopAnm(cAnm_LampOff4, cPane_Lamp11);
    StopAnm(cAnm_LampOff5, cPane_Lamp12);
    PlayAnm(cAnm_In, cPane_Judge);

    mIsActive = true;
    mPoint0 = 0;
    mPoint1 = 0;
    mRound = 0;
    mState = cState_In;
    mTimer = mLength;

    mppPanes[cPane_Point0]->SetVisible(false);
    mppPanes[cPane_Point1]->SetVisible(false);
}

void RPBoxLytJudge::Exit() {}




void RPBoxLytJudge::Calc() {
    if (!mIsActive) {
        return;
    }

    if (mTimer == 0) {
        switch (mState) {
        case cState_In: {
            mState = cState_Open;
            break;
        }

        case cState_Round0:
        case cState_Round1:
        case cState_Round2: {
            switch (mArg.results[mRound]) {
            case 1: {
                mPoint0++;
                u16 anm = mRound + cAnm_LampB0;
                StopLamp(mRound + cPane_Lamp00, anm);
                break;
            }

            case 2: {
                mPoint1++;
                u16 anm = mRound + cAnm_LampR0;
                StopLamp(mRound + cPane_Lamp10, anm);
                break;
            }

            case 3: {
                mPoint0++;
                u16 anm0 = mRound + cAnm_LampB0;
                StopLamp(mRound + cPane_Lamp00, anm0);
                mPoint1++;
                u16 anm1 = mRound + cAnm_LampR0;
                StopLamp(mRound + cPane_Lamp10, anm1);
                break;
            }
            }

            if (mRound == 0) {
                if (mPoint0 > 0) {
                    mIsFirstWon = true;
                } else {
                    mIsFirstWon = false;
                }
            }

            mRound++;

            if (mRound > mArg.round) {
                mTimer = 30;
            } else {
                mTimer = 60;
            }

            mState++;
            break;
        }

        case cState_Point: {
            SetNumber(cPane_Point0, mPoint0);
            SetNumber(cPane_Point1, mPoint1);
            mTimer = mLength;
            mState = cState_PointIn;
            break;
        }

        case cState_PointIn: {
            mState = cState_Finish;
            break;
        }

        case cState_Finish: {
            mState = cState_None;
            mTimer = -1;
            break;
        }

        case cState_Out: {
            mState = cState_None;
            mTimer = -1;
            mIsActive = false;
            break;
        }
        }
    } else {
        mTimer--;
    }

    mpLayout->calc();
}

void RPBoxLytJudge::Draw() {
    mpLayout->draw();
}

void RPBoxLytJudge::Reset() {
    mState = cState_None;
    mppPanes[cPane_Judge]->SetVisible(false);
    mIsActive = false;
    mTimer = 0;
    mPoint0 = 0;
    mPoint1 = 0;

    StopAnm(cAnm_LampOff0, cPane_Lamp00);
    StopAnm(cAnm_LampOff1, cPane_Lamp01);
    StopAnm(cAnm_LampOff2, cPane_Lamp02);
    StopAnm(cAnm_LampOff3, cPane_Lamp10);
    StopAnm(cAnm_LampOff4, cPane_Lamp11);
    StopAnm(cAnm_LampOff5, cPane_Lamp12);
}

void RPBoxLytJudge::LoadResource(const char* pName) {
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

    for (i = 0; i < cMessageNum; i++) {
        RPSysLytTextBox* pTextBox = mpLayout->findTextBox(MESSAGE_NAMES[i]);
        pTextBox->setMessage(RPBoxLayoutManager::GetInstance()->GetMessage(),
                             MESSAGES[i][0], MESSAGES[i][1]);
    }

    for (i = 0; i < cTextBoxNum; i++) {
        mppTextBoxes[i] = mpLayout->findTextBox(TEXT_BOX_NAMES[i]);
        mppTextBoxes[i]->setText(L"");
    }
}

void RPBoxLytJudge::Create() {
    mppAnms = new RPSysLytAnmObj*[cAnmNum];
    mppPanes = new nw4r::lyt::Pane*[cPaneNum];
    mppTextBoxes = new RPSysLytTextBox*[cTextBoxNum];
}
