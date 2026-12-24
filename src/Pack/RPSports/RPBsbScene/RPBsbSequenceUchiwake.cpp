#include <Pack/RPSports/RPBsbScene/RPBsbSequenceUchiwake.h>

#include <Pack/RPSports/RPBsbScene/RPBsbAreaHit2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBatter.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCamera.h>
#include <Pack/RPSports/RPBsbScene/RPBsbConfig.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCtrl.h>
#include <Pack/RPSports/RPBsbScene/RPBsbField.h>
#include <Pack/RPSports/RPBsbScene/RPBsbGameText2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbJudge.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytAreaHit.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytResult.h>
#include <Pack/RPSports/RPBsbScene/RPBsbPitcher.h>
#include <Pack/RPSports/RPBsbScene/RPBsbRemote.h>
#include <Pack/RPSports/RPBsbScene/RPBsbResult2D.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytGameStart.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsScore.h>
#include <Pack/RPUtility/RPUtlMath.h>
#include <Pack/RPUtility/RPUtlResourceManager.h>

// NOTE: The names of the static variables are guesses.

static const char* ARROW_A_FILE = "model/G3D/bbl_Arrow_A.brres";
static const char* ARROW_B_FILE = "model/G3D/bbl_Arrow_B.brres";
static const char* AREA_A_FILE = "model/G3D/bbl_RangeBoard_A.brres";
static const char* AREA_B_FILE = "model/G3D/bbl_RangeBoard_B.brres";
static const char* AREA_C_FILE = "model/G3D/bbl_RangeBoard_C.brres";
static const char* ARROW_A_MODEL = "bbl_Arrow_A";
static const char* ARROW_B_MODEL = "bbl_Arrow_B";
static const char* AREA_A_MODEL = "bbl_RangeBoard_A";
static const char* AREA_B_MODEL = "bbl_RangeBoard_B";
static const char* AREA_C_MODEL = "bbl_RangeBoard_C";

static int sBallNum = 10;
static f32 sAreaInLength = 120.0f;
static f32 sAreaOutLength = 100.0f;
static f32 sMaxHitTime = 120.0f;
static f32 sJudgeLength = 120.0f;
static f32 sFinishDelay = 60.0f;
static f32 sFinishLength = 120.0f;

// Widths of the areas in degrees, for the models and for the points
static f32 sModelAngleA = 10.0f;
static f32 sModelAngleB = 40.0f;
static f32 sModelAngleC = 80.0f;
static f32 sJudgeAngleA = 10.0f;
static f32 sJudgeAngleB = 36.0f;
static f32 sJudgeAngleC = 78.0f;
// Angle between the center and the areas at the sides
static f32 sSideAngle = 30.0f;

static f32 sMissDelay = 0.0f;

RPBsbAreaModel::~RPBsbAreaModel() {}

void RPBsbAreaModel::Load(const char* pFileName, const char* pModelName,
                          const char* /* pLabel */) {
    RPUtlModelDebug::Load(pFileName, pModelName,
                          RPUtlResourceManager::EArchive_GameCommon, 0, 0);
}

void RPBsbAreaModel::LoadShp(const char* pFileName, const char* pModelName,
                             const char* /* pLabel */) {
    LoadAnm(pFileName, pModelName, RPGrpModelAnm::Anm_Shp, 1, 0x7000, 0.0f);
}

void RPBsbAreaModel::LoadTexSrt(const char* pFileName, const char* pModelName,
                                const char* /* pLabel */) {
    LoadAnm(pFileName, pModelName, RPGrpModelAnm::Anm_TexSrt, 0, 0, 1.0f);
}

void RPBsbAreaModel::Reset() {
    mIsVisible = false;
    RPUtlMath::Identity(&mMtx);
}

void RPBsbAreaModel::Calc() {
    static RPUtlVec3 sScale(1.0f, 1.0f, 1.0f);

    SetMtx(sScale, mMtx);
    RPUtlModelDebug::Calc();
}

void RPBsbAreaModel::Entry() {
    UpdateFrame();

    if (mIsVisible) {
        RPUtlModelDebug::Entry();
    }
}

