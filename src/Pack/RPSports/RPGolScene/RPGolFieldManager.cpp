#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSingleton.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraMap.h>
#include <Pack/RPSports/RPGolScene/RPGolClubManager.h>
#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolEffect.h>
#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolLayoutArg.h>
#include <Pack/RPSports/RPGolScene/RPGolLayoutManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolModel.h>
#include <Pack/RPSports/RPGolScene/RPGolPin.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolString.h>
#include <Pack/RPSports/RPGolScene/RPGolTarget.h>
#include <Pack/RPSports/RPGolScene/RPGolTargetPin.h>
#include <Pack/RPSports/RPGolScene/RPGolTee.h>
#include <Pack/RPSports/RPGolScene/RPGolTree.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlMtx.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlUnit.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>
#include <Pack/RPSports/RPGolScene/RPGolWind.h>
#include <Pack/RPUtility/RPUtlDohGraphSun.h>
#include <Pack/RPUtility/RPUtlMapData.h>

// The order of these headers sets the order of the vtables
// clang-format off
#include <Pack/RPSports/RPGolScene/RPGolTreeWater.h>
#include <Pack/RPSports/RPGolScene/RPGolTeeObj.h>
#include <Pack/RPSports/RPGolScene/RPGolSky.h>
#include <Pack/RPSports/RPGolScene/RPGolCup.h>
// clang-format on

#include <egg/core.h>
#include <egg/gfxe.h>

#include <nw4r/math.h>
#include <revolution/GX.h>
#include <revolution/MTX.h>

// NOTE: The functions are written in reverse address order (-inline deferred).
// All names in this file are guesses.

//! Texture coordinate matrices of the green
enum { EFFECT_MTX_GRID = 0, EFFECT_MTX_CUP = 2 };

//! Material of the green
static const char* sGreenName = "M_Green";

//! Files that are used if the course has none of its own
static const char* sLightFile = "Environment/scene_Light.plight";
static const char* sLightMapFile = "Environment/scene_Lm.plmap";
static const char* sBloomFile = "Environment/scene_Bloom.pblm";

//! Color of the shadows
static const GXColor sShadowColor = {0, 0, 0, 80};
//! Color of the grid on the green
static const GXColor sGridColor = {30, 60, 90, 255};

//! Textures of the course model that the shadows replace
static const char* sShadowNames[] = {"projection_1", "projection_2",
                                     "projection_3"};
static const u16 sShadowSizes[] = {128, 400, 400};
static const bool sShadowFlags[] = {true, false, false};
//! Height of the light above the ground, in degrees
static const f32 sShadowAngles[] = {45.0f, 45.0f, 45.0f};

// The definitions are at the end of the file
static const char* GetScenePath(const char* pExt);
static const char* GetPartName(const char* pExt, const char* pDir,
                               const char* pName);
static const char* GetCollisionFile();
static const char* GetMapDataFile();
static const char* GetCourseFile();
static const char* GetCourseModel();
static const char* GetCameraAnimName();
static const char* GetSceneAnimName();
static const char* GetLightMapFile();
static const char* GetBloomFile();
static const char* GetLightFile();
static const char* GetMapFile();
static const char* GetMapModel();
static const char* GetMapTreeModel();

static inline f32 Lerp(f32 from, f32 to, f32 t) {
    return from + t * (to - from);
}

static inline bool IsLess(f32 a, f32 b) {
    return a < b;
}

/**
 * @brief Keeps the lower one of two values
 *
 * @return Whether the value was lower
 */
static inline BOOL UpdateMin(f32* pMin, f32 value) {
    if (value < *pMin) {
        *pMin = value;
        return TRUE;
    }
    return FALSE;
}

/**
 * @brief Gets the material of the green
 */
static inline RPGrpModelMaterial* GetGreenMaterial(const RPGolModel* pModel) {
    return pModel->GetModel()->GetMaterial(sGreenName);
}

RP_SINGLETON_IMPL(RPGolFieldManager);

//! Half of the size of a square of the grid
static f32 sGridSize = RPGolUtlUnit::FromYard(2.0f);

RPGolFieldManager::RPGolFieldManager() {
    mpCourse = new RPGolModel();
    mpMap = new RPGolModel();
    mpMapTree = new RPGolModel();
    mpWind = new RPGolWind();
    mpTeeObj = NULL;
    mpTargets = NULL;
    mpSky = NULL;
    mpCup = new RPGolCup();

    mpHoleEffect = new RPSysEffect("Gol_mapobj_hole", 1, 0);
    mpHoleGreenEffect = new RPSysEffect("Gol_mapobj_hole_green", 1, 0);
    mpPlayerEffect = new RPSysEffect("Gol_mapobj_player", 1, 0);
    mpBarEffect = new RPSysEffect("Gol_mapobj_bar", 1, 0);
    mpBarPointEffect = new RPSysEffect("Gol_mapobj_barpoint", 1, 0);
    mpTargetEffect = new RPSysEffect("Gol_mapobj_target", 1, 0);
    mIsKillTarget = false;

    mpTargetPins = NULL;

    mpSun = new RPUtlDohGraphSun(1);
    mpSun->SetConeScale(0.001f);
    mpSun->SetSunSize(220.0f);
    mpSun->SetLensScale(0.08f);
    mpSun->SetLensDepth(0.85f, 1.0f);
}

RPGolFieldManager::~RPGolFieldManager() {}

void RPGolFieldManager::LoadTargetPins() {
    for (int i = 0; i < TARGET_PIN_NUM; i++) {
        mpTargetPins[i].LoadResource();
    }
}

