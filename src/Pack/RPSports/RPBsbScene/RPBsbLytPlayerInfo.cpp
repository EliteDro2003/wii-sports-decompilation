#include <Pack/RPSports/RPBsbScene/RPBsbLytPlayerInfo.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBatter.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

#include <egg/core/eggController.h>

static const char* ARC_NAME = "baseball.arc";
static const char* LYT_NAME = "pIBbl_00.brlyt";
static const char* ANM_IN = "pIBbl_00_in_00.brlan";
static const char* ANM_OUT = "pIBbl_00_out_00.brlan";
static const char* ANM_LED_ON = "pIBbl_00_onLED_00.brlan";
static const char* ANM_LED_OFF = "pIBbl_00_offLED_00.brlan";
static const char* ANM_FIRST_BAT = "pIBbl_00_pIFirstBat_00.brlan";
static const char* ANM_BAT = "pIBbl_00_pIBat_00.brlan";

static wchar_t sTextBuffer[8];

enum {
    EAnm_In,
    EAnm_Out,
    EAnm_LedOn,
    EAnm_LedOff,
    EAnm_FirstBat,
    EAnm_Bat,
    EAnm_Max
};

enum {
    EPane_Root,
    EPane_Base,
    EPane_FirstBat,
    EPane_Score, //!< Parent of the three results
    EPane_Led, //!< Parent of the four LEDs
    EPane_Led1,
    EPane_Led2,
    EPane_Led3,
    EPane_Led4,
    EPane_BattingNo0,
    EPane_BattingNo1,
    EPane_Name,
    EPane_Score0, //!< Result of the oldest time at bat
    EPane_Score1,
    EPane_Score2,
    EPane_Max
};

//! Results of a time at bat, in the order of RPBsbBatter::EHistory
static const int MESSAGE_HISTORY = 0x56C2;

RPBsbLytPlayerInfo::RPBsbLytPlayerInfo()
    : mTimer(0.0f), mStep(0), mPlayer(0), mIsCpu(false), mIsFirstBat(true) {}

RPBsbLytPlayerInfo::~RPBsbLytPlayerInfo() {}

/**
 * @brief Creates the tables
 */
void RPBsbLytPlayerInfo::OnConfigure() {
    InitTables(EAnm_Max, EPane_Max);
}

/**
 * @brief Loads the layout and the animations
 */
void RPBsbLytPlayerInfo::OnLoadResource() {
    Load(ARC_NAME, LYT_NAME);

    CreateAnm(EAnm_In, ANM_IN, -1);
    CreateAnm(EAnm_Out, ANM_OUT, -1);
    CreateAnm(EAnm_LedOn, ANM_LED_ON, -1);
    CreateAnm(EAnm_LedOff, ANM_LED_OFF, -1);
    CreateAnm(EAnm_FirstBat, ANM_FIRST_BAT, -1);
    CreateAnm(EAnm_Bat, ANM_BAT, -1);

    FindPanes();
}

/**
 * @brief Goes back to the start
 */
void RPBsbLytPlayerInfo::OnReset() {
    mStep = EStep_In;
    mpLayout->unbindAllAnmObj();
    RPUtlLyt::OnCalculate();
}

/**
 * @brief Closes the layout after its time and updates it
 * @details An object that Remove took out of the list is not updated any more.
 * So the steps after EStep_Show are not reached, and the layout disappears at
 * once. The animation ANM_OUT is not used.
 */
BOOL RPBsbLytPlayerInfo::OnCalculate() {
    CalcLed();

    switch (mStep) {
    case EStep_In: {
        if (GetAnm(EAnm_In)->mpAnmObj->isFinished()) {
            mStep++;
        }
        break;
    }

    case EStep_Show: {
        if (mTimer < 0.0f) {
            Remove();
            mStep++;
        }
        break;
    }

    case EStep_Out: {
        if (GetAnm(EAnm_Out)->mpAnmObj->isFinished()) {
            Remove();
            mStep++;
        }
        break;
    }

    case EStep_End: {
        break;
    }
    }

    mTimer -= 1.0f;
    return RPUtlLyt::OnCalculate();
}

/**
 * @brief Draws the layout
 */
BOOL RPBsbLytPlayerInfo::OnUserDraw() {
    return RPUtlLyt::OnUserDraw();
}

/**
 * @brief Takes the layout out of the list
 */
void RPBsbLytPlayerInfo::OnExit() {
    Remove();
}

/**
 * @brief Shows a batter
 *
 * @param pBatter Batter
 * @param time Frames until the layout closes, with the animation at the start
 */
