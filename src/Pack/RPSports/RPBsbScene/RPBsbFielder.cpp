#include <Pack/RPSports/RPBsbScene/RPBsbFielder.h>

#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBatter.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCtrl.h>
#include <Pack/RPSports/RPBsbScene/RPBsbField.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielderSequence.h>
#include <Pack/RPSports/RPBsbScene/RPBsbModelAnm.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSound3DActor.h>
#include <Pack/RPUtility/RPUtlKokeshi.h>
#include <Pack/RPUtility/RPUtlMath.h>
#include <Pack/RPUtility/RPUtlShadowDrawer.h>
#include <egg/gfxe.h>
#include <float.h>

// NOTE: The names of the static variables are guesses.

enum {
    POSITION_PITCHER = 1,
    POSITION_CATCHER = 2,
    POSITION_INFIELD_END = 6
};

enum {
    ANM_RUN,
    ANM_WAIT,
    ANM_BASE_RUN,
    ANM_HAPPY,
    ANM_CATCHER_CATCH,
    ANM_CATCHER_WAIT,

    ANM_MAX
};

enum {
    LOOK_BALL = 0,
    LOOK_POS_SLOW = 10,
    LOOK_POS = 20,
    LOOK_AHEAD_START = 30,
    LOOK_AHEAD,
    LOOK_DOWN,
    LOOK_BASE = 40
};

static const char* sGloveFile = "model/G3D/bbl_Glove.brres";
static const char* sGloveNameL = "bbl_Glove_l";
static const char* sGloveNameR = "bbl_Glove_r";
static const char* sMaskFile = "model/G3D/bbl_c_mask.brres";
static const char* sMaskNames[] = {"bbl_c_mask", "bbl_c_mask"};
static const char* sProtectorFile = "model/G3D/bbl_c_pl.brres";
static const char* sProtectorNames[] = {"bbl_c_pl", "bbl_c_pl"};
static const char* sMittFile = "model/G3D/bbl_c_glove.brres";
static const char* sMittName = "bbl_c_glove";

static const char* sAnmNames[ANM_MAX] = {"bbl_A0_runR",   "bbl_A0_waitR",
                                         "bbl_r_runR",    "bbl_r_happyR",
                                         "bbl_c_recerveR", "bbl_c_waitR"};

static f32 sRunAnmRate = 1.0f;
static f32 sGravity = -0.05f;

// Limits of the ball for a jump
static f32 sJumpAhead = 50.0f;
static f32 sJumpHeight = 38.0f;
static f32 sJumpRadius = 12.0f;
static f32 sJumpSpeed = 1.4f;
static f32 sJumpSpeedPitcher = 1.0f;
static f32 sJumpDirMin = -0.1f;
static f32 sJumpDirMax = 0.2f;
static f32 sJumpBallSpeed = 2.5f;

// Limits of the ball for a dive
static f32 sDiveAhead = 20.0f;
static f32 sDiveSide = 21.0f;
static f32 sDiveHeight = 5.0f;
static f32 sDiveRadius = 11.0f;
static f32 sDiveBallSpeed = 1.5f;

static f32 sShockDelay = 8.0f;

//! Joint that carries the glove
static int sShoulderJoint = 2;
//! Joint that turns the glove
static int sBodyJoint = 0;

static f32 sLookRatioSlow = 0.005f;
static f32 sLookRatioPos = 0.1f;
static f32 sLookRatioAhead = 0.15f;
static f32 sLookRatioBase = 0.05f;
static f32 sLookHeight = 10.0f;
static f32 sLookAheadTime = 30.0f;
static f32 sLookDownTime = 15.0f;


static RPUtlVec3 sUnused0(2.6f, 0.0f, 0.0f);
static RPUtlVec3 sUnused1(0.0f, 10.0f, 0.0f);
static RPUtlVec3 sUnused2(3.5f, 3.5f, 3.5f);
static RPUtlVec3 sShoulderOffset(-12.0f, -1.0f, 0.0f);
static RPUtlVec3 sGloveOffset(-4.0f, -1.0f, 0.0f);
static RPUtlVec3 sMittOffset(2.0f, 2.0f, 0.0f);
static RPUtlVec3 sUnused3(-0.5f, -0.5f, 1.0f);
//! Position of the ball in the glove
static RPUtlVec3 sBallOffset(2.6f, 0.03f, 0.7f);
static RPUtlVec3 sUnused4(3.0f, 0.0f, 2.0f);
static RPUtlVec3 sUnused5(2.0f, 0.0f, 0.0f);
static EGG::Matrix34f sShadowMtx;
static RPUtlVec3 sLookDownDir(0.0f, -0.1f, 0.0f);
static EGG::Matrix34f sUnusedMtx0;
static EGG::Matrix34f sUnusedMtx1;
static RPUtlVec3 sUnused6;
static RPUtlVec3 sUnused7;
static RPUtlVec3 sUnused8;
static EGG::Matrix34f sUnusedMtx2;
static EGG::Matrix34f sUnusedMtx3;
static RPUtlVec3 sUnused9;

static inline f32 Clamp(f32 x, f32 min, f32 max) {
    if (x > max) {
        x = max;
    } else if (x < min) {
        x = min;
    }

    return x;
}

static inline void SetColumn(nw4r::math::MTX34* pMtx, int col,
                             const nw4r::math::VEC3& rVec) {
    pMtx->m[0][col] = rVec.x;
    pMtx->m[1][col] = rVec.y;
    pMtx->m[2][col] = rVec.z;
}

static inline void CopyColumn(const nw4r::math::MTX34& rMtx, int col,
                              nw4r::math::VEC3* pVec) {
    pVec->x = rMtx.m[0][col];
    pVec->y = rMtx.m[1][col];
    pVec->z = rMtx.m[2][col];
}

