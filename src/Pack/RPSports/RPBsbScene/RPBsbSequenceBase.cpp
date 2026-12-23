#include <Pack/RPSports/RPBsbScene/RPBsbSequenceBase.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBatter.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCamera.h>
#include <Pack/RPSports/RPBsbScene/RPBsbConfig.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCtrl.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFeet2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbField.h>
#include <Pack/RPSports/RPBsbScene/RPBsbGameText2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbJudge.h>
// Declared before the layouts, whose vtables come first
#include <Pack/RPSports/RPBsbScene/RPBsbSoundActor.h>

#include <Pack/RPSports/RPBsbScene/RPBsbLytGuide.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytPitchGuide.h>
#include <Pack/RPSports/RPBsbScene/RPBsbPitcher.h>
#include <Pack/RPSports/RPBsbScene/RPBsbRemote.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSpeed2D.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsCpuData.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytGameStart.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerIntro.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>
#include <Pack/RPUtility/RPUtlMath.h>

#include <egg/math.h>

// TODO: Not linked yet, for three reasons:
// - CalcHitBall is a near match.
// - The weak VF_0x14 of RPSportsLytBase comes before LoadResource in the
//   original, and after it here.
// - The vtable of TRPSndActor2D<4,4> is empty in the original, because a unit
//   earlier in the link (probably RPBsbBall) provides it. That unit has to be
//   linked from source first.

// NOTE: The names of the static variables are guesses.

static f32 sIntroDelay = 40.0f;
static f32 sReadyDelay = 80.0f;
static f32 sReadyLength = 150.0f;
static f32 sHomerun0TextY = 25.0f;
static f32 sHomerun1TextY = 25.0f;

static f32 sAdviceSwingTime = 8.0f;
static f32 sAdviceEarlyTime = 8.75f;
static f32 sAdviceLateTime = 7.4f;

static f32 sGuidePitchInterval = 200.0f;
static f32 sGuideEndDelay = 40.0f;
static int sGuidePageLength = 20; // In seconds
static f32 sGuideBgmDelay = 80.0f;
static f32 sGuideBgmEnd = 60.0f;
static f32 sGuideBgmFade = 60.0f;

static f32 sBallTimeMax = 100000.0f;
static f32 sPitcherAngle = NW4R_MATH_PI * 0.75f;
static f32 sBatterAngle = -NW4R_MATH_PI * 0.25f;

static int sPitchBallStepNum = 20;
static int sHitBallStepNum = 10;
static f32 sGroundLimit = -10.0f;

static f32 sPlayBallTextY = 0.0f;
static f32 sGameSetTextY = 0.0f;
static f32 sReadyTime = 0.0f;
static f32 sResultTextY = 0.0f;

static RPUtlVec3 sSpeedPos(80.0f, 0.0f, 80.0f);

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
    : mpAdvice(NULL),
      mFrameStep(1.0f),
      mBallTime(0.0f),
      mTimer(0.0f),
      mStep(0),
      mpConfig(NULL),
      mpGameText(NULL),
      mpJudge(NULL),
      mpPitcher(NULL),
      mpBatter(NULL),
      mpBatters(NULL),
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

    mIntroState.Set(this, &RPBsbSequenceBase::EnterIntro,
                    &RPBsbSequenceBase::CalcIntro);
    mGuideState.Set(this, &RPBsbSequenceBase::EnterGuide,
                    &RPBsbSequenceBase::CalcGuide);
    mReadyState.Set(this, &RPBsbSequenceBase::EnterReady,
                    &RPBsbSequenceBase::CalcReady);
    mMainState.Set(this, &RPBsbSequenceBase::EnterMain,
                   &RPBsbSequenceBase::CalcMain);
    mFinishState.Set(this, &RPBsbSequenceBase::EnterFinish,
                     &RPBsbSequenceBase::CalcFinish);
    mEndState.Set(this, &RPBsbSequenceBase::EnterEnd,
                  &RPBsbSequenceBase::CalcEnd);
}

RPBsbSequenceBase::~RPBsbSequenceBase() {}

void RPBsbSequenceBase::Configure(RPBsbConfig* pConfig) {
    mpGameText = RPBsbGameText2D::GetInstance();
    mpConfig = pConfig;

    RPBsbRemote* pRemotes = pConfig->mpRemotes;
    RPBsbField* pField = pConfig->mpField;
    RPBsbCameraData* pCameraData0 = pConfig->mpCameraData0;
    RPBsbCameraData* pCameraData1 = pConfig->mpCameraData1;
    mpRemotes[0] = &pRemotes[0];
    mpRemotes[1] = &pRemotes[1];

    mpSound = new RPBsbSoundActor();

    RPUtlVec3 homePos = pField->GetHomePos();

    mpCameras[0] = new RPBsbCamera(pCameraData0, homePos, 0);
    mpCameras[0]->VF_0xC();
    mpCameras[1] = new RPBsbCamera(pCameraData1, homePos, 1);
    mpCameras[1]->VF_0xC();

    mpAdvice = new SwingAdvice();

    mpGuide = new Guide2D();
    mpGuide->VF_0xC();

    mpPitchGuide = new PitchGuide2D();
    mpPitchGuide->VF_0xC();
}

