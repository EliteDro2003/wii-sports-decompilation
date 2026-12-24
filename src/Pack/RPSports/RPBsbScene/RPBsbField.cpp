#include <Pack/RPGraphics/RPGrpCaptureTexture.h>
#include <Pack/RPGraphics/RPGrpDrawPathManager.h>
#include <Pack/RPGraphics/RPGrpDrawPathShadowTexture.h>
#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPGraphics/RPGrpModelManager.h>
#include <Pack/RPGraphics/RPGrpModelMaterial.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpShadowTexture.h>
#include <Pack/RPGraphics/RPGrpTexture.h>
#include <Pack/RPKernel/RPSysKokeshiGenInfo.h>
#include <Pack/RPKernel/RPSysKokeshiIcon.h>
#include <Pack/RPKernel/RPSysKokeshiLocation.h>
#include <Pack/RPKernel/RPSysMiddleDB.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBatter.h>
#include <Pack/RPSports/RPBsbScene/RPBsbField.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielder.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielderManager.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSoundActor.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsCpuData.h>
#include <Pack/RPUtility/RPUtlKokeshi.h>
#include <Pack/RPUtility/RPUtlMath.h>
#include <Pack/RPUtility/RPUtlResourceManager.h>

#include <egg/gfxe/eggDrawGX.h>

#include <math.h>

static const char* sKCollisionName = "bbl_Field_a.kcl";
static const char* sFieldFileName = "G3D/bbl_Field_a.brres";
static const char* sFieldModelName = "bbl_Field_a";
static const char* sScreenFileName = "G3D/bbl_Field_Screen.brres";
static const char* sScreenModelName = "bbl_Field_Screen";
static const char* sScoreFileName = "G3D/bbl_Field_Score.brres";
static const char* sScoreModelName = "bbl_Field_Score";

// The scores of the first team in each inning and its total, then the same of
// the second team
static const char* sNumAnmNames[] = {
    "bbl_Field_numA1", "bbl_Field_numA2", "bbl_Field_numA3", "bbl_Field_numA4",
    "bbl_Field_numB1", "bbl_Field_numB2", "bbl_Field_numB3", "bbl_Field_numB4"};
static const char* sNumMaterialNames[] = {"numA1", "numA2", "numA3", "numA4",
                                          "numB1", "numB2", "numB3", "numB4"};

static const char* sBatterShadowName = "shadow_tex1";
static const char* sPitcherShadowName = "shadow_tex2";
static const char* sCloudAnmNames0 = "bbl_Field_cloud01";
static const char* sCloudAnmNames1 = "bbl_Field_cloud02";

static GXColor sFieldColor = {0x2D, 0x1E, 0x00, 0xFF};

static RPUtlVec3 sHomePos(0.0f, 0.0f, 0.0f);
static RPUtlVec3 sUnused0 = sHomePos + RPUtlVec3(-50.0f, 0.0f, -50.0f);
static RPUtlVec3 sBehindHomePos = sHomePos + RPUtlVec3(-15.0f, 0.0f, -15.0f);
static RPUtlVec3 sFarBehindHomePos =
    sHomePos + RPUtlVec3(-50.0f, 0.0f, -50.0f);
static RPUtlVec3 sUnused1(0.0f, 80.0f, 0.0f);
static RPUtlVec3 sUnused2(0.0f, 2000.0f, 0.0f);

//! Where a right-handed and a left-handed batter stand
static RPUtlVec3 sBatPos[] = {RPUtlVec3(7.6000004f, 0.0f, -6.0f),
                              RPUtlVec3(-6.0f, 0.0f, 7.6000004f)};

static RPUtlVec3 sBasePos[] = {
    RPUtlVec3(static_cast<const nw4r::math::VEC3&>(sHomePos)),
    RPUtlVec3(5.0f, 0.0f, 213.0f),
    RPUtlVec3(217.0f, 0.0f, 217.0f), RPUtlVec3(213.0f, 0.0f, 5.0f),
    RPUtlVec3(-50.0f, 0.0f, 0.0f)};