void RPGolFieldManager::LoadResource() {
    mpMapData = RPUtlMapData::Create(
        RPGolResourceManager::hasFile(GetMapDataFile(),
                                      RPGolResourceManager::EArchive_GameStage),
        1, EGG::Heap::getCurrentHeap());
    CountObjects();
    CreateObjects();

    void* pCollision = RPGolResourceManager::hasFile(
        GetCollisionFile(), RPGolResourceManager::EArchive_GameStage);
    RPGolKColManager::GetInstance()->Init(
        static_cast<RPGolKclHeader*>(pCollision));

    LoadModels();
    CreateShadowTextures();

    mpWind->LoadResource();
    mpCup->LoadResource();
    LoadTargetPins();

    mpSun->CreateModel();
    mpSun->GetEntry(0).viewID = 0;
}

void RPGolFieldManager::Reset() {
    for (int i = 0; i < mTeeNum; i++) {
        mpTees[i].Calc();
    }

    SelectPin();

    mIsGrid = false;
    mGridRate = 0.0f;

    for (int i = 0; i < TARGET_PIN_NUM; i++) {
        mpTargetPins[i].Reset();
    }

    mpSun->Reset();
}

void RPGolFieldManager::SetupTraining() {
    SelectPin();
}

/**
 * @brief Moves the cup to the pin and the tee of the hole
 */
void RPGolFieldManager::SelectPin() {
    mpCurrentTee = &mpTees[RPGolConfig::GetInstance()->GetCurrentTee()];
    mpCurrentTee->SetLevel(RPGolConfig::GetInstance()->GetCurrentTeeLevel());
    mpCurrentPin = &mpPins[RPGolConfig::GetInstance()->GetCurrentPin()];
    mpCup->SetPos(mpCurrentPin->GetPos());
    SetupCupGrid();
}

void RPGolFieldManager::SetupFirst() {
    for (int i = 0; i < mPinNum; i++) {
        mpPins[i].SetupShot();
    }
}

void RPGolFieldManager::SetupShot(int player) {
    if (player == 0) {
        mIsGrid = false;
        mGridRate = 0.0f;
    }

    mpCurrentPin->Reset();
    for (int i = 0; i < mTreeNum; i++) {
        mpTrees[i].SetupShot();
    }

    if (player == 0) {
        mIsMapVisible = false;
        mIsMapWait = false;
        RPGolDrawManager::GetInstance()->PlaceMap();
    }
    if (player == 0) {
        mIsWindVisible = false;
        RPGolDrawManager::GetInstance()->PlaceSmall();
    }
}

static inline nw4r::g3d::ResAnmScn
GetSceneAnim(const RPGrpModelResManager* pResManager, RPGrpHandle handle,
             const char* pName) {
    return pResManager->GetData<RPGrpModelResManager::Type_ResAnmScn>(handle,
                                                                      pName);
}

/**
 * @brief Gets the length of a scene animation
 */
static inline int GetSceneAnimFrame(const RPGrpModelResManager* pResManager,
                                    RPGrpHandle handle, const char* pName) {
    return GetSceneAnim(pResManager, handle, pName).GetNumFrame();
}

void RPGolFieldManager::LoadModels() {
    RPGrpModelResManager* pResManager = RPGrpModelResManager::GetCurrent();

    RPGrpHandle handle = RPGolResourceManager::createModel(
        GetCourseFile(), RPGolResourceManager::EArchive_GameStage);
    const char* pName = GetCourseModel();
    mpCourse->Construct(handle, pName, 0, 0, 1, 0, 0, 1);
    mpCourse->GetModel()->SetUnk3(RPGolDrawManager::UNK3_FIELD);
    if (pResManager->HasFile<RPGrpModelResManager::Type_ResAnmTexSrt>(handle,
                                                                      pName)) {
        mpCourse->RegistAnim(handle, RPGrpModelAnm::Anm_TexSrt, pName, true);
    }

    pName = GetCameraAnimName();
    if (pResManager->HasFile<RPGrpModelResManager::Type_ResAnmScn>(handle,
                                                                   pName)) {
        RPGolCameraManager::GetInstance()->SetDemoAnim(
            handle, pName, GetSceneAnimFrame(pResManager, handle, pName));
    }

    if (RPGolConfig::fn_8029D970()) {
        GetGreenMaterial(mpCourse)->SetManualMapMode(EFFECT_MTX_GRID);
        GetGreenMaterial(mpCourse)->SetManualMapMode(EFFECT_MTX_CUP);
    }

    pName = GetSceneAnimName();
    RPGrpLightManager* pLightManager =
        RPGrpModelManager::GetCurrent()->GetModelScene(0)->GetLightManager();
    pLightManager->LoadScnLight(handle, pName);
    RPGrpModelManager::GetCurrent()
        ->GetModelScene(0)
        ->GetFogManager()
        ->LoadScnFog(handle, pName);

    RPGrpDrawPathLightMap* pLightMap = RPGrpModelManager::GetCurrent()
                                           ->GetDrawPathManager(0)
                                           ->GetDrawPathLightMap();
    const char* pFile = GetLightMapFile();
    pLightMap->SetBinary(
        RPGolResourceManager::checkFile(
            pFile, RPGolResourceManager::EArchive_GameStage)
            ? RPGolResourceManager::hasFile(
                  pFile, RPGolResourceManager::EArchive_GameStage)
            : RPGolResourceManager::hasFile(
                  sLightMapFile, RPGolResourceManager::EArchive_GameCommon));

    RPGrpDrawPathBloom* pBloom = RPGrpModelManager::GetCurrent()
                                     ->GetDrawPathManager(0)
                                     ->GetDrawPathBloom();
    pFile = GetBloomFile();
    pBloom->SetBinary(
        RPGolResourceManager::checkFile(
            pFile, RPGolResourceManager::EArchive_GameStage)
            ? RPGolResourceManager::hasFile(
                  pFile, RPGolResourceManager::EArchive_GameStage)
            : RPGolResourceManager::hasFile(
                  sBloomFile, RPGolResourceManager::EArchive_GameCommon));

    pFile = GetLightFile();
    pLightManager->SetBinary(
        RPGolResourceManager::checkFile(
            pFile, RPGolResourceManager::EArchive_GameStage)
            ? RPGolResourceManager::hasFile(
                  pFile, RPGolResourceManager::EArchive_GameStage)
            : RPGolResourceManager::hasFile(
                  sLightFile, RPGolResourceManager::EArchive_GameCommon));

    handle = RPGolResourceManager::createModel(
        GetMapFile(), RPGolResourceManager::EArchive_GameStage);
    pName = GetMapModel();
    mpMap->Construct(handle, pName, 1, 1, 1, 0, 0, 1);
    if (pResManager->HasFile<RPGrpModelResManager::Type_ResAnmTexSrt>(handle,
                                                                      pName)) {
        mpMap->RegistAnim(handle, RPGrpModelAnm::Anm_TexSrt, pName, true);
    }

    pName = GetMapTreeModel();
    if (pResManager->HasFile<RPGrpModelResManager::Type_ResMdl>(handle,
                                                                pName)) {
        mpMapTree->Construct(handle, pName, 1, 1, 1, 0, 0, 1);
    } else {
        mpMapTree = NULL;
    }

    if (RPGolConfig::fn_8029D970()) {
        GetGreenMaterial(mpMap)->SetManualMapMode(EFFECT_MTX_GRID);
        GetGreenMaterial(mpMap)->SetManualMapMode(EFFECT_MTX_CUP);
    }
}

