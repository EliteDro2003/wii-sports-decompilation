#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLayoutManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLytFTest.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSound.h>

#include <cmath>

// NOTE: The names of the static variables are guesses.

extern "C" RPGrpScreen* RPSportsLytBwgGlfScorecardGetScreen();

//! Colour of the shadow behind the trainer
static const GXColor SHADOW_COLOR = {0, 0, 0, 100};

//! Group and index of the unit after a score in sports_message.bmg, for more
//! than one point and for one point
static const u32 UNIT_MESSAGES[][2] = {{0x61D0, 1}, {0x61D0, 0}};

static const char* ANM_NAMES[] = {
    "boxFTest_00_in_00.brlan",    "boxFTest_00_in_00.brlan",
    "boxFTest_00_count_00.brlan", "boxFTest_00_count_00.brlan",
    "boxFTest_00_point_00.brlan", "boxFTest_00_point_01.brlan",
    "boxFTest_00_out_00.brlan"};

static const char* PANE_NAMES[] = {
    "N_box_00",      "N_FTest_00",    "N_score_00",   "N_tScore_00",
    "N_score_01",    "N_tScore_01",   "N_trainer_00", "N_trainer_01",
    "N_FTest_01",    "N_tScore_02",   "N_tScore_04",  "N_FTest_02",
    "N_tScore_03",   "N_timeWBase_00", "N_timeBase_00", "N_hand_00"};

static const char* TEXT_BOX_NAMES[] = {
    "T_point_00", "T_point_02", "T_pt_00", "T_pt_02",    "T_point_04",
    "T_point_08", "T_pt_04",    "T_pt_08", "T_point_06", "T_pt_06"};

void RPBoxLytFTest::SetScale(f32 scale) {
    f32 step;
    f32 time = 359.0f * scale;

    if (time <= 60.0f && time != 0.0f) {
        if (mIsHandStopped) {
            mIsHandStopped = false;

            switch (mKind) {
            case cKind_1: {
                PlayAnmLoop(cAnm_Hand, cPane_TimeWBase, 1.0f);
                break;
            }

            case cKind_2: {
                PlayAnmLoop(cAnm_Hand, cPane_TimeWBase, 6.0f / 7.0f);
                break;
            }

            case cKind_3: {
                PlayAnmLoop(cAnm_Hand, cPane_TimeWBase, 1.0f);
                break;
            }
            }
        }
    } else {
        if (!mIsHandStopped) {
            SetAnmEnd(cAnm_Hand, cPane_TimeWBase);
        }

        mIsHandStopped = true;
    }

    step = std::floor(time / 6.0f);

    if (time != 0.0f) {
        step += 1.0f;
    }

    if (time != 0.0f) {
        f32 half = std::floor(time / 3.0f);
        time = 0.5f * half + 0.5f;
    }

    if (time == 30.0f || time == 20.0f || time == 15.0f || time == 10.0f ||
        time == 9.0f || time == 8.0f || time == 7.0f || time == 6.0f ||
        time == 5.0f || time == 4.0f || time == 3.0f || time == 2.0f ||
        time == 1.0f) {

        if (mLastTime > time) {
            mLastTime = time;

            if (time == 5.0f && time != 0.0f) {
                switch (mKind) {
                case cKind_1: {
                    PlayAnmLoop(cAnm_Hand, cPane_TimeWBase, 2.0f);
                    break;
                }

                case cKind_2: {
                    PlayAnmLoop(cAnm_Hand, cPane_TimeWBase, 12.0f / 7.0f);
                    break;
                }

                case cKind_3: {
                    PlayAnmLoop(cAnm_Hand, cPane_TimeWBase, 2.0f);
                    break;
                }
                }
            }

            RPBoxScene::GetInstance()->GetSound()->PlaySe(3);
        }
    }

    mppPanes[cPane_Hand]->SetRotate(nw4r::math::VEC3(0.0f, 0.0f, 6.0f * step));
}