static inline bool IsZero(const nw4r::math::VEC3& rVec) {
    return rVec.LenSq() <= FLT_EPSILON;
}

static inline void Normalize(nw4r::math::VEC3* pVec) {
    if (0.0f != pVec->x || 0.0f != pVec->y || 0.0f != pVec->z) {
        nw4r::math::VEC3Normalize(pVec, pVec);
    }
}

static inline void CalcModel(RPGrpModel* pModel,
                             const nw4r::math::MTX34& rMtx) {
    if (pModel->GetScnObj() != NULL) {
        pModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &rMtx);
    }

    pModel->Calc();
}

static inline void Slerp(EGG::Matrix34f* pOut, EGG::Matrix34f& rFrom,
                         EGG::Matrix34f& rTo, const f32& t) {
    EGG::Matrix34f mtx;
    RPUtlMath::SlerpMtx(&mtx, rFrom, rTo, t);
    *pOut = mtx;
}

void RPBsbFielder::LoadResource() {}

RPBsbGlove::RPBsbGlove() {}

RPBsbGlove::~RPBsbGlove() {}

void RPBsbGlove::Load(const char* pFileName, const char* pModelName,
                      const char* /* pAnmName */) {
    RPUtlModelDebug::Load(pFileName, pModelName,
                          RPUtlResourceManager::EArchive(0), 0, 0);
    CreateBoundingInfo();
}

void RPBsbGlove::LoadAnm(const char* pFileName, const char* pModelName,
                         const char* /* pAnmName */, int frame) {
    RPGrpHandle handle = RPUtlModelDebug::Load(
        pFileName, pModelName, RPUtlResourceManager::EArchive(0), 0, 0);
    CreateBoundingInfo();

    RPGrpModelAnm* pAnm = mpModel->GetModelAnm();
    pAnm->CreateBuffer(RPGrpModelAnm::Anm_TexPat, 1);
    pAnm->RegistFromResFile(RPGrpModelAnm::Anm_TexPat, 0, handle, pModelName);
    pAnm->Start(RPGrpModelAnm::Anm_TexPat, 0, 0.0f);
    pAnm->SetUpdateRate(RPGrpModelAnm::Anm_TexPat, 0, 0.0f);
    pAnm->SetFrame(RPGrpModelAnm::Anm_TexPat, 0, frame);
}

void RPBsbGlove::Reset() {
    mpModel->SetUnk3(12);
    mpModel->SetUnk4(12);
}

void RPBsbGlove::Calc() {
    static RPUtlVec3 scale(1.0f, 1.0f, 1.0f);
    SetMtx(scale, mMtx);
    RPUtlModelDebug::Calc();
}

void RPBsbGlove::Draw() {
    UpdateFrame();
    Entry();
}

RPBsbFielder::RPBsbFielder()
    : RPBsbAvatar(7),
      mpSequence(NULL),
      mpManager(NULL),
      mpSmokeEffect(NULL),
      mpGrassEffect(NULL),
      mpShockEffect(NULL),
      unk244(NULL),
      mIsRunEffect(false),
      mRunAttr(-1),
      mpDelayedShock(NULL),
      unk254(NULL),
      mpGlove(NULL),
      mpMask(NULL),
      mpProtector(NULL),
      mIsGloveFollow(false),
      mGloveRatio(0.0f),
      mGloveBallRatio(0.0f),
      mLookTimer(0.0f),
      mIsCollidable(true),
      mIsPitched(false),
      mIsRunScored(false),
      mRank(-1),
      mGroupRank(-1),
      mIsThrowToFirst(false),
      mIsBallTaken(false) {
    RPUtlMath::Identity(&sShadowMtx);
    RPUtlMath::RotXYZRad(&sShadowMtx, NW4R_MATH_PI / 2, 0.0f, 0.0f);

    static RPUtlVec3 scale(2.2f, 5.0f, 2.2f);
    EGG::Matrix34f mtx;
    mtx.makeS(reinterpret_cast<const EGG::Vector3f&>(scale));
    PSMTXConcat(mtx, sShadowMtx, sShadowMtx);
}

RPBsbFielder::~RPBsbFielder() {}

void RPBsbFielder::CreateKokeshi(const RPSysKokeshiGenInfo& rInfo) {
    RPBsbAvatar::LoadResource();

    // TODO: The original likely takes a pointer that is not const
    RPSysKokeshiGenInfo* pInfo = const_cast<RPSysKokeshiGenInfo*>(&rInfo);
    pInfo->SetGenType(RPSysKokeshiManager::cGenType_Direct);
    pInfo->SetBodyType(1);
    pInfo->SetResolution(RFLResolution_128M);
    pInfo->SetExpressionFlag(RFLExpFlag_Normal | RFLExpFlag_Blink);
    mpKokeshi = new RPUtlKokeshi(pInfo);
    CreateFaceChanger();

    mpGlove = new RPBsbGlove();
    if (mPosition == POSITION_CATCHER) {
        mpMask = new RPBsbGlove();
        mpProtector = new RPBsbGlove();
    }

    mpSmokeEffect = new RPSysEffect("Bsb_run_smoke01", 0, 0);
    mpGrassEffect = new RPSysEffect("Bsb_run_grass01", 0, 0);
    mpShockEffect = new RPSysEffect("Bsb_error_shock", 0, 0);
    mpDelayedShock = new RPBsbDelayedEffect(mpShockEffect);

    mpSequence = new RPBsbFielderSequence();
    mpSequence->Configure(this);
}