void RPGolFieldManager::PreCalc() {
    if (RPGolConfig::fn_8029D970()) {
        for (int i = 0; i < SHADOW_NUM; i++) {
            mpShadows[i]->ResetList();
        }
    }
}

void RPGolFieldManager::Calc() {
    if (RPGolCameraManager::IsFollowing() ||
        RPGolConfig::GetInstance()->IsNearpin()) {
        mpSun->GetEntry(0).enable = false;
    } else {
        mpSun->GetEntry(0).enable = true;
    }

    mpSun->Calc(mSunPos);
}

void RPGolFieldManager::CalcTrees() {
    RPGolCameraBase* pCamera = RPGolCameraManager::GetInstance()->GetCurrent();
    for (int i = 0; i < mTreeNum; i++) {
        mpTrees[i].Calc(pCamera);
    }
}

void RPGolFieldManager::CalcTargets() {
    for (int i = 0; i < mTargetNum; i++) {
        mpTargets[i].Calc();
    }
}

void RPGolFieldManager::CalcTargetPins() {
    for (int i = 0; i < TARGET_PIN_NUM; i++) {
        mpTargetPins[i].Calc();
    }
}

void RPGolFieldManager::PostCalc() {
    mpCourse->UpdateFrame();
    if (mpSky != NULL) {
        mpSky->UpdateFrame();
    }

    UpdateGridColor();

    CalcTrees();

    mpCurrentPin->Calc();

    if (RPGolConfig::GetInstance()->IsTarget()) {
        CalcTargets();
        CalcTargetPins();
    }

    CalcMapEffects();
    RPGolDrawManager::GetInstance()->PlaceSmall();
    mpWind->Calc();
}

/**
 * @brief Converts a pose to a matrix
 */
static inline void SetMtx(nw4r::math::MTX34* pMtx, const RPGolPose& rPose) {
    pMtx->_00 = rPose.dir.x.x;
    pMtx->_01 = rPose.dir.y.x;
    pMtx->_02 = rPose.dir.z.x;
    pMtx->_03 = rPose.pos.x;
    pMtx->_10 = rPose.dir.x.y;
    pMtx->_11 = rPose.dir.y.y;
    pMtx->_12 = rPose.dir.z.y;
    pMtx->_13 = rPose.pos.y;
    pMtx->_20 = rPose.dir.x.z;
    pMtx->_21 = rPose.dir.y.z;
    pMtx->_22 = rPose.dir.z.z;
    pMtx->_23 = rPose.pos.z;
}

/**
 * @brief Gets how much the camera of the map has zoomed in
 */
// NOTE: Not matching. The first two loads of the scales are swapped. Tried 20
// forms: other orders of the locals, and an inline curve with every order of
// its arguments.
static inline f32 GetMapScale(const RPGolCameraMap* pMap) {
    if (!pMap->IsZoom()) {
        return 1.0f;
    }
    f32 from = pMap->GetHoleScale();
    f32 to = pMap->GetBallScale();
    f32 t = pMap->GetZoomRate();
    return (from + (2.0f * t - 3.0f) * (t * (t * (from - to)))) / to;
}

