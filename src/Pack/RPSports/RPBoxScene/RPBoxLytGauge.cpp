#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLayoutManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLytGauge.h>

// NOTE: The names of the static variables are guesses.

extern "C" RPGrpScreen* RPSportsLytBwgGlfScorecardGetScreen();

//! Frame of the count animation for each digit
static const u16 DIGIT_FRAMES[] = {0, 11, 21, 31, 41, 51, 61, 71, 81, 91};

static const char* ANM_NAMES[] = {
    "boxGauge_00_in_00.brlan",       "boxGauge_00_roundOn_00.brlan",
    "boxGauge_00_roundOn_00.brlan",  "boxGauge_00_roundOn_00.brlan",
    "boxGauge_00_roundOff_00.brlan", "boxGauge_00_roundOff_00.brlan",
    "boxGauge_00_roundOff_00.brlan", "boxGauge_00_count_00.brlan",
    "boxGauge_00_count_00.brlan",    "boxGauge_00_count_00.brlan",
    "boxGauge_00_player2p_00.brlan", "boxGauge_00_playerCpu_00.brlan",
    "boxGauge_00_out_00.brlan"};

static const char* PANE_NAMES[] = {
    "N_box_gauge_00", "P_count_02",    "P_count_01",    "P_count_00",
    "P_round_00",     "P_round_01",    "P_round_02",    "N_player00_00",
    "N_player01_00",  "N_frame00_01"};

static const char* TEXT_BOX_NAMES[] = {"T_name_00", "T_name_01"};

/**
 * @brief Shows a digit of the clock
 */
// MATCH: Its place here gives the order of the constants.
void RPBoxLytGauge::SetDigit(u16 anm, u16 pane, u16 digit) {
    InitAnmFrame(anm, pane, DIGIT_FRAMES[digit]);
}

/**
 * @brief Sets the clock
 *
 * The clock runs three times as fast as real time: a round of 3600 frames is
 * shown as three minutes.
 *
 * @param frame Remaining time in frames
 */
void RPBoxLytGauge::SetTime(int frame) {
    // Round up, so that the clock shows 0:00 only at the end
    if (frame != 0 && frame != 3600) {
        frame += 20;
    }

    u16 time = 0.05f * frame;
    u16 minute = static_cast<int>(time / 60.0f);
    int rest = time - minute * 60;
    u16 second10 = static_cast<int>(rest / 10.0f);
    u16 second = rest - second10 * 10;

    if (minute != mMinute) {
        SetDigit(cAnm_Minute, cPane_Minute, minute);
    }

    if (second10 != mSecond10) {
        SetDigit(cAnm_Second10, cPane_Second10, second10);
    }

    if (second != mSecond) {
        SetDigit(cAnm_Second, cPane_Second, second);
    }

    mMinute = minute;
    mSecond10 = second10;
    mSecond = second;
}

/**
 * @brief Sets the names, the faces and the colors of the boxers
 *
 * @param rArg Command with the icons, the names and playMode
 */
void RPBoxLytGauge::SetNames(const RPBoxLayoutArg& rArg) {
    mpIcon0 = rArg.icon0;
    mpIcon1 = rArg.icon1;

    if (rArg.playMode == RPBoxLayoutArg::EPlay_Single) {
        StopAnmAt(cAnm_PlayerCpu, cPane_Frame, 0);
    } else {
        StopAnmAt(cAnm_Player2P, cPane_Frame, 0);
    }

    for (u8 i = 0; i < cTextBoxNum; i++) {
        mppTextBoxes[i]->setText(rArg.names[i]);
    }
}

/**
 * @brief Turns the lamps of all rounds off
 */
inline void RPBoxLytGauge::ClearRounds() {
    for (u8 i = 0; i < cRoundNum; i++) {
        PlayAnmForce(cAnm_RoundOff0 + i, cPane_Round0 + i);
    }
}

/**
 * @brief Lights the lamp of a round, and turns the others off
 *
 * @param round Round from 0, or cRoundNum for none
 */
void RPBoxLytGauge::SetRound(int round) {
    mRound = round;

    ClearRounds();

    if (round >= 0 && round < cRoundNum) {
        PlayAnmForce(cAnm_RoundOn0 + round, cPane_Round0 + round);
    }
}

