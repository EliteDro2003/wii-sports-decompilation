#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLayoutManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLytExplain.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLytFTest.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLytGauge.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLytJudge.h>
#include <Pack/RPSystem.h>

/**
 * @brief Layout files
 */
enum {
    ELytFile_Msg, //!< Not loaded by RPBoxLayoutManager
    ELytFile_Gauge,
    ELytFile_Judge,
    ELytFile_FTest,
    ELytFile_Explain,

    ELytFile_Max
};

static const char* LYT_NAMES[ELytFile_Max] = {
    "boxMsg_00.brlyt", "boxGauge_00.brlyt", "boxJudge_00.brlyt",
    "boxFTest_00.brlyt", "boxEx_00.brlyt"};

RPBoxLayoutManager* RPBoxLayoutManager::spInstance = NULL;

/**
 * @brief Opens or closes a page of the explanation
 */
void RPBoxLayoutManager::SendExplain(const RPBoxLayoutArg& rArg) {
    // 0 to 5 for the right main hand, 6 to 11 for the left one
    int page;
    BOOL isOpen = FALSE;

    // Find the page
    switch (rArg.command) {
    case RPBoxLayoutArg::EExplainCommand_OpenRight + 0:
    case RPBoxLayoutArg::EExplainCommand_CloseRight + 0: {
        page = 0;
        break;
    }

    case RPBoxLayoutArg::EExplainCommand_OpenRight + 1:
    case RPBoxLayoutArg::EExplainCommand_CloseRight + 1: {
        page = 1;
        break;
    }

    case RPBoxLayoutArg::EExplainCommand_OpenRight + 2:
    case RPBoxLayoutArg::EExplainCommand_CloseRight + 2: {
        page = 2;
        break;
    }

    case RPBoxLayoutArg::EExplainCommand_OpenRight + 3:
    case RPBoxLayoutArg::EExplainCommand_CloseRight + 3: {
        page = 3;
        break;
    }

    case RPBoxLayoutArg::EExplainCommand_OpenRight + 4:
    case RPBoxLayoutArg::EExplainCommand_CloseRight + 4: {
        page = 4;
        break;
    }

    case RPBoxLayoutArg::EExplainCommand_OpenRight + 5:
    case RPBoxLayoutArg::EExplainCommand_CloseRight + 5: {
        page = 5;
        break;
    }

    case RPBoxLayoutArg::EExplainCommand_OpenLeft + 0:
    case RPBoxLayoutArg::EExplainCommand_CloseLeft + 0: {
        page = 6;
        break;
    }

    case RPBoxLayoutArg::EExplainCommand_OpenLeft + 1:
    case RPBoxLayoutArg::EExplainCommand_CloseLeft + 1: {
        page = 7;
        break;
    }

    case RPBoxLayoutArg::EExplainCommand_OpenLeft + 2:
    case RPBoxLayoutArg::EExplainCommand_CloseLeft + 2: {
        page = 8;
        break;
    }

    case RPBoxLayoutArg::EExplainCommand_OpenLeft + 3:
    case RPBoxLayoutArg::EExplainCommand_CloseLeft + 3: {
        page = 9;
        break;
    }

    case RPBoxLayoutArg::EExplainCommand_OpenLeft + 4:
    case RPBoxLayoutArg::EExplainCommand_CloseLeft + 4: {
        page = 10;
        break;
    }

    case RPBoxLayoutArg::EExplainCommand_OpenLeft + 5:
    case RPBoxLayoutArg::EExplainCommand_CloseLeft + 5: {
        page = 11;
        break;
    }
    }

    // Tell the open commands from the close commands
    switch (rArg.command) {
    case RPBoxLayoutArg::EExplainCommand_OpenRight + 0:
    case RPBoxLayoutArg::EExplainCommand_OpenRight + 1:
    case RPBoxLayoutArg::EExplainCommand_OpenRight + 2:
    case RPBoxLayoutArg::EExplainCommand_OpenRight + 3:
    case RPBoxLayoutArg::EExplainCommand_OpenRight + 4:
    case RPBoxLayoutArg::EExplainCommand_OpenRight + 5:
    case RPBoxLayoutArg::EExplainCommand_OpenLeft + 0:
    case RPBoxLayoutArg::EExplainCommand_OpenLeft + 1:
    case RPBoxLayoutArg::EExplainCommand_OpenLeft + 2:
    case RPBoxLayoutArg::EExplainCommand_OpenLeft + 3:
    case RPBoxLayoutArg::EExplainCommand_OpenLeft + 4:
    case RPBoxLayoutArg::EExplainCommand_OpenLeft + 5:
        isOpen = TRUE;
        break;

    case RPBoxLayoutArg::EExplainCommand_CloseRight + 0:
    case RPBoxLayoutArg::EExplainCommand_CloseRight + 1:
    case RPBoxLayoutArg::EExplainCommand_CloseRight + 2:
    case RPBoxLayoutArg::EExplainCommand_CloseRight + 3:
    case RPBoxLayoutArg::EExplainCommand_CloseRight + 4:
    case RPBoxLayoutArg::EExplainCommand_CloseRight + 5:
    case RPBoxLayoutArg::EExplainCommand_CloseLeft + 0:
    case RPBoxLayoutArg::EExplainCommand_CloseLeft + 1:
    case RPBoxLayoutArg::EExplainCommand_CloseLeft + 2:
    case RPBoxLayoutArg::EExplainCommand_CloseLeft + 3:
    case RPBoxLayoutArg::EExplainCommand_CloseLeft + 4:
    case RPBoxLayoutArg::EExplainCommand_CloseLeft + 5:
        isOpen = FALSE;
        break;
    }

    if (isOpen) {
        mpExplain->Open(page, isOpen, rArg.frame, rArg.playMode);
    } else {
        mpExplain->Close(page, isOpen);
    }
}

