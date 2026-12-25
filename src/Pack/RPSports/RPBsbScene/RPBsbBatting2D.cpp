#include <Pack/RPSports/RPBsbScene/RPBsbBatting2D.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBsbScene/RPBsbGameText2D.h>

static const char* ARC_NAME = "baseball.arc";
static const char* LYT_NAME = "bblBatting_00.brlyt";
static const char* ANM_COUNT_DOWN = "bblBatting_00_countDown_00.brlan";
static const char* ANM_HIT = "bblBatting_00_hit_00.brlan";
static const char* ANM_INOUT_HIT = "bblBatting_00_inoutHit_00.brlan";
static const char* ANM_INOUT_COMBO = "bblBatting_00_inoutCombo_00.brlan";
static const char* ANM_COMBO = "bblBatting_00_Combo_00.brlan";

// Not used, but the original keeps the strings
static const char* PANE_NAMES[] = {
    "P_3ballOn_00",
    "P_3ballOn_01",
    "P_3ballOn_02",
    "P_3ballHit_00",
    "P_3ballHit_01",
    "P_3ballHit_02",
    "P_10ballOn_00",
    "P_10ballOn_01",
    "P_10ballOn_02",
    "P_10ballOn_03",
    "P_10ballOn_04",
    "P_10ballOn_05",
    "P_10ballOn_06",
    "P_10ballOn_07",
    "P_10ballOn_08",
    "P_10ballOn_09",
    "P_10ballHit_00",
    "P_10ballHit_01",
    "P_10ballHit_02",
    "P_10ballHit_03",
    "P_10ballHit_04",
    "P_10ballHit_05",
    "P_10ballHit_06",
    "P_10ballHit_07",
    "P_10ballHit_08",
    "P_10ballHit_09",
    "N_3ballWindow_00",
    "N_10ballWindow_00",
};

enum {
    EAnm_CountDown,
    EAnm_Hit,
    EAnm_InOutHit,
    EAnm_InOutCombo,
    EAnm_Combo,
    EAnm_Max
};

enum {
    EPane_Rest, //!< Number of balls that are left
    EPane_1,    //!< Not used
    EPane_Hit,  //!< Number of hits
    EPane_3,    //!< Not used
    EPane_HitRoot,
    EPane_ComboMark,
    EPane_HitCount,
    EPane_HitCount0,
    EPane_HitCount1,
    EPane_Max
};

RPBsbBatting2D::RPBsbBatting2D()
    : mpBallNumAnm(NULL), mpHitNumAnm(NULL), mpComboAnm(NULL), unk38(0.0f) {}

RPBsbBatting2D::~RPBsbBatting2D() {}

/**
 * @brief Creates the tables and the helpers
 */
void RPBsbBatting2D::OnConfigure() {
    InitTables(EAnm_Max, EPane_Max);

    mpBallNumAnm = new NumAnm();
    mpHitNumAnm = new NumAnm();
    mpComboAnm = new ComboAnm();
}

/**
 * @brief Loads the layout and connects its parts
 */
void RPBsbBatting2D::OnLoadResource() {
    Load(ARC_NAME, LYT_NAME);

    CreateAnm(EAnm_CountDown, ANM_COUNT_DOWN, -1)->Bind("T_rest_01");
    CreateAnm(EAnm_Hit, ANM_HIT, -1)->Bind("T_hit_01");
    CreateAnm(EAnm_InOutHit, ANM_INOUT_HIT, -1)->Bind("N_hit_00");
    CreateAnm(EAnm_InOutCombo, ANM_INOUT_COMBO, -1);
    CreateAnm(EAnm_Combo, ANM_COMBO, -1);

    FindPanes();

    mpComboAnm->mpAnmIn = GetAnm(EAnm_InOutCombo);
    mpComboAnm->mpAnmLoop = GetAnm(EAnm_Combo);
    mpComboAnm->mpPaneMark = GetPane(EPane_ComboMark);
    mpComboAnm->mpPaneCount = GetPane(EPane_HitCount);

    mpBallNumAnm->mpAnm = GetAnm(EAnm_CountDown);
    mpBallNumAnm->mpPane = GetPane(EPane_Rest);
    mpBallNumAnm->mpLyt = this;
    mpBallNumAnm->mType = ENum_Ball;

    mpHitNumAnm->mpAnm = GetAnm(EAnm_Hit);
    mpHitNumAnm->mpPane = GetPane(EPane_Hit);
    mpHitNumAnm->mpLyt = this;
    mpHitNumAnm->mType = ENum_Hit;
}

/**
 * @brief Resets the animations and sets the fixed texts
 */
void RPBsbBatting2D::OnReset() {
    GetAnm(EAnm_CountDown)->mpAnmObj->reset();
    GetAnm(EAnm_Hit)->mpAnmObj->reset();
    GetAnm(EAnm_InOutHit)->mpAnmObj->reset();

    RPSysMessage* pMessage = RPBsbGameText2D::GetInstance()->GetMessage();
    mpLayout->findTextBox("T_rest_00")->setMessage(pMessage, 0x5848, 0);
    mpLayout->findTextBox("T_hit_00")->setMessage(pMessage, 0x5852, 0);
    mpLayout->findTextBox("T_hitM_01")->setMessage(pMessage, 0x5854, 0);
    mpLayout->findTextBox("T_hitM_00")->setMessage(pMessage, 0x5854, 0);

    RPUtlLyt::OnCalculate();
}

