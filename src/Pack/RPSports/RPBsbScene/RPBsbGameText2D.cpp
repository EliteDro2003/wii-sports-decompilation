#include <Pack/RPSports/RPBsbScene/RPBsbGameText2D.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSystem.h>

static const char* MSG_NAME = "sports_message.bmg";
static const char* ARC_NAME = "baseball.arc";
static const char* LYT_NAME = "bblGameText_00.brlyt";
static const char* ANM_BATTING = "bblGameText_00_batting_00.brlan";
static const char* ANM_PITCHING = "bblGameText_00_pitching_00.brlan";
static const char* ANM_BALL = "bblGameText_00_ball_00.brlan";
static const char* ANM_GAME = "bblGameText_00_game00.brlan";
static const char* ANM_ADVISE = "bblGameText_00_advise_00.brlan";

static f32 TIMER_STEP = 1.0f;
static f32 LOWER_Y = -90.0f;

enum {
    EAnm_Batting,
    EAnm_Pitching,
    EAnm_Ball,
    EAnm_Game,
    EAnm_Advise,
    EAnm_Max
};

enum {
    EPane_Batting0,
    EPane_Batting1,
    EPane_Pitching0,
    EPane_Pitching1,
    EPane_Ball0,
    EPane_Ball1,
    EPane_Game0,
    EPane_Game1,
    EPane_Advise0,
    EPane_Advise1,
    EPane_Max
};

enum { EType_Batting, EType_Pitching, EType_Ball, EType_Game, EType_Advise };