void RPGolFieldManager::CalcMapEffects() {
    RPGolDrawManager::GetInstance()->PlaceMap();
    f32 zoom = GetMapScale(RPGolCameraManager::GetMap());

    mpMap->UpdateFrame();

    if (IsMapHidden()) {
        mpHoleGreenEffect->forceKill();
        mpBarEffect->forceKill();
        mpBarPointEffect->forceKill();
        mpTargetEffect->forceKill();
        mpPlayerEffect->forceKill();
        mpHoleEffect->forceKill();
        return;
    }

    f32 screen = RPGolDrawManager::GetInstance()->GetMapScreen()->GetScale().x;
    f32 size = 0.04f * screen / zoom;
    f32 pointSize = 0.05f * screen / zoom;
    nw4r::math::VEC2 scale(size, size);
    nw4r::math::VEC2 pointScale(pointSize, pointSize);

    RPGolDir dir;
    RPGolUtlMtx::FromDirXZ(
        &dir,
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->GetShotDir());
    RPGolPose pose(dir, RPGolPlayerManager::GetInstance()
                            ->GetCurrentPlayer()
                            ->GetBallPos());
    nw4r::math::MTX34 mtx;
    SetMtx(&mtx, pose);

    if (!RPGolConfig::GetInstance()->IsTarget() &&
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->IsOnGreen()) {
        nw4r::math::VEC2 holeScale(2.1f, 2.1f);
        mpHoleGreenEffect->create();
        mpHoleGreenEffect->setPos(mpCup->GetPos());
        mpHoleGreenEffect->setParticleScale(holeScale);
        mpHoleGreenEffect->update();
    }

    // The bar is as long as the club can shoot
    f32 length = RPGolClubManager::GetClubDistance() / 2000.0f;
    mtx._02 *= length;
    mtx._12 *= length;
    mtx._22 *= length;

    mpBarEffect->create();
    mpBarEffect->setMtx(mtx);
    nw4r::math::VEC2 barScale(0.7f * scale.x, scale.y);
    mpBarEffect->setParticleScale(barScale);
    mpBarEffect->update();

    if (!RPGolConfig::GetInstance()->IsTarget() &&
        !RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->IsOnGreen()) {
        mpHoleEffect->create();
        mpHoleEffect->setPos(mpCup->GetPos());
        mpHoleEffect->setParticleScale(scale);
        mpHoleEffect->update();
    }

    if (mIsKillTarget) {
        mIsKillTarget = false;
        mpTargetEffect->forceKill();
    }

    mpBarPointEffect->create();
    mpTargetEffect->create();
    mpPlayerEffect->create();
    mpBarPointEffect->setMtx(mtx);
    mpTargetEffect->setMtx(mtx);
    mpPlayerEffect->setMtx(mtx);
    mpBarPointEffect->setParticleScale(pointScale);
    mpTargetEffect->setParticleScale(scale);
    mpPlayerEffect->setParticleScale(scale);
    mpBarPointEffect->update();
    mpTargetEffect->update();
    mpPlayerEffect->update();
}

void RPGolFieldManager::fn_80292678(RPGolCameraBase* pCamera) {
    for (int i = 0; i < mTreeNum; i++) {
        mpTrees[i].SelectModel(pCamera);
    }
}

BOOL RPGolFieldManager::IsMapHidden() {
    if (RPGolPlayerManager::GetInstance()->IsExplain()) {
        mIsMapWait = true;
    } else if (!RPGolPlayerManager::GetInstance()
                    ->GetCurrentPlayer()
                    ->GetController()
                    ->down(EGG::cCORE_BUTTON_A)) {
        mIsMapWait = false;
    }

    if (mIsMapWait) {
        return TRUE;
    }
    if (RPGolDrawManager::GetInstance()->IsHideMap()) {
        return TRUE;
    }
    if (!RPGolCameraManager::GetMap()->IsStarted()) {
        return TRUE;
    }
    if (RPGolCameraManager::GetInstance()->IsDemo()) {
        return TRUE;
    }
    if (RPGolCameraManager::IsPlayerView()) {
        return TRUE;
    }
    if (RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->IsUnk74()) {
        return TRUE;
    }
    return !mIsMapVisible;
}

/**
 * @brief Tests whether the small window with the wind is hidden
 */
BOOL RPGolFieldManager::IsWindHidden() const {
    if (RPGolDrawManager::GetInstance()->IsHideMap()) {
        return TRUE;
    }
    if (RPGolCameraManager::GetInstance()->IsDemo()) {
        return TRUE;
    }
    if (RPGolCameraManager::IsPlayerView()) {
        return TRUE;
    }
    if (RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->IsUnk74()) {
        return TRUE;
    }
    return !mIsWindVisible;
}

void RPGolFieldManager::CalcModel() {
    int type = RPGolConfig::GetInstance()->GetUnkAC(2);

    mpCourse->Calc();
    if (!IsMapHidden()) {
        mpMap->Calc();
        if (mpMapTree != NULL) {
            mpMapTree->Calc();
        }
    }
    if (mpTeeObj != NULL) {
        mpTeeObj->Calc();
    }
    if (type != 6 && mpSky != NULL) {
        mpSky->Calc();
    }

    if (type != 4 && type != 6) {
        for (int i = 0; i < mTreeNum; i++) {
            mpTrees[i].CalcModel();
        }
        for (int i = 0; i < mTreeWaterNum; i++) {
            mpTreeWaters[i].Calc();
        }
    }

    if (RPGolConfig::GetInstance()->IsTarget()) {
        for (int i = 0; i < mTargetNum; i++) {
            mpTargets[i].CalcModel(IsMapHidden());
        }
        for (int i = 0; i < TARGET_PIN_NUM; i++) {
            mpTargetPins[i].CalcModel();
        }
    }

    if (!RPGolConfig::GetInstance()->IsTarget()) {
        mpCurrentPin->CalcModel();
    }
    mpCup->CalcModel();

    if (!IsWindHidden()) {
        mpWind->CalcModel();
    }

    if (mShadowTimer > 0) {
        mShadowTimer--;
    } else {
        mpShadows[1]->SHORT_0x70 &= ~0x10;
    }
}

const RPGolVec3& RPGolFieldManager::fn_802922EC() const {
    return mpCurrentTee->GetPos();
}

const RPGolVec3* RPGolFieldManager::GetTeeDir() const {
    if (mpCurrentTee->GetLevel() == 0) {
        return &mpCurrentTee->GetDir().z;
    }
    return NULL;
}

BOOL RPGolFieldManager::IsFirstLevel() const {
    return mpCurrentTee->GetLevel() == 0;
}