RPBsbSequenceUchiwake::RPBsbSequenceUchiwake()
    : mpAreaHit2D(NULL),
      mpResult2D(NULL),
      mpLytAreaHit(NULL),
      mpLytResult(NULL),
      mBallCount(0),
      mArea(-1),
      mPoint(0),
      mScore(0),
      mAngleSum(0),
      unk278(0.0f) {
    for (int i = 0; i < EModel_Max; i++) {
        mpModels[i] = NULL;
    }

    mSetupState.Set(this, &RPBsbSequenceUchiwake::EnterSetup,
                    &RPBsbSequenceUchiwake::CalcSetup);
    mAreaState.Set(this, &RPBsbSequenceUchiwake::EnterArea,
                   &RPBsbSequenceUchiwake::CalcArea);
    mPitchWaitState.Set(this, &RPBsbSequenceUchiwake::EnterPitchWait,
                        &RPBsbSequenceUchiwake::CalcPitchWait);
    mPitchState.Set(this, &RPBsbSequenceUchiwake::EnterPitch,
                    &RPBsbSequenceUchiwake::CalcPitch);
    mHitState.Set(this, &RPBsbSequenceUchiwake::EnterHit,
                  &RPBsbSequenceUchiwake::CalcHit);
    mJudgeState.Set(this, &RPBsbSequenceUchiwake::EnterJudge,
                    &RPBsbSequenceUchiwake::CalcJudge);
}

RPBsbSequenceUchiwake::~RPBsbSequenceUchiwake() {}

void RPBsbSequenceUchiwake::Configure(RPBsbConfig* pConfig) {
    RPSportsPlayerMgr* pPlayerMgr = RPSportsPlayerMgr::GetInstance();

    RPBsbSequenceBase::Configure(pConfig);

    RPUtlVec3 homePos = pConfig->mpField->GetHomePos();

    mpJudge = new RPBsbJudge();
    mpJudge->SetHomePos(homePos);
    mpJudge->mpSequence = this;

    mpCtrls[0] = new RPBsbPlayerCtrl(mpRemotes[0]);
    mpCtrls[0]->mpConfig = pConfig;
    mpCtrls[1] = new RPBsbCpuCtrl();
    mpCtrls[1]->mpConfig = pConfig;

    mpBatters = new RPBsbBatter[cBatterNum];

    for (int i = 0; i < cBatterNum; i++) {
        RPBsbBatter* pBatter = &mpBatters[i];

        pBatter->mIsCpu = FALSE;
        pBatter->SetTeam(i, RPSportsPlayerMgr::GetInstance()->GetChannel(i));
        pBatter->mPosition = 0;
        pBatter->LoadResource();
        pBatter->SetCtrl(mpCtrls[0]);
        pBatter->mHomePlatePos = homePos;
        pBatter->mIsLeftHanded = pPlayerMgr->GetPlayer(i)->GetHandSecondary();
    }

    CreatePitcher();

    mpBall = new RPBsbBall();
    mpBall->Create();

    RPBsbBall* pBall = mpBall;
    pBall->mScale.x = 1.0f;
    pBall->mScale.y = 1.0f;
    pBall->mScale.z = 1.0f;

    mpLytAreaHit = new RPBsbLytAreaHit();
    mpLytAreaHit->OnConfigure();

    mpAreaHit2D = new RPBsbAreaHit2D();
    mpAreaHit2D->OnConfigure();
    mpAreaHit2D->mpLyt = mpLytAreaHit;

    mpLytResult = new RPBsbLytResult();

    mpResult2D = new RPBsbResult2D();
    mpResult2D->OnConfigure();
    mpResult2D->mpLyt = mpLytResult;

    for (int i = 0; i < EModel_Max; i++) {
        mpModels[i] = new RPBsbAreaModel();
    }
}