// The last entry ends the table
static RPBsbGameText2D::Entry ENTRIES[] = {
    RPBsbGameText2D::Entry(1, EType_Ball, 0x5780, 0, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(2, EType_Ball, 0x5780, 1, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(3, EType_Advise, 0x578A, 0, 0.0f, 60.0f, false),
    RPBsbGameText2D::Entry(4, EType_Advise, 0x578A, 1, 0.0f, 60.0f, false),
    RPBsbGameText2D::Entry(5, EType_Advise, 0x578A, 2, 0.0f, 60.0f, false),
    RPBsbGameText2D::Entry(6, EType_Advise, 0x578A, 3, 0.0f, 60.0f, false),
    RPBsbGameText2D::Entry(7, EType_Batting, 0x5668, 0, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(8, EType_Batting, 0x5668, 1, 0.0f, 0.0f, true),
    RPBsbGameText2D::Entry(9, EType_Batting, 0x5668, 2, 0.0f, 0.0f, true),
    RPBsbGameText2D::Entry(10, EType_Batting, 0x5668, 3, 0.0f, 0.0f, true),
    RPBsbGameText2D::Entry(11, EType_Batting, 0x5668, 4, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(12, EType_Batting, 0x5668, 5, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(13, EType_Pitching, 0x565E, 0, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(14, EType_Pitching, 0x565E, 1, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(15, EType_Pitching, 0x565E, 2, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(16, EType_Pitching, 0x565E, 3, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(17, EType_Game, 0x5672, 0, 0.0f, 0.0f, true),
    RPBsbGameText2D::Entry(18, EType_Game, 0x5672, 1, 0.0f, 0.0f, true),
    RPBsbGameText2D::Entry(19, EType_Game, 0x5672, 2, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(20, EType_Game, 0x5672, 3, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(21, EType_Game, 0x5672, 4, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(0, 0, 0, 0, 0.0f, 0.0f, false),
};

RPBsbGameText2D::Item::~Item() {}

void RPBsbGameText2D::Item::VF_0x14() {
    mStep = 0;
    mTimer = 0.0f;
}

// NOTE: One load differs. The original loads TIMER_STEP before it saves the
// link register, as if it were a constant (as in RPBsbSpeed2D::Show). Making it
// const folds it into .sdata2. About 20 forms were tried.
BOOL RPBsbGameText2D::Item::VF_0x18() {
    mTimer += TIMER_STEP;

    switch (mStep) {
    case 0: {
        if (mTimer > mpEntry->delay) {
            mpAnm->Play();
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 1: {
        if (mTimer > 30.0f) {
            mpAnm->Stop();
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 2: {
        if (!mIsHold && mTimer > mpEntry->hold) {
            mpAnm->mpAnmObj->play(-1);
            mStep++;
        }
        break;
    }

    case 3: {
        if (mpAnm->mpAnmObj->isFinished()) {
            Remove();
        }
        break;
    }
    }

    return TRUE;
}

BOOL RPBsbGameText2D::Item::VF_0x1C() {
    return FALSE;
}

void RPBsbGameText2D::Item::VF_0x24() {
    Remove();
}

inline RPBsbGameText2D::RPBsbGameText2D() : mpMessage(NULL), unk58(0) {
    for (int i = 0; i < cItemNum; i++) {
        mpItems[i] = NULL;
    }
}

RP_SINGLETON_IMPL(RPBsbGameText2D);

RPBsbGameText2D::~RPBsbGameText2D() {}

void RPBsbGameText2D::VF_0xC() {
    InitTables(EAnm_Max, EPane_Max);

    for (int i = 0; i < cItemNum; i++) {
        mpItems[i] = new Item();
    }
}

void RPBsbGameText2D::VF_0x10() {
    const void* pBinary = RPSysResourceManager::GetMessageResource(MSG_NAME);
    mpMessage = new RPSysMessage(pBinary);

    for (int i = 0; i < cItemNum; i++) {
        mpItems[i]->mpMessage = mpMessage;
    }

    Load(ARC_NAME, LYT_NAME);

    CreateAnm(EAnm_Batting, ANM_BATTING, -1);
    CreateAnm(EAnm_Pitching, ANM_PITCHING, -1);
    CreateAnm(EAnm_Ball, ANM_BALL, -1);
    CreateAnm(EAnm_Game, ANM_GAME, -1);
    CreateAnm(EAnm_Advise, ANM_ADVISE, -1);

    VF_0x28();
}

void RPBsbGameText2D::VF_0x14() {
    mpLayout->unbindAllAnmObj();

    GetAnm(EAnm_Batting)->Bind("N_batting_00");
    GetAnm(EAnm_Pitching)->Bind("N_pitching_00");
    GetAnm(EAnm_Ball)->Bind("N_ball_00");
    GetAnm(EAnm_Game)->Bind("N_gameTex_00");
    GetAnm(EAnm_Advise)->Bind("N_advise_00");

    for (int i = 0; i < EAnm_Max; i++) {
        GetAnm(i)->mpAnmObj->reset();
        GetAnm(i)->mpAnmObj->stop();
    }
}

RPSysMessage* RPBsbGameText2D::GetMessage() const {
    return mpMessage;
}

inline RPBsbGameText2D::Entry* RPBsbGameText2D::FindEntry(int id) {
    for (int i = 0; ENTRIES[i].id != 0; i++) {
        if (id == ENTRIES[i].id) {
            return &ENTRIES[i];
        }
    }

    return NULL;
}

inline const wchar_t* RPBsbGameText2D::GetText(int id) {
    Entry* pEntry = FindEntry(id);
    const wchar_t* pText = NULL;

    if (pEntry->group != 0 || pEntry->idx != 0) {
        pText = mpMessage->GetMsg(pEntry->group, pEntry->idx);
    }

    return pText;
}

void RPBsbGameText2D::Show(int id, bool hold) {
    Entry* pEntry = FindEntry(id);

    if (GetText(id) != NULL) {
        ShowEntry(pEntry, hold);
    }
}

bool RPBsbGameText2D::IsShown(int id) {
    for (int i = 0; i < cItemNum; i++) {
        Item* pItem = mpItems[i];

        if (pItem->IsRegistered() && id == pItem->GetID()) {
            return true;
        }
    }

    return false;
}

bool RPBsbGameText2D::IsAnyShown() {
    for (int i = 0; i < cItemNum; i++) {
        if (mpItems[i]->IsRegistered()) {
            return true;
        }
    }

    return false;
}

BOOL RPBsbGameText2D::VF_0x18() {
    return RPUtlLyt::VF_0x18();
}

void RPBsbGameText2D::VF_0x24() {
    for (int i = 0; i < cItemNum; i++) {
        mpItems[i]->VF_0x24();
    }

    Remove();
}

void RPBsbGameText2D::VF_0x28() {
    SetPane(EPane_Batting0, mpLayout->findTextBox("T_batting_00"));
    SetPane(EPane_Batting1, mpLayout->findTextBox("T_batting_01"));
    SetPane(EPane_Pitching0, mpLayout->findTextBox("T_pitching_00"));
    SetPane(EPane_Pitching1, mpLayout->findTextBox("T_pitching_01"));
    SetPane(EPane_Ball0, mpLayout->findTextBox("T_ball_00"));
    SetPane(EPane_Ball1, mpLayout->findTextBox("T_ball_01"));
    SetPane(EPane_Game0, mpLayout->findTextBox("T_gameTex_00"));
    SetPane(EPane_Game1, mpLayout->findTextBox("T_gameTex_01"));
    SetPane(EPane_Advise0, mpLayout->findTextBox("T_advise_00"));
    SetPane(EPane_Advise1, mpLayout->findTextBox("T_advise_01"));
}

void RPBsbGameText2D::SetText(Entry* pEntry) {
    int pane = EPane_Batting0;

    switch (pEntry->type) {
    case EType_Batting: {
        pane = EPane_Batting0;
        break;
    }

    case EType_Pitching: {
        pane = EPane_Pitching0;
        break;
    }

    case EType_Ball: {
        pane = EPane_Ball0;
        break;
    }

    case EType_Game: {
        pane = EPane_Game0;
        break;
    }

    case EType_Advise: {
        pane = EPane_Advise0;
        break;
    }
    }

    RPSysLytTextBox* pBox0 = static_cast<RPSysLytTextBox*>(GetPane(pane));
    pBox0->setMessage(mpMessage, pEntry->group, pEntry->idx);
    static_cast<RPSysLytTextBox*>(GetPane(pane + 1))
        ->setMessage(mpMessage, pEntry->group, pEntry->idx);
}

inline RPUtlLytAnm* RPBsbGameText2D::GetEntryAnm(Entry* pEntry) {
    RPUtlLytAnm* pAnm = NULL;

    switch (pEntry->type) {
    case EType_Batting: {
        pAnm = GetAnm(EAnm_Batting);
        break;
    }

    case EType_Pitching: {
        pAnm = GetAnm(EAnm_Pitching);
        break;
    }

    case EType_Ball: {
        pAnm = GetAnm(EAnm_Ball);
        break;
    }

    case EType_Game: {
        pAnm = GetAnm(EAnm_Game);
        break;
    }

    case EType_Advise: {
        pAnm = GetAnm(EAnm_Advise);
        break;
    }
    }

    return pAnm;
}

void RPBsbGameText2D::ShowEntry(Entry* pEntry, bool hold) {
    for (int i = 0; i < cItemNum; i++) {
        Item* pItem = mpItems[i];

        if (!pItem->IsRegistered()) {
            pItem->VF_0x14();
            pItem->mpEntry = pEntry;
            pItem->mpAnm = GetEntryAnm(pEntry);
            pItem->mIsHold = hold;
            SetText(pEntry);

            if (pEntry->lower) {
                mpLayout->findPane("RootPane")
                    ->SetTranslate(nw4r::math::VEC3(0.0f, LOWER_Y, 0.0f));
            } else {
                mpLayout->findPane("RootPane")
                    ->SetTranslate(nw4r::math::VEC3(0.0f, 0.0f, 0.0f));
            }

            pItem->Insert(0x4000, NULL);
            break;
        }
    }
}