static RPUtlVec3 sFielderPos[] = {
    RPUtlVec3(0.0f, 0.0f, 0.0f),     RPUtlVec3(108.8f, 3.6f, 108.8f),
    RPUtlVec3(-32.0f, 0.0f, -32.0f), RPUtlVec3(27.0f, 0.0f, 227.0f),
    RPUtlVec3(150.0f, 0.0f, 230.0f), RPUtlVec3(230.0f, 0.0f, 30.0f),
    RPUtlVec3(240.0f, 0.0f, 150.0f), RPUtlVec3(580.0f, 0.0f, 180.0f),
    RPUtlVec3(512.0f, 0.0f, 512.0f), RPUtlVec3(180.0f, 0.0f, 580.0f)};

//! Where the batters of the two teams wait
static RPUtlVec3 sBatterPos[] = {RPUtlVec3(120.0f, 0.0f, -145.0f),
                                 RPUtlVec3(-145.0f, 0.0f, 120.0f)};

static RPUtlVec3 sUnused3(-150.0f, -1.5f, -150.0f);
static RPUtlVec3 sUnused4 = sUnused3 + sHomePos;
static RPUtlVec3 sUnused5(-330.0f, 0.0f, -330.0f);
static RPUtlVec3 sUnused6 = sUnused5 + sHomePos;
// NOTE: The type is a guess, only the size is known
static nw4r::math::MTX34 sUnused7;

//! Speed into the ground from which a bounce has an effect
static f32 sBoundEffectSpeed = 0.5f;
//! Speed that a bounce keeps
static f32 sRestitution = 0.4f;
static f32 sFriction = 4.0f;
//! Distance from the home base where the outfield starts
static f32 sOutfieldDist = 300.0f;
//! Radius of a fielder
static f32 sFielderRadius = 4.0f;

static inline bool IsZero(const nw4r::math::VEC3& rVec) {
    return rVec.LenSq() <= NW4R_MATH_FLT_EPSILON;
}

inline void RPBsbField::SetTevKColor(int idx, const GXColor& rColor) {
    int num = GetModel()->GetMaterialNum();
    for (int i = 0; i < num; i++) {
        RPGrpModelMaterial* pMaterial = GetModel()->GetMaterials()[i];
        pMaterial->GetMatTevColor()->SetTevKColor(idx, rColor);
        pMaterial->SetSyncFlags(RPGrpModelMaterial::ESyncFlag_ResMatTev);
    }
}

RPBsbField::RPBsbField() {
    mpSound = NULL;
    unk58 = 0.4f;
    unk5C = false;
    mpScreenBoard = NULL;
    mpScoreBoard = NULL;
    mpCapture = NULL;
    mScale.x = 1.0f;
    mScale.y = 1.0f;
    mScale.z = 1.0f;
    RPUtlMath::Identity(&mMtx);

    mpSound = new RPBsbSoundActor();

    for (int i = 0; i < 2; i++) {
        mpShadows[i] = NULL;
    }

    for (int i = 0; i < 2; i++) {
        mCpuIndex[i] = 0;
        mIsCpu[i] = FALSE;
        mpIcons[i] = NULL;
    }
}

RPBsbField::~RPBsbField() {}

void RPBsbField::Create() {
    RPBsbKCol::Create();

    RPGrpDrawPathManager* pManager =
        RPGrpModelManager::GetCurrent()->GetDrawPathManager(0);

    for (int i = 0; i < 2; i++) {
        mpShadows[i] = new RPGrpShadowTexture(0x80, 1, 4);
        mpShadows[i]->InitList();
        mpShadows[i]->SHORT_0x70 |= 2;
        mpShadows[i]->mAlpha = 0x78;
        mpShadows[i]->VEC_0x78 = nw4r::math::VEC3(0.2f, -1.0f, 0.0f);
        pManager->GetDrawPathShadowTexture()->SetTexture(mpShadows[i]);
    }

    mpScreenBoard = new RPBsbBoard();
    mpScoreBoard = new RPBsbBoard();
    mpScreenBoard->mIsVisible = true;
    mpScoreBoard->mIsVisible = false;
}

