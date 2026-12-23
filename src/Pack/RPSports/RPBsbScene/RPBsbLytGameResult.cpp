#include <Pack/RPSports/RPBsbScene/RPBsbLytGameResult.h>

#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBsbScene/RPBsbJudge.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsSkipAButton.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>

static const char* ARC_NAME = "baseball.arc";
static const char* LYT_NAME = "bblGameResult_00.brlyt";
static const char* ANM_INOUT = "bblGameResult_00_inoutScene_00.brlan";
static const char* ANM_COLD_GAME = "bblGameResult_00_coldGame_00.brlan";

static f32 SKIP_DELAY = 30.0f;
static f32 SCORE_POS_Y = 100.0f;

enum { EAnm_InOut, EAnm_ColdGame, EAnm_Max };

enum {
    EPane_Scene,
    EPane_Icon0,
    EPane_Icon1,
    EPane_Cold0,
    EPane_Cold1,
    EPane_Max
};

// NOTE: Guesses from the panes that they show
static const u32 FLAG_NO_LAST_HALF = 1 << 20;
static const u32 FLAG_WALK_OFF = 1 << 19;

RPBsbLytGameResult::RPBsbLytGameResult() : mTimer(0.0f), mStep(0) {}

RPBsbLytGameResult::~RPBsbLytGameResult() {}

void RPBsbLytGameResult::VF_0xC() {
    InitTables(EAnm_Max, EPane_Max);
}

void RPBsbLytGameResult::VF_0x10() {
    Load(ARC_NAME, LYT_NAME);

    CreateAnm(EAnm_InOut, ANM_INOUT, -1);
    CreateAnm(EAnm_ColdGame, ANM_COLD_GAME, -1);

    VF_0x28();
}

inline void RPBsbLytGameResult::SetNumber(int team, int idx, int num,
                                          bool visible) {
    wchar_t text[32];
    RPSysStringUtility::GetStringHalfSizeNumber(num, text, 32);

    const char* const names[2][4] = {
        {"T_score_00", "T_score_01", "T_score_02", "T_score_03"},
        {"T_score_04", "T_score_05", "T_score_06", "T_score_07"},
    };

    RPSysLytTextBox* pTextBox = mpLayout->findTextBox(names[team][idx]);
    pTextBox->SetVisible(visible);
    pTextBox->setText(text);
}

void RPBsbLytGameResult::VF_0x14() {
    mStep = 0;

    mpLayout->unbindAllAnmObj();
    GetAnm(EAnm_InOut)->Bind("N_scene_00");
    GetAnm(EAnm_ColdGame)->Bind("P_cold_01");

    GetPane(EPane_Cold0)->SetVisible(false);
    GetPane(EPane_Cold1)->SetVisible(false);

    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 4; j++) {
            SetNumber(i, j, 0, false);
        }
    }

    mpLayout->findTextBox("T_total_00")
        ->setMessage(RPSportsBaseScene::GetInstance()->GetMessage(), 0x56E0, 0);

    RPUtlLyt::VF_0x18();
}

void RPBsbLytGameResult::OpenButton() {
    RPSportsSkipAButton* pButton =
        RPSportsBaseScene::GetInstance()->GetSkipAButton();
    s32 player = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();

    pButton->Reset();
    pButton->ClearPlayers();
    pButton->AddPlayer(player);
    pButton->Open(mpLayout->findPane("N_AButton_00"),
                  RPSportsSkipAButton::EMode_All, 0.0f, 0.0f);
}

BOOL RPBsbLytGameResult::VF_0x18() {
    switch (mStep) {
    case 0: {
        OpenButton();

        mTimer = 0.0f;
        mStep++;
        break;
    }

    case 1: {
        if (mTimer > SKIP_DELAY &&
            RPSportsBaseScene::GetInstance()->GetSkipAButton()->IsPressed()) {
            GetAnm(EAnm_InOut)->PlayReverse();
            RPSportsBaseScene::GetInstance()->GetWipeText3D()->EndScoreWait();
            mStep++;
        }
        break;
    }

    case 2: {
        if (GetAnm(EAnm_InOut)->mpAnmObj->isFinished()) {
            Remove();
            mStep++;
        }
        break;
    }

    case 3: {
        break;
    }
    }

    mTimer += 1.0f;
    return RPUtlLyt::VF_0x18();
}