const RPGolVec3& RPGolFieldManager::GetPinPos() const {
    if (mTargetNum > 0) {
        return mpTargets[0].GetPos();
    }
    return mpCurrentPin->GetPos();
}

/**
 * @brief Sets the opacity and the blur of a shadow
 */
static inline void SetupShadow(RPGrpShadowTexture*& rpShadow) {
    rpShadow->SetAlpha(sShadowColor.a);
    EGG::ShadowTexture::Blur blur0 = {1.0f, 65};
    rpShadow->SetBlur0(blur0);
    EGG::ShadowTexture::Blur blur1 = {2.0f, 45};
    rpShadow->SetBlur1(blur1);
}

void RPGolFieldManager::CreateShadowTextures() {
    if (!RPGolConfig::fn_8029D970()) {
        return;
    }

    for (int i = 0; i < SHADOW_NUM; i++) {
        RPGrpShadowTexture*& rpShadow = mpShadows[i];
        rpShadow = new RPGrpShadowTexture(sShadowSizes[i], 1, 128);
        rpShadow->InitList();
        if (sShadowFlags[i]) {
            rpShadow->SHORT_0x70 |= 0x2;
        } else {
            rpShadow->SHORT_0x70 &= ~0x2;
        }
        RPGolDrawManager::GetInstance()->SetShadowTexture(i, rpShadow);
        rpShadow->Replace(mpCourse->GetModel(), sShadowNames[i]);
    }

    if (RPGolConfig::fn_8029D970()) {
        mpCourse->SetTevKColor(3, sShadowColor);

        for (int i = 0; i < SHADOW_NUM; i++) {
            SetupShadow(mpShadows[i]);
        }
    }

    UpdateLight();
}

void RPGolFieldManager::CountObjects() {
    u16 num = mpMapData->GetObjectNum();

    mTreeNum = 0;
    mTreeWaterNum = 0;
    mTeeNum = 0;
    mTargetNum = 0;
    mPinNum = 0;

    for (int i = 0; i < num; i++) {
        RPUtlMapData::Object* pObject = mpMapData->GetObject(i);

        switch (pObject->type) {
        case EObject_Tree1:
        case EObject_Tree2:
        case EObject_Tree3:
        case EObject_Tree4:
        case EObject_Tree5: {
            mTreeNum++;
            break;
        }
        case EObject_TreeWater1:
        case EObject_TreeWater2:
        case EObject_TreeWater3:
        case EObject_TreeWater4:
        case EObject_TreeWater5: {
            mTreeWaterNum++;
            break;
        }
        case EObject_TargetA:
        case EObject_TargetB:
        case EObject_TargetC:
        case EObject_TargetD: {
            if (RPGolConfig::GetInstance()->IsTarget()) {
                mTargetNum++;
            }
            break;
        }
        case EObject_Pin: {
            RPGolConfig::GetInstance()->SetPin(pObject->params[0], mPinNum);
            mPinNum++;
            break;
        }
        case EObject_Tee: {
            mTeeNum++;
            break;
        }
        }
    }
}

void RPGolFieldManager::CreateObjects() {
    u16 num = mpMapData->GetObjectNum();

    RPGolTree* pTree = mpTrees = new RPGolTree[mTreeNum];
    RPGolTreeWater* pTreeWater = mpTreeWaters =
        new RPGolTreeWater[mTreeWaterNum];
    RPGolTee* pTee = mpTees = new RPGolTee[mTeeNum];
    RPGolTarget* pTarget = mpTargets = new RPGolTarget[mTargetNum];
    RPGolPin* pPin = mpPins = new RPGolPin[mPinNum];
    mpTargetPins = new RPGolTargetPin[TARGET_PIN_NUM];

    for (int i = 0; i < num; i++) {
        RPUtlMapData::Object* pObject = mpMapData->GetObject(i);
        // The map data and the models share this layout
        RPGolModel::Placement* pPlacement =
            reinterpret_cast<RPGolModel::Placement*>(pObject);

        switch (pObject->type) {
        case EObject_Tree1: {
            pTree->Create(pPlacement, i, 1);
            pTree++;
            break;
        }
        case EObject_Tree2: {
            pTree->Create(pPlacement, i, 2);
            pTree++;
            break;
        }
        case EObject_Tree3: {
            pTree->Create(pPlacement, i, 3);
            pTree++;
            break;
        }
        case EObject_Tree4: {
            pTree->Create(pPlacement, i, 4);
            pTree++;
            break;
        }
        case EObject_Tree5: {
            pTree->Create(pPlacement, i, 5);
            pTree++;
            break;
        }
        case EObject_TreeWater1: {
            pTreeWater->Create(pPlacement, i, 1);
            pTreeWater++;
            break;
        }
        case EObject_TreeWater2: {
            pTreeWater->Create(pPlacement, i, 2);
            pTreeWater++;
            break;
        }
        case EObject_TreeWater3: {
            pTreeWater->Create(pPlacement, i, 3);
            pTreeWater++;
            break;
        }
        case EObject_TreeWater4: {
            pTreeWater->Create(pPlacement, i, 4);
            pTreeWater++;
            break;
        }
        case EObject_TreeWater5: {
            pTreeWater->Create(pPlacement, i, 5);
            pTreeWater++;
            break;
        }
        case EObject_Sky: {
            mpSky = new RPGolSky();
            mpSky->Create(pPlacement, i);
            break;
        }
        case EObject_TargetD: {
            if (RPGolConfig::GetInstance()->IsTarget()) {
                if (RPGolConfig::GetInstance()->IsTarget()) {
                    pTarget->Create(pPlacement, i, RPGolTarget::EType_D);
                    pTarget++;
                }
            }
            break;
        }
        case EObject_TargetC: {
            if (RPGolConfig::GetInstance()->IsTarget()) {
                pTarget->Create(pPlacement, i, RPGolTarget::EType_C);
                pTarget++;
            }
            break;
        }
        case EObject_TargetB: {
            if (RPGolConfig::GetInstance()->IsTarget()) {
                pTarget->Create(pPlacement, i, RPGolTarget::EType_B);
                pTarget++;
            }
            break;
        }
        case EObject_TargetA: {
            if (RPGolConfig::GetInstance()->IsTarget()) {
                pTarget->Create(pPlacement, i, RPGolTarget::EType_A);
                pTarget++;
            }
            break;
        }
        case EObject_Pin: {
            pPin->Create(pPlacement, i);
            pPin++;
            break;
        }
        case EObject_Tee: {
            pTee->SetPlacement(pPlacement);
            RPGolConfig::GetInstance()->AddTee(pObject->params[0],
                                               pTee - mpTees,
                                               pObject->params[1], FALSE);
            pTee++;
            break;
        }
        case EObject_TeeObj: {
            mpTeeObj = new RPGolTeeObj();
            mpTeeObj->Create(pPlacement, i);
            break;
        }
        }
    }
}