void RPBoxLytFTest::SetScore(int score, BOOL isAdd) {
    int text;
    int unit;
    int pane;
    int anm;

    BOOL isSingular = RPSysStringUtility::IsSingular(static_cast<s32>(score));
    bool isSign = score != 0 && HasSign();

    RPSysStringUtility::GetStringFullSizeNumber(score, mText,
                                                ARRAY_SIZE(mText), isSign);

    anm = cAnm_Point0;

    switch (mKind) {
    case cKind_1: {
        if (!isAdd) {
            text = 0;
            unit = 2;
            pane = cPane_TScore0;
        } else {
            text = 1;
            unit = 3;
            pane = cPane_TScore1;
            anm = cAnm_Point1;
        }
        break;
    }

    case cKind_2: {
        if (!isAdd) {
            text = 4;
            unit = 6;
            pane = cPane_TScore2;
        } else {
            text = 5;
            unit = 7;
            anm = cAnm_Point1;
            pane = cPane_TScore4;
        }
        break;
    }

    case cKind_3: {
        text = 8;
        unit = 9;
        pane = cPane_TScore3;
        break;
    }

    case cKind_None: {
        return;
    }
    }

    mppTextBoxes[text]->setText(mText);
    mppTextBoxes[unit]->setMessage(
        RPBoxLayoutManager::GetInstance()->GetMessage(),
        UNIT_MESSAGES[isSingular][0], UNIT_MESSAGES[isSingular][1]);

    if (mScore != score && !isAdd) {
        PlayAnm(anm, pane);
        mScore = score;
    }

    if (mAddScore != score && isAdd) {
        PlayAnm(anm, pane);
        mAddScore = score;
    }
}

void RPBoxLytFTest::Close(int /* kind */) {
    mKind = cKind_None;
    PlayAnmForce(cAnm_Out, cPane_Box);
    mOutTimer = mLength;
}

void RPBoxLytFTest::Open(int kind) {
    int pane;

    mIsVisible = true;
    mKind = kind;
    StopAnm(cAnm_Out, cPane_Box);

    switch (kind) {
    case cKind_1: {
        mpIcon = RPBoxLayoutManager::GetInstance()->GetArg().icon0;
        pane = cPane_FTest0;
        break;
    }

    case cKind_2: {
        pane = cPane_FTest1;
        break;
    }

    case cKind_3: {
        pane = cPane_FTest2;
        break;
    }
    }

    PlayAnm(cAnm_In, cPane_Box);
    PlayAnm(cAnm_InTraining, pane);

    mIsHandStopped = true;
    mLastTime = 360.0f;

    HidePanes();

    mppPanes[pane]->SetVisible(true);
    mppPanes[cPane_TimeWBase]->SetVisible(true);
    mppPanes[cPane_TimeBase]->SetVisible(true);

    mScore = 0;
    mAddScore = 0;
}

void RPBoxLytFTest::Exit() {}

void RPBoxLytFTest::Calc() {
    if (!mIsVisible) {
        return;
    }

    if (mOutTimer > 0) {
        mOutTimer--;
    }

    if (mOutTimer == 0) {
        mIsVisible = false;
        mOutTimer = -1;
    }

    mpLayout->calc();
}

void RPBoxLytFTest::Draw() {
    if (!mIsVisible) {
        return;
    }

    mpLayout->draw();

    if (mpIcon != NULL) {
        RPSysLayout::drawKokeshiIcon(RPSportsLytBwgGlfScorecardGetScreen(),
                                     mppPanes[cPane_Trainer1], mpIcon,
                                     SHADOW_COLOR);
        RPSysLayout::drawKokeshiIcon(RPSportsLytBwgGlfScorecardGetScreen(),
                                     mppPanes[cPane_Trainer0], mpIcon);
    }
}

void RPBoxLytFTest::Reset() {
    mppPanes[cPane_Box]->SetAlpha(255);
    HidePanes();

    mpIcon = NULL;
    mOutTimer = -1;
    mIsHandStopped = true;
    mLastTime = 360.0f;
    mIsVisible = false;
}

void RPBoxLytFTest::LoadResource(const char* pName) {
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

void RPBoxLytFTest::Create() {
    mppAnms = new RPSysLytAnmObj*[cAnmNum];
    mppPanes = new nw4r::lyt::Pane*[cPaneNum];
    mppTextBoxes = new RPSysLytTextBox*[cTextBoxNum];
}
