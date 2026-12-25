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

//! Frames until the animation of a message stops
static const f32 IN_TIME = 30.0f;

enum {
    EAnm_Batting,
    EAnm_Pitching,
    EAnm_Ball,
    EAnm_Game,
    EAnm_Advise,
    EAnm_Max
};

// Each type has two text boxes with the same text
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

// Values of Entry::type
enum { EType_Batting, EType_Pitching, EType_Ball, EType_Game, EType_Advise };

// Columns: ID, type, group and index of the text, delay, hold, lower. The last
// entry ends the table.
static RPBsbGameText2D::Entry ENTRIES[] = {
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_10Balls, EType_Ball,
                           0x5780, 0, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_30Balls, EType_Ball,
                           0x5780, 1, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_EarlyMiss, EType_Advise,
                           0x578A, 0, 0.0f, 60.0f, false),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_EarlyFoul, EType_Advise,
                           0x578A, 1, 0.0f, 60.0f, false),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_LateMiss, EType_Advise,
                           0x578A, 2, 0.0f, 60.0f, false),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_LateFoul, EType_Advise,
                           0x578A, 3, 0.0f, 60.0f, false),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_Foul, EType_Batting,
                           0x5668, 0, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_Single, EType_Batting,
                           0x5668, 1, 0.0f, 0.0f, true),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_Double, EType_Batting,
                           0x5668, 2, 0.0f, 0.0f, true),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_Triple, EType_Batting,
                           0x5668, 3, 0.0f, 0.0f, true),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_Homerun, EType_Batting,
                           0x5668, 4, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_BigHomerun, EType_Batting,
                           0x5668, 5, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_Strike, EType_Pitching,
                           0x565E, 0, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_Ball, EType_Pitching,
                           0x565E, 1, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_Walk, EType_Pitching,
                           0x565E, 2, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_StrikeOut, EType_Pitching,
                           0x565E, 3, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_Out, EType_Game,
                           0x5672, 0, 0.0f, 0.0f, true),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_DoublePlay, EType_Game,
                           0x5672, 1, 0.0f, 0.0f, true),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_Error, EType_Game,
                           0x5672, 2, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_Change, EType_Game,
                           0x5672, 3, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(RPBsbGameText2D::EText_Called, EType_Game,
                           0x5672, 4, 0.0f, 0.0f, false),
    RPBsbGameText2D::Entry(0, 0, 0, 0, 0.0f, 0.0f, false),
};

RPBsbGameText2D::Item::~Item() {}

/**
 * @brief Goes back to the start
 */
void RPBsbGameText2D::Item::OnReset() {
    mStep = 0;
    mTimer = 0.0f;
}

/**
 * @brief Plays the message, then leaves the list
 * @details The first part of the animation brings the message in. Then the
 * animation stops for Entry::hold frames, and the rest of it ends the message.
 */
