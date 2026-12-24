#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/archive/rp_Gol_sound.h>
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

// MATCH: The order of these headers sets the order of the vtables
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

//! Pictures on the material of the green, by texture coordinate matrix
enum { EFFECT_MTX_GRID = 0, EFFECT_MTX_CUP = 2 };

//! Frames for which the shadow of the trees is drawn again
enum { SHADOW_UPDATE_FRAME = 2 };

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

//! Change of the color of the grid per frame
static const f32 GRID_FADE_RATE = 0.08f;

//! Textures of the course model that the shadows replace
static const char* sShadowNames[] = {"projection_1", "projection_2",
                                     "projection_3"};
//! Width and height of the shadow textures, in pixels
static const u16 sShadowSizes[] = {128, 400, 400};
static const bool sShadowBlurs[] = {true, false, false};
//! Height of the light of each shadow above the horizon, in degrees. 0 keeps
//! the direction of the light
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

//! Length on the ground that one copy of the picture of the grid covers
static f32 sGridSize = RPGolUtlUnit::FromYard(2.0f);

/**
 * @brief Creates the parts that every course has
 */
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
    mIsRestartTarget = false;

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

/**
 * @brief Creates the current course from its files
 */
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
    mpSun->GetEntry(0).viewID = 0; // Main view
}

/**
 * @brief Resets the course: the tee and the pin, the grid and the target pins
 */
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

/**
 * @brief Takes a newly chosen tee and pin, before a shot or a hole
 */
void RPGolFieldManager::SetupPin() {
    SelectPin();
}

/**
 * @brief Takes the tee and the pin that RPGolConfig has chosen
 *
 * The cup and its picture on the green move to the pin.
 */
void RPGolFieldManager::SelectPin() {
    mpCurrentTee = &mpTees[RPGolConfig::GetInstance()->GetCurrentTee()];
    mpCurrentTee->SetLevel(RPGolConfig::GetInstance()->GetCurrentTeeLevel());
    mpCurrentPin = &mpPins[RPGolConfig::GetInstance()->GetCurrentPin()];
    mpCup->SetPos(mpCurrentPin->GetPos());
    SetupCupGrid();
}

/**
 * @brief Resets every pin, when the scene starts
 */
void RPGolFieldManager::SetupFirst() {
    for (int i = 0; i < mPinNum; i++) {
        mpPins[i].SetupShot();
    }
}

/**
 * @brief Resets the course for the next shot
 *
 * @param retry Whether the last shot does not count. Then the grid, the map and
 * the wind stay as they are
 */
