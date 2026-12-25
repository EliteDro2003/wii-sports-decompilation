#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLayoutManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLytFTest.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSound.h>

#include <cmath>

// NOTE: The names of the static variables are guesses.

extern "C" RPGrpScreen* RPSportsLytBwgGlfScorecardGetScreen();

//! Color of the shadow behind the trainer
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

/**
 * @brief Turns the hand of the watch, and warns of the end of the game
 *
 * The hand turns once per game, in 60 steps. A step is a second in the games
 * with the mitts and the sandbags. The game with the balls is longer: 7/6 of a
 * second.
 *
 * @param ratio Remaining time, from 1 to 0
 */
void RPBoxLytFTest::SetTimeRatio(f32 ratio) {
    f32 step;
    // First the angle in degrees, later the steps that are left
    f32 time = 359.0f * ratio;

    // Flash once per step in the last ten steps
    if (time <= 60.0f && time != 0.0f) {
        if (mIsWarningOff) {
            mIsWarningOff = false;

            switch (mKind) {
            case cKind_Mitt: {
                PlayAnmLoop(cAnm_Warning, cPane_TimeWBase, 1.0f);
                break;
            }

            case cKind_Ball: {
                PlayAnmLoop(cAnm_Warning, cPane_TimeWBase, 6.0f / 7.0f);
                break;
            }

            case cKind_Sandbag: {
                PlayAnmLoop(cAnm_Warning, cPane_TimeWBase, 1.0f);
                break;
            }
            }
        }
    } else {
        if (!mIsWarningOff) {
            SetAnmEnd(cAnm_Warning, cPane_TimeWBase);
        }

        mIsWarningOff = true;
    }

    // Round up to a whole step for the hand
    step = std::floor(time / 6.0f);

    if (time != 0.0f) {
        step += 1.0f;
    }

    // Round up to half a step for the sounds
    if (time != 0.0f) {
        f32 half = std::floor(time / 3.0f);
        time = 0.5f * half + 0.5f;
    }

    // Sound at some of the steps, once for each
    if (time == 30.0f || time == 20.0f || time == 15.0f || time == 10.0f ||
        time == 9.0f || time == 8.0f || time == 7.0f || time == 6.0f ||
        time == 5.0f || time == 4.0f || time == 3.0f || time == 2.0f ||
        time == 1.0f) {

        if (mLastTime > time) {
            mLastTime = time;

            // Flash twice per step from here on
            if (time == 5.0f && time != 0.0f) {
                switch (mKind) {
                case cKind_Mitt: {
                    PlayAnmLoop(cAnm_Warning, cPane_TimeWBase, 2.0f);
                    break;
                }

                case cKind_Ball: {
                    PlayAnmLoop(cAnm_Warning, cPane_TimeWBase, 12.0f / 7.0f);
                    break;
                }

                case cKind_Sandbag: {
                    PlayAnmLoop(cAnm_Warning, cPane_TimeWBase, 2.0f);
                    break;
                }
                }
            }

            RPBoxScene::GetInstance()->GetSound()->PlaySe(
                RPBoxSound::ESe_CountDown);
        }
    }

    mppPanes[cPane_Hand]->SetRotate(nw4r::math::VEC3(0.0f, 0.0f, 6.0f * step));
}

/**
 * @brief Shows the points, with an animation when they changed
 *
 * @param score Points, 0 or less when lost
 * @param isLost Whether these are the lost points. The sandbags have none.
 */