BOOL RPBsbGameText2D::Item::OnCalculate() {
    static f32 TIMER_STEP = 1.0f;

    mTimer += TIMER_STEP;

    switch (mStep) {
    case EStep_Delay: {
        if (mTimer > mpEntry->delay) {
            mpAnm->Play();
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case EStep_In: {
        if (mTimer > IN_TIME) {
            mpAnm->Stop();
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case EStep_Hold: {
        if (!mIsHold && mTimer > mpEntry->hold) {
            // Go on from the current frame
            mpAnm->mpAnmObj->play(-1);
            mStep++;
        }
        break;
    }

    case EStep_Out: {
        if (mpAnm->mpAnmObj->isFinished()) {
            Remove();
        }
        break;
    }
    }

    return TRUE;
}

/**
 * @brief Has nothing to draw, the layout does it
 */
BOOL RPBsbGameText2D::Item::OnUserDraw() {
    return FALSE;
}

/**
 * @brief Takes the item out of the list
 */
void RPBsbGameText2D::Item::OnExit() {
    Remove();
}

inline RPBsbGameText2D::RPBsbGameText2D() : mpMessage(NULL), unk58(0) {
    for (int i = 0; i < cItemNum; i++) {
        mpItems[i] = NULL;
    }
}

RP_SINGLETON_IMPL(RPBsbGameText2D);

RPBsbGameText2D::~RPBsbGameText2D() {}

/**
 * @brief Creates the items
 */
void RPBsbGameText2D::OnConfigure() {
    InitTables(EAnm_Max, EPane_Max);

    for (int i = 0; i < cItemNum; i++) {
        mpItems[i] = new Item();
    }
}

/**
 * @brief Loads the texts, the layout and the animations
 */
void RPBsbGameText2D::OnLoadResource() {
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

    FindPanes();
}

/**
 * @brief Binds each animation to the pane of its type and rewinds it
 */
void RPBsbGameText2D::OnReset() {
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

/**
 * @brief Finds the entry of a message, or NULL
 */
inline RPBsbGameText2D::Entry* RPBsbGameText2D::FindEntry(int id) {
    for (int i = 0; ENTRIES[i].id != 0; i++) {
        if (id == ENTRIES[i].id) {
            return &ENTRIES[i];
        }
    }

    return NULL;
}

/**
 * @brief Gets the text of a message
 *
 * @param id EText, it must be in the table
 */
inline const wchar_t* RPBsbGameText2D::GetText(int id) {
    Entry* pEntry = FindEntry(id);
    const wchar_t* pText = NULL;

    if (pEntry->group != 0 || pEntry->idx != 0) {
        pText = mpMessage->GetMsg(pEntry->group, pEntry->idx);
    }

    return pText;
}

/**
 * @brief Shows a message
 * @details Does nothing when all items are in use.
 *
 * @param id EText, it must be in the table
 * @param hold Whether the message stays on the screen, never set in the game
 */
void RPBsbGameText2D::Show(int id, bool hold) {
    Entry* pEntry = FindEntry(id);

    if (GetText(id) != NULL) {
        ShowEntry(pEntry, hold);
    }
}

/**
 * @brief Tests whether a message is still on the screen
 */
bool RPBsbGameText2D::IsShown(int id) {
    for (int i = 0; i < cItemNum; i++) {
        Item* pItem = mpItems[i];

        if (pItem->IsRegistered() && id == pItem->GetID()) {
            return true;
        }
    }

    return false;
}

/**
 * @brief Tests whether any message is still on the screen
 */
bool RPBsbGameText2D::IsAnyShown() {
    for (int i = 0; i < cItemNum; i++) {
        if (mpItems[i]->IsRegistered()) {
            return true;
        }
    }

    return false;
}

/**
 * @brief Updates the layout
 */
BOOL RPBsbGameText2D::OnCalculate() {
    return RPUtlLyt::OnCalculate();
}

/**
 * @brief Takes the layout and all items out of the list
 */
void RPBsbGameText2D::OnExit() {
    for (int i = 0; i < cItemNum; i++) {
        mpItems[i]->OnExit();
    }

    Remove();
}

/**
 * @brief Finds the text boxes
 */
void RPBsbGameText2D::FindPanes() {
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

/**
 * @brief Writes the text into both text boxes of its type
 */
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

/**
 * @brief Gets the animation for the type of a message
 */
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

/**
 * @brief Starts a free item with a message
 */
void RPBsbGameText2D::ShowEntry(Entry* pEntry, bool hold) {
    //! Y position of the layout for Entry::lower
    static f32 LOWER_Y = -90.0f;

    for (int i = 0; i < cItemNum; i++) {
        Item* pItem = mpItems[i];

        if (!pItem->IsRegistered()) {
            pItem->OnReset();
            pItem->mpEntry = pEntry;
            pItem->mpAnm = GetEntryAnm(pEntry);
            pItem->mIsHold = hold;
            SetText(pEntry);

            // Moves the whole layout, also a message that is still shown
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