void RPBsbSequenceUchiwake::LoadResource() {
    RPBsbSequenceBase::LoadResource();

    mpResult2D->OnLoadResource();
    mpAreaHit2D->OnLoadResource();
    mpBall->LoadResource();

    for (int i = 0; i < cBatterNum; i++) {
        mpBatters[i].Create();
    }

    mpPitcher->Create();

    mpLytResult->Load(RPUtlResourceManager::instance()->GetArchive(
        RPUtlResourceManager::EArchive_GameLocal));
    mpLytAreaHit->OnLoadResource();

    // Labels: "arrow", "stick", "area A", "area B" and "area C"
    mpModels[EModel_Arrow]->Load(ARROW_A_FILE, ARROW_A_MODEL, "\x96\xEE\x88\xF3");
    mpModels[EModel_Stick]->LoadTexSrt(ARROW_B_FILE, ARROW_B_MODEL, "\x96\x5F");
    mpModels[EModel_AreaA]->LoadShp(AREA_A_FILE, AREA_A_MODEL,
                                    "\x83\x47\x83\x8A\x83\x41\x82\x60");
    mpModels[EModel_AreaB]->LoadShp(AREA_B_FILE, AREA_B_MODEL,
                                    "\x83\x47\x83\x8A\x83\x41\x82\x61");
    mpModels[EModel_AreaC]->LoadShp(AREA_C_FILE, AREA_C_MODEL,
                                    "\x83\x47\x83\x8A\x83\x41\x82\x62");
}

void RPBsbSequenceUchiwake::Reset() {
    RPBsbSequenceBase::Reset();

    mpBall->Reset();

    int player = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    SetBatter(player);
    mpRemotes[0]->mChannel =
        RPSportsPlayerMgr::GetInstance()->GetChannel(player);

    mpPitcher->Reset();

    mpAreaHit2D->OnReset();
    mpResult2D->OnReset();
    mpLytAreaHit->OnReset();
    mpLytResult->Reset();

    mArea = -1;
    mPoint = 0;
    mIsMiss = false;
    SetMarksVisible(false);

    RPUtlMath::Identity(&unk218);
    mStickScale.x = 1.0f;
    mStickScale.y = 1.0f;
    mStickScale.z = 1.0f;

    mpModels[EModel_AreaC]->SetPriority(6);
    mpModels[EModel_AreaB]->SetPriority(7);
    mpModels[EModel_AreaA]->SetPriority(8);
    mpModels[EModel_Stick]->SetPriority(9);
    mpModels[EModel_Arrow]->SetPriority(10);

    for (int i = 0; i < EModel_Max; i++) {
        mpModels[i]->Reset();
    }
}

BOOL RPBsbSequenceUchiwake::Update(f32 step) {
    mFrameStep = step;
    Calc();

    for (int i = 0; i < EModel_Max; i++) {
        mpModels[i]->Calc();
    }

    CalcTime(step);

    return IsCurrentState(&mEndState);
}

void RPBsbSequenceUchiwake::CalcView() {
    RPBsbSequenceBase::CalcView();

    mpPitcher->CalcFace();
    mpBatter->CalcFace();
    mpJudge->CalcView();
    mpBall->CalcView();

    for (int i = 0; i < EModel_Max; i++) {
        mpModels[i]->Entry();
    }
}

void RPBsbSequenceUchiwake::DrawOpa() {
    mpPitcher->Draw();
}

void RPBsbSequenceUchiwake::DrawXlu() {}

void RPBsbSequenceUchiwake::DrawShadow() {
    mpBall->DrawShadow();
}

void RPBsbSequenceUchiwake::Exit() {
    RPBsbSequenceBase::Exit();

    mpAreaHit2D->OnExit();
    mpResult2D->OnExit();
    mpLytAreaHit->OnExit();
}

u32 RPBsbSequenceUchiwake::GetPhysicalScore() {
    return static_cast<u16>(mScore * 10);
}

void RPBsbSequenceUchiwake::StoreResult() {
    RPSportsPlayerMgr* pPlayerMgr = RPSportsPlayerMgr::GetInstance();

    RPSportsScore score;
    score.SetValue(0, mScore);

    pPlayerMgr->SetScore(score, -1);
}

void RPBsbSequenceUchiwake::CalcInit() {
    SetNextState(&mSetupState);
}

void RPBsbSequenceUchiwake::EnterSetup() {}

void RPBsbSequenceUchiwake::CalcSetup() {
    Setup();
    SetNextState(&mIntroState);
}

void RPBsbSequenceUchiwake::EnterMain() {
    mpAreaHit2D->Show();
    mpBall->Reset();
}

void RPBsbSequenceUchiwake::CalcMain() {
    CalcBatter(mFrameStep);
    mpPitcher->Move(mFrameStep);

    SetNextState(&mAreaState);
}

void RPBsbSequenceUchiwake::EnterArea() {
    mStep = 0;
    mTimer = 0.0f;
    SetMarksVisible(false);
}