void RPBoxLytFTest::SetScore(int score, BOOL isLost) {
    int text;
    int unit;
    int pane;
    int anm;

    BOOL isSingular = RPSysStringUtility::IsSingular(static_cast<s32>(score));
    bool isSign = score != 0 && HasSign();

    RPSysStringUtility::GetStringFullSizeNumber(score, mText,
                                                ARRAY_SIZE(mText), isSign);

    anm = cAnm_Won;

    switch (mKind) {
    case cKind_Mitt: {
        if (!isLost) {
            text = cText_MittWon;
            unit = cText_MittWonUnit;
            pane = cPane_MittWon;
        } else {
            text = cText_MittLost;
            unit = cText_MittLostUnit;
            pane = cPane_MittLost;
            anm = cAnm_Lost;
        }
        break;
    }

    case cKind_Ball: {
        if (!isLost) {
            text = cText_BallWon;
            unit = cText_BallWonUnit;
            pane = cPane_BallWon;
        } else {
            text = cText_BallLost;
            unit = cText_BallLostUnit;
            anm = cAnm_Lost;
            pane = cPane_BallLost;
        }
        break;
    }

    case cKind_Sandbag: {
        text = cText_SandbagWon;
        unit = cText_SandbagWonUnit;
        pane = cPane_SandbagWon;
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

    if (mScore != score && !isLost) {
        PlayAnm(anm, pane);
        mScore = score;
    }

    if (mLostScore != score && isLost) {
        PlayAnm(anm, pane);
        mLostScore = score;
    }
}

/**
 * @brief Fades the layout out
 *
 * The game never gets here. RPBoxMain::CalcTrainingEnd would send the command
 * at frame 40 of a phase, but leaves that phase at frame 10. So the layout
 * stays open until the scene ends or starts again.
 */
void RPBoxLytFTest::Close(int /* kind */) {
    mKind = cKind_None;
    PlayAnmForce(cAnm_Out, cPane_Box);
    mOutTimer = mLength;
}

/**
 * @brief Shows the watch and the panels of a game
 *
 * @param kind Game, see EKind
 */
void RPBoxLytFTest::Open(int kind) {
    int pane;

    mIsVisible = true;
    mKind = kind;
    StopAnm(cAnm_Out, cPane_Box);

    switch (kind) {
    case cKind_Mitt: {
        mpIcon = RPBoxLayoutManager::GetInstance()->GetArg().icon0;
        pane = cPane_Mitt;
        break;
    }

    case cKind_Ball: {
        pane = cPane_Ball;
        break;
    }

    case cKind_Sandbag: {
        pane = cPane_Sandbag;
        break;
    }
    }

    PlayAnm(cAnm_In, cPane_Box);
    PlayAnm(cAnm_InTraining, pane);

    mIsWarningOff = true;
    mLastTime = 360.0f;

    HidePanes();

    mppPanes[pane]->SetVisible(true);
    mppPanes[cPane_TimeWBase]->SetVisible(true);
    mppPanes[cPane_TimeBase]->SetVisible(true);

    mScore = 0;
    mLostScore = 0;
}

void RPBoxLytFTest::Exit() {}

/**
 * @brief Updates the layout, and hides it after the animation of Close
 */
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

/**
 * @brief Draws the layout, and the face of the trainer with a shadow
 */
void RPBoxLytFTest::Draw() {
    if (!mIsVisible) {
        return;
    }

    mpLayout->draw();

    if (mpIcon != NULL) {
        RPSysLayout::drawKokeshiIcon(RPSportsLytBwgGlfScorecardGetScreen(),
                                     mppPanes[cPane_TrainerShadow], mpIcon,
                                     SHADOW_COLOR);
        RPSysLayout::drawKokeshiIcon(RPSportsLytBwgGlfScorecardGetScreen(),
                                     mppPanes[cPane_Trainer], mpIcon);
    }
}

/**
 * @brief Hides the layout
 */
void RPBoxLytFTest::Reset() {
    mppPanes[cPane_Box]->SetAlpha(255);
    HidePanes();

    mpIcon = NULL;
    mOutTimer = -1;
    mIsWarningOff = true;
    mLastTime = 360.0f;
    mIsVisible = false;
}

/**
 * @brief Loads the layout and its animations, and finds the panes
 *
 * @param pName Name of the layout file
 */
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

/**
 * @brief Creates the tables that LoadResource fills
 */
void RPBoxLytFTest::Create() {
    mppAnms = new RPSysLytAnmObj*[cAnmNum];
    mppPanes = new nw4r::lyt::Pane*[cPaneNum];
    mppTextBoxes = new RPSysLytTextBox*[cTextBoxNum];
}