void RPBsbFielder::LoadGlove() {
    if (mPosition == POSITION_CATCHER) {
        mpGlove->Load(sMittFile, sMittName, "キャッチャーミット");
        mpProtector->LoadAnm(sProtectorFile, sProtectorNames[mTeam],
                             "プロテクター", mTeamColor);
        mpMask->LoadAnm(sMaskFile, sMaskNames[mTeam], "マスク", mTeamColor);
    } else if (mIsLeftHanded) {
        mpGlove->Load(sGloveFile, sGloveNameR, "グローブ");
    } else {
        mpGlove->Load(sGloveFile, sGloveNameL, "グローブ");
    }

    mpModelAnm->SetModel(mpKokeshi->GetBodyModel());
}

void RPBsbFielder::Create() {
    RPSysKokeshiOverloadInfo info;
    SetupOverloadInfo(&info);
    mpKokeshi->Load(&info);
    mpKokeshi->CreateBoundingInfo();
    LoadGlove();

    mBodyJoint = mpModelAnm->GetJointIndex("skl_root");

    mpKokeshi->GetBodyModel()->GetModelAnm()->CreateBuffer(
        RPGrpModelAnm::Anm_Chr, ANM_MAX);

    RPGrpHandle handle = LoadAnm();
    RegistAnm(ANM_RUN, sAnmNames[ANM_RUN], handle);
    RegistAnm(ANM_WAIT, sAnmNames[ANM_WAIT], handle);
    RegistAnm(ANM_BASE_RUN, sAnmNames[ANM_BASE_RUN], handle);
    RegistAnm(ANM_HAPPY, sAnmNames[ANM_HAPPY], handle);

    if (mPosition == POSITION_CATCHER) {
        RegistAnm(ANM_CATCHER_CATCH, sAnmNames[ANM_CATCHER_CATCH], handle);
        RegistAnm(ANM_CATCHER_WAIT, sAnmNames[ANM_CATCHER_WAIT], handle);
    }
}

void RPBsbFielder::Reset() {
    RPBsbAvatar::Reset();

    mVel.x = mVel.y = mVel.z = 0.0f;
    mAccel.x = mAccel.y = mAccel.z = 0.0f;
    mLastPos.x = mLastPos.y = mLastPos.z = 0.0f;
    mTargetPos.x = mTargetPos.y = mTargetPos.z = 0.0f;
    mTargetFront.x = -1.0f;
    mTargetFront.y = 0.0f;
    mTargetFront.z = -1.0f;
    mTargetUp.x = 0.0f;
    mTargetUp.y = 1.0f;
    mTargetUp.z = 0.0f;
    unk1AC.x = 0.0f;
    unk1AC.y = 1.0f;
    unk1AC.z = 0.0f;
    mShadowPos.x = mShadowPos.y = mShadowPos.z = 0.0f;
    mEffectOffset.x = mEffectOffset.y = mEffectOffset.z = 0.0f;
    RPUtlMath::Identity(&mHeadMtx);

    mIsBallPassed = false;
    mSpeed = 0.0f;
    mFrontRatio = 0.0f;
    mUpRatio = 0.0f;
    mIsPitched = false;
    mIsRunScored = false;
    mRank = -1;
    mGroupRank = -1;
    mIsRunEffect = false;
    mRunAttr = -1;

    RPUtlMath::Identity(&mGloveMtx);
    RPUtlMath::Identity(&mFromMtx0);
    RPUtlMath::Identity(&mFromMtx1);
    RPUtlMath::Identity(&mFromMtx2);
    RPUtlMath::Identity(&mToMtx0);
    RPUtlMath::Identity(&mToMtx1);
    RPUtlMath::Identity(&mToMtx2);

    mIsGloveFollow = false;
    mGlovePush.x = mGlovePush.y = mGlovePush.z = 0.0f;
    mGlovePushVel.x = mGlovePushVel.y = mGlovePushVel.z = 0.0f;
    mGloveOffset.x = mGloveOffset.y = mGloveOffset.z = 0.0f;
    unk218.x = unk218.y = unk218.z = 0.0f;
    mIsBallCaught = false;
    mIsThrowToFirst = false;
    mIsBallTaken = false;
    mGloveRatio = 0.0f;
    mGloveBallRatio = 0.0f;
    mLookTimer = 0.0f;
    mLookMode = LOOK_BALL;
    mNextLookMode = LOOK_BALL;
    mBase = 0;
    mRunNum = 0;

    if (mpGlove != NULL) {
        mpGlove->Reset();
    }
    if (mpMask != NULL) {
        mpMask->Reset();
    }
    if (mpProtector != NULL) {
        mpProtector->Reset();
    }
    if (mpSmokeEffect != NULL) {
        mpSmokeEffect->forceKill();
    }
    if (mpGrassEffect != NULL) {
        mpGrassEffect->forceKill();
    }
    if (mpSequence != NULL) {
        mpSequence->Reset();
    }
}

void RPBsbFielder::SetSpeed(f32 speed, f32 anmRate) {
    mSpeed = speed;
    mpModelAnm->SetRate(sRunAnmRate * (speed * anmRate));
}

void RPBsbFielder::SetGravity() {
    mAccel.y = sGravity;
    mAccel.x = 0.0f;
    mAccel.z = 0.0f;
}

void RPBsbFielder::ResetLastPos() {
    RPUtlVec3 pos = GetPos();
    mShadowPos = mLastPos = pos;
}

void RPBsbFielder::StartReturn(const RPUtlVec3& rPos, bool turn) {
    mpSequence->StartReturn(rPos, turn);
}

void RPBsbFielder::StartReady() {
    mpSequence->StartReady();
}

void RPBsbFielder::ReturnHome() {
    mpSequence->ReturnHome();
}

void RPBsbFielder::ResetToHome() {
    mpSequence->ResetToHome();
}

void RPBsbFielder::StartBaseRun(int num) {
    mRunNum = num;

    if (mBase == 0) {
        SetPos(mHomePlatePos);
        mIsRunScored = false;
    }

    mpSequence->StartBaseRun();
}