void RPGolFieldManager::DrawOpa() {
    if (!RPGolConfig::GetInstance()->IsTarget()) {
        mpCurrentPin->DrawLine();
    }
}

void RPGolFieldManager::AddShadowModel(int idx, RPGrpModel* pModel,
                                       BOOL useMaterial) {
    if (RPGolConfig::fn_8029D970()) {
        RPGrpShadowTexture* pShadow = GetInstance()->mpShadows[idx];
        if (useMaterial) {
            pShadow->AddModelUseMaterial(pModel, 1.0f);
        } else {
            pShadow->AddModel(pModel, 1.0f);
        }
    }
}

void RPGolFieldManager::SetShadowAlpha(int idx, f32 alpha) {
    if (RPGolConfig::fn_8029D970()) {
        GetInstance()->mpShadows[idx]->SetAlpha(sShadowColor.a * alpha);
    }
}

/**
 * @brief Moves the picture of the hole on the green to the cup
 */
void RPGolFieldManager::SetupCupGrid() {
    if (RPGolConfig::fn_8029D970()) {
        RPGrpModelMaterial* pMaterial = GetGreenMaterial(mpCourse);

        nw4r::math::MTX34 projMtx;
        f32 size = 32.5f * RPGolCup::fn_802B7450() / 1.5f;
        C_MTXLightOrtho(projMtx, size, -size, size, -size, 1.0f, 1.0f, 0.05f,
                        0.95f);

        RPGolDir dir(RPGolUtlVec::Z, RPGolUtlVec::X, RPGolUtlVec::Y);
        nw4r::math::MTX34 invMtx;
        RPGolUtlMtx::MakeInvMtx(dir, mpCup->GetPos(), &invMtx);

        nw4r::math::MTX34Mult(pMaterial->GetEffectMtx(EFFECT_MTX_CUP), &projMtx,
                              &invMtx);
        pMaterial->SetSyncFlags(RPGrpModelMaterial::ESyncFlag_ResTexSrt);
    }
}

void RPGolFieldManager::CalcGrid() {
    UpdateGrid();
}

void RPGolFieldManager::UpdateGrid() {
    if (RPGolConfig::fn_8029D970()) {
        RPGrpModelMaterial* pMaterial = GetGreenMaterial(mpCourse);
        RPGrpModelMaterial* pMapMaterial = GetGreenMaterial(mpMap);

        nw4r::math::MTX34 projMtx;
        C_MTXLightOrtho(projMtx, sGridSize, -sGridSize, sGridSize, -sGridSize,
                        1.0f, 1.0f, 0.75f, 0.75f);

        RPGolVec2 pinDir;
        RPGolMath::SubXZ(
            &pinDir,
            RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->GetBallPos(),
            GetPinPos());
        if (0.0f != RPGolMath::Normalize(&pinDir)) {
            RPGolDir dir;
            dir.y.Set(pinDir.x, 0.0f, pinDir.y);
            dir.z.Set(0.0f, 1.0f, 0.0f);
            nw4r::math::VEC3Cross(&dir.x, &dir.y, &dir.z);

            nw4r::math::MTX34 invMtx;
            RPGolUtlMtx::MakeInvMtx(dir, GetPinPos(), &invMtx);

            nw4r::math::MTX34Mult(pMaterial->GetEffectMtx(EFFECT_MTX_GRID),
                                  &projMtx, &invMtx);
            nw4r::math::MTX34Mult(pMapMaterial->GetEffectMtx(EFFECT_MTX_GRID),
                                  &projMtx, &invMtx);
            pMaterial->SetSyncFlags(RPGrpModelMaterial::ESyncFlag_ResTexSrt);
            pMapMaterial->SetSyncFlags(RPGrpModelMaterial::ESyncFlag_ResTexSrt);
        }
    }
}

static inline f32 AddMin(f32 x, f32 add, f32 max) {
    f32 sum = x + add;
    return sum > max ? max : sum;
}

static inline f32 SubMax(f32 x, f32 sub, f32 min) {
    f32 diff = x - sub;
    return diff < min ? min : diff;
}

/**
 * @brief Sets the color of the grid on a model
 */
static inline void SetGreenColor(const RPGolModel* pModel,
                                 const GXColor& rColor) {
    GXColor color;
    color.r = rColor.r;
    color.g = rColor.g;
    color.b = rColor.b;
    color.a = 255;
    RPGrpModelMaterial* pMaterial = GetGreenMaterial(pModel);
    pMaterial->GetMatTevColor()->SetTevKColor(
        RPGrpModelMaterial::ETevKColor_Reg2, color);
    pMaterial->SetSyncFlags(RPGrpModelMaterial::ESyncFlag_ResMatTev);
}