void RPBsbSequenceUchiwake::CalcArea() {
    BOOL isLeftHanded =
        RPSportsPlayerMgr::GetInstance()->GetPlayer(-1)->GetHandSecondary();
    f32 step = mFrameStep;

    CalcBatter(step);
    mpPitcher->Move(step);
    mTimer += step;

    switch (mStep) {
    case 0: {
        int area;

        if (mBallCount < 4) {
            area = EArea_Center;
        } else if (mBallCount < 7) {
            area = EArea_0;
            if (isLeftHanded) {
                area = EArea_2;
            }
        } else {
            area = EArea_2;
            if (isLeftHanded) {
                area = EArea_0;
            }
        }

        if (mArea == area) {
            SetNextState(&mPitchWaitState);
        } else {
            mArea = area;
            ShowArea(area);
            mpCameras[0]->SetMode(7);
            StartSystemSe(39);
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 1: {
        if (mTimer > sAreaInLength) {
            mpCameras[0]->SetMode(8);
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 2: {
        if (mTimer > sAreaOutLength) {
            SetNextState(&mPitchWaitState);
        }
        break;
    }
    }
}

void RPBsbSequenceUchiwake::EnterPitchWait() {
    RPBsbBall* pBall = mpBall;
    pBall->Reset();

    RPBsbCpuCtrl* pCtrl = static_cast<RPBsbCpuCtrl*>(mpCtrls[1]);
    pCtrl->mpBall = pBall;
    pCtrl->SelectPitchUchiwake();

    mpJudge->Start();
    ResetBallTime(pBall);
}

void RPBsbSequenceUchiwake::CalcPitchWait() {
    CalcPlay(mFrameStep);

    if (mpPitcher->mIsReleased) {
        SetNextState(&mPitchState);
    }
}

void RPBsbSequenceUchiwake::EnterPitch() {
    mBallCount++;
    mpAreaHit2D->PlayOff(sBallNum - mBallCount);
    mIsMiss = false;
}

void RPBsbSequenceUchiwake::CalcPitch() {
    RPBsbBallPhysics* pPhysics;
    RPBsbBall* pBall = mpBall;
    pPhysics = pBall->mpPhysics;
    RPUtlVec3 pos = pPhysics->GetPos();
    RPBsbField* pField = mpConfig->mpField;

    CalcPlay(mFrameStep);

    if (pPhysics->mIsJustHit) {
        if (mpBatter->mIsSwing) {
            mIsMiss = false;
        } else {
            mIsMiss = true;
        }

        SetNextState(&mHitState);
    } else if (pField->IsBehindHome(pos)) {
        pBall->Hide(false);
        pBall->PlayMittSound();
        mTimer = sMissDelay;
        SetNextState(&mJudgeState);
    }
}

void RPBsbSequenceUchiwake::EnterHit() {
    mStep = 0;
    mTimer = 0.0f;

    if (!mIsMiss) {
        SetMarksVisible(true);
    }
}

void RPBsbSequenceUchiwake::CalcHit() {
    RPBsbBall* pBall = mpBall;
    RPBsbBallPhysics* pPhysics = pBall->mpPhysics;
    RPBsbKCol::Result* pHit = pBall->mpHit;

    CalcPlay(mFrameStep);
    mTimer += mFrameStep;

    switch (mStep) {
    case 0: {
        mBallPos = pPhysics->GetPos();

        if (pPhysics->mIsTouching) {
            switch (static_cast<int>(pHit->attribute)) {
            case 1:
            case 2:
            case 3:
            case 6:
            case 7: {
                break;
            }

            case 4: {
                mStep++;
                break;
            }

            case 5:
            default: {
                mStep++;
                break;
            }
            }
        }
        break;
    }

    case 1: {
        break;
    }
    }

    if (mTimer > sMaxHitTime) {
        SetNextState(&mJudgeState);
    }

    CalcMarks(pPhysics->GetPos(), mBallPos);
}

void RPBsbSequenceUchiwake::EnterJudge() {
    if (mIsMiss) {
        mPoint = 0;
    } else {
        JudgeArea(mBallPos, mArea);
    }

    mpAreaHit2D->PlayHit(sBallNum - mBallCount, mPoint);

    switch (mPoint) {
    case 3: {
        StartSystemSe(44);
        StartSystemSe(61);
        StartSound(98);
        break;
    }

    case 2: {
        StartSystemSe(45);
        StartSystemSe(60);
        StartSound(97);
        break;
    }

    case 1: {
        StartSystemSe(46);
        StartSystemSe(59);
        StartSound(96);
        break;
    }

    case 0: {
        StartSystemSe(43);
        StartSystemSe(62);
        break;
    }
    }

    mStep = 0;
}

void RPBsbSequenceUchiwake::CalcJudge() {
    RPBsbBallPhysics* pPhysics = mpBall->mpPhysics;

    CalcPlay(mFrameStep);
    mTimer += mFrameStep;

    switch (mStep) {
    case 0: {
        if (!mpGameText->IsAnyShown()) {
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 1: {
        if (mTimer > sJudgeLength) {
            if (sBallNum - mBallCount == 0) {
                SetNextState(&mFinishState);
            } else {
                SetNextState(&mAreaState);
            }
        }
        break;
    }
    }

    CalcMarks(pPhysics->GetPos(), mBallPos);
}

void RPBsbSequenceUchiwake::EnterFinish() {
    mStep = 0;
    mTimer = 0.0f;
    mpAreaHit2D->Hide();
    SetMarksVisible(false);
}

void RPBsbSequenceUchiwake::CalcFinish() {
    CalcPlay(mFrameStep);
    mTimer += mFrameStep;

    switch (mStep) {
    case 0: {
        if (mTimer > sFinishDelay) {
            RPSportsBaseScene::GetInstance()->GetLytGameStart()->End();
            StopStream(5);
            mpConfig->mpField->mIsCheerOn = false;
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 1: {
        if (mTimer > sFinishLength) {
            StartStream(1);
            SetNextState(&mEndState);
        }
        break;
    }
    }
}

void RPBsbSequenceUchiwake::Setup() {
    StartPlay();

    mpLytAreaHit->OnReset();
    mpLytAreaHit->Insert(0x3FFE, NULL);

    SetPitcherPos(mpPitcher);
    SetBatterPos(mpBatter);
    mpBall->Hide(false);
    mpBatter->mpBat->SetTrail(true);

    RPBsbField* pField = mpConfig->mpField;
    pField->SetBatterShadow(mpBatter);
    pField->SetPitcherShadow(mpPitcher);

    mBallCount = 0;
    mScore = 0;
    mAngleSum = 0;
    unk278 = 0.0f;
    mBallPos.x = mBallPos.y = mBallPos.z = 0.0f;
}

/**
 * @brief Gets the direction of an area, from the first base line
 */
static inline f32 GetJudgeAngle(int area) {
    f32 angles[RPBsbSequenceUchiwake::EArea_Max] = {0.0f, 45.0f, 0.0f};
    angles[RPBsbSequenceUchiwake::EArea_0] = 45.0f - sSideAngle;
    angles[RPBsbSequenceUchiwake::EArea_2] = 45.0f + sSideAngle;
    return angles[area];
}

static inline void SetColumn(EGG::Matrix34f* pMtx, int col,
                             const nw4r::math::VEC3& rVec) {
    (*pMtx)(0, col) = rVec.x;
    (*pMtx)(1, col) = rVec.y;
    (*pMtx)(2, col) = rVec.z;
}

f32 RPBsbSequenceUchiwake::JudgeArea(const nw4r::math::VEC3& rPos, int area) {
    RPBsbBallPhysics* pPhysics = mpBall->mpPhysics;
    f32 areaAngle = GetJudgeAngle(area);

    RPUtlVec3 homePos = mpConfig->mpField->GetHomePos();
    RPUtlVec3 diff = static_cast<const RPUtlVec3&>(rPos) - homePos;
    diff.y = 0.0f;

    bool isZero = diff.LenSq() <= FLT_EPSILON;
    if (isZero) {
        diff.x = 1.0f;
        diff.y = 0.0f;
        diff.z = 1.0f;
    }
    PSVECNormalize(diff, diff);

    f32 angle = __fabsf(nw4r::math::Atan2Deg(diff.z, diff.x) - areaAngle);
    f32 score = 0.0f;

    if (pPhysics->mIsFlying) {
        if (angle < 0.5f * sJudgeAngleA) {
            mPoint = 3;
            score = 10.0f;
        } else if (angle < 0.5f * sJudgeAngleB) {
            mPoint = 2;
            score = 6.0f;
        } else if (angle < 0.5f * sJudgeAngleC) {
            mPoint = 1;
            score = 3.0f;
        } else {
            mPoint = 0;
            score = 1.0f;
        }
    } else {
        mPoint = 0;
    }

    mScore += static_cast<int>(score);
    mAngleSum += static_cast<int>(angle);

    return score;
}

void RPBsbSequenceUchiwake::CalcMarks(const nw4r::math::VEC3& rBallPos,
                                      const nw4r::math::VEC3& rDirPos) {
    f32 height = 0.1f;

    RPUtlVec3 homePos = mpConfig->mpField->GetHomePos();
    homePos.y = height;

    RPUtlVec3 ballPos;
    ballPos.x = rBallPos.x;
    ballPos.z = rBallPos.z;
    ballPos.y = 0.0f;

    RPUtlVec3 dirPos;
    dirPos.x = rDirPos.x;
    dirPos.z = rDirPos.z;
    dirPos.y = 0.0f;

    RPUtlVec3 pos;
    pos = RPUtlMath::Project(ballPos, dirPos);
    RPUtlVec3 dir = pos - homePos;
    dir.y = 0.0f;

    f32 length = PSVECMag(dir);

    bool isZero = dir.LenSq() <= FLT_EPSILON;
    if (isZero) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 1.0f;
    } else {
        PSVECNormalize(dir, dir);
    }

    RPUtlVec3 up(0.0f, 1.0f, 0.0f);
    RPUtlVec3 right;
    PSVECCrossProduct(up, dir, right);

    length /= 1000.0f;

    EGG::Matrix34f arrowMtx;
    EGG::Matrix34f mtx;
    SetColumn(&mtx, 0, right);
    SetColumn(&mtx, 1, up);
    SetColumn(&mtx, 2, dir * length);
    SetColumn(&mtx, 3, homePos);

    mStickScale.x = 1.0f;
    mStickScale.y = 1.0f;
    mStickScale.z = length;

    mpModels[EModel_Stick]->mMtx = mtx;

    arrowMtx = mtx;
    SetColumn(&arrowMtx, 2, dir);
    ballPos.y = height;
    SetColumn(&arrowMtx, 3, ballPos);

    mpModels[EModel_Arrow]->mMtx = arrowMtx;
}

void RPBsbSequenceUchiwake::ShowArea(int area) {
    f32 angles[EArea_Max] = {0.0f, 0.0f, 0.0f};
    angles[EArea_0] = -sSideAngle;
    angles[EArea_2] = sSideAngle;
    f32 angle = NW4R_MATH_DEG_TO_RAD(angles[area]);

    EGG::Matrix34f mtx;
    RPUtlMath::Identity(&mtx);
    RPUtlMath::RotXYZRad(&mtx, 0.0f, -angle, 0.0f);

    mpModels[EModel_AreaA]->mIsVisible = true;
    mpModels[EModel_AreaA]->mMtx = mtx;
    mpModels[EModel_AreaB]->mIsVisible = true;
    mpModels[EModel_AreaB]->mMtx = mtx;
    mpModels[EModel_AreaC]->mIsVisible = true;
    mpModels[EModel_AreaC]->mMtx = mtx;

    mpModels[EModel_AreaA]->SetAngle(sModelAngleA);
    mpModels[EModel_AreaB]->SetAngle(sModelAngleB);
    mpModels[EModel_AreaC]->SetAngle(sModelAngleC);
}

inline void RPBsbSequenceUchiwake::SetMarksVisible(bool visible) {
    mIsMarksVisible = visible;
    mpModels[EModel_Arrow]->mIsVisible = visible;
    mpModels[EModel_Stick]->mIsVisible = visible;
}

void RPBsbSequenceUchiwake::DrawSubView() {}

// NOTE: Nothing calls this function, so the linker removes it. The order of the
// constants shows that something here used 0.0, 1.0, 0.5 and 45.0. The name and
// the body are guesses.
f32 RPBsbSequenceUchiwake::GetAreaRate(f32 angle) const {
    f32 rate = 0.0f;

    if (angle >= 0.0f) {
        rate = 1.0f - 0.5f * angle / 45.0f;
    }

    return rate;
}
