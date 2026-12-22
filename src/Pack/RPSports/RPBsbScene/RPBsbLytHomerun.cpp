#include <Pack/RPSports/RPBsbScene/RPBsbLytHomerun.h>

#include <cstdio>

static const char* ARC_NAME = "baseball.arc";
static const char* LYT_NAME = "bblHomerun_00.brlyt";
static const char* ANM_HIT = "bblHomerun_00_hit_00.brlan";
static const char* ANM_BIG_HIT = "bblHomerun_00_bigHit_00.brlan";
static const char* ANM_OFF = "bblHomerun_00_offBall_00.brlan";

// Every pane of the layout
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

RPBsbLytHomerun::RPBsbLytHomerun() : unk2C(0.0f) {}

RPBsbLytHomerun::~RPBsbLytHomerun() {}

void RPBsbLytHomerun::VF_0xC() {
    InitTables(30, 20);
}

void RPBsbLytHomerun::VF_0x10() {
    Load(ARC_NAME, LYT_NAME);

    for (int i = 0; i < BALL_NUM; i++) {
        CreateAnm(i, ANM_HIT, -1);
        CreateAnm(i + 10, ANM_BIG_HIT, -1);
        CreateAnm(i + 20, ANM_OFF, -1);
    }

    VF_0x28();
}

void RPBsbLytHomerun::VF_0x14() {
    mpLayout->unbindAllAnmObj();

    for (int i = 0; i < BALL_NUM; i++) {
        GetAnm(i)->mpAnmObj->reset();
        GetAnm(i + 10)->mpAnmObj->reset();
        GetAnm(i + 20)->mpAnmObj->reset();

        RPUtlLytAnm* pAnm = GetAnm(i + 20);
        pAnm->ForceBind(GetPane(i + 10));
        pAnm->mpAnmObj->setRate(0.0f);
        pAnm->mpAnmObj->play();
    }

    RPUtlLyt::VF_0x18();
}

BOOL RPBsbLytHomerun::VF_0x18() {
    return RPUtlLyt::VF_0x18();
}

void RPBsbLytHomerun::VF_0x24() {
    Remove();
}

void RPBsbLytHomerun::StartIn() {
    mpLayout->startDynAnmIn(0);
}

void RPBsbLytHomerun::StartOut() {
    mpLayout->startDynAnmOut(0);
}

void RPBsbLytHomerun::PlayOff(int idx) {
    GetAnm(idx + 20)->Play();
}

void RPBsbLytHomerun::PlayHit(int idx) {
    RPUtlLytAnm* pAnm = GetAnm(idx);
    pAnm->ForceBind(GetPane(idx));
    pAnm->Play();
}

void RPBsbLytHomerun::PlayBigHit(int idx) {
    RPUtlLytAnm* pAnm = GetAnm(idx + 10);
    pAnm->ForceBind(GetPane(idx));
    pAnm->Play();
}

void RPBsbLytHomerun::VF_0x28() {
    char name[64];

    for (int i = 0; i < BALL_NUM; i++) {
        std::sprintf(name, "P_hit_%02d", i);
        SetPane(i, mpLayout->findPane(name));
        std::sprintf(name, "P_on_%02d", i);
        SetPane(i + 10, mpLayout->findPane(name));
    }
}