void RPBsbField::LoadResource() {
    RPUtlResourceManager::instance()->LoadGameStageArchive("ballpark00.carc");

    RPGrpHandle handle =
        RPUtlModelDebug::Load(sFieldFileName, sFieldModelName,
                              RPUtlResourceManager::EArchive_GameStage, 0, 0);
    RPGrpModel* pModel = GetModel();
    pModel->SetDrawGroup(2);
    pModel->SetPriorityOpa(4);
    pModel->SetPriorityXlu(4);

    RPBsbKCol::Load(sKCollisionName);

    SetTevKColor(RPGrpModelMaterial::ETevKColor_Reg3, sFieldColor);

    RPGrpModelAnm* pAnm = pModel->GetModelAnm();
    pAnm->CreateBuffer(RPGrpModelAnm::Anm_TexSrt, 2);
    pAnm->RegistFromResFile(RPGrpModelAnm::Anm_TexSrt, 0, handle,
                            sCloudAnmNames0, 0);
    pAnm->Start(RPGrpModelAnm::Anm_TexSrt, 0);
    pAnm->RegistFromResFile(RPGrpModelAnm::Anm_TexSrt, 1, handle,
                            sCloudAnmNames1, 0);
    pAnm->Start(RPGrpModelAnm::Anm_TexSrt, 1);

    mpShadows[0]->Replace(pModel, sBatterShadowName);
    mpShadows[1]->Replace(pModel, sPitcherShadowName);

    mpScreenBoard->Load(sScreenFileName, sScreenModelName);
    mpScoreBoard->LoadAnm(sScoreFileName, sScoreModelName);

    for (int i = 0; i < 2; i++) {
        if (mpIcons[i] != NULL) {
            mpIcons[i]->LoadResource();
        }
    }

    RPGrpScreen* pScreen =
        RPGrpRenderer::GetCurrent()->GetView(0)->GetScreen();
    mpCapture = new RPGrpCaptureTexture(pScreen, GX_TF_RGB565);
    mpCapture->GetCapTexture()->setWrapS(GX_REPEAT);
    mpCapture->GetCapTexture()->setWrapT(GX_REPEAT);
    mpCapture->SetEfbFlags(6);
    GXColor clear = {0, 0, 0, 0};
    mpCapture->GetCapTexture()->setClearColor(clear);

    if (mpIcons[0] != NULL) {
        mpScoreBoard->GetModel()->ReplaceTexture(
            "faceDummy_A", RPGrpTexture(mpIcons[0]->GetResTIMG()), true);
    }
    if (mpIcons[1] != NULL) {
        mpScoreBoard->GetModel()->ReplaceTexture(
            "faceDummy_B", RPGrpTexture(mpIcons[1]->GetResTIMG()), true);
    }
}

void RPBsbField::Reset() {
    unk5C = true;
    mpScreenBoard->Reset();
    mpScoreBoard->Reset();

    for (int i = 0; i < 2; i++) {
        for (int j = 1; j <= 3; j++) {
            SetBoardScore(FALSE, i, j, 0);
        }
        SetBoardScore(TRUE, i, 4, 0);
    }
}

void RPBsbField::SetBoardCapture() {
    mpScreenBoard->GetModel()->ReplaceTexture("backscreen",
                                              RPGrpTexture(mpCapture), true);
}

void RPBsbField::SetBoardCpuIndex(int team, int cpu) {
    mCpuIndex[team] = cpu;
}

void RPBsbField::SetBoardCpu(int team, BOOL isCpu) {
    mIsCpu[team] = isCpu;
}

void RPBsbField::SetBoardType(int type) {
    switch (type) {
    case 0:
        mpScreenBoard->mIsVisible = true;
        mpScoreBoard->mIsVisible = false;
        break;
    case 1:
        mpScreenBoard->mIsVisible = false;
        mpScoreBoard->mIsVisible = true;
        break;
    }
}

void RPBsbField::SetBoardScore(BOOL lit, int team, int inning, int score) {
    mpScoreBoard->GetModel()->GetModelAnm()->SetFrame(
        RPGrpModelAnm::Anm_TexSrt, inning + team * 4 - 1, static_cast<f32>(score));

    RPGrpModelMaterial* pMaterial =
        mpScoreBoard->GetModel()->GetMaterial(sNumMaterialNames[inning + team * 4 - 1]);

    if (lit) {
        RPGrpModelMaterial::GenMode genMode;
        pMaterial->GetGenMode(&genMode);
        genMode.cullMode = GX_CULL_BACK;
        pMaterial->SetGenMode(genMode);
    } else {
        RPGrpModelMaterial::GenMode genMode;
        pMaterial->GetGenMode(&genMode);
        genMode.cullMode = GX_CULL_FRONT;
        pMaterial->SetGenMode(genMode);
    }
}

