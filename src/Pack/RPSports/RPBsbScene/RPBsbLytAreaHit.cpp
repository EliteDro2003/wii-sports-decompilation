#include <Pack/RPSports/RPBsbScene/RPBsbLytAreaHit.h>

#include <cstdio>

static const char* ARC_NAME = "baseball.arc";
static const char* LYT_NAME = "bblAreaHit_00.brlyt";
static const char* ANM_HIT3 = "bblAreaHit_00_hit3_00.brlan";
static const char* ANM_HIT2 = "bblAreaHit_00_hit2_00.brlan";
static const char* ANM_HIT1 = "bblAreaHit_00_hit1_00.brlan";
static const char* ANM_OFF = "bblAreaHit_00_offBall_00.brlan";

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

RPBsbLytAreaHit::RPBsbLytAreaHit() : unk2C(0.0f) {}

RPBsbLytAreaHit::~RPBsbLytAreaHit() {}

void RPBsbLytAreaHit::VF_0xC() {
    InitTables(40, 10);
}

void RPBsbLytAreaHit::VF_0x10() {
    Load(ARC_NAME, LYT_NAME);

    for (int i = 0; i < BALL_NUM; i++) {
        CreateAnm(i, ANM_HIT3, -1);
        CreateAnm(i + 10, ANM_HIT2, -1);
        CreateAnm(i + 20, ANM_HIT1, -1);
        CreateAnm(i + 30, ANM_OFF, -1);
    }

    VF_0x28();
}

void RPBsbLytAreaHit::VF_0x14() {
    mpLayout->unbindAllAnmObj();

    for (int i = 0; i < BALL_NUM; i++) {
        GetAnm(i)->mpAnmObj->reset();
        GetAnm(i + 10)->mpAnmObj->reset();
        GetAnm(i + 20)->mpAnmObj->reset();
        GetAnm(i + 30)->mpAnmObj->reset();

        RPUtlLytAnm* pAnm = GetAnm(i + 30);
        pAnm->ForceBind(GetPane(i));
        pAnm->mpAnmObj->setRate(0.0f);
        pAnm->mpAnmObj->play();
    }

    RPUtlLyt::VF_0x18();
}

BOOL RPBsbLytAreaHit::VF_0x18() {
    return RPUtlLyt::VF_0x18();
}

void RPBsbLytAreaHit::VF_0x24() {
    Remove();
}

void RPBsbLytAreaHit::StartIn() {
    mpLayout->startDynAnmIn(0);
}

void RPBsbLytAreaHit::StartOut() {
    mpLayout->startDynAnmOut(0);
}

void RPBsbLytAreaHit::PlayOff(int idx) {
    GetAnm(idx + 30)->Play();
}

void RPBsbLytAreaHit::PlayHit(int idx, int type) {
    RPUtlLytAnm* pAnm;

    if (type == 0) {
        return;
    }

    switch (type) {
    case 1: {
        pAnm = GetAnm(idx + 20);
        break;
    }

    case 2: {
        pAnm = GetAnm(idx + 10);
        break;
    }

    case 3: {
        pAnm = GetAnm(idx);
        break;
    }
    }

    pAnm->ForceBind(GetPane(idx));
    pAnm->Play();
}

void RPBsbLytAreaHit::VF_0x28() {
    char name[64];

    for (int i = 0; i < BALL_NUM; i++) {
        std::sprintf(name, "P_on_%02d", i);
        SetPane(i, mpLayout->findPane(name));
    }
}
