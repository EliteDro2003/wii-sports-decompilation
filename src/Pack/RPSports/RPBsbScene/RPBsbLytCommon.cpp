#include <Pack/RPSports/RPBsbScene/RPBsbLytCommon.h>

#include <Pack/RPSports/RPBsbScene/RPBsbGameText2D.h>
#include <Pack/RPSystem.h>

static const char* ARC_NAME = "baseball.arc";
static const char* LYT_NAME = "bblCommon_00.brlyt";
static const char* ANM_SPEED = "bblCommon_00_inoutSpeed_00.brlan";
static const char* ANM_FEET = "bblCommon_00_inoutFeet_00.brlan";

// Every pane of the layout
static const char* const sPaneNames[] = {
    "T_feet_00",
    "T_feet_01",
    "T_feetScore_00",
    "T_feetScore_01",
    "T_ballName_00",
    "T_ballName_01",
    "T_ballSpeed_00",
    "T_ballSpeed_01",
    "T_mph_00",
    "T_mph_01",
    "N_ballSpeed_00",
    "N_feet_00",
};

RPBsbLytCommon::RPBsbLytCommon() : unk2C(0.0f) {}

RPBsbLytCommon::~RPBsbLytCommon() {}

void RPBsbLytCommon::VF_0xC() {
    InitTables(EAnm_Max, EPane_Max);
}

void RPBsbLytCommon::VF_0x10() {
    Load(ARC_NAME, LYT_NAME);

    CreateAnm(EAnm_Speed, ANM_SPEED, -1)->Bind("N_ballSpeed_00");
    CreateAnm(EAnm_Feet, ANM_FEET, -1)->Bind("N_feet_00");

    VF_0x28();
}

void RPBsbLytCommon::VF_0x14() {
    GetAnm(EAnm_Speed)->mpAnmObj->reset();
    GetAnm(EAnm_Feet)->mpAnmObj->reset();

    RPUtlLyt::VF_0x18();
}

BOOL RPBsbLytCommon::VF_0x18() {
    return RPUtlLyt::VF_0x18();
}

void RPBsbLytCommon::VF_0x24() {
    Remove();
}

void RPBsbLytCommon::ShowSpeed(int speed, bool fast) {
    if (fast) {
        u32 color = 0xFF0000FF;
        SetSpeed(speed, color);
    } else {
        u32 color = 0xFFFFFFFF;
        SetSpeed(speed, color);
    }

    GetAnm(EAnm_Speed)->Play();
}

void RPBsbLytCommon::HideSpeed() {
    GetAnm(EAnm_Speed)->PlayReverse();
}

void RPBsbLytCommon::SetFeet(int feet) {
    wchar_t text[32];

    RPSysStringUtility::GetStringFullSizeNumber(feet, text, 32);
    static_cast<RPSysLytTextBox*>(GetPane(EPane_Feet0))->setText(text);
    static_cast<RPSysLytTextBox*>(GetPane(EPane_Feet1))->setText(text);
}

void RPBsbLytCommon::SetBallName(u32 group, u32 idx) {
    RPSysMessage* pMessage = RPBsbGameText2D::GetInstance()->GetMessage();

    static_cast<RPSysLytTextBox*>(GetPane(EPane_BallName0))
        ->setMessage(pMessage, group, idx);
    static_cast<RPSysLytTextBox*>(GetPane(EPane_BallName1))
        ->setMessage(pMessage, group, idx);
}

void RPBsbLytCommon::SetSpeedUnit(u32 group, u32 idx) {
    RPSysMessage* pMessage = RPBsbGameText2D::GetInstance()->GetMessage();

    static_cast<RPSysLytTextBox*>(GetPane(EPane_SpeedUnit0))
        ->setMessage(pMessage, group, idx);
    static_cast<RPSysLytTextBox*>(GetPane(EPane_SpeedUnit1))
        ->setMessage(pMessage, group, idx);
}

void RPBsbLytCommon::SetFeetUnit(u32 group, u32 idx) {
    RPSysMessage* pMessage = RPBsbGameText2D::GetInstance()->GetMessage();

    static_cast<RPSysLytTextBox*>(GetPane(EPane_FeetUnit0))
        ->setMessage(pMessage, group, idx);
    static_cast<RPSysLytTextBox*>(GetPane(EPane_FeetUnit1))
        ->setMessage(pMessage, group, idx);
}

void RPBsbLytCommon::ShowFeet() {
    GetAnm(EAnm_Feet)->Play();
}

void RPBsbLytCommon::HideFeet() {
    GetAnm(EAnm_Feet)->PlayReverse();
}

void RPBsbLytCommon::SetSpeed(int speed, const u32& /* rColor */) {
    static wchar_t text[32];

    RPSysStringUtility::GetStringHalfSizeNumber(speed, text, 32);
    static_cast<RPSysLytTextBox*>(GetPane(EPane_Speed0))->setText(text);
    static_cast<RPSysLytTextBox*>(GetPane(EPane_Speed1))->setText(text);
}

void RPBsbLytCommon::VF_0x28() {
    SetPane(EPane_Speed0, mpLayout->findTextBox("T_ballSpeed_00"));
    SetPane(EPane_Speed1, mpLayout->findTextBox("T_ballSpeed_01"));
    SetPane(EPane_Feet0, mpLayout->findTextBox("T_feetScore_00"));
    SetPane(EPane_Feet1, mpLayout->findTextBox("T_feetScore_01"));
    SetPane(EPane_BallName0, mpLayout->findTextBox("T_ballName_00"));
    SetPane(EPane_BallName1, mpLayout->findTextBox("T_ballName_01"));
    SetPane(EPane_SpeedUnit0, mpLayout->findTextBox("T_mph_00"));
    SetPane(EPane_SpeedUnit1, mpLayout->findTextBox("T_mph_01"));
    SetPane(EPane_FeetUnit0, mpLayout->findTextBox("T_feet_00"));
    SetPane(EPane_FeetUnit1, mpLayout->findTextBox("T_feet_01"));
}