void RPBsbField::HideShadow(int no) {
    mpShadows[no]->ResetList();
}

void RPBsbField::SetBatterShadow(RPBsbAvatar* pBatter) {
    RPUtlKokeshi* pKokeshi = pBatter->mpKokeshi;
    RPGrpShadowTexture* pShadow = mpShadows[0];

    pShadow->ResetList();
    pShadow->setAdjust(1.5f);
    pShadow->AddModel(pKokeshi->GetBodyModel(), 1.0f);
    pShadow->AddModel(pKokeshi->GetHeadModel(), 1.0f);
    pShadow->AddModel(pKokeshi->GetLeftHand(), 1.0f);
    pShadow->AddModel(static_cast<RPBsbBatter*>(pBatter)->mpBat->GetModel(),
                      1.0f);
}

void RPBsbField::SetPitcherShadow(RPBsbAvatar* pPitcher) {
    RPUtlKokeshi* pKokeshi = pPitcher->mpKokeshi;
    RPGrpShadowTexture* pShadow = mpShadows[1];

    pShadow->ResetList();
    pShadow->setAdjust(1.5f);
    pShadow->AddModel(pKokeshi->GetBodyModel(), 1.0f);
    pShadow->AddModel(pKokeshi->GetHeadModel(), 1.0f);
    pShadow->AddModel(pKokeshi->GetRightHand(), 1.0f);
    pShadow->AddModel(static_cast<RPBsbFielder*>(pPitcher)->mpGlove->GetModel(),
                      1.0f);
}

RPUtlVec3 RPBsbField::GetHomePos() {
    return static_cast<const nw4r::math::VEC3&>(sHomePos);
}

RPUtlVec3 RPBsbField::GetBasePos(int base) {
    return static_cast<const nw4r::math::VEC3&>(sBasePos[base]);
}

RPUtlVec3 RPBsbField::GetBatPos(int side) {
    return static_cast<const nw4r::math::VEC3&>(sBatPos[side]);
}

RPUtlVec3 RPBsbField::GetPitchPos(int no) {
    return static_cast<const nw4r::math::VEC3&>(sFielderPos[no]);
}

RPUtlVec3 RPBsbField::GetBatterPos(int team) const {
    return static_cast<const nw4r::math::VEC3&>(sBatterPos[team]);
}

BOOL RPBsbField::IsFoulGround(const nw4r::math::VEC3& rPos) {
    static RPUtlVec3 offset(-0.5f, 0.0f, -0.5f);
    RPUtlVec3 limit = sHomePos + offset;

    if (rPos.x < limit.x || rPos.z < limit.z) {
        return TRUE;
    }

    return FALSE;
}

BOOL RPBsbField::IsFoulFly(const nw4r::math::VEC3& rPos) {
    static RPUtlVec3 offset(-20.0f, 0.0f, -20.0f);
    RPUtlVec3 limit = sHomePos + offset;

    if (rPos.x < limit.x || rPos.z < limit.z) {
        return TRUE;
    }

    return FALSE;
}

BOOL RPBsbField::IsFarFoul(const nw4r::math::VEC3& rPos) {
    static RPUtlVec3 offset(-130.0f, 0.0f, -130.0f);
    RPUtlVec3 limit = sHomePos + offset;

    if (rPos.x < limit.x || rPos.z < limit.z) {
        return TRUE;
    }

    return FALSE;
}

bool RPBsbField::IsBehindHome(const nw4r::math::VEC3& rPos) {
    return rPos.x + rPos.z + -1.0f * sBehindHomePos.x +
               -1.0f * sBehindHomePos.z <
           0.0f;
}

bool RPBsbField::IsFarBehindHome(const nw4r::math::VEC3& rPos) {
    return rPos.x + rPos.z + -1.0f * sFarBehindHomePos.x +
               -1.0f * sFarBehindHomePos.z <
           0.0f;
}

BOOL RPBsbField::IsOutfield(const RPUtlVec3& rPos) {
    if (!IsFoulGround(rPos)) {
        RPUtlVec3 dist = rPos - sHomePos;
        dist.y = 0.0f;

        if (nw4r::math::VEC3Len(&dist) > sOutfieldDist) {
            return TRUE;
        }
    }

    return FALSE;
}