void RPBsbLytPlayerInfo::Show(RPBsbBatter* pBatter, f32 time) {
    OnReset();

    mTimer = time;
    mStep = EStep_In;
    SetBatter(pBatter);

    mpLayout->unbindAllAnmObj();
    GetAnm(EAnm_In)->Bind(GetPane(EPane_Root));

    // The window is smaller when there are no results
    if (mIsFirstBat) {
        GetAnm(EAnm_FirstBat)->Bind(GetPane(EPane_Base));
        GetAnm(EAnm_FirstBat)->Bind(GetPane(EPane_FirstBat));
        GetAnm(EAnm_FirstBat)->Bind(GetPane(EPane_Score));
        GetAnm(EAnm_FirstBat)->Play();
    } else {
        GetAnm(EAnm_Bat)->Bind(GetPane(EPane_Base));
        GetAnm(EAnm_Bat)->Bind(GetPane(EPane_FirstBat));
        GetAnm(EAnm_Bat)->Bind(GetPane(EPane_Score));
        GetAnm(EAnm_Bat)->Play();
    }

    GetAnm(EAnm_In)->Play();

    if (!IsRegistered()) {
        Insert(0x4000, NULL);
    }
}

/**
 * @brief Sets the texts and the color for a batter
 */
void RPBsbLytPlayerInfo::SetBatter(RPBsbBatter* pBatter) {
    RPSysMessage* pMessage = RPSportsBaseScene::GetInstance()->GetMessage();

    RPSysStringUtility::GetStringHalfSizeNumber(
        pBatter->mBattingNo, sTextBuffer, ARRAY_SIZE(sTextBuffer));
    static_cast<RPSysLytTextBox*>(GetPane(EPane_BattingNo0))
        ->setText(sTextBuffer);
    static_cast<RPSysLytTextBox*>(GetPane(EPane_BattingNo1))
        ->setText(sTextBuffer);

    RPSysLytTextBox* pNameBox =
        static_cast<RPSysLytTextBox*>(GetPane(EPane_Name));
    pNameBox->setText(pBatter->GetName());

    mIsFirstBat = true;

    for (int i = 0; i < RPBsbBatter::HISTORY_MAX; i++) {
        int result = pBatter->GetHistory(i);
        RPSysLytTextBox* pTextBox =
            static_cast<RPSysLytTextBox*>(GetPane(EPane_Score0 + i));

        if (result < 0) {
            pTextBox->setText(L"");
        } else {
            pTextBox->setMessage(pMessage, MESSAGE_HISTORY, result);
            mIsFirstBat = false;
        }
    }

    mPlayer = pBatter->mTeam;

    if (pBatter->mIsCpuTeam) {
        mIsCpu = true;
        mpLayout->findPicture("P_playerColor_00")->applyCpuColor();
    } else {
        mIsCpu = false;
        mpLayout->findPicture("P_playerColor_00")->applyPlayerColor(mPlayer);
    }
}

/**
 * @brief Lights the LED of the remote that the batter uses
 * @details A batter of the CPU team has no LEDs.
 */
void RPBsbLytPlayerInfo::CalcLed() {
    if (mIsCpu) {
        GetPane(EPane_Led)->SetVisible(false);
        return;
    }

    GetPane(EPane_Led)->SetVisible(true);

    s32 chan = RPSportsPlayerMgr::GetInstance()->GetChannel(mPlayer);
    s32 led = EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                  ->getNthController(chan)
                  ->getChannelID();

    for (int i = 0; i < 4; i++) {
        GetAnm(EAnm_LedOn)->Unbind(GetPane(EPane_Led1 + i));
        GetAnm(EAnm_LedOff)->Unbind(GetPane(EPane_Led1 + i));
    }

    for (int i = 0; i < 4; i++) {
        if (i == led) {
            GetAnm(EAnm_LedOn)->Bind(GetPane(EPane_Led1 + i));
        } else {
            GetAnm(EAnm_LedOff)->Bind(GetPane(EPane_Led1 + i));
        }
    }
}

/**
 * @brief Finds the panes and the text boxes
 */
void RPBsbLytPlayerInfo::FindPanes() {
    SetPane(EPane_Root, mpLayout->findPane("N_pI_00"));
    SetPane(EPane_Base, mpLayout->findPane("W_base_00"));
    SetPane(EPane_FirstBat, mpLayout->findPane("N_firstBat_00"));
    SetPane(EPane_Score, mpLayout->findPane("N_score_00"));
    SetPane(EPane_Led, mpLayout->findPane("N_LED_00"));
    SetPane(EPane_Led1, mpLayout->findPane("P_P1LED_00"));
    SetPane(EPane_Led2, mpLayout->findPane("P_P2LED_00"));
    SetPane(EPane_Led3, mpLayout->findPane("P_P3LED_00"));
    SetPane(EPane_Led4, mpLayout->findPane("P_P4LED_00"));
    SetPane(EPane_BattingNo0, mpLayout->findTextBox("T_nBatting_00"));
    SetPane(EPane_BattingNo1, mpLayout->findTextBox("T_nBatting_01"));
    SetPane(EPane_Name, mpLayout->findTextBox("T_pName_00"));
    SetPane(EPane_Score0, mpLayout->findTextBox("T_score_00"));
    SetPane(EPane_Score1, mpLayout->findTextBox("T_score_01"));
    SetPane(EPane_Score2, mpLayout->findTextBox("T_score_02"));
}