static inline f32 CalcMoveRatio(const RPUtlVec3& rMove);

inline void RPBsbFielder::CalcPos(f32 step) {
    RPUtlVec3 pos = GetPos();
    mVel += mAccel * step;
    pos += mVel * step;
    SetPos(pos);
}

void RPBsbFielder::Move(f32 step) {
    mTimeStep = step;
    RPBsbAvatar::Move(step);
    mpSequence->Calc();
    CalcLookRatio(step);

    RPUtlVec3 move = GetPos() - mLastPos;
    // The original does not use the result
    CalcMoveRatio(move);

    CalcTurn(step);

    CalcPos(step);
    ResetLastPos();

    static RPUtlVec3 scale(1.0f, 1.0f, 1.0f);
    SetModelMtx(scale, mMtx);
    CalcAnm(step);
    CalcGloveMtx(step);
    CalcHeldBall(1.0f);
}

void RPBsbFielder::MoveRunner(f32 step) {
    mTimeStep = step;
    mpSequence->Calc();
    CalcTurn(step);

    CalcPos(step);
    ResetLastPos();

    static RPUtlVec3 scale(1.0f, 1.0f, 1.0f);
    SetModelMtx(scale, mMtx);
    CalcAnm(step);
}

void RPBsbFielder::CalcFace() {
    RPBsbAvatar::CalcFace();
    CalcLookPos();
    CalcParts();
    CalcGlove();

    if (mIsVisible) {
        if (mIsRunEffect && static_cast<int>(mpGround->attribute) != mRunAttr) {
            StopRunEffect();
            StartRunEffect(false);
        }

        mpGlove->Draw();
        if (mpMask != NULL) {
            mpMask->Draw();
        }
        if (mpProtector != NULL) {
            mpProtector->Draw();
        }
        EntryBody();
    }

    mpSmokeEffect->setPos(mShadowPos + mEffectOffset);
    mpSmokeEffect->update();
    mpGrassEffect->setPos(mShadowPos + mEffectOffset);
    mpGrassEffect->update();
    mpShockEffect->setMtx(mHeadMtx);
    mpShockEffect->update();

    RPUtlVec3 pos = GetPos();
    mpSound3D->set3DPosition(pos);
}

void RPBsbFielder::CalcRunnerFace() {
    RPBsbAvatar::CalcFace();
    CalcParts();
    EntryBody();

    mpSmokeEffect->setPos(mShadowPos + mEffectOffset);
    mpSmokeEffect->update();

    RPUtlVec3 pos = GetPos();
    mpSound3D->set3DPosition(pos);
}

bool RPBsbFielder::IsInfielder() const {
    if (mPosition >= POSITION_PITCHER && mPosition <= POSITION_INFIELD_END) {
        return true;
    }

    return false;
}

bool RPBsbFielder::HasCaught() {
    return mpSequence->IsThrowing();
}

bool RPBsbFielder::IsJumping() {
    return mpSequence->IsJumping();
}

bool RPBsbFielder::IsDiving() {
    return mpSequence->IsDiving();
}

bool RPBsbFielder::IsDropping() {
    return mpSequence->IsMissed();
}

bool RPBsbFielder::IsDropping2() {
    return mpSequence->IsMissed2();
}

bool RPBsbFielder::IsCatcherCatch() {
    return mpSequence->IsCatcherCatch();
}

bool RPBsbFielder::IsWaiting() {
    return mpSequence->IsWaiting();
}

bool RPBsbFielder::IsRunner() {
    if (mpSequence->IsBaseRun() || mpSequence->IsBaseStop() ||
        mpSequence->IsBaseWait()) {
        return true;
    }

    return false;
}

bool RPBsbFielder::IsRunning() {
    if (mpSequence->IsBaseRun() || mpSequence->IsBaseStop()) {
        return true;
    }

    return false;
}

void RPBsbFielder::DrawShadow() {
    static GXColor sShadowColor = {255, 255, 255, 255};

    RPUtlShadowDrawer shadow;
    shadow.mLocalMtx = sShadowMtx;
    SetColumn(&shadow.mLocalMtx, 3, mShadowPos);
    shadow.mLocalMtx._13 = 0.0f;
    shadow.mColor = sShadowColor;

    if (!mIsVisible) {
        return;
    }

    EGG::DrawGX::BeginDrawShadowVolume(0);
    EGG::DrawGX::SetVtxState(EGG::DrawGX::VTXTYPE_CYLINDER);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_NOOP);
    GXSetCullMode(GX_CULL_BACK);
    shadow.drawShadow();
    GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ONE, GX_BL_ONE, GX_LO_NOOP);
    GXSetCullMode(GX_CULL_FRONT);
    shadow.drawShadow();
}

bool RPBsbFielder::IsGloveLow() const {
    return mGloveMtx._13 - mMtx._13 < 8.0f;
}

void RPBsbFielder::CalcGlove() {
    mpGlove->mMtx = mGloveMtx;
    mpGlove->Calc();
}

void RPBsbFielder::StartGloveFollow(bool isMitt) {
    mIsGloveFollow = true;
    mGloveBallRatio = 0.0f;
    mGlovePush.x = mGlovePush.y = mGlovePush.z = 0.0f;
    mGlovePushVel.x = mGlovePushVel.y = mGlovePushVel.z = 0.0f;
    mEffectOffset.x = mEffectOffset.y = mEffectOffset.z = 0.0f;

    mFromMtx0 = mToMtx0;
    mFromMtx1 = mToMtx1;
    mFromMtx2 = mToMtx2;
    mGloveRatio = 0.0f;

    if (isMitt) {
        mGloveOffset = sMittOffset;
    } else {
        mGloveOffset = sGloveOffset;
    }
}