BOOL RPBsbField::IsInfield(const nw4r::math::VEC3& rPos) {
    static RPUtlVec3 limit(209.0f, 0.0f, 209.0f);

    if (rPos.x < limit.x && rPos.z < limit.z) {
        return TRUE;
    }

    return FALSE;
}

BOOL RPBsbField::IsInAngle(RPBsbBall* pBall, f32 angle) {
    RPUtlVec3 dir = pBall->mpPhysics->GetVel();
    RPUtlVec3 center(1.0f, 0.0f, 1.0f);
    nw4r::math::VEC3Normalize(&center, &center);

    dir.y = 0.0f;
    if (IsZero(dir)) {
        dir.x = -1.0f;
        dir.y = 0.0f;
        dir.z = -1.0f;
    } else {
        nw4r::math::VEC3Normalize(&dir, &dir);
    }

    f32 between = acos(nw4r::math::VEC3Dot(&center, &dir));
    if (between < 0.017453292f * (0.5f * angle)) {
        return TRUE;
    }

    return FALSE;
}

BOOL RPBsbField::Check(Result* pResult, const nw4r::math::VEC3* pPos,
                       f32 radius) {
    if (RPBsbKCol::Check(pResult, pPos, radius)) {
        pResult->unk15 = true;

        switch (pResult->attribute) {
        case 9:
        case 10:
        case 11:
        case 12:
            pResult->unk14 = false;
            break;
        default:
            pResult->unk14 = true;
            break;
        }

        return TRUE;
    }

    return FALSE;
}

BOOL RPBsbField::CheckBall(Result* pResult, RPBsbBall* pBall) {
    RPBsbBallPhysics* pPhysics = pBall->mpPhysics;
    RPUtlVec3 pos = pPhysics->GetPos();
    RPUtlVec3 vel = pPhysics->GetVel();
    static f32 radiusOffset = 0.0f;
    f32 radius = pBall->mRadius;
    bool wasTouching = pPhysics->mIsCaught;
    bool isFirst = false;

    radius = radiusOffset + radius;
    pResult->ignoreAttribute = 2;

    if (Check(pResult, &pos, radius)) {
        if (!wasTouching) {
            isFirst = true;
        }

        RPUtlVec3 normal = static_cast<const nw4r::math::VEC3&>(pResult->push);
        f32 dot = nw4r::math::VEC3Dot(&normal, &vel);

        if (pResult->unk14 && dot < 0.0f) {
            pPhysics->mIsLanded = isFirst;
            pPhysics->SetPos(pos + normal);

            nw4r::math::VEC3Normalize(&normal, &normal);

            RPUtlVec3 velN;
            velN = RPUtlMath::Project(vel, normal);
            f32 speed = nw4r::math::VEC3Len(&velN);

            RPUtlVec3 velT;
            velT = vel - velN;

            f32 friction = 0.998f;
            if (!IsZero(velT)) {
                friction = sFriction / (1.0f + nw4r::math::VEC3Len(&velT));
            }
            if (friction > 1.0f) {
                friction = 1.0f;
            } else if (friction < 0.0f) {
                friction = 0.0f;
            }

            RPUtlVec3 bound;
            bound = velN * -1.0f * sRestitution;
            velT *= friction;
            vel = bound + velT;

            pPhysics->mVel = vel;
            pPhysics->SetSpin(normal, 1.0f);

            if (speed > sBoundEffectSpeed && !wasTouching) {
                pBall->PlayBoundSound();
                pBall->StartBoundEffect(pResult->attribute);
            }
        }

        if (pResult->attribute == 9) {
            pBall->Hide(false);
        }
    }

    return isFirst;
}

void RPBsbField::SetFielderShadows(RPBsbFielderManager* pManager) {
    for (int i = 0; i < 9; i++) {
        RPBsbFielder* pFielder = pManager->GetFielder(i);
        if (pFielder != NULL) {
            CollideFielder(pFielder);
        }
    }
}

void RPBsbField::Calc() {
    SetMtx(mScale, mMtx);
    RPUtlModelDebug::Calc();
    mpScreenBoard->Calc();
    mpScoreBoard->Calc();
}