/**
 * @brief Fades the grid on the green in and out
 */
void RPGolFieldManager::UpdateGridColor() {
    if (RPGolConfig::fn_8029D970()) {
        if (mIsGrid) {
            mGridRate = AddMin(mGridRate, 0.08f, 1.0f);
        } else {
            mGridRate = SubMax(mGridRate, 0.08f, 0.0f);
        }

        GXColor color;
        color.r = Lerp(255.0f, sGridColor.r, mGridRate);
        color.g = Lerp(255.0f, sGridColor.g, mGridRate);
        color.b = Lerp(255.0f, sGridColor.b, mGridRate);
        SetGreenColor(mpCourse, color);
        SetGreenColor(mpMap, color);
    }
}

static inline void StartPlayerSe(unsigned int id) {
    RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
        id,
        1 << RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mChannel);
}

static inline BOOL IsPar3() {
    return RPGolConfig::GetCurrentPar() == 3;
}

void RPGolFieldManager::ToggleGrid() {
    if (RPGolCameraManager::GetMap()->IsZoom() || IsPar3()) {
        if (!RPGolConfig::IsDebugMode() ||
            RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->IsOnGreen()) {
            if (mIsGrid) {
                StartPlayerSe(0x25);
                StartPlayerSe(0x26);
            } else {
                StartPlayerSe(0x23);
                StartPlayerSe(0x24);
            }
        }

        mIsGrid = !mIsGrid;
        if (RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->IsOnGreen()) {
            RPGolLayoutManager::GetInstance()->GetArg()->mIsContour = mIsGrid;
        }
    }
}

void RPGolFieldManager::HideGrid() {
    mIsGrid = false;
    RPGolLayoutManager::GetInstance()->GetArg()->mIsContour = false;
}

void RPGolFieldManager::GetWindVelocity(RPGolVec3* pOut, f32 height) {
    mpWind->GetVelocity(pOut, height);
}

void RPGolFieldManager::DrawMap() {
    // NOTE: Most likely debug code follows in the original source
    if (IsMapHidden()) {
        return;
    }
}

void RPGolFieldManager::DrawSmall() {}

int RPGolFieldManager::TestHitTree(const RPGolVec3& rPos, RPGolVec3* pNormal,
                                   f32* pDepth, f32 radius) {
    int hit = RPGolTree::EHit_None;

    for (int i = 0; i < mTreeNum; i++) {
        int treeHit = mpTrees[i].TestHit(rPos, pNormal, pDepth, radius);
        if (treeHit != RPGolTree::EHit_None) {
            hit = treeHit;
        }
        if (treeHit == RPGolTree::EHit_Trunk) {
            break;
        }
    }

    return hit;
}

BOOL RPGolFieldManager::TestHitPole(const RPGolVec3& rPos, RPGolVec3* pNormal,
                                    f32* pDepth, f32 radius) {
    return mpCurrentPin->TestHitPole(rPos, pNormal, pDepth, radius);
}

BOOL RPGolFieldManager::TestHitFlag(const RPGolVec3& rPos, RPGolVec3* pNormal,
                                    f32* pDepth, f32 /* radius */) {
    return mpCurrentPin->TestHitFlag(rPos, pNormal, pDepth);
}

BOOL RPGolFieldManager::TestHitTarget(const RPGolVec3& rPos, RPGolVec3* pNormal,
                                      f32* pDepth, int* pScore, int* pTarget,
                                      RPGolVec3* pLocalPos, f32 radius) {
    for (int i = 0; i < mTargetNum; i++) {
        if (mpTargets[i].TestHit(rPos, radius, pNormal, pDepth, pScore,
                                 pLocalPos)) {
            *pTarget = i;
            return TRUE;
        }
    }
    return FALSE;
}

const RPGolVec3& RPGolFieldManager::GetNearestTargetPos(const RPGolVec3& rPos) {
    f32 minDist = NW4R_MATH_FLT_MAX;
    int nearest = 0;

    for (int i = 0; i < mTargetNum; i++) {
        if (UpdateMin(&minDist, nw4r::math::VEC3DistSq(
                                    &rPos, &mpTargets[i].GetPos()))) {
            nearest = i;
        }
    }

    return mpTargets[nearest].GetPos();
}

void RPGolFieldManager::GetTargetWorldPos(int target,
                                          const RPGolVec3& rLocalPos,
                                          RPGolVec3* pPos) {
    mpTargets[target].GetWorldPos(rLocalPos, pPos);
}

int RPGolFieldManager::CountNearTrees(const RPGolVec3& rPos, f32 radius) {
    int num = 0;
    f32 radiusSq = radius * radius;

    for (int i = 0; i < mTreeNum; i++) {
        if (IsLess(nw4r::math::VEC3DistSq(&mpTrees[i].GetPos(), &rPos),
                   radiusSq)) {
            num++;
        }
    }

    return num;
}

int RPGolFieldManager::GetWindSpeed() {
    return mpWind->GetSpeed();
}

void RPGolFieldManager::SetWind(int dir, int speed) {
    mpWind->Set(dir, speed);
}

const RPGolVec3& RPGolFieldManager::GetCommonTeePos() {
    return GetInstance()
        ->mpTees[RPGolConfig::GetInstance()->GetCommonTee()]
        .GetPos();
}