void RPBsbFielder::CalcParts() {
    EGG::Matrix34f head;
    GetHeadMtx(&head);
    CalcModel(mpKokeshi->GetHeadModel(), head);
    mHeadMtx = head;

    if (mpMask != NULL) {
        mpMask->mMtx = head;
        mpMask->Calc();
    }

    EGG::Matrix34f body;
    mpKokeshi->GetBodyModel()->GetWorldMtx(mBodyJoint, &body);

    if (mpProtector != NULL) {
        mpProtector->mMtx = body;
        mpProtector->Calc();
    }
}

void RPBsbFielder::SetTargetFront(const RPUtlVec3& rDir, f32 ratio) {
    mTargetFront = rDir;
    mFrontRatio = ratio;
}

void RPBsbFielder::SetTargetUp(const RPUtlVec3& rDir, f32 ratio) {
    mTargetUp = rDir;
    mUpRatio = ratio;
}

void RPBsbFielder::ResetWaitAnm() {
    mpModelAnm->Start(ANM_WAIT, 0.0f);
}

void RPBsbFielder::StartWaitAnm() {
    mpModelAnm->StartBlend(ANM_WAIT, 5.0f, 0.0f);
}

void RPBsbFielder::StartRunAnm() {
    mpModelAnm->StartBlend(ANM_RUN, 5.0f, 0.0f);
}

void RPBsbFielder::StartRunAnmAuto() {
    mpModelAnm->StartAuto(ANM_RUN, 5.0f, 0.0f);
}

void RPBsbFielder::StartBaseRunAnm() {
    mpModelAnm->StartAuto(ANM_BASE_RUN, 5.0f, 0.0f);
}

void RPBsbFielder::StartHappyAnm() {
    mpModelAnm->StartAuto(ANM_HAPPY, 5.0f, 0.0f);
}

void RPBsbFielder::StartCatcherWaitAnm() {
    mpModelAnm->StartBlend(ANM_CATCHER_WAIT, 5.0f, 0.0f);
}

f32 RPBsbFielder::GetJumpSpeed() const {
    if (mPosition == POSITION_PITCHER) {
        return sJumpSpeedPitcher;
    }

    return sJumpSpeed;
}

bool RPBsbFielder::CanCatch(bool isFly) {
    static f32 sCatchRadius = 5.0f;

    RPBsbBallPhysics* pPhysics = mpBall->mpPhysics;

    if (!mpBall->mIsVisible) {
        return false;
    }
    if (isFly && !pPhysics->mIsFlying) {
        return false;
    }

    RPUtlVec3 pos;
    pos = RPUtlMath::MultVec(mGloveMtx, GetBallOffset());
    RPUtlVec3 diff = pPhysics->GetPos() - pos;

    if (nw4r::math::VEC3Len(&diff) < sCatchRadius && !pPhysics->mIsCaught) {
        pPhysics->mIsCaught = true;
        return true;
    }

    return false;
}

bool RPBsbFielder::CanJump() {
    RPBsbBallPhysics* pPhysics = mpBall->mpPhysics;
    RPUtlVec3 ballPos = pPhysics->GetPos();
    RPUtlVec3 ballVel = pPhysics->GetVel();
    RPUtlVec3 pos = GetPos();

    RPUtlVec3 front = mHomePlatePos - pos;
    Normalize(&front);
    front *= sJumpAhead;

    RPUtlVec3 target = pos + front;
    target.y += sJumpHeight;
    RPUtlVec3 diff = ballPos - target;
    f32 dist = nw4r::math::VEC3Len(&diff);
    f32 speed = nw4r::math::VEC3Len(&ballVel);
    Normalize(&ballVel);

    if (dist < sJumpRadius && ballVel.y > sJumpDirMin &&
        ballVel.y < sJumpDirMax && speed > sJumpBallSpeed) {
        return true;
    }

    return false;
}

int RPBsbFielder::GetDiveSide() {
    RPBsbBallPhysics* pPhysics = mpBall->mpPhysics;
    static RPUtlVec3 up(0.0f, 1.0f, 0.0f);

    RPUtlVec3 ballPos = pPhysics->GetPos();
    RPUtlVec3 ballVel = pPhysics->GetVel();
    RPUtlVec3 pos = GetPos();

    RPUtlVec3 front = mHomePlatePos - pos;
    Normalize(&front);
    front *= sDiveAhead;

    RPUtlVec3 side;
    nw4r::math::VEC3Cross(&side, &up, &front);
    Normalize(&side);
    side *= sDiveSide;

    RPUtlVec3 target1 = pos + front + side;
    target1.y += sDiveHeight;
    RPUtlVec3 target2 = pos + front - side;
    target2.y += sDiveHeight;

    RPUtlVec3 diff1 = ballPos - target1;
    RPUtlVec3 diff2 = ballPos - target2;
    f32 dist1 = nw4r::math::VEC3Len(&diff1);
    f32 dist2 = nw4r::math::VEC3Len(&diff2);

    if (nw4r::math::VEC3Len(&ballVel) > sDiveBallSpeed) {
        if (dist1 < sDiveRadius) {
            return 1;
        }
        if (dist2 < sDiveRadius) {
            return 2;
        }
    }

    return 0;
}

void RPBsbFielder::CheckBallPassed() {
    RPBsbBallPhysics* pPhysics = mpBall->mpPhysics;
    RPUtlVec3 pos = GetPos();
    pos.y = 0.0f;
    RPUtlVec3 ballPos = pPhysics->GetPos();
    ballPos.y = 0.0f;

    RPUtlVec3 dir1 = ballPos - pos;
    RPUtlVec3 dir2 = ballPos - mHomePlatePos;

    if (nw4r::math::VEC3Dot(&dir1, &dir2) > 0.0f) {
        mIsBallPassed = true;
    }
}