/**
 * @brief Carries out a command for the training score
 */
void RPBoxLayoutManager::SendFTest(const RPBoxLayoutArg& rArg) {
    switch (rArg.command) {
    case RPBoxLayoutArg::EFTestCommand_OpenMitt: {
        mpFTest->Open(RPBoxLytFTest::cKind_Mitt);
        break;
    }

    case RPBoxLayoutArg::EFTestCommand_CloseMitt: {
        mpFTest->Close(RPBoxLytFTest::cKind_Mitt);
        break;
    }

    case RPBoxLayoutArg::EFTestCommand_OpenBall: {
        mpFTest->Open(RPBoxLytFTest::cKind_Ball);
        break;
    }

    case RPBoxLayoutArg::EFTestCommand_CloseBall: {
        mpFTest->Close(RPBoxLytFTest::cKind_Ball);
        break;
    }

    case RPBoxLayoutArg::EFTestCommand_OpenSandbag: {
        mpFTest->Open(RPBoxLytFTest::cKind_Sandbag);
        break;
    }

    case RPBoxLayoutArg::EFTestCommand_CloseSandbag: {
        mpFTest->Close(RPBoxLytFTest::cKind_Sandbag);
        break;
    }

    case RPBoxLayoutArg::EFTestCommand_SetTimeRatio: {
        f32 ratio = rArg.timeRatio;
        mpFTest->SetTimeRatio(ratio);
        break;
    }

    case RPBoxLayoutArg::EFTestCommand_SetScore: {
        mpFTest->SetScore(rArg.score,
                          rArg.scoreKind == RPBoxLayoutArg::EScore_Lost);
        break;
    }
    }
}

/**
 * @brief Carries out a command for the points at the end of a match
 */
void RPBoxLayoutManager::SendJudge(const RPBoxLayoutArg& rArg) {
    switch (rArg.command) {
    case RPBoxLayoutArg::EJudgeCommand_Start: {
        mpJudge->Start();
        break;
    }

    case RPBoxLayoutArg::EJudgeCommand_SetResult: {
        mpJudge->SetResult(rArg);
        break;
    }

    case RPBoxLayoutArg::EJudgeCommand_End: {
        mpJudge->End();
        break;
    }

    case RPBoxLayoutArg::EJudgeCommand_Lamp00: {
        mpJudge->SetLamp(3, 3);
        break;
    }

    case RPBoxLayoutArg::EJudgeCommand_Lamp01: {
        mpJudge->SetLamp(4, 4);
        break;
    }

    case RPBoxLayoutArg::EJudgeCommand_Lamp02: {
        mpJudge->SetLamp(5, 5);
        break;
    }

    case RPBoxLayoutArg::EJudgeCommand_Lamp10: {
        mpJudge->SetLamp(6, 6);
        break;
    }

    case RPBoxLayoutArg::EJudgeCommand_Lamp11: {
        mpJudge->SetLamp(7, 7);
        break;
    }

    case RPBoxLayoutArg::EJudgeCommand_Lamp12: {
        mpJudge->SetLamp(8, 8);
        break;
    }

    case RPBoxLayoutArg::EJudgeCommand_Point0: {
        mpJudge->SetNumber(1, 2);
        break;
    }

    case RPBoxLayoutArg::EJudgeCommand_Point1: {
        mpJudge->SetNumber(2, 1);
        break;
    }
    }
}

