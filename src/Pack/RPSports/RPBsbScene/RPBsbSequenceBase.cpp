#include <Pack/RPSports/RPBsbScene/RPBsbSequenceBase.h>

#include <Pack/RPSports/RPBsbScene/RPBsbCamera.h>
#include <Pack/RPSports/RPBsbScene/RPBsbConfig.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCtrl.h>
#include <Pack/RPSports/RPBsbScene/RPBsbJudge.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPUtility/RPUtlMath.h>
#include <Pack/RPUtility/RPUtlObject.h>

// TODO: Only the functions that show the layout of the shared classes are here.
// Configure, the states, the draw functions, the guide classes and the static
// vector are missing.

RPBsbConfig::RPBsbConfig()
    : mpField(NULL), mpRemotes(NULL), mGameType(0), mCpuTeam(0), mSkill(0.0f) {
    mpCameraData1 = NULL;
    mpCameraData0 = NULL;
}

void RPBsbConfig::InitSkill() {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    if (pStaticMem == NULL) {
        return;
    }

    switch (pStaticMem->mMode) {
    case 2: {
        RPSportsPlayer* pPlayer = RPSportsPlayerMgr::GetInstance()->GetPlayer(0);
        f32 random = 0.0f;
        f32 skill = pPlayer->GetSkillLevel(0);

        if (skill > 0.0f && skill < 1200.0f) {
            random = RPUtlMath::RandF(100.0f) - 50.0f;
        }

        f32 ratio = (skill + random) / 1200.0f;
        if (ratio > 1.0f) {
            ratio = 1.0f;
        } else if (ratio < 0.0f) {
            ratio = 0.0f;
        }

        mSkill = ratio;
        break;
    }
    }
}

RPBsbSequenceBase::RPBsbSequenceBase()
    : unkEC(NULL),
      unkF0(1.0f),
      unkF4(0.0f),
      unkF8(0.0f),
      unkFC(0),
      mpConfig(NULL),
      mpGameText(NULL),
      mpJudge(NULL),
      unk11C(NULL),
      unk120(NULL),
      unk124(NULL),
      mpBall(NULL),
      mpSound(NULL),
      mpGuide(NULL),
      mpPitchGuide(NULL),
      mpOwner(NULL) {
    for (int i = 0; i < cTeamNum; i++) {
        mpCtrls[i] = NULL;
        mpRemotes[i] = NULL;
    }

    for (int i = 0; i < cViewNum; i++) {
        mpCameras[i] = NULL;
    }

    mState0.Set(this, &RPBsbSequenceBase::EnterState0,
                   &RPBsbSequenceBase::CalcState0);
    mState1.Set(this, &RPBsbSequenceBase::EnterState1,
                   &RPBsbSequenceBase::CalcState1);
    mState2.Set(this, &RPBsbSequenceBase::EnterState2,
                   &RPBsbSequenceBase::CalcState2);
    mState3.Set(this, &RPBsbSequenceBase::EnterState3,
                   &RPBsbSequenceBase::CalcState3);
    mState4.Set(this, &RPBsbSequenceBase::EnterState4,
                   &RPBsbSequenceBase::CalcState4);
    mState5.Set(this, &RPBsbSequenceBase::EnterState5,
                   &RPBsbSequenceBase::CalcState5);
}

RPBsbSequenceBase::~RPBsbSequenceBase() {}

void RPBsbSequenceBase::LoadResource() {
    mpCameras[0]->VF_0x10();
    mpCameras[1]->VF_0x10();
    mpGuide->VF_0x10();
    mpPitchGuide->VF_0x10();
}

void RPBsbSequenceBase::Reset() {
    RPUtlBaseSequence::Reset();

    unkFC = 0;
    mpJudge->Init();

    mpCameras[0]->VF_0x14();
    mpCameras[1]->VF_0x14();

    for (int i = 0; i < cTeamNum; i++) {
        mpCtrls[i]->Reset();
    }

    mpGuide->VF_0x14();
    mpPitchGuide->VF_0x14();
    unkEC->VF_0x14();
}

BOOL RPBsbSequenceBase::Update(f32) {
    return FALSE;
}

void RPBsbSequenceBase::CalcView() {}

void RPBsbSequenceBase::Exit() {
    mpCameras[0]->VF_0x24();
    mpCameras[1]->VF_0x24();
    mpGuide->VF_0x24();
    mpPitchGuide->VF_0x24();
}