void RPBsbFielder::CalcHeldBall(f32 ratio) {
    if (mpBall == NULL) {
        return;
    }
    if (mIsBallTaken) {
        return;
    }

    RPBsbBallPhysics* pPhysics = mpBall->mpPhysics;
    if ((pPhysics != NULL && pPhysics->IsHeldBy(mPlayerNo)) || mIsBallCaught) {
        RPUtlVec3 pos;
        pos = RPUtlMath::MultVec(mGloveMtx, GetBallOffset());
        EGG::Matrix34f mtx = pPhysics->mMtx;
        RPUtlVec3 cur(mtx._03, mtx._13, mtx._23);
        // NOTE: The original computes this position and does not use it
        nw4r::math::VEC3 next;
        next = cur + (pos - cur) * ratio;
        SetColumn(&mtx, 3, pos);
        pPhysics->mMtx = mtx;
        mIsBallCaught = false;
    }
}

bool RPBsbFielder::IsError(f32 scale) {
    if (mpBall->mIsDropped) {
        return false;
    }

    f32 ratio = scale * GetErrorRatio();
    return RPUtlMath::RandF(1.0f) < ratio;
}

f32 RPBsbFielder::GetErrorRatio() {
    static f32 sErrorBallSpeed = 3.0f;

    RPUtlVec3 vel = mpBall->mpPhysics->GetVel();
    f32 speed = Clamp(nw4r::math::VEC3Len(&vel) / sErrorBallSpeed, 0.0f, 1.0f);
    f32 dist = Clamp(mGloveDist / mGloveDistMax, 0.0f, 1.0f);
    return mpCtrl->VF_0x44(speed, dist);
}

void RPBsbFielder::BounceBall() {
    //! Column of the glove matrix that points out of the glove
    static int sGloveNormal = 2;
    static f32 sBounceSide = 0.5f;
    static f32 sBounceSpeed = 0.8f;

    RPUtlVec3 normal = RPUtlMath::GetColumn(mGloveMtx, sGloveNormal);
    if (mIsLeftHanded) {
        normal *= -1.0f;
    }
    Normalize(&normal);

    RPUtlVec3 side =
        RPUtlMath::GetColumn(mMtx, 0) + RPUtlMath::GetColumn(mMtx, 1);
    side.y = 0.0f;

    RPUtlVec3 pos = GetPos();
    RPUtlVec3 glovePos;
    CopyColumn(mGloveMtx, 3, &glovePos);
    RPUtlVec3 diff = glovePos - pos;
    diff = RPUtlMath::Project(diff, side);
    Normalize(&diff);
    normal += diff * sBounceSide;

    static RPUtlVec3 up(0.0f, 0.5f, 0.0f);
    normal += up;
    if (IsZero(normal)) {
        normal.x = 0.0f;
        normal.y = 1.0f;
        normal.z = 0.0f;
    } else {
        nw4r::math::VEC3Normalize(&normal, &normal);
    }

    RPBsbBallPhysics* pPhysics = mpBall->mpPhysics;
    RPUtlVec3 vel = pPhysics->GetVel();
    RPUtlVec3 proj;
    proj = RPUtlMath::Project(vel, normal);
    vel -= proj * 2.0f;

    if (IsZero(vel)) {
        vel = normal * sBounceSpeed;
    } else {
        nw4r::math::VEC3Normalize(&vel, &vel);
        vel *= sBounceSpeed;
    }

    pPhysics->mVel = vel;
    pPhysics->SetSpin(normal, 1.0f);
}

static inline f32 CalcMoveRatio(const RPUtlVec3& rMove) {
    static f32 sMoveScale = 0.5f;

    f32 ratio = nw4r::math::VEC3Len(&rMove);
    return Clamp(ratio * sMoveScale, 0.0f, 1.0f);
}

void RPBsbFielder::CalcTurn(f32 step) {
    RPUtlVec3 front = RPUtlMath::GetColumn(mMtx, 2);
    RPUtlVec3 up = RPUtlMath::GetColumn(mMtx, 1);
    front = RPBsbLerp(front, mTargetFront, mFrontRatio * step);
    up = RPBsbLerp(up, mTargetUp, mUpRatio * step);

    if (!IsZero(front)) {
        nw4r::math::VEC3Normalize(&front, &front);

        if (!IsZero(up)) {
            nw4r::math::VEC3Normalize(&up, &up);
        } else {
            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
        }

        RPUtlVec3 right;
        nw4r::math::VEC3Cross(&right, &up, &front);
        if (!IsZero(right)) {
            nw4r::math::VEC3Normalize(&right, &right);
        } else {
            right.x = -1.0f;
            right.y = 0.0f;
            right.z = 1.0f;
            nw4r::math::VEC3Normalize(&right, &right);
        }

        nw4r::math::VEC3Cross(&front, &right, &up);
        if (!IsZero(front)) {
            nw4r::math::VEC3Normalize(&front, &front);
        } else {
            front.x = -1.0f;
            front.y = 0.0f;
            front.z = -1.0f;
            nw4r::math::VEC3Normalize(&front, &front);
        }

        SetColumn(&mMtx, 0, right);
        SetColumn(&mMtx, 1, up);
        SetColumn(&mMtx, 2, front);
    }
}