void RPBsbSequenceBase::LoadResource() {
    mpCameras[0]->VF_0x10();
    mpCameras[1]->VF_0x10();
    mpGuide->VF_0x10();
    mpPitchGuide->VF_0x10();
}

void RPBsbSequenceBase::Reset() {
    RPUtlBaseSequence::Reset();

    mStep = 0;
    mpJudge->Init();

    mpCameras[0]->VF_0x14();
    mpCameras[1]->VF_0x14();

    for (int i = 0; i < cTeamNum; i++) {
        mpCtrls[i]->Reset();
    }

    mpGuide->VF_0x14();
    mpPitchGuide->VF_0x14();
    mpAdvice->VF_0x14();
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

f32 RPBsbSequenceBase::GetReadyTime() {
    return sReadyTime;
}

void RPBsbSequenceBase::EnterIntro() {
    if (RPSportsStaticMem::instance()->mMode != 1) {
        mpCameras[0]->mpBatter = mpBatter;
        mpCameras[0]->SetMode(13);
    }

    mStep = 0;
    mTimer = 0.0f;
}

static inline GXColor GetWhite() {
    return (GXColor){255, 255, 255, 255};
}

static inline void OpenIntro() {
    RPSportsLytPlayerIntro* pIntro =
        RPSportsBaseScene::GetInstance()->GetLytPlayerIntro();
    if (pIntro != NULL) {
        pIntro->Open();
    }
}

static inline bool IsIntroClosed() {
    RPSportsLytPlayerIntro* pIntro =
        RPSportsBaseScene::GetInstance()->GetLytPlayerIntro();
    if (pIntro != NULL && pIntro->IsClosed()) {
        return true;
    }

    return false;
}

void RPBsbSequenceBase::CalcIntro() {
    int mode = RPSportsStaticMem::instance()->mMode;
    RPSportsWipeText3D* pWipe = RPSportsBaseScene::GetInstance()->GetWipeText3D();
    f32 step = mFrameStep;

    CalcBatter(step);
    mpPitcher->Move(step);

    mTimer += step;

    switch (mStep) {
    case 0: {
        if (mTimer > sIntroDelay) {
            mpSound->Start(78);

            if (mode == 1) {
                SetNextState(&mReadyState);
            } else {
                OpenIntro();
                mStep++;
            }
        }
        break;
    }

    case 1: {
        if (IsIntroClosed()) {
            pWipe->StartFade(5, 1, GetWhite());
            mStep++;
        }
        break;
    }

    case 2: {
        mpCameras[0]->SetMode(3);
        mpBatter->mIsLooking = false;

        if (IsNeedGuide()) {
            SetNextState(&mGuideState);
        } else {
            SetNextState(&mReadyState);
        }
        break;
    }
    }
}

void RPBsbSequenceBase::EnterGuide() {
    mTimer = 0.0f;
    mStep = 0;
    mpCameras[0]->SetMode(3);
    mpCtrls[1]->mpBall = mpBall;

    if (mpConfig->mGameType == RPBsbConfig::EGameType_Vs && IsNoCpu()) {
        if (mpBatter->mIsLeftHanded) {
            mpGuide->Start(RPBsbLytGuide::EPage_BatLeft,
                           RPBsbLytGuide::EPage_PitchLeft);
        } else {
            mpGuide->Start(RPBsbLytGuide::EPage_BatRight,
                           RPBsbLytGuide::EPage_PitchRight);
        }
    } else {
        if (mpBatter->mIsLeftHanded) {
            mpGuide->Start(RPBsbLytGuide::EPage_BatLeft, -1);
        } else {
            mpGuide->Start(RPBsbLytGuide::EPage_BatRight, -1);
        }
    }
}

void RPBsbSequenceBase::CalcGuide() {
    RPBsbCtrl* pCtrl = mpCtrls[1];
    RPBsbBall* pBall = mpBall;
    RPBsbField* pField = mpConfig->mpField;
    RPUtlVec3 ballPos = pBall->mpPhysics->GetPos();

    pCtrl->mpBall = pBall;
    pCtrl->CalcPitch(mFrameStep);

    RPBsbSequenceBase::CalcPlay(mFrameStep);

    switch (mStep) {
    case 0: {
        pCtrl->StartGuidePitch();
        mStep++;
        break;
    }

    case 1: {
        if (pCtrl->mIsReleased) {
            ResetBallTime(pBall);
            mTimer = 0.0f;
            mStep++;
        } else if (mpGuide->IsEnd()) {
            mStep = 3;
            mTimer = 0.0f;
        }

        if (RPSportsBaseScene::GetInstance()->IsSkipDemoAny()) {
            mpGuide->Skip();
            mStep = 4;
        }
        break;
    }

    case 2: {
        if (mpGuide->IsEnd()) {
            mStep++;
            mTimer = 0.0f;
        } else if (mTimer > sGuidePitchInterval) {
            mStep = 0;
        }

        if (pField->IsBehindHome(ballPos)) {
            pBall->Hide(false);
        }

        if (RPSportsBaseScene::GetInstance()->IsSkipDemoAny()) {
            mpGuide->Skip();
            mStep = 4;
        }
        break;
    }

    case 3: {
        if (mTimer > sGuideEndDelay) {
            SetNextState(&mReadyState);
        }
        break;
    }

    case 4: {
        if (mpGuide->IsEnd()) {
            mStep = 3;
            mTimer = 0.0f;
        }

        if (pField->IsBehindHome(ballPos)) {
            pBall->Hide(false);
        }
        break;
    }
    }

    mTimer += mFrameStep;
}

void RPBsbSequenceBase::EnterReady() {
    mStep = 0;
    mTimer = 0.0f;
}

void RPBsbSequenceBase::CalcReady() {
    f32 step = mFrameStep;
    RPBsbSequenceBase::CalcPlay(step);

    mTimer += step;

    switch (mStep) {
    case 0: {
        if (mTimer > sReadyDelay) {
            switch (mpConfig->mGameType) {
            case RPBsbConfig::EGameType_Homerun: {
                RPSportsBaseScene::GetInstance()->GetLytGameStart()->Start(68);
                break;
            }

            case RPBsbConfig::EGameType_Renzoku: {
                RPSportsBaseScene::GetInstance()->GetLytGameStart()->Start(69);
                break;
            }

            case RPBsbConfig::EGameType_Uchiwake: {
                RPSportsBaseScene::GetInstance()->GetLytGameStart()->Start(70);
                break;
            }
            }

            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 1: {
        if (mTimer > sReadyLength) {
            SetNextState(&mMainState);
        }
        break;
    }
    }
}

void RPBsbSequenceBase::EnterMain() {}

void RPBsbSequenceBase::CalcMain() {}

void RPBsbSequenceBase::EnterFinish() {}

void RPBsbSequenceBase::CalcFinish() {}

void RPBsbSequenceBase::EnterEnd() {}

void RPBsbSequenceBase::CalcEnd() {}

bool RPBsbSequenceBase::IsNoCpu() {
    return mpConfig->mCpuTeam == 0;
}

bool RPBsbSequenceBase::IsNeedGuide() {
    RPSportsPlayerMgr* pPlayerMgr = RPSportsPlayerMgr::GetInstance();
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    int player = pPlayerMgr->GetCurrentPlayer();
    int playerNum = pPlayerMgr->GetPlayerNum();

    if (mpConfig->mGameType == RPBsbConfig::EGameType_Vs) {
        if (IsNoCpu()) {
            f32 skill0 = pPlayerMgr->GetPlayer(0)->GetSkillLevel(0);
            f32 skill1 = pPlayerMgr->GetPlayer(1)->GetSkillLevel(0);
            if (skill0 <= 0.0f && skill1 <= 0.0f) {
                return true;
            }
        } else {
            if (pPlayerMgr->GetPlayer(0)->GetSkillLevel(0) <= 0.0f) {
                return true;
            }
        }
    } else if (pStaticMem->mMode != 1 && player == 0) {
        int total = 0;

        for (int i = 0; i < playerNum; i++) {
            RPSportsPlayer* pPlayer = pPlayerMgr->GetPlayer(i);
            int homerun = pPlayer->GetBsbHomerunRunsBest();
            int uchiwake = pPlayer->GetBsbUchiwakeBest();
            int renzoku = pPlayer->GetBsbRenzokuBest();
            total += homerun + uchiwake + renzoku;
        }

        if (total == 0) {
            return true;
        }
    }

    return false;
}

bool RPBsbSequenceBase::IsNeedAdvice() {
    RPSportsPlayerMgr* pPlayerMgr = RPSportsPlayerMgr::GetInstance();
    pPlayerMgr->GetCurrentPlayer();
    pPlayerMgr->GetPlayerNum();

    if (mpConfig->mGameType == RPBsbConfig::EGameType_Vs) {
        if (IsNoCpu()) {
            f32 skill0 = pPlayerMgr->GetPlayer(0)->GetSkillLevel(0);
            f32 skill1 = pPlayerMgr->GetPlayer(1)->GetSkillLevel(0);
            if (skill0 <= 300.0f && skill1 <= 300.0f) {
                return true;
            }
        } else {
            if (pPlayerMgr->GetPlayer(0)->GetSkillLevel(0) <= 300.0f) {
                return true;
            }
        }
    } else if (mpConfig->mGameType == RPBsbConfig::EGameType_Homerun) {
        int best = pPlayerMgr->GetPlayer(-1)->GetBsbHomerunRunsBest();
        if (best <= 5) {
            return true;
        }
    }

    return false;
}

void RPBsbSequenceBase::CreatePitcher() {
    RPSportsCpuData* pCpuData = RPSportsBaseScene::GetInstance()->GetCpuData();
    int id = RPUtlMath::RandI(pCpuData->GetNum());
    pCpuData->FindBsb(id);

    mpPitcher = new RPBsbPitcher();
    mpPitcher->mCpuID = id;
    mpPitcher->mIsCpu = TRUE;
    mpPitcher->SetTeam(1, -1);
    mpPitcher->unk114 = 1;
    mpPitcher->InitCpuHand();
    mpPitcher->LoadResource();
    mpPitcher->SetCtrl(mpCtrls[1]);
    mpCtrls[1]->SetPitcher(mpPitcher);
    mpCtrls[0]->mpRival = mpPitcher;
}

void RPBsbSequenceBase::StartPlay() {
    mpCameras[0]->Insert(0x4000, NULL);
    mpCameras[0]->mpBatter = mpBatter;
    mpCameras[0]->SetMode(3);
    mpCameras[1]->Insert(0x4000, NULL);

    mpJudge->Init();

    RPBsbField* pField = mpConfig->mpField;
    pField->unk5C = true;

    mpAdvice->mpJudge = mpJudge;
    mpAdvice->mpGameText = mpGameText;
    mpAdvice->mpField = pField;
}

void RPBsbSequenceBase::SetBatter(int no) {
    for (int i = 0; i < cBatterNum; i++) {
        mpBatters[i].Reset();
    }

    mpBatter = &mpBatters[no];
    mpBatter->mpPitcher = mpPitcher;
}

void RPBsbSequenceBase::ShowSpeed(RPBsbSpeed2D* pSpeed, RPBsbBall* pBall,
                                  int type) {
    if (pSpeed != NULL && !pSpeed->IsRegistered()) {
        RPUtlVec3 speedPos = GetSpeedPos();
        RPUtlVec3 pos = pBall->mpPhysics->GetPos();

        if (pos.x < speedPos.x && pos.z < speedPos.z) {
            RPUtlVec3 vel = pBall->mpPhysics->GetVel();
            pSpeed->Show(PSVECMag(vel), type);
        }
    }
}

void RPBsbSequenceBase::ShowFeet(RPBsbFeet2D* pFeet, RPBsbBall* pBall) {
    if (pFeet != NULL && !pFeet->IsRegistered()) {
        if (pBall->mpPhysics->mTime > 30.0f) {
            pFeet->Show();
        }
    }
}

RPUtlVec3 RPBsbSequenceBase::GetSpeedPos() {
    RPUtlVec3 pos;
    pos = sSpeedPos;
    return pos;
}

f32 RPBsbSequenceBase::GetFeetScale() {
    return 0.125f;
}

void RPBsbSequenceBase::ResetBallTime(RPBsbBall* pBall) {
    mBallTime = 0.0f;
    pBall->mpPhysics->mTime = 0.0f;
}

void RPBsbSequenceBase::CalcTime(f32 step) {
    f32 max = sBallTimeMax;
    f32 old = mBallTime;
    f32 time = old + step;
    mBallTime = time;

    if (time > max) {
        mBallTime = 0.0f;
    }
}

void RPBsbSequenceBase::SetPitcherPos(RPBsbAvatar* pPitcher) {
    RPUtlVec3 pos = mpConfig->mpField->GetPitchPos(1);

    EGG::Matrix34f mtx;
    RPUtlMath::Identity(&mtx);

    if (pPitcher->mIsLeftHanded) {
        RPUtlMath::RotXYZRad(&mtx, 0.0f, NW4R_MATH_PI + sPitcherAngle, 0.0f);
    } else {
        RPUtlMath::RotXYZRad(&mtx, 0.0f, sPitcherAngle, 0.0f);
    }

    mtx(0, 3) = pos.x;
    mtx(1, 3) = pos.y;
    mtx(2, 3) = pos.z;
    pPitcher->SetMtx(mtx);
}

void RPBsbSequenceBase::SetBatterPos(RPBsbAvatar* pBatter) {
    RPBsbField* pField = mpConfig->mpField;

    EGG::Matrix34f mtx;
    RPUtlMath::Identity(&mtx);

    if (pBatter->mIsLeftHanded) {
        RPUtlMath::RotXYZRad(&mtx, 0.0f, NW4R_MATH_PI + sBatterAngle, 0.0f);

        RPUtlVec3 pos = pField->GetBatPos(1);
        mtx(0, 3) = pos.x;
        mtx(1, 3) = pos.y;
        mtx(2, 3) = pos.z;
    } else {
        RPUtlMath::RotXYZRad(&mtx, 0.0f, sBatterAngle, 0.0f);

        RPUtlVec3 pos = pField->GetBatPos(0);
        mtx(0, 3) = pos.x;
        mtx(1, 3) = pos.y;
        mtx(2, 3) = pos.z;
    }

    pBatter->SetMtx(mtx);
}

void RPBsbSequenceBase::CalcCtrls(f32 step) {
    for (int i = 0; i < cTeamNum; i++) {
        if (mpCtrls[i] != NULL) {
            mpCtrls[i]->Calc(step);
        }
    }
}

void RPBsbSequenceBase::CalcPlay(f32 step) {
    CalcBall(mpBall, step);
    mpPitcher->Move(step);

    SetJudgeInput(mpJudge->mpInput);
    mpJudge->Update();
}

void RPBsbSequenceBase::CalcBatter(f32 step) {
    mpBatter->mpBall = NULL;
    mpBatter->CalcSwing(false, step, 0.0f);
}

void RPBsbSequenceBase::CalcPitchBall(RPBsbBall* pBall, f32 step) {
    RPBsbBallPhysics* pPhysics;
    RPBsbBatter* pBatter = mpBatter;
    pPhysics = pBall->mpPhysics;
    RPBsbField* pField = mpConfig->mpField;

    static RPBsbKCol::Result sHit;

    int stepNum = sPitchBallStepNum;
    f32 subStep = step / stepNum;
    f32 time = 0.0f;

    pBatter->mpBall = pBall;

    for (int i = 0; i < stepNum; i++) {
        pBall->Calc(subStep);
        pBatter->CalcSwing(false, subStep, time);

        if (pPhysics->unkAC) {
            pPhysics->unkAB = false;
            ResetBallTime(pBall);
            pBall->SetHitEffect(true);
            break;
        }

        time += subStep;
    }

    if (pField->CheckBall(&sHit, pBall)) {
        pPhysics->unkAA = true;
        pBall->mpHit->attribute = sHit.attribute;
    }
}

// TODO: Near match. The registers of pPhysics and stepNum are swapped (r27 and
// r28). Other declaration orders, copies of the locals and loop forms were
// tried.
void RPBsbSequenceBase::CalcHitBall(RPBsbBall* pBall, f32 step) {
    RPBsbBallPhysics* pPhysics = pBall->mpPhysics;
    RPBsbField* pField = mpConfig->mpField;

    static RPBsbKCol::Result sHit;

    int stepNum = sHitBallStepNum;
    f32 subStep = step / stepNum;
    bool isHit = false;
    f32 time = 0.0f;

    for (int i = 0; i < stepNum; i++) {
        pBall->Calc(subStep);

        if (pBall->mIsVisible && pField->CheckBall(&sHit, pBall)) {
            isHit = true;
            pBall->mpHit->attribute = sHit.attribute;
        }

        time += subStep;
    }

    if (isHit) {
        pPhysics->unkAA = true;
    }
}

void RPBsbSequenceBase::CalcBall(RPBsbBall* pBall, f32 step) {
    if (!pBall->mpPhysics->mIsFlying) {
        CalcPitchBall(pBall, step);
    } else {
        CalcHitBall(pBall, step);
        mpBatter->CalcSwing(false, step, 0.0f);
    }
}

void RPBsbSequenceBase::SetJudgeInput(RPBsbJudge::Input* pInput) {
    pInput->pPitcher = mpPitcher;
    pInput->pBatter = mpBatter;
    pInput->pBall = mpBall;
    pInput->unk20 = -1;
}

BOOL RPBsbSequenceBase::IsFoul(RPBsbBall* pBall, BOOL landing) {
    RPBsbBallPhysics* pPhysics = pBall->mpPhysics;
    RPUtlVec3 pos = pPhysics->GetPos();
    RPBsbField* pField = mpConfig->mpField;

    if (pField != NULL) {
        if (pPhysics->unkAB || landing) {
            return pField->IsFoulFly(pos);
        }

        return pField->IsFoulGround(pos);
    }

    return FALSE;
}

void RPBsbSequenceBase::StartSound(u32 id) {
    mpSound->Start(id);
}

void RPBsbSequenceBase::StartOutSound(int num) {
    switch (num) {
    case 1: {
        mpSound->Start(85);
        break;
    }

    case 2: {
        mpSound->Start(91);
        break;
    }

    case 3: {
        mpSound->Start(92);
        break;
    }
    }
}

void RPBsbSequenceBase::StartHomerunSound(BOOL normal) {
    if (!normal) {
        mpSound->Start(84);
        RPSndAudioMgr::GetInstance()->startFanfare(74);
    } else {
        mpSound->Start(95);
        RPSndAudioMgr::GetInstance()->startFanfare(75);
    }
}

void RPBsbSequenceBase::StartStream(int type) {
    switch (type) {
    case 0: {
        RPSndAudioMgr::GetInstance()->playStreamOnce(66);
        break;
    }

    case 1: {
        break;
    }
    }
}

void RPBsbSequenceBase::StartFanfare(u32 id) {
    RPSndAudioMgr::GetInstance()->startFanfare(id);
}

void RPBsbSequenceBase::StopStream(int frames) {
    RPSndAudioMgr::GetInstance()->stopStream(frames);
}

void RPBsbSequenceBase::StartSystemSe(u32 id) {
    RPSndAudioMgr::GetInstance()->playSystemSe(id);
}

bool RPBsbSequenceBase::IsBelowGround(const nw4r::math::VEC3& rPos) {
    return rPos.y < sGroundLimit;
}

void RPBsbSequenceBase::StartTextHomerun0() {
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();
    if (pWipe != NULL) {
        pWipe->StartText(4, RPSportsText3D::EType_HomeRun0, false, 0.0f,
                         sHomerun0TextY);
    }
}

void RPBsbSequenceBase::StartTextHomerun1() {
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();
    if (pWipe != NULL) {
        pWipe->StartText(4, RPSportsText3D::EType_HomeRun1, false, 0.0f,
                         sHomerun1TextY);
    }
}

void RPBsbSequenceBase::StartTextPlayBall() {
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();
    if (pWipe != NULL) {
        pWipe->StartText(4, RPSportsText3D::EType_PlayBall, false, 0.0f,
                         sPlayBallTextY);
    }
}

void RPBsbSequenceBase::StartTextGameSet() {
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();
    if (pWipe != NULL) {
        pWipe->StartText(4, RPSportsText3D::EType_GameSet, false, 0.0f,
                         sGameSetTextY);
    }
}

void RPBsbSequenceBase::StartTextResult(int view, int result, bool sound) {
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();
    if (pWipe != NULL) {
        switch (result) {
        case -1: {
            pWipe->StartText(view, RPSportsText3D::EType_Lose, sound, 0.0f,
                             sResultTextY);
            break;
        }

        case 0: {
            pWipe->StartText(view, RPSportsText3D::EType_Tie, sound, 0.0f,
                             sResultTextY);
            break;
        }

        case 1: {
            pWipe->StartText(view, RPSportsText3D::EType_Win, sound, 0.0f,
                             sResultTextY);
            break;
        }
        }
    }
}

void RPBsbSequenceBase::Draw2D() {}

void RPBsbSequenceBase::SysDraw() {}

void RPBsbSequenceBase::DrawBefore() {}

void RPBsbSequenceBase::DrawOpa() {
    if (mpPitcher != NULL) {
        mpPitcher->Draw();
    }
}

void RPBsbSequenceBase::DrawXlu() {}

void RPBsbSequenceBase::DrawShadow() {
    mpBall->DrawShadow();
}

void RPBsbSequenceBase::DrawSubView() {}

RPBsbSequenceBase::SwingAdvice::~SwingAdvice() {}

void RPBsbSequenceBase::SwingAdvice::VF_0x14() {
    mStep = cStep_None;
    mTimer = 0.0f;
}

BOOL RPBsbSequenceBase::SwingAdvice::VF_0x18() {
    u32 flags = mpJudge->mFlags;
    RPBsbBallPhysics* pPhysics = mpBall->mpPhysics;
    RPUtlVec3 pos = pPhysics->GetPos();
    BOOL isSlow = mpCtrl->mPitch.type == RPBsbPitchParam::EType_Splitter;
    f32 timing = mpBatter->mSwingTiming;

    switch (mStep) {
    case cStep_None: {
        mTimer = 0.0f;
        break;
    }

    case cStep_Pitch: {
        if (isSlow) {
            break;
        }

        if (mpBatter->mIsSwing) {
            if (timing >= sAdviceSwingTime) {
                static RPUtlVec3 sBasePos(4.5f, 0.0f, 4.5f);

                if (pos.x + pos.z + -1.0f * sBasePos.x + -1.0f * sBasePos.z >
                    0.0f) {
                    mStep = cStep_Early;
                } else {
                    mStep = cStep_Late;
                }
            } else if (pPhysics->unkAC) {
                mStep = cStep_Late;
            }
        } else if (flags & RPBsbJudge::cFlag_Catcher) {
            if (mpBatter->mIsSwing) {
                mTextId = 5;
                mTimer = 0.0f;
                mStep = cStep_Text;
            } else {
                mStep = cStep_Wait;
            }
        }
        break;
    }

    case cStep_Early: {
        if (pPhysics->mIsFlying) {
            if (timing > sAdviceEarlyTime && !IsInField()) {
                mTextId = 4;
                mTimer = 20.0f;
                mStep = cStep_Text;
            } else {
                mStep = cStep_Wait;
            }
        } else if (flags & RPBsbJudge::cFlag_Catcher) {
            mTextId = 3;
            mTimer = 0.0f;
            mStep = cStep_Text;
        }
        break;
    }

    case cStep_Late: {
        if (pPhysics->mIsFlying) {
            if (timing < sAdviceLateTime && !IsInField()) {
                mTextId = 6;
                mTimer = 20.0f;
                mStep = cStep_Text;
            } else {
                mStep = cStep_Wait;
            }
        } else if (flags & RPBsbJudge::cFlag_Catcher) {
            mTextId = 5;
            mTimer = 0.0f;
            mStep = cStep_Text;
        }
        break;
    }

    case cStep_Text: {
        if (mTimer < 0.0f) {
            mpGameText->Show(mTextId, false);
            mStep = cStep_Wait;
        }
        break;
    }

    case cStep_Wait: {
        if (!mpGameText->IsShown(mTextId)) {
            mStep = cStep_End;
        }
        break;
    }

    case cStep_End: {
        break;
    }
    }

    mTimer -= 1.0f;
    return FALSE;
}

void RPBsbSequenceBase::SwingAdvice::Start(RPBsbBatter* pBatter,
                                           RPBsbBall* pBall,
                                           RPBsbCtrl* pCtrl) {
    mpBatter = pBatter;
    mpBall = pBall;
    mStep = cStep_Pitch;
    mpCtrl = pCtrl;
    Insert(0x4000, NULL);
}

void RPBsbSequenceBase::SwingAdvice::Stop() {
    mStep = cStep_None;
}

BOOL RPBsbSequenceBase::SwingAdvice::IsInField() const {
    return mpField->IsInAngle(mpBall, 180.0f);
}

RPBsbSequenceBase::Guide2D::Guide2D()
    : mpLyt(NULL),
      mStep(cStep_Start),
      mCurrentPage(-1),
      mIsBgm(false),
      mTimer(-1.0f) {
    mpLyt = new RPBsbLytGuide();
    mPage = -1;
    mNextPage = -1;
}

RPBsbSequenceBase::Guide2D::~Guide2D() {}

void RPBsbSequenceBase::Guide2D::VF_0xC() {
    mpLyt->Create();
}

void RPBsbSequenceBase::Guide2D::VF_0x10() {
    mpLyt->LoadResource();
}

void RPBsbSequenceBase::Guide2D::VF_0x14() {
    mpLyt->Reset();
    mStep = cStep_Start;
}

BOOL RPBsbSequenceBase::Guide2D::VF_0x18() {
    mpLyt->Calc();
    mTimer += 1.0f;

    switch (mStep) {
    case cStep_Start: {
        if (mPage >= 0) {
            StartPage(mPage);
            mStep = cStep_Play;
        }
        break;
    }

    case cStep_Play: {
        if (mTimer > sGuideBgmDelay) {
            if (!mIsBgm) {
                RPSndAudioMgr::GetInstance()->startWaveSound("Bgm_Tutorial");
                mIsBgm = true;
            }

            mStep = cStep_Wait;
        }
        break;
    }

    case cStep_Wait: {
        if (!mpLyt->IsShown()) {
            if (mNextPage < 0) {
                Remove();
                mStep = cStep_End;
            } else {
                mStep = cStep_StartNext;
            }
        }
        break;
    }

    case cStep_StartNext: {
        if (mNextPage >= 0) {
            StartPage(mNextPage);
            mStep = cStep_WaitNext;
        }
        break;
    }

    case cStep_WaitNext: {
        if (!mpLyt->IsShown()) {
            mStep = cStep_End;
            Remove();
        }
        break;
    }

    case cStep_Skip: {
        if (!mpLyt->IsShown()) {
            mStep = cStep_End;
            Remove();
        }
        break;
    }

    case cStep_End: {
        break;
    }
    }

    if (mIsBgm && mTimer > mLength - sGuideBgmEnd) {
        StopBgm();
    }

    return FALSE;
}

BOOL RPBsbSequenceBase::Guide2D::VF_0x1C() {
    if (GetConfig().unk14 == RPGrpRenderer::GetCurrentViewID() &&
        RPGrpRenderer::GetDrawPass() == 5 && mpLyt != NULL) {
        mpLyt->Draw();
    }

    return FALSE;
}

void RPBsbSequenceBase::Guide2D::VF_0x24() {
    mpLyt->Exit();
}

void RPBsbSequenceBase::Guide2D::Start(int page, int nextPage) {
    Insert(0x4000, NULL);

    mStep = cStep_Start;
    mPage = page;
    mNextPage = nextPage;
    mIsBgm = false;
    mTimer = 0.0f;
    mLength = 60.0f * sGuidePageLength;

    if (nextPage >= 0) {
        mLength = 2.0f * mLength;
    }
}

void RPBsbSequenceBase::Guide2D::StopBgm() {
    RPSndAudioMgr::GetInstance()->stopWaveSound(
        static_cast<int>(sGuideBgmFade));
    mIsBgm = false;
}

void RPBsbSequenceBase::Guide2D::Skip() {
    if (mStep != cStep_End) {
        mStep = cStep_Skip;
        mpLyt->End();

        if (mIsBgm) {
            StopBgm();
        }
    }
}

void RPBsbSequenceBase::Guide2D::StartPage(int page) {
    int frames = sGuidePageLength * 60;
    mCurrentPage = page;

    switch (page) {
    case RPBsbLytGuide::EPage_BatRight: {
        mpLyt->Start(RPBsbLytGuide::EPage_BatRight, frames);
        break;
    }

    case RPBsbLytGuide::EPage_PitchRight: {
        mpLyt->Start(RPBsbLytGuide::EPage_PitchRight, frames);
        break;
    }

    case RPBsbLytGuide::EPage_BatLeft: {
        mpLyt->Start(RPBsbLytGuide::EPage_BatLeft, frames);
        break;
    }

    case RPBsbLytGuide::EPage_PitchLeft: {
        mpLyt->Start(RPBsbLytGuide::EPage_PitchLeft, frames);
        break;
    }
    }
}

RPBsbSequenceBase::PitchGuide2D::PitchGuide2D()
    : mpLyt(NULL), mStep(cStep_None) {
    mpLyt = new RPBsbLytPitchGuide();
    unk1C = -1;
}

RPBsbSequenceBase::PitchGuide2D::~PitchGuide2D() {}

void RPBsbSequenceBase::PitchGuide2D::VF_0xC() {
    mpLyt->Create();
}

void RPBsbSequenceBase::PitchGuide2D::VF_0x10() {
    mpLyt->LoadResource();
}

void RPBsbSequenceBase::PitchGuide2D::VF_0x14() {
    mpLyt->Reset();
    mStep = cStep_None;
}

BOOL RPBsbSequenceBase::PitchGuide2D::VF_0x18() {
    mpLyt->Calc();

    switch (mStep) {
    case cStep_None: {
        break;
    }

    case cStep_StartIn: {
        mpLyt->Start(0, -1);
        mStep = cStep_Shown;
        break;
    }

    case cStep_Shown: {
        break;
    }

    case cStep_StartOut: {
        mpLyt->End(0);
        mStep = cStep_Out;
        break;
    }

    case cStep_Out: {
        if (!mpLyt->IsShown()) {
            mStep = cStep_None;
            Remove();
        }
        break;
    }
    }

    return FALSE;
}

BOOL RPBsbSequenceBase::PitchGuide2D::VF_0x1C() {
    if (GetConfig().unk14 == RPGrpRenderer::GetCurrentViewID() &&
        RPGrpRenderer::GetDrawPass() == 5 && mpLyt != NULL) {
        mpLyt->Draw();
    }

    return FALSE;
}

void RPBsbSequenceBase::PitchGuide2D::VF_0x24() {
    mpLyt->Exit();
}

void RPBsbSequenceBase::PitchGuide2D::Show() {
    Insert(0x4000, NULL);

    if (mStep == cStep_None) {
        mStep = cStep_StartIn;
    }
}

void RPBsbSequenceBase::PitchGuide2D::Hide() {
    if (mStep == cStep_Shown) {
        mStep = cStep_StartOut;
    }
}