void RPBsbField::CalcView() {
    if (unk5C) {
        mpSound->HoldCheer(unk58);
    }

    UpdateFrame();
    Entry();
    mpScreenBoard->Draw();
    mpScoreBoard->Draw();
}

void RPBsbField::Draw() {
    if (mpCapture != NULL) {
        mpCapture->Capture();
    }
}

void RPBsbField::CreateBoard() {
    RPSysMiddleDB* pMiddleDB =
        RPSportsBaseScene::GetInstance()->GetCpuData()->GetMiddleDB();
    RPSysKokeshiGenInfo info;

    info.SetWidth(0x80);
    info.SetHeight(0x80);
    info.SetOverSampling(true);
    const GXColor color = EGG::DrawGX::BLACK;
    info.SetIconBGType(RFLIconBG_Direct);
    info.SetIconBGColor(color);
    info.SetEdgeWidth(3);
    info.SetIconView(RPSysKokeshiManager::cIconView_Front);
    info.SetEdge(true);

    for (int i = 0; i < 2; i++) {
        if (!mIsCpu[i]) {
            info.SetPlayerNo(i);
            info.SetGenType(RPSysKokeshiManager::cGenType_Player);
            info.SetEdgeColor(color);
        } else {
            pMiddleDB->SetCurrentIndex(mCpuIndex[i]);

            RPSysKokeshiLocation location;
            location.SetDataSource(RFLDataSource_Middle);
            location.SetMiddleDB(pMiddleDB);
            info.SetGenType(RPSysKokeshiManager::cGenType_Friend);
            info.SetLocation(location);
            info.SetEdgeColor(color);
        }

        mpIcons[i] = new RPSysKokeshiIcon(&info);
    }
}

void RPBsbField::CollideFielder(RPBsbFielder* pFielder) {
    if (!pFielder->unk3FC) {
        return;
    }

    RPUtlVec3 pos = pFielder->GetPos();
    RPUtlVec3 center = static_cast<const nw4r::math::VEC3&>(pos);
    center.y += sFielderRadius;

    static Result result;
    result.ignoreAttribute = 2;

    if (Check(&result, &center, sFielderRadius)) {
        pos += result.push;
        pFielder->SetPos(pos);

        RPUtlVec3 vel = pFielder->GetVel();
        vel.y = 0.0f;
        pFielder->unk164 = vel;
    }

    pFielder->SetGround(result);
}

RPBsbBoard::~RPBsbBoard() {}

void RPBsbBoard::LoadAnm(const char* pFileName, const char* pModelName) {
    RPGrpHandle handle =
        RPUtlModelDebug::Load(pFileName, pModelName,
                              RPUtlResourceManager::EArchive_GameStage, 0, 0);
    RPGrpModel* pModel = mpModel;
    pModel->SetDrawGroup(2);
    pModel->SetPriorityOpa(4);
    pModel->SetPriorityXlu(4);

    RPGrpModelAnm* pAnm = pModel->GetModelAnm();
    pAnm->CreateBuffer(RPGrpModelAnm::Anm_TexSrt, 8);

    for (int i = 0; i < 8; i++) {
        pAnm->RegistFromResFile(RPGrpModelAnm::Anm_TexSrt, i, handle,
                                sNumAnmNames[i], 0);
        pAnm->Start(RPGrpModelAnm::Anm_TexSrt, i);
        pAnm->SetUpdateRate(RPGrpModelAnm::Anm_TexSrt, i, 0.0f);
        pAnm->SetFrame(RPGrpModelAnm::Anm_TexSrt, i, 0.0f);
    }
}

void RPBsbBoard::Load(const char* pFileName, const char* pModelName) {
    RPUtlModelDebug::Load(pFileName, pModelName,
                          RPUtlResourceManager::EArchive_GameStage, 0, 0);
    RPGrpModel* pModel = mpModel;
    pModel->SetDrawGroup(2);
    pModel->SetPriorityOpa(4);
    pModel->SetPriorityXlu(4);
}

void RPBsbBoard::Reset() {}

void RPBsbBoard::Calc() {
    RPUtlModelDebug::Calc();
}

void RPBsbBoard::Draw() {
    if (mIsVisible) {
        UpdateFrame();
        Entry();
    }
}