void RPBsbFielder::CalcLookPos() {
    static f32 sLookRatio = 1.0f;

    RPUtlVec3 target(0.0f, 0.0f, 0.0f);
    RPUtlVec3 pos = GetPos();
    RPUtlVec3 front = mHomePlatePos - pos;
    front.y = 0.0f;
    Normalize(&front);
    f32 ratio = sLookRatio;

    switch (mLookMode) {
    case LOOK_BALL:
        if (mpBall != NULL) {
            RPBsbBallPhysics* pPhysics = mpBall->mpPhysics;
            if (mpBall->mIsVisible) {
                target = pPhysics->GetPos();
            }
        }
        break;
    case LOOK_POS_SLOW:
        target = mCameraPos;
        ratio = sLookRatioSlow;
        break;
    case LOOK_POS:
        target = mCameraPos;
        ratio = sLookRatioPos;
        break;
    case LOOK_AHEAD_START:
        mLookMode++;
        mLookTimer = 0.0f;
        // fallthrough
    case LOOK_AHEAD:
        target = pos + front * 20.0f;
        target.y = sLookHeight;
        ratio = sLookRatioAhead;
        mLookTimer += 1.0f;
        if (mLookTimer > sLookAheadTime) {
            SetFaceBlink();
            mLookMode++;
            mLookTimer = 0.0f;
        }
        break;
    case LOOK_DOWN: {
        RPUtlVec3 from;
        from = pos + front * 20.0f;
        from.y = sLookHeight;
        RPUtlVec3 to;
        to = pos + (front + sLookDownDir) * 20.0f;
        target = RPBsbLerp(from, to, mLookTimer / sLookDownTime);
        mLookTimer += 1.0f;
        if (mLookTimer > sLookDownTime) {
            mLookTimer = sLookDownTime;
        }
        ratio = 1.0f;
        break;
    }
    case LOOK_BASE:
        target = GetBasePos(1);
        ratio = sLookRatioBase;
        break;
    }

    target = RPBsbLerp(mLookPos, target, ratio);
    mLookPos = target;
}

void RPBsbFielder::SetGloveTarget(f32 dist, const RPUtlVec3& rDir,
                                  bool isMitt) {
    mIsGloveFollow = false;
    mFromMtx0 = mToMtx0;
    mFromMtx1 = mToMtx1;
    mFromMtx2 = mToMtx2;
    mGloveRatio = 0.0f;

    if (mPosition == POSITION_CATCHER && isMitt) {
        mGloveOffset = sMittOffset;
    } else {
        mGloveOffset = sGloveOffset;
    }

    RPUtlMath::Identity(&mToMtx0);
    CalcGloveDir(rDir, &mToMtx1);
    RPUtlMath::Identity(&mToMtx2);
    mGloveDist = dist;
}

void RPBsbFielder::GetGloveBaseMtx(nw4r::math::MTX34* pOut) {
    nw4r::math::MTX34 mtx;
    mpKokeshi->GetBodyModel()->GetWorldMtx(sShoulderJoint, &mtx);
    RPUtlVec3 pos = RPUtlMath::GetColumn(mtx, 3);

    mpKokeshi->GetBodyModel()->GetWorldMtx(sBodyJoint, &mtx);
    RPUtlVec3 axisX = RPUtlMath::GetColumn(mtx, 0);
    RPUtlVec3 axisY = RPUtlMath::GetColumn(mtx, 1);
    RPUtlVec3 axisZ = RPUtlMath::GetColumn(mtx, 2);
    nw4r::math::VEC3Normalize(&axisX, &axisX);
    nw4r::math::VEC3Normalize(&axisY, &axisY);
    nw4r::math::VEC3Normalize(&axisZ, &axisZ);
    SetColumn(pOut, 0, axisX);
    SetColumn(pOut, 1, axisY);
    SetColumn(pOut, 2, axisZ);

    axisX *= mGloveOffset.x;
    axisY *= mGloveOffset.y;
    axisZ *= mGloveOffset.z;
    pos += axisX + axisY + axisZ;
    SetColumn(pOut, 3, pos);
}

void RPBsbFielder::CalcGloveMtx(f32 step) {
    static f32 sGloveSpeed = 0.1f;

    mGloveRatio += sGloveSpeed * step;
    if (mGloveRatio > 1.0f) {
        mGloveRatio = 1.0f;
    }

    EGG::Matrix34f base;
    GetGloveBaseMtx(&base);

    EGG::Matrix34f cur;
    EGG::Matrix34f mtx0;
    Slerp(&mtx0, mFromMtx0, mToMtx0, mGloveRatio);
    PSMTXConcat(base, mtx0, cur);

    if (mIsGloveFollow && mpBall != NULL && mpBall->mIsVisible) {
        RPUtlVec3 offset;
        CopyColumn(mToMtx1, 3, &offset);
        CalcGloveToBall(cur, offset);
    }

    EGG::Matrix34f mtx1;
    Slerp(&mtx1, mFromMtx1, mToMtx1, mGloveRatio);
    PSMTXConcat(cur, mtx1, cur);

    RPUtlVec3 trans(mGloveDist, 0.0f, 0.0f);
    EGG::Matrix34f& rTo = mToMtx2;
    SetColumn(&rTo, 3, trans);
    EGG::Matrix34f mtx2;
    Slerp(&mtx2, mFromMtx2, rTo, mGloveRatio);
    PSMTXConcat(cur, mtx2, mGloveMtx);

    MirrorMtx(&mGloveMtx, 2);
    mGloveMtx._03 += mGlovePush.x;
    mGloveMtx._13 += mGlovePush.y;
    mGloveMtx._23 += mGlovePush.z;
}

RPUtlVec3 RPBsbFielder::GetBallOffset() {
    RPUtlVec3 offset;
    offset = sBallOffset;
    if (mIsLeftHanded) {
        offset.z *= -1.0f;
    }

    return offset;
}