// NOTE: Not matching. The two addi before the call of NormalizeXZ are swapped.
// Tried 12 forms: other orders and types of the locals, and inline wrappers.
void RPGolFieldManager::UpdateLight() {
    RPGolVec3 lightDir = RPGrpModelManager::GetCurrent()
                             ->GetModelScene(0)
                             ->GetLightManager()
                             ->GetLightObj(0)
                             ->GetDir();
    RPGolVec2 dir;
    RPGolMath::NormalizeXZ(&dir, lightDir);

    for (int i = 0; i < SHADOW_NUM; i++) {
        f32 angle = -sShadowAngles[i];
        if (0.0f != angle) {
            RPGolVec3 shadowDir;
            RPGolMath::MakeDir(dir, &shadowDir, NW4R_MATH_PI / 180.0f * angle);
            mpShadows[i]->SetDir(shadowDir);
        } else {
            mpShadows[i]->SetDir(lightDir);
        }
    }

    RPGolSky* pSky = mpSky;
    mSunPos.x = 0.0f;
    mSunPos.y = 0.0f;
    mSunPos.z = 0.0f;

    f32 dist = 3000.0f;
    f32 height = 1500.0f;
    if (RPGolConfig::GetInstance()->GetHole() == 8) {
        dist = 2500.0f;
        height = 1050.0f;
    }
    if (RPGolConfig::GetInstance()->GetHole() == 9) {
        dist = 1000.0f;
        height = 2000.0f;
    }

    dist = -dist * pSky->GetScale().x;
    mSunPos.x += dir.x * dist;
    mSunPos.z += dir.y * dist;
    mSunPos.y += height * pSky->GetScale().y;
}

void RPGolFieldManager::KillTargetEffect() {
    mIsKillTarget = true;
}

void RPGolFieldManager::DisableShadow() {
    mShadowTimer = 2;
    mpShadows[1]->SHORT_0x70 |= 0x10;
    RPGrpModelManager::GetCurrent()
        ->GetDrawPathManager(0)
        ->GetDrawPathSV()
        ->Off();
}

void RPGolFieldManager::EnableShadow() {
    mShadowTimer = 2;
    mpShadows[1]->SHORT_0x70 |= 0x10;
    RPGrpModelManager::GetCurrent()
        ->GetDrawPathManager(0)
        ->GetDrawPathSV()
        ->On();
}

void RPGolFieldManager::StartTargetPin(int idx, const RPGolVec3& rPos,
                                       int target) {
    const RPGolTarget& rTarget = mpTargets[target];

    if (rTarget.GetType() == RPGolTarget::EType_C) {
        const nw4r::math::MTX34& rMtx = rTarget.GetMtx();
        nw4r::math::MTX34 invMtx;
        RPGolVec3 localPos;
        nw4r::math::MTX34Inv(&invMtx, &rMtx);
        nw4r::math::VEC3TransformCoord(&localPos, &invMtx, &rPos);
        mpTargetPins[idx].Start(localPos, &rMtx);
    } else {
        mpTargetPins[idx].Start(rPos, NULL);
    }
}

int RPGolFieldManager::GetTargetPinFrame(int idx) {
    return mpTargetPins[idx].GetFrame();
}

void RPGolFieldManager::PlayWindSound() {
    mpWind->PlaySound();
}

void RPGolFieldManager::SetPinWind(int speed, f32 angle) {
    for (int i = 0; i < mPinNum; i++) {
        mpPins[i].SetWind(speed, angle);
    }
}

void RPGolFieldManager::DrawSun() {
    mpSun->Draw();
}

void RPGolFieldManager::fn_80290B4C(const RPGolVec3& rOffset) {
    UpdateLight();
    mSunPos += rOffset;
}

void RPGolFieldManager::AddPinShake(f32 shake) {
    mpCurrentPin->AddShake(shake);
}

static const char* GetMapTreeModel() {
    return GetPartName(NULL, NULL, "tree");
}

static const char* GetMapModel() {
    return GetPartName(NULL, NULL, "map");
}

static const char* GetMapFile() {
    return GetPartName("brres", "G3D", "map");
}

static const char* GetLightFile() {
    return GetScenePath("plight");
}

static const char* GetBloomFile() {
    return GetScenePath("pblm");
}

static const char* GetLightMapFile() {
    return GetScenePath("plmap");
}

static const char* GetSceneAnimName() {
    return GetPartName(NULL, NULL, "scene");
}

static const char* GetCameraAnimName() {
    return GetPartName(NULL, NULL, "cam");
}

static const char* GetCourseModel() {
    return GetPartName(NULL, NULL, "course");
}

static const char* GetCourseFile() {
    return GetPartName("brres", "G3D", "course");
}

static const char* GetMapDataFile() {
    return GetPartName("pmp", NULL, "course");
}

static const char* GetCollisionFile() {
    return GetPartName("kcl", NULL, "course");
}

/**
 * @brief Gets the name of a part of the course
 *
 * @param pExt File extension, or NULL to get the name of a resource
 * @param pDir Directory, or NULL
 * @param pName Part
 */
static const char* GetPartName(const char* pExt, const char* pDir,
                               const char* pName) {
    const char* pCourse = RPGolConfig::GetCourseName();

    if (pExt != NULL) {
        if (pDir != NULL) {
            return RPGolString::GetInstance()->FormatFixed(
                0, "%s/glf_%s_%s.%s", pDir, pName, pCourse, pExt);
        }
        return RPGolString::GetInstance()->FormatFixed(0, "glf_%s_%s.%s", pName,
                                                       pCourse, pExt);
    }
    return RPGolString::GetInstance()->FormatFixed(0, "glf_%s_%s", pName,
                                                   pCourse);
}

/**
 * @brief Gets the path of an environment file of the course
 */
static const char* GetScenePath(const char* pExt) {
    const char* pCourse = RPGolConfig::GetCourseName();
    return RPGolString::GetInstance()->FormatFixed(
        0, "glf_scene_%s/glf_scene_%s.%s", pCourse, pCourse, pExt);
}