/**
 * @brief Moves the layout in from the bottom of the screen, or out again
 *
 * SetTime has to come first. After Reset the clock has no digits, and
 * DIGIT_FRAMES would be read past its end.
 */
void RPBoxLytGauge::SetVisible(BOOL visible) {
    // Bind the animations of the lamps and the digits again
    SetRound(mRound);

    SetDigit(cAnm_Minute, cPane_Minute, mMinute);
    SetDigit(cAnm_Second10, cPane_Second10, mSecond10);
    SetDigit(cAnm_Second, cPane_Second, mSecond);

    if (visible) {
        mppPanes[cPane_Gauge]->SetVisible(true);
        PlayAnm(cAnm_In, cPane_Gauge);
        SetRound(mRound);
        mIsVisible = true;
    } else {
        PlayAnm(cAnm_Out, cPane_Gauge);
        mOutTimer = mLength;
    }
}

void RPBoxLytGauge::Exit() {}

/**
 * @brief Updates the layout, and hides it when it has moved out
 */
void RPBoxLytGauge::Calc() {
    if (!mIsVisible) {
        return;
    }

    mFrameStep = RPBoxLayoutManager::GetInstance()->GetFrameStep();

    if (mOutTimer > 0) {
        mOutTimer--;

        if (mOutTimer == 0) {
            mIsVisible = false;
        }
    }

    mpLayout->calc();
}

inline void RPBoxLytGauge::DrawIcon(RPSysKokeshiIcon* pIcon, int pane) {
    if (pIcon != NULL && mIsVisible) {
        RPSysLayout::drawKokeshiIcon(RPSportsLytBwgGlfScorecardGetScreen(),
                                     mppPanes[pane], pIcon);
    }
}

/**
 * @brief Draws the layout and the faces of the boxers
 */
void RPBoxLytGauge::Draw() {
    if (!mIsVisible) {
        return;
    }

    mpLayout->draw();
    DrawIcon(mpIcon0, cPane_Player0);
    DrawIcon(mpIcon1, cPane_Player1);
}

/**
 * @brief Hides the layout, and forgets the boxers, the round and the time
 */
void RPBoxLytGauge::Reset() {
    mppPanes[cPane_Gauge]->SetVisible(false);
    mpIcon0 = NULL;
    mpIcon1 = NULL;
    mOutTimer = 0;

    SetRound(cRoundNum);

    InitAnmFrame(cAnm_Minute, cPane_Minute, DIGIT_FRAMES[0]);
    InitAnmFrame(cAnm_Second10, cPane_Second10, DIGIT_FRAMES[0]);
    InitAnmFrame(cAnm_Second, cPane_Second, DIGIT_FRAMES[0]);

    mIsVisible = false;
    // No digit, so that SetTime sets all of them
    mMinute = mSecond10 = mSecond = cDigitNum;
}

/**
 * @brief Loads the layout and its animations, and finds the panes
 *
 * @param pName Name of the layout file
 */
void RPBoxLytGauge::LoadResource(const char* pName) {
    mpLayout = RPSysLayout::create(
        NULL, RPBoxLayoutManager::GetInstance()->GetAccessor(), pName);

    for (u16 i = 0; i < cAnmNum; i++) {
        mppAnms[i] = mpLayout->createAnmObj(
            NULL, RPBoxLayoutManager::GetInstance()->GetAccessor(),
            ANM_NAMES[i]);
    }

    for (u16 i = 0; i < cPaneNum; i++) {
        mppPanes[i] = mpLayout->findPane(PANE_NAMES[i]);
    }

    for (u16 i = 0; i < cTextBoxNum; i++) {
        mppTextBoxes[i] = mpLayout->findTextBox(TEXT_BOX_NAMES[i]);
    }
}

/**
 * @brief Creates the tables that LoadResource fills
 */
void RPBoxLytGauge::Create() {
    mppAnms = new RPSysLytAnmObj*[cAnmNum];
    mppPanes = new nw4r::lyt::Pane*[cPaneNum];
    mppTextBoxes = new RPSysLytTextBox*[cTextBoxNum];
}