void RPBsbFielder::CalcGloveDir(const RPUtlVec3& rDir,
                                nw4r::math::MTX34* pOut) {
    static f32 sGloveSideMax = 0.8f;
    static f32 sGloveFrontMin = 0.3f;
    static f32 sGloveFrontMax = -0.2f;
    static f32 sGlovePushMin = 1.0f;
    static f32 sGlovePushMax = 4.0f;

    RPUtlVec3 axisX;
    axisX = rDir;
    if (!IsZero(axisX)) {
        nw4r::math::VEC3Normalize(&axisX, &axisX);
    } else {
        axisX.x = 1.0f;
        axisX.y = 0.0f;
        axisX.z = 0.0f;
    }

    RPUtlVec3 side;
    side.x = axisX.x;
    side.y = axisX.y;
    side.z = 0.0f;
    f32 sideLen = nw4r::math::VEC3Len(&side);
    f32 z = axisX.z;

    if (sideLen < sGloveSideMax && z > 0.0f) {
        nw4r::math::VEC3Normalize(&side, &side);
        axisX = side * sGloveSideMax;
        f32 len = nw4r::math::FSqrt(1.0f - sGloveSideMax * sGloveSideMax);
        f32 sign = z > 0.0f ? 1.0f : -1.0f;
        axisX.z = sign * len;
    }

    RPUtlVec3 axisZ(0.0f, 0.0f, 1.0f);
    RPUtlVec3 axisY;
    nw4r::math::VEC3Cross(&axisY, &axisZ, &axisX);
    nw4r::math::VEC3Cross(&axisZ, &axisX, &axisY);
    SetColumn(pOut, 0, axisX);
    SetColumn(pOut, 1, axisY);
    SetColumn(pOut, 2, axisZ);

    f32 ratio = Clamp((axisX.z - sGloveFrontMin) / (sGloveFrontMax - sGloveFrontMin), 0.0f, 1.0f);
    RPUtlVec3 trans;
    trans.x = 0.0f;
    trans.y = 0.0f;
    trans.z = sGlovePushMin + ratio * (sGlovePushMax - sGlovePushMin);
    SetColumn(pOut, 3, trans);
}

void RPBsbFielder::CalcGloveToBall(const nw4r::math::MTX34& rBase,
                                   const RPUtlVec3& rOffset) {
    static f32 sGloveSize = 2.7f;
    static f32 sGloveFrontLimit = 2.0f;

    RPUtlVec3 ballPos = mpBall->mpPhysics->GetPos();
    nw4r::math::MTX34 inv;
    RPUtlMath::Inverse(&inv, rBase);
    RPUtlVec3 dir;
    dir = RPUtlMath::MultVec(inv, ballPos);
    dir -= rOffset;

    f32 len = 0.0f;
    f32 sign = 1.0f;
    CalcGloveDir(dir, &mToMtx1);

    if (!IsZero(dir)) {
        f32 dist = nw4r::math::VEC3Len(&dir);
        len = dist - sGloveSize;
        if (len < 0.0f) {
            sign = -1.0f;
        }
        dir *= len / dist;
    }

    if (dir.z > sGloveFrontLimit) {
        dir *= sGloveFrontLimit / dir.z;
    }

    mGloveDist = sign * nw4r::math::VEC3Len(&dir);
    if (mGloveBallRatio > 0.0f) {
        mGloveDist += mGloveBallRatio * (len - mGloveDist);
    } else if (mGloveDist > mGloveDistMax) {
        mGloveDist = mGloveDistMax;
    }
}

void RPBsbFielder::CalcShoulderPos() {
    nw4r::math::MTX34 mtx;
    mpKokeshi->GetBodyModel()->GetWorldMtx(sShoulderJoint, &mtx);
    RPUtlVec3 pos = RPUtlMath::GetColumn(mtx, 3);

    mpKokeshi->GetBodyModel()->GetWorldMtx(sBodyJoint, &mtx);
    RPUtlVec3 axisX = RPUtlMath::GetColumn(mtx, 0);
    RPUtlVec3 axisY = RPUtlMath::GetColumn(mtx, 1);
    RPUtlVec3 axisZ = RPUtlMath::GetColumn(mtx, 2);
    nw4r::math::VEC3Normalize(&axisX, &axisX);
    nw4r::math::VEC3Normalize(&axisY, &axisY);
    nw4r::math::VEC3Normalize(&axisZ, &axisZ);

    axisX *= sShoulderOffset.x;
    axisY *= sShoulderOffset.y;
    axisZ *= sShoulderOffset.z;
    pos += axisX + axisY + axisZ;
    mShoulderPos = pos;
}

void RPBsbFielder::StartRunEffect(bool isSmoke) {
    if (!mIsVisible) {
        return;
    }

    mIsRunEffect = true;

    if (isSmoke) {
        mpSmokeEffect->create();
    } else {
        switch (mpGround->attribute) {
        case 1:
        case 2:
        case 3:
        case 4:
            mpSmokeEffect->create();
            break;
        case 5:
            break;
        case 6:
        case 7:
            mpGrassEffect->create();
            break;
        }
    }

    mRunAttr = mpGround->attribute;
}

void RPBsbFielder::StopRunEffect() {
    mpSmokeEffect->fade();
    mpGrassEffect->fade();
    mIsRunEffect = false;
}

void RPBsbFielder::StartShock() {
    mpDelayedShock->Start(sShockDelay);
}

void RPBsbFielder::PlayThrowSound() {
    f32 volume = 1.0f;
    mpSound3D->StartPlayer(9, volume, 0);
}

RPUtlVec3 RPBsbFielder::GetBasePos(int base) {
    return mpField->GetBasePos(base);
}

RPBsbDelayedEffect::RPBsbDelayedEffect(RPSysEffect* pEffect)
    : mStep(0), mTimer(0.0f), mpEffect(pEffect) {}

RPBsbDelayedEffect::~RPBsbDelayedEffect() {}

BOOL RPBsbDelayedEffect::VF_0x18() {
    switch (mStep) {
    case 0:
        if (mTimer < 0.0f) {
            mTimer = 0.0f;
            mStep++;
        }
        break;
    case 1:
        mpEffect->create();
        Remove();
        break;
    }

    mTimer -= 1.0f;
    return FALSE;
}