int RPBoxLayoutManager::GetJudgeState() const {
    return mpJudge->GetState();
}

bool RPBoxLayoutManager::IsExplainActive() const {
    return mpExplain->IsActive();
}

void RPBoxLayoutManager::SetFTestTimeRatio(f32 ratio) {
    mpFTest->SetTimeRatio(ratio);
}

void RPBoxLayoutManager::SetGaugeTime(int frame) {
    mpGauge->SetTime(frame);
}

/**
 * @brief Hands a command to one of the layouts, and keeps it as the last one
 */
void RPBoxLayoutManager::Send(RPBoxLayoutArg arg) {
    mArg = arg;

    switch (arg.layout) {
    case RPBoxLayoutArg::ELayout_Gauge: {
        switch (arg.command) {
        case RPBoxLayoutArg::EGaugeCommand_Show: {
            mpGauge->SetVisible(TRUE);
            break;
        }

        case RPBoxLayoutArg::EGaugeCommand_SetRound: {
            mpGauge->SetRound(arg.round);
            break;
        }

        case RPBoxLayoutArg::EGaugeCommand_SetNames: {
            mpGauge->SetNames(arg);
            break;
        }

        case RPBoxLayoutArg::EGaugeCommand_Hide: {
            mpGauge->SetVisible(FALSE);
            break;
        }
        }
        break;
    }

    case RPBoxLayoutArg::ELayout_Judge: {
        SendJudge(arg);
        break;
    }

    case RPBoxLayoutArg::ELayout_FTest: {
        SendFTest(arg);
        break;
    }

    case RPBoxLayoutArg::ELayout_Explain: {
        SendExplain(arg);
        break;
    }
    }
}

/**
 * @brief Tells the layouts that the scene ends (none of them does anything)
 */
void RPBoxLayoutManager::Exit() {
    mpGauge->Exit();
    mpJudge->Exit();
    mpFTest->Exit();
    mpExplain->Exit();
}

/**
 * @brief Updates the layouts, once per frame
 */
void RPBoxLayoutManager::Calc() {
    mpGauge->Calc();
    mpJudge->Calc();
    mpFTest->Calc();
    mpExplain->Calc();
}

/**
 * @brief Draws the layouts, the training score on top
 */
void RPBoxLayoutManager::UserDraw() {
    mpJudge->Draw();
    mpExplain->Draw();
    mpGauge->Draw();
    mpFTest->Draw();
}

/**
 * @brief Hides all layouts
 */
void RPBoxLayoutManager::Reset() {
    mFrameStep = 1.0f;

    mpGauge->Reset();
    mpJudge->Reset();
    mpFTest->Reset();
    mpExplain->Reset();
}

/**
 * @brief Opens the files of the layouts and loads the layouts from them
 */
void RPBoxLayoutManager::LoadResource() {
    void* pFile = RPSysResourceManager::GetFileFromArchive(
        RPSysResourceManager::LoadGameLocalArchive(-1, NULL), "boxing.arc",
        NULL);

    mpAccessor = RPSysLytResAccessor::create(NULL);
    mpAccessor->mountArchive(pFile, NULL);

    void* pMessage =
        RPSysResourceManager::GetMessageResource("sports_message.bmg");
    mpMessage = new RPSysMessage(pMessage, NULL);

    mpGauge->LoadResource(LYT_NAMES[ELytFile_Gauge]);
    mpJudge->LoadResource(LYT_NAMES[ELytFile_Judge]);
    mpFTest->LoadResource(LYT_NAMES[ELytFile_FTest]);
    mpExplain->LoadResource(LYT_NAMES[ELytFile_Explain]);

    mFrameStep = 1.0f;
}

/**
 * @brief Creates the layouts, still without their files
 */
void RPBoxLayoutManager::Configure() {
    mpGauge = new RPBoxLytGauge();
    mpJudge = new RPBoxLytJudge();
    mpFTest = new RPBoxLytFTest();
    mpExplain = new RPBoxLytExplain();

    mpGauge->Create();
    mpJudge->Create();
    mpFTest->Create();
    mpExplain->Create();
}

RPBoxLayoutManager::~RPBoxLayoutManager() {}

void RPBoxLayoutManager::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

void RPBoxLayoutManager::CreateInstance() {
    spInstance = new RPBoxLayoutManager();
}
