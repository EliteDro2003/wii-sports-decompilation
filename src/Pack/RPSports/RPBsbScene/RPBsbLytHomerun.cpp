#include <Pack/RPSports/RPBsbScene/RPBsbLytHomerun.h>

#include <cstdio>

static const char* ARC_NAME = "baseball.arc";
static const char* LYT_NAME = "bblHomerun_00.brlyt";
static const char* ANM_HIT = "bblHomerun_00_hit_00.brlan";
static const char* ANM_BIG_HIT = "bblHomerun_00_bigHit_00.brlan";
static const char* ANM_OFF = "bblHomerun_00_offBall_00.brlan";

// Nothing uses this list. The panes are of an older layout, close to
// homerunChallenge_01. bblHomerun_00 has none of them.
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

/**
 * @brief Index of the animation for ball 0. The other balls follow.
 */
enum { EAnm_Hit = 0, EAnm_BigHit = 10, EAnm_Off = 20, EAnm_Max = 30 };

/**
 * @brief Index of the pane for ball 0. The other balls follow.
 */
enum {
    EPane_Hit = 0, //!< Mark of a home run
    EPane_On = 10, //!< Ball
    EPane_Max = 20
};

RPBsbLytHomerun::RPBsbLytHomerun() : unk2C(0.0f) {}

RPBsbLytHomerun::~RPBsbLytHomerun() {}

/**
 * @brief Creates the tables
 */
void RPBsbLytHomerun::OnConfigure() {
    InitTables(EAnm_Max, EPane_Max);
}

/**
 * @brief Loads the layout and the animations
 */
void RPBsbLytHomerun::OnLoadResource() {
    Load(ARC_NAME, LYT_NAME);

    for (int i = 0; i < BALL_NUM; i++) {
        CreateAnm(i + EAnm_Hit, ANM_HIT, -1);
        CreateAnm(i + EAnm_BigHit, ANM_BIG_HIT, -1);
        CreateAnm(i + EAnm_Off, ANM_OFF, -1);
    }

    FindPanes();
}

/**
 * @brief Shows all balls without a mark
 */
void RPBsbLytHomerun::OnReset() {
    mpLayout->unbindAllAnmObj();

    for (int i = 0; i < BALL_NUM; i++) {
        GetAnm(i + EAnm_Hit)->mpAnmObj->reset();
        GetAnm(i + EAnm_BigHit)->mpAnmObj->reset();
        GetAnm(i + EAnm_Off)->mpAnmObj->reset();

        // The first frame shows the ball
        RPUtlLytAnm* pAnm = GetAnm(i + EAnm_Off);
        pAnm->ForceBind(GetPane(i + EPane_On));
        pAnm->mpAnmObj->setRate(0.0f);
        pAnm->mpAnmObj->play();
    }

    RPUtlLyt::OnCalculate();
}

/**
 * @brief Updates the layout
 */
BOOL RPBsbLytHomerun::OnCalculate() {
    return RPUtlLyt::OnCalculate();
}

/**
 * @brief Takes the layout out of the list
 */
void RPBsbLytHomerun::OnExit() {
    Remove();
}

void RPBsbLytHomerun::StartIn() {
    mpLayout->startDynAnmIn(0);
}

void RPBsbLytHomerun::StartOut() {
    mpLayout->startDynAnmOut(0);
}

/**
 * @brief Plays the animation in which the ball blinks and goes out
 *
 * @param idx Balls that are left after this one
 */
void RPBsbLytHomerun::PlayOff(int idx) {
    GetAnm(idx + EAnm_Off)->Play();
}

/**
 * @brief Marks a ball as a home run
 *
 * @param idx Balls that are left after this one
 */
void RPBsbLytHomerun::PlayHit(int idx) {
    RPUtlLytAnm* pAnm = GetAnm(idx + EAnm_Hit);
    pAnm->ForceBind(GetPane(idx + EPane_Hit));
    pAnm->Play();
}

/**
 * @brief Marks a ball as a big home run. The mark grows larger.
 *
 * @param idx Balls that are left after this one
 */
void RPBsbLytHomerun::PlayBigHit(int idx) {
    RPUtlLytAnm* pAnm = GetAnm(idx + EAnm_BigHit);
    pAnm->ForceBind(GetPane(idx + EPane_Hit));
    pAnm->Play();
}

/**
 * @brief Finds the balls and the marks
 */
void RPBsbLytHomerun::FindPanes() {
    char name[64];

    for (int i = 0; i < BALL_NUM; i++) {
        std::sprintf(name, "P_hit_%02d", i);
        SetPane(i + EPane_Hit, mpLayout->findPane(name));
        std::sprintf(name, "P_on_%02d", i);
        SetPane(i + EPane_On, mpLayout->findPane(name));
    }
}
