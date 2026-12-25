#include <Pack/RPSports/RPBsbScene/RPBsbLytAreaHit.h>

#include <cstdio>

static const char* ARC_NAME = "baseball.arc";
static const char* LYT_NAME = "bblAreaHit_00.brlyt";
static const char* ANM_HIT3 = "bblAreaHit_00_hit3_00.brlan";
static const char* ANM_HIT2 = "bblAreaHit_00_hit2_00.brlan";
static const char* ANM_HIT1 = "bblAreaHit_00_hit1_00.brlan";
static const char* ANM_OFF = "bblAreaHit_00_offBall_00.brlan";

// Panes of the layout, not used
static const char* const sPaneNames[] = {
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

static const int BALL_NUM = 10;

// First index of each animation. Every ball has its own copy.
enum {
    EAnm_Hit3 = 0,
    EAnm_Hit2 = 10,
    EAnm_Hit1 = 20,
    EAnm_Off = 30,
    EAnm_Max = 40
};

RPBsbLytAreaHit::RPBsbLytAreaHit() : unk2C(0.0f) {}

RPBsbLytAreaHit::~RPBsbLytAreaHit() {}

/**
 * @brief Creates the tables of the animations and the panes
 */
void RPBsbLytAreaHit::OnConfigure() {
    InitTables(EAnm_Max, BALL_NUM);
}

/**
 * @brief Loads the layout and creates the animations of all balls
 */
void RPBsbLytAreaHit::OnLoadResource() {
    Load(ARC_NAME, LYT_NAME);

    for (int i = 0; i < BALL_NUM; i++) {
        CreateAnm(i + EAnm_Hit3, ANM_HIT3, -1);
        CreateAnm(i + EAnm_Hit2, ANM_HIT2, -1);
        CreateAnm(i + EAnm_Hit1, ANM_HIT1, -1);
        CreateAnm(i + EAnm_Off, ANM_OFF, -1);
    }

    FindPanes();
}

/**
 * @brief Turns all balls on again
 */
void RPBsbLytAreaHit::OnReset() {
    mpLayout->unbindAllAnmObj();

    for (int i = 0; i < BALL_NUM; i++) {
        GetAnm(i + EAnm_Hit3)->mpAnmObj->reset();
        GetAnm(i + EAnm_Hit2)->mpAnmObj->reset();
        GetAnm(i + EAnm_Hit1)->mpAnmObj->reset();
        GetAnm(i + EAnm_Off)->mpAnmObj->reset();

        // Stops at the first frame, where the ball is on
        RPUtlLytAnm* pAnm = GetAnm(i + EAnm_Off);
        pAnm->ForceBind(GetPane(i));
        pAnm->mpAnmObj->setRate(0.0f);
        pAnm->mpAnmObj->play();
    }

    RPUtlLyt::OnCalculate();
}

/**
 * @brief Updates the layout
 */
BOOL RPBsbLytAreaHit::OnCalculate() {
    return RPUtlLyt::OnCalculate();
}

/**
 * @brief Stops the updates and the drawing
 */
void RPBsbLytAreaHit::OnExit() {
    Remove();
}

void RPBsbLytAreaHit::StartIn() {
    mpLayout->startDynAnmIn(0);
}

void RPBsbLytAreaHit::StartOut() {
    mpLayout->startDynAnmOut(0);
}

/**
 * @brief Turns a ball off when it is pitched
 *
 * @param idx Ball index
 */
void RPBsbLytAreaHit::PlayOff(int idx) {
    GetAnm(idx + EAnm_Off)->Play();
}

/**
 * @brief Shows the points of a ball
 *
 * @param idx Ball index
 * @param type Points, from 0 (a miss, which shows nothing) to 3
 */
void RPBsbLytAreaHit::PlayHit(int idx, int type) {
    RPUtlLytAnm* pAnm;

    if (type == 0) {
        return;
    }

    switch (type) {
    case 1: {
        pAnm = GetAnm(idx + EAnm_Hit1);
        break;
    }

    case 2: {
        pAnm = GetAnm(idx + EAnm_Hit2);
        break;
    }

    case 3: {
        pAnm = GetAnm(idx + EAnm_Hit3);
        break;
    }
    }

    pAnm->ForceBind(GetPane(idx));
    pAnm->Play();
}

/**
 * @brief Finds the pane of each ball
 */
void RPBsbLytAreaHit::FindPanes() {
    char name[64];

    for (int i = 0; i < BALL_NUM; i++) {
        std::sprintf(name, "P_on_%02d", i);
        SetPane(i, mpLayout->findPane(name));
    }
}
