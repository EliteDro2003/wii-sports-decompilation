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
    ELytFile_Msg,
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

void RPBoxLayoutManager::SendExplain(const RPBoxLayoutArg& rArg) {
    int kind;
    BOOL isOpen = FALSE;

    switch (rArg.command) {
    case 0:
    case 6: {
        kind = 0;
        break;
    }

    case 1:
    case 7: {
        kind = 1;
        break;
    }

    case 2:
    case 8: {
        kind = 2;
        break;
    }

    case 3:
    case 9: {
        kind = 3;
        break;
    }

    case 4:
    case 10: {
        kind = 4;
        break;
    }

    case 5:
    case 11: {
        kind = 5;
        break;
    }

    case 12:
    case 18: {
        kind = 6;
        break;
    }

    case 13:
    case 19: {
        kind = 7;
        break;
    }

    case 14:
    case 20: {
        kind = 8;
        break;
    }

    case 15:
    case 21: {
        kind = 9;
        break;
    }

    case 16:
    case 22: {
        kind = 10;
        break;
    }

    case 17:
    case 23: {
        kind = 11;
        break;
    }
    }

    switch (rArg.command) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
        isOpen = TRUE;
        break;

    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
        isOpen = FALSE;
        break;
    }

    if (isOpen) {
        mpExplain->Open(kind, isOpen, rArg.frame, rArg.unk44);
    } else {
        mpExplain->Close(kind, isOpen);
    }
}

void RPBoxLayoutManager::SendFTest(const RPBoxLayoutArg& rArg) {
    switch (rArg.command) {
    case 0: {
        mpFTest->Open(1);
        break;
    }

    case 1: {
        mpFTest->Close(1);
        break;
    }

    case 2: {
        mpFTest->Open(2);
        break;
    }

    case 3: {
        mpFTest->Close(2);
        break;
    }

    case 4: {
        mpFTest->Open(3);
        break;
    }

    case 5: {
        mpFTest->Close(3);
        break;
    }

    case 6: {
        f32 scale = rArg.scale;
        mpFTest->SetScale(scale);
        break;
    }

    case 7: {
        mpFTest->SetScore(rArg.score, rArg.unk2C == 1);
        break;
    }
    }
}

void RPBoxLayoutManager::SendJudge(const RPBoxLayoutArg& rArg) {
    switch (rArg.command) {
    case 0: {
        mpJudge->Start();
        break;
    }

    case 1: {
        mpJudge->SetResult(rArg);
        break;
    }

    case 2: {
        mpJudge->End();
        break;
    }

    case 3: {
        mpJudge->Play(3, 3);
        break;
    }

    case 4: {
        mpJudge->Play(4, 4);
        break;
    }

    case 5: {
        mpJudge->Play(5, 5);
        break;
    }

    case 6: {
        mpJudge->Play(6, 6);
        break;
    }

    case 7: {
        mpJudge->Play(7, 7);
        break;
    }

    case 8: {
        mpJudge->Play(8, 8);
        break;
    }

    case 9: {
        mpJudge->SetNumber(1, 2);
        break;
    }

    case 10: {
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

void RPBoxLayoutManager::SetFTestScale(f32 scale) {
    mpFTest->SetScale(scale);
}

void RPBoxLayoutManager::SetGaugeTime(int frame) {
    mpGauge->SetTime(frame);
}

void RPBoxLayoutManager::Send(RPBoxLayoutArg arg) {
    mArg = arg;

    switch (arg.layout) {
    case RPBoxLayoutArg::ELayout_Gauge: {
        switch (arg.command) {
        case 0: {
            mpGauge->SetVisible(TRUE);
            break;
        }

        case 1: {
            mpGauge->SetRound(arg.round);
            break;
        }

        case 2: {
            mpGauge->SetNames(arg);
            break;
        }

        case 3: {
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

void RPBoxLayoutManager::Exit() {
    mpGauge->Exit();
    mpJudge->Exit();
    mpFTest->Exit();
    mpExplain->Exit();
}

void RPBoxLayoutManager::Calc() {
    mpGauge->Calc();
    mpJudge->Calc();
    mpFTest->Calc();
    mpExplain->Calc();
}

void RPBoxLayoutManager::UserDraw() {
    mpJudge->UserDraw();
    mpExplain->UserDraw();
    mpGauge->UserDraw();
    mpFTest->UserDraw();
}

void RPBoxLayoutManager::Reset() {
    unk6C = 1.0f;

    mpGauge->Reset();
    mpJudge->Reset();
    mpFTest->Reset();
    mpExplain->Reset();
}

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

    unk6C = 1.0f;
}

void RPBoxLayoutManager::Configure() {
    mpGauge = new RPBoxLytGauge();
    mpJudge = new RPBoxLytJudge();
    mpFTest = new RPBoxLytFTest();
    mpExplain = new RPBoxLytExplain();

    mpGauge->Configure();
    mpJudge->Configure();
    mpFTest->Configure();
    mpExplain->Configure();
}

RPBoxLayoutManager::~RPBoxLayoutManager() {}

void RPBoxLayoutManager::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

void RPBoxLayoutManager::CreateInstance() {
    spInstance = new RPBoxLayoutManager();
}