inline void RPBsbLytGameResult::DrawIcons() {
    u8 alpha = GetPane(EPane_Scene)->GetGlbAlpha();
    GXColor color = {255, 255, 255, alpha};
    RPSysLayout::drawKokeshiIcon(RPGrpRenderer::GetCurrentScreen(),
                                 GetPane(EPane_Icon0), mpIcons[0], color);
    RPSysLayout::drawKokeshiIcon(RPGrpRenderer::GetCurrentScreen(),
                                 GetPane(EPane_Icon1), mpIcons[1], color);
}

BOOL RPBsbLytGameResult::VF_0x1C() {
    if (GetConfig().unk14 == RPGrpRenderer::GetCurrentViewID() &&
        RPGrpRenderer::GetDrawPass() == 5 && mpLayout != NULL) {
        mpLayout->draw();

        // The results are not used
        RPSportsPlayerMgr* pPlayerMgr = RPSportsPlayerMgr::GetInstance();
        pPlayerMgr->GetPlayer(0);
        pPlayerMgr->GetPlayer(1);

        DrawIcons();
        RPGrpRenderer::BeginDraw2D();
    }

    return FALSE;
}

void RPBsbLytGameResult::VF_0x24() {
    Remove();
}

void RPBsbLytGameResult::Open(RPBsbJudge* pJudge) {
    VF_0x14();

    if (!IsRegistered()) {
        mStep = 0;
        mTimer = 0.0f;

        RPBsbScore* pScore = pJudge->mpScore;
        int newScore[2];
        int oldScore[2];
        oldScore[0] = pScore->GetTotal(0);
        oldScore[1] = pScore->GetTotal(1);
        newScore[0] = pScore->GetTotal(0);
        newScore[1] = pScore->GetTotal(1);

        RPSportsBaseScene::GetInstance()->GetWipeText3D()->StartScore(
            4, newScore, oldScore, -1, 0.0f, SCORE_POS_Y);

        SetScores(pJudge);
        GetAnm(EAnm_InOut)->Play();
        Insert(0x4000, NULL);
    }
}

BOOL RPBsbLytGameResult::IsEnd() const {
    return mStep == 3;
}

// NOTE: 7 instructions differ, only by registers: flags and the offset of the
// total in the name table swap r29 and r27. Tried: the order and the types of
// the locals (30 forms), reads through pJudge, a loop for the totals.
void RPBsbLytGameResult::SetScores(RPBsbJudge* pJudge) {
    RPBsbScore* pScore = pJudge->mpScore;
    int inning = pJudge->mpScore->mInning;
    u32 flags = pJudge->mFlags;
    int total = pScore->GetInningNum();

    SetNumber(0, 0, pScore->GetScore(0, 1), true);
    SetNumber(1, 0, pScore->GetScore(1, 1), true);

    if (inning >= 2) {
        SetNumber(0, 1, pScore->GetScore(0, 2), true);
        SetNumber(1, 1, pScore->GetScore(1, 2), true);
    }

    if (inning >= 3) {
        SetNumber(0, 2, pScore->GetScore(0, 3), true);

        if (!(flags & FLAG_NO_LAST_HALF)) {
            SetNumber(1, 2, pScore->GetScore(1, 3), true);
        }
    }

    SetNumber(0, total, pScore->GetTotal(0), true);
    SetNumber(1, total, pScore->GetTotal(1), true);

    if (inning >= 3) {
        if (flags & FLAG_NO_LAST_HALF) {
            GetPane(EPane_Cold0)->SetVisible(true);
        } else if (flags & FLAG_WALK_OFF) {
            GetPane(EPane_Cold1)->SetVisible(true);

            // Moves the mark behind a number with two digits
            if (pScore->GetScore(1, total) > 9) {
                GetAnm(EAnm_ColdGame)->JumpToEnd();
            } else {
                GetAnm(EAnm_ColdGame)->Reset();
            }
        }
    }
}

void RPBsbLytGameResult::VF_0x28() {
    SetPane(EPane_Scene, mpLayout->findPane("N_scene_00"));
    SetPane(EPane_Icon0, mpLayout->findPane("N_face_00"));
    SetPane(EPane_Icon1, mpLayout->findPane("N_face_01"));
    SetPane(EPane_Cold0, mpLayout->findPane("P_cold_00"));
    SetPane(EPane_Cold1, mpLayout->findPane("P_cold_01"));
}