void RPGolFieldManager::SetupShot(BOOL retry) {
    if (retry == 0) {
        mIsGrid = false;
        mGridRate = 0.0f;
    }

    mpCurrentPin->Reset();
    for (int i = 0; i < mTreeNum; i++) {
        mpTrees[i].SetupShot();
    }

    if (retry == 0) {
        mIsMapVisible = false;
        mIsMapWait = false;
        RPGolDrawManager::GetInstance()->PlaceMap();
    }
    if (retry == 0) {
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

/**
 * @brief Loads the models of the course and of the map, and the lighting
 *
 * A course can have its own files for the light maps, the bloom and the lights.
 * Otherwise the game uses the common ones.
 */
void RPGolFieldManager::LoadModels() {
    RPGrpModelResManager* pResManager = RPGrpModelResManager::GetCurrent();

    // Model of the course, with a texture animation if it has one
    RPGrpHandle handle = RPGolResourceManager::createModel(
        GetCourseFile(), RPGolResourceManager::EArchive_GameStage);
    const char* pName = GetCourseModel();
    mpCourse->Construct(handle, pName, 0, 0, 1, 0, 0, 1);
    mpCourse->GetModel()->SetPriorityOpa(RPGolDrawManager::OPA_FIELD);
    if (pResManager->HasFile<RPGrpModelResManager::Type_ResAnmTexSrt>(handle,
                                                                      pName)) {
        mpCourse->RegistAnim(handle, RPGrpModelAnm::Anm_TexSrt, pName, true);
    }

    // Camera flight of the demo
    pName = GetCameraAnimName();
    if (pResManager->HasFile<RPGrpModelResManager::Type_ResAnmScn>(handle,
                                                                   pName)) {
        RPGolCameraManager::GetInstance()->SetDemoAnim(
            handle, pName, GetSceneAnimFrame(pResManager, handle, pName));
    }

    // UpdateGrid() and SetupCupGrid() place these pictures on the green
    if (RPGolConfig::IsTexProjectionEnabled()) {
        GetGreenMaterial(mpCourse)->SetManualMapMode(EFFECT_MTX_GRID);
        GetGreenMaterial(mpCourse)->SetManualMapMode(EFFECT_MTX_CUP);
    }

    // Lights and fog
    pName = GetSceneAnimName();
    RPGrpLightManager* pLightManager =
        RPGrpModelManager::GetCurrent()->GetModelScene(0)->GetLightManager();
    pLightManager->LoadScnLight(handle, pName);
    RPGrpModelManager::GetCurrent()
        ->GetModelScene(0)
        ->GetFogManager()
        ->LoadScnFog(handle, pName);

    // Settings of the light maps, the bloom and the lights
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

    // Model of the map, and of its trees if there are any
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

    if (RPGolConfig::IsTexProjectionEnabled()) {
        GetGreenMaterial(mpMap)->SetManualMapMode(EFFECT_MTX_GRID);
        GetGreenMaterial(mpMap)->SetManualMapMode(EFFECT_MTX_CUP);
    }
}

/**
 * @brief Empties the shadows. The models add themselves again in CalcModel()
 */
void RPGolFieldManager::PreCalc() {
    if (RPGolConfig::IsTexProjectionEnabled()) {
        for (int i = 0; i < SHADOW_NUM; i++) {
            mpShadows[i]->ResetList();
        }
    }
}

/**
 * @brief Updates the sun
 *
 * It is hidden in the views of the shot, zoom and pursuit cameras, and in the
 * Nearpin modes.
 */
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

/**
 * @brief Updates the animations, the grid, the course objects, the map and the
 * wind
 */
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
 * @brief Places the map and updates the marks on it
 *
 * The marks are the hole, the direction of the shot, the target and the player.
 */
void RPGolFieldManager::CalcMapEffects() {
    RPGolDrawManager::GetInstance()->PlaceMap();
    f32 zoom = RPGolCameraManager::GetMap()->GetZoomScale();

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

    // After the zoom, the marks have the same size on the screen for every hole
    f32 screen = RPGolDrawManager::GetInstance()->GetMapScreen()->GetScale().x;
    f32 size = 0.04f * screen / zoom;
    f32 pointSize = 0.05f * screen / zoom;
    nw4r::math::VEC2 scale(size, size);
    nw4r::math::VEC2 pointScale(pointSize, pointSize);

    // Position of the ball, turned to the direction of the shot
    RPGolDir dir;
    RPGolUtlMtx::FromDirXZ(
        &dir,
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->GetShotDir());
    RPGolPose pose(dir, RPGolPlayerManager::GetInstance()
                            ->GetCurrentPlayer()
                            ->GetBallPos());
    nw4r::math::MTX34 mtx;
    SetMtx(&mtx, pose);

    // Hole, for a player on the green
    if (!RPGolConfig::GetInstance()->IsTarget() &&
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->IsOnGreen()) {
        nw4r::math::VEC2 holeScale(2.1f, 2.1f);
        mpHoleGreenEffect->create();
        mpHoleGreenEffect->setPos(mpCup->GetPos());
        mpHoleGreenEffect->setParticleScale(holeScale);
        mpHoleGreenEffect->update();
    }

    // Bar in the direction of the shot. It gets longer with the distance
    // of the club
    f32 length = RPGolClubManager::GetClubDistance() / 2000.0f;
    mtx._02 *= length;
    mtx._12 *= length;
    mtx._22 *= length;

    mpBarEffect->create();
    mpBarEffect->setMtx(mtx);
    nw4r::math::VEC2 barScale(0.7f * scale.x, scale.y);
    mpBarEffect->setParticleScale(barScale);
    mpBarEffect->update();

    // Hole, for a player off the green
    if (!RPGolConfig::GetInstance()->IsTarget() &&
        !RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->IsOnGreen()) {
        mpHoleEffect->create();
        mpHoleEffect->setPos(mpCup->GetPos());
        mpHoleEffect->setParticleScale(scale);
        mpHoleEffect->update();
    }

    // End of the bar, target and player. They share the matrix of the bar
    if (mIsRestartTarget) {
        mIsRestartTarget = false;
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

void RPGolFieldManager::SelectTreeModels(RPGolCameraBase* pCamera) {
    for (int i = 0; i < mTreeNum; i++) {
        mpTrees[i].SelectModel(pCamera);
    }
}

/**
 * @brief Tests whether the map is hidden
 *
 * After the explanation of the controls, the map stays hidden until the player
 * releases A. This function updates that state.
 */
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
    if (RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->IsAddress()) {
        return TRUE;
    }
    return !mIsMapVisible;
}

/**
 * @brief Tests whether the arrow of the wind is hidden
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
    if (RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->IsAddress()) {
        return TRUE;
    }
    return !mIsWindVisible;
}

/**
 * @brief Updates the models and adds them to the draw lists
 *
 * This also runs while the game is stopped.
 */
void RPGolFieldManager::CalcModel() {
    // The type is always 0. Type 4 would leave out the trees, and type 6 also
    // the sky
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

    // Keep the last picture of the shadow of the trees
    if (mShadowTimer > 0) {
        mShadowTimer--;
    } else {
        mpShadows[EShadow_Tree]->SHORT_0x70 &=
            ~EGG::ShadowTexture::cFlag_Enable;
    }
}

const RPGolVec3& RPGolFieldManager::GetTeePos() const {
    return mpCurrentTee->GetPos();
}

/**
 * @brief Gets the direction of the current tee
 *
 * @return NULL if this is a tee of a training level
 */
const RPGolVec3* RPGolFieldManager::GetTeeDir() const {
    if (mpCurrentTee->GetLevel() == 0) {
        return &mpCurrentTee->GetDir().z;
    }
    return NULL;
}

/**
 * @brief Tests whether this is the tee that all pins share
 *
 * The tees of the training levels have a level above 0.
 */
BOOL RPGolFieldManager::IsCommonTee() const {
    return mpCurrentTee->GetLevel() == 0;
}

/**
 * @brief Gets the position of the pin, or of the first target if there is one
 */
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

/**
 * @brief Creates the shadow textures of the player, the trees and the pin
 *
 * Each one takes the place of a texture of the course model.
 */
void RPGolFieldManager::CreateShadowTextures() {
    if (!RPGolConfig::IsTexProjectionEnabled()) {
        return;
    }

    for (int i = 0; i < SHADOW_NUM; i++) {
        RPGrpShadowTexture*& rpShadow = mpShadows[i];
        rpShadow = new RPGrpShadowTexture(sShadowSizes[i], 1, 128);
        rpShadow->InitList();
        if (sShadowBlurs[i]) {
            rpShadow->SHORT_0x70 |= EGG::ShadowTexture::cFlag_Blur;
        } else {
            rpShadow->SHORT_0x70 &= ~EGG::ShadowTexture::cFlag_Blur;
        }
        RPGolDrawManager::GetInstance()->SetShadowTexture(i, rpShadow);
        rpShadow->Replace(mpCourse->GetModel(), sShadowNames[i]);
    }

    if (RPGolConfig::IsTexProjectionEnabled()) {
        mpCourse->SetTevKColor(3, sShadowColor);

        for (int i = 0; i < SHADOW_NUM; i++) {
            SetupShadow(mpShadows[i]);
        }
    }

    UpdateLight();
}

/**
 * @brief Counts the objects of each kind in the map data
 *
 * This also tells RPGolConfig the number of each pin.
 */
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

/**
 * @brief Creates the objects of the map data, and the target pins
 *
 * This also tells RPGolConfig the pin and the level of each tee.
 */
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

/**
 * @brief Adds a model to a shadow texture for this frame
 *
 * @param idx Shadow texture (EShadow)
 * @param pModel Model that casts the shadow
 * @param useMaterial Whether to draw it with its own material
 */
void RPGolFieldManager::AddShadowModel(int idx, RPGrpModel* pModel,
                                       BOOL useMaterial) {
    if (RPGolConfig::IsTexProjectionEnabled()) {
        RPGrpShadowTexture* pShadow = GetInstance()->mpShadows[idx];
        if (useMaterial) {
            pShadow->AddModelUseMaterial(pModel, 1.0f);
        } else {
            pShadow->AddModel(pModel, 1.0f);
        }
    }
}

/**
 * @brief Sets the opacity of a shadow texture
 *
 * @param idx Shadow texture (EShadow)
 * @param alpha Factor for the normal opacity
 */
void RPGolFieldManager::SetShadowAlpha(int idx, f32 alpha) {
    if (RPGolConfig::IsTexProjectionEnabled()) {
        GetInstance()->mpShadows[idx]->SetAlpha(sShadowColor.a * alpha);
    }
}

/**
 * @brief Moves the picture of the hole on the green to the cup
 *
 * The size of the picture follows the radius of the cup.
 */
void RPGolFieldManager::SetupCupGrid() {
    if (RPGolConfig::IsTexProjectionEnabled()) {
        RPGrpModelMaterial* pMaterial = GetGreenMaterial(mpCourse);

        nw4r::math::MTX34 projMtx;
        f32 size = 32.5f * RPGolCup::GetDrawRadius() / 1.5f;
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

/**
 * @brief Places the grid for the position of the ball
 */
void RPGolFieldManager::CalcGrid() {
    UpdateGrid();
}

/**
 * @brief Places the grid on the green, on the course and on the map
 *
 * Its origin is the pin, and it is turned to the direction from the ball to the
 * pin. It does not change while the ball is exactly at the pin.
 */
void RPGolFieldManager::UpdateGrid() {
    if (RPGolConfig::IsTexProjectionEnabled()) {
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

static inline f32 AddClamp(f32 x, f32 add, f32 max) {
    f32 sum = x + add;
    return sum > max ? max : sum;
}

static inline f32 SubClamp(f32 x, f32 sub, f32 min) {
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
 *
 * White hides the grid.
 */
void RPGolFieldManager::UpdateGridColor() {
    if (RPGolConfig::IsTexProjectionEnabled()) {
        if (mIsGrid) {
            mGridRate = AddClamp(mGridRate, GRID_FADE_RATE, 1.0f);
        } else {
            mGridRate = SubClamp(mGridRate, GRID_FADE_RATE, 0.0f);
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

/**
 * @brief Shows or hides the grid that shows the slope of the green
 *
 * This needs a map that zooms in for this shot, or a hole of par 3. On the
 * green, the layout shows the state too. In debug mode, there is no sound off
 * the green.
 */
void RPGolFieldManager::ToggleGrid() {
    if (RPGolCameraManager::GetMap()->IsZoom() || IsPar3()) {
        if (!RPGolConfig::IsHideInfo() ||
            RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->IsOnGreen()) {
            if (mIsGrid) {
                StartPlayerSe(SE_TR_ToukousenClose);
                StartPlayerSe(SE_TR_ToukousenClose_TVSP);
            } else {
                StartPlayerSe(SE_TR_ToukousenDisp);
                StartPlayerSe(SE_TR_ToukousenDisp_TVSP);
            }
        }

        mIsGrid = !mIsGrid;
        if (RPGolPlayerManager::GetInstance()
                ->GetCurrentPlayer()
                ->IsOnGreen()) {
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
    // MATCH: The game makes this call and draws nothing
    if (IsMapHidden()) {
        return;
    }
}

void RPGolFieldManager::DrawSmall() {}

/**
 * @brief Tests a sphere against all trees
 *
 * A hit on a trunk ends the search. Without one, the last tree that was hit
 * counts.
 *
 * @return RPGolTree::EHit
 */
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

//! The flag ignores the radius
BOOL RPGolFieldManager::TestHitFlag(const RPGolVec3& rPos, RPGolVec3* pNormal,
                                    f32* pDepth, f32 /* radius */) {
    return mpCurrentPin->TestHitFlag(rPos, pNormal, pDepth);
}

/**
 * @brief Tests a sphere against the targets, until the first hit
 *
 * @param[out] pTarget Target that was hit
 * @param[out] pLocalPos Position of the sphere relative to the target. Not set
 * for type A, which does not move
 */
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

/**
 * @brief Gets the position of the target that is closest to a point
 */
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

/**
 * @brief Counts the trees around a point
 */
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

/**
 * @brief Sets the wind of the course
 *
 * @param dir Wind direction, in eighths of a turn
 * @param speed Wind speed (0-15)
 */
void RPGolFieldManager::SetWind(int dir, int speed) {
    mpWind->Set(dir, speed);
}

const RPGolVec3& RPGolFieldManager::GetCommonTeePos() {
    return GetInstance()
        ->mpTees[RPGolConfig::GetInstance()->GetCommonTee()]
        .GetPos();
}

/**
 * @brief Sets the direction of the shadows and the position of the sun
 *
 * Both follow the first light of the course. The sun is on the side from which
 * the light comes, and its distance grows with the size of the sky.
 */
void RPGolFieldManager::UpdateLight() {
    const RPGolVec3& lightDir = RPGrpModelManager::GetCurrent()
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
    if (RPGolConfig::GetInstance()->GetHole() == 8) { // Hole 9
        dist = 2500.0f;
        height = 1050.0f;
    }
    if (RPGolConfig::GetInstance()->GetHole() == 9) { // Putting, targets
        dist = 1000.0f;
        height = 2000.0f;
    }

    dist = -dist * pSky->GetScale().x;
    mSunPos.x += dir.x * dist;
    mSunPos.z += dir.y * dist;
    mSunPos.y += height * pSky->GetScale().y;
}

/**
 * @brief Starts the mark of the target on the map again
 */
void RPGolFieldManager::RestartTargetEffect() {
    mIsRestartTarget = true;
}

/**
 * @brief Turns off the shadows of the balls, and draws the tree shadow again
 */
void RPGolFieldManager::DisableShadow() {
    mShadowTimer = SHADOW_UPDATE_FRAME;
    mpShadows[EShadow_Tree]->SHORT_0x70 |= EGG::ShadowTexture::cFlag_Enable;
    RPGrpModelManager::GetCurrent()
        ->GetDrawPathManager(0)
        ->GetDrawPathSV()
        ->Off();
}

/**
 * @brief Turns on the shadows of the balls, and draws the tree shadow again
 */
void RPGolFieldManager::EnableShadow() {
    mShadowTimer = SHADOW_UPDATE_FRAME;
    mpShadows[EShadow_Tree]->SHORT_0x70 |= EGG::ShadowTexture::cFlag_Enable;
    RPGrpModelManager::GetCurrent()
        ->GetDrawPathManager(0)
        ->GetDrawPathSV()
        ->On();
}

/**
 * @brief Puts a target pin where the ball hit a target
 *
 * The pin moves with a target of type C. On the others it stays in place.
 *
 * @param idx Target pin (0-9)
 * @param rPos Position of the hit
 * @param target Target that was hit
 */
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

/**
 * @brief Sets the wind that moves the flags
 *
 * @param speed Wind speed (0-15)
 * @param angle Wind direction, in radians
 */
void RPGolFieldManager::SetPinWind(int speed, f32 angle) {
    for (int i = 0; i < mPinNum; i++) {
        mpPins[i].SetWind(speed, angle);
    }
}

void RPGolFieldManager::DrawSun() {
    mpSun->Draw();
}

/**
 * @brief Moves the sun away from its normal position
 *
 * The result camera uses this on some holes.
 */
void RPGolFieldManager::OffsetSun(const RPGolVec3& rOffset) {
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