/**
 * @brief Updates the layout
 */
BOOL RPBsbBatting2D::OnCalculate() {
    return RPUtlLyt::OnCalculate();
}

/**
 * @brief Takes the layout off the screen
 */
void RPBsbBatting2D::OnExit() {
    Remove();
}

void RPBsbBatting2D::StartIn() {
    mpLayout->startDynAnmIn(0);
}

void RPBsbBatting2D::StartOut() {
    mpLayout->startDynAnmOut(0);
}

/**
 * @brief Changes the number of balls that are left, with an animation
 */
void RPBsbBatting2D::PlayBallNum(int num) {
    mpBallNumAnm->Start(num);
}

/**
 * @brief Changes the number of hits, with an animation
 */
void RPBsbBatting2D::PlayHitNum(int num) {
    mpHitNumAnm->Start(num);
}

/**
 * @brief Starts a new series of hits
 * @details Called at the first hit. PlayCombo follows from the second one on.
 */
void RPBsbBatting2D::StartComboIn() {
    GetAnm(EAnm_InOutHit)->Play();
    GetAnm(EAnm_Combo)->Unbind(GetPane(EPane_ComboMark));
    GetAnm(EAnm_InOutCombo)->Unbind(GetPane(EPane_ComboMark));
    GetAnm(EAnm_InOutCombo)->Unbind(GetPane(EPane_HitCount));
}

/**
 * @brief Ends the series of hits after a miss or the last ball
 */
void RPBsbBatting2D::StartComboOut() {
    GetAnm(EAnm_InOutHit)->PlayReverse();
}

/**
 * @brief Changes the number of hits in a row, with an animation
 */
void RPBsbBatting2D::PlayCombo(int num) {
    mpComboAnm->Start();

    wchar_t text[32];
    RPSysStringUtility::GetStringHalfSizeNumber(num, text, ARRAY_SIZE(text));
    static_cast<RPSysLytTextBox*>(GetPane(EPane_HitCount0))->setText(text);
    static_cast<RPSysLytTextBox*>(GetPane(EPane_HitCount1))->setText(text);
}

void RPBsbBatting2D::SetBallNum(int num) {
    // The result is not used
    RPBsbGameText2D::GetInstance()->GetMessage();

    wchar_t text[32];
    RPSysStringUtility::GetStringFullSizeNumber(num, text, ARRAY_SIZE(text));
    static_cast<RPSysLytTextBox*>(GetPane(EPane_Rest))->setText(text);
}

void RPBsbBatting2D::SetHitNum(int num) {
    // The result is not used
    RPBsbGameText2D::GetInstance()->GetMessage();

    wchar_t text[32];
    RPSysStringUtility::GetStringFullSizeNumber(num, text, ARRAY_SIZE(text));
    static_cast<RPSysLytTextBox*>(GetPane(EPane_Hit))->setText(text);
}

/**
 * @brief Finds the panes in the layout
 */
void RPBsbBatting2D::FindPanes() {
    SetPane(EPane_Rest, mpLayout->findTextBox("T_rest_01"));
    SetPane(EPane_Hit, mpLayout->findTextBox("T_hit_01"));
    SetPane(EPane_HitRoot, mpLayout->findPane("N_hit_00"));
    SetPane(EPane_ComboMark, mpLayout->findPane("N_comboMark_00"));
    SetPane(EPane_HitCount, mpLayout->findPane("N_hitCount_00"));
    SetPane(EPane_HitCount0, mpLayout->findTextBox("T_hitCount_00"));
    SetPane(EPane_HitCount1, mpLayout->findTextBox("T_hitCount_01"));
}

RPBsbBatting2D::NumAnm::~NumAnm() {}

/**
 * @brief Runs the current step, once per frame
 */
BOOL RPBsbBatting2D::NumAnm::OnCalculate() {
    switch (mStep) {
    case EStep_Start: {
        mpAnm->Play();
        mTimer = 0.0f;
        mStep++;
        break;
    }

    case EStep_Change: {
        if (mTimer >= 10.0f) {
            mpLyt->SetNum(mType, mNum);
            Remove();
            mStep++;
        }
        break;
    }

    case EStep_End: {
        break;
    }
    }

    mTimer += 1.0f;
    return FALSE;
}

RPBsbBatting2D::ComboAnm::~ComboAnm() {}

/**
 * @brief Runs the current step, once per frame
 */
BOOL RPBsbBatting2D::ComboAnm::OnCalculate() {
    switch (mStep) {
    case EStep_Start: {
        mpAnmLoop->Unbind(mpPaneMark);
        mpAnmIn->Unbind(mpPaneMark);
        mpAnmIn->Unbind(mpPaneCount);
        mpAnmIn->Bind(mpPaneMark);
        mpAnmIn->Bind(mpPaneCount);
        mpAnmIn->Play();
        mStep++;
        break;
    }

    case EStep_In: {
        if (mpAnmIn->mpAnmObj->isFinished()) {
            mpAnmIn->Unbind(mpPaneMark);
            mpAnmLoop->Bind(mpPaneMark);
            mpAnmLoop->PlayLoop();
            Remove();
            mStep++;
        }
        break;
    }

    case EStep_End: {
        break;
    }
    }

    return FALSE;
}
