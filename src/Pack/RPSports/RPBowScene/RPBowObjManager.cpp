#include <Pack/RPSports/RPBowScene/RPBowObjManager.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPBowScene/RPBowAudience.h>
#include <Pack/RPSports/RPBowScene/RPBowBallModel.h>
#include <Pack/RPSports/RPBowScene/RPBowCamera.h>
#include <Pack/RPSports/RPBowScene/RPBowSceneObject.h>
#include <Pack/RPSports/RPBowScene/RPBowField.h>
#include <Pack/RPSports/RPBowScene/RPBowGate.h>
#include <Pack/RPSports/RPBowScene/RPBowNPCBall.h>
#include <Pack/RPSports/RPBowScene/RPBowNPCPlayer.h>
#include <Pack/RPSports/RPBowScene/RPBowPinModel.h>
#include <Pack/RPSports/RPBowScene/RPBowPinModelNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowPinsetter.h>
#include <Pack/RPSports/RPBowScene/RPBowPlayer.h>
#include <Pack/RPSports/RPBowScene/RPBowResourceManager.h>
#include <Pack/RPSports/RPBowScene/RPBowThrowLine.h>
#include <Pack/RPSports/RPBowScene/RPBowWaitPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsCpuData.h>
#include <Pack/RPUtility/RPUtlRandom.h>

#include <cstring>

// Updates the clipper (in RPUtlDraw, which declares it with other types)
extern "C" void RPUtlDrawSetupClipper(nw4r::math::MTX34* pMtx,
                                      CameraProjection* pProj,
                                      RPBowCamera* pCam);

// Gets a file from the common archive
extern "C" void* RPBowResourceManagerGetFile(RPBowResourceManager* pData,
                                             const char* pName);
// Creates the sound object and the face changers (in RPBowPlayer)
extern "C" void RPBowPlayerInit(RPBowPlayer* pPlayer);

namespace {

// SceneEntities with every entity as its base class
struct RPBowEntityView {
    void* vtable;                       // at 0x0
    RPBowSceneObject* pField;           // at 0x4
    RPBowSceneObject* pPlayer;          // at 0x8
    RPBowSceneObject* pThrowLine;       // at 0xC
    RPBowSceneObject* pPins91;          // at 0x10
    RPBowSceneObject* pPins[7];         // at 0x14
    RPBowSceneObject* balls[7];         // at 0x30
    RPBowSceneObject* npcs[18];         // at 0x4C
    RPBowSceneObject* pWaitPlayers[4];  // at 0x94
    RPBowSceneObject* setters[7];       // at 0xA4
    RPBowSceneObject* pGates[64];       // at 0xC0
    RPBowSceneObject* pBallRacks[4];    // at 0x1C0
    RPBowSceneObject* pAudiences[4];    // at 0x1D0
};

// The same, as one array
struct RPBowEntityList {
    void* vtable;                    // at 0x0
    RPBowSceneObject* entities[120]; // at 0x4
};

} // namespace

// Indices in RPBowEntityList
enum {
    ENTITY_PLAYER = 1,
    ENTITY_FIRST_BALL = 11,

    ENTITY_NUM = 120
};

// EGG::DrawPathXluSnap::cFlag_DrawLate, which is private
#define XLU_SNAP_DRAW_LATE (1 << 2)

// The parts of a model file that a model gets its own copy of, so that the code
// can change them (nw4r::g3d::ScnMdl::BUFFER_*)
enum {
    MODEL_BUFFER_CULL = nw4r::g3d::ScnMdl::BUFFER_RESGENMODE,
    MODEL_BUFFER_COLOR = nw4r::g3d::ScnMdl::BUFFER_RESTEVCOLOR,
    MODEL_BUFFER_BALL = nw4r::g3d::ScnMdl::BUFFER_RESCHAN |
                        nw4r::g3d::ScnMdl::BUFFER_RESGENMODE |
                        nw4r::g3d::ScnMdl::BUFFER_RESTEVCOLOR
};

/**
 * @brief Adds a shadow texture to the main scene's draw path
 */
static inline void RegistShadow(u16 idx, RPGrpShadowTexture* pShadow) {
    RPGrpModelManager::GetCurrent()
        ->GetDrawPathManager(0)
        ->GetDrawPathShadowTexture()
        ->SetTexture(idx, pShadow);
}

// Where a scene Mii can come from
enum {
    MII_SOURCE_OFFICIAL,
    MII_SOURCE_RANDOM,
    MII_SOURCE_CPU,

    MII_SOURCE_NUM
};

// The names of the Mii sources, for debug printing
static const char* const MII_SOURCE_NAMES[] = {"表ＤＢ", "裏ＤＢ", "ＣＰＵ ＤＢ"};

/**
 * @brief Picks the next unused Mii, starting at the given source
 */
static inline void PickMii(RPSysKokeshiGenInfo& rInfo, int first, int* pCounts,
                           RPSysKokeshiLocation* pLocations, u8* pOrder,
                           RPSysMiddleDB* pCpuDB) {
    for (int i = first; i < MII_SOURCE_NUM; i++) {
        if (pCounts[i] > 0) {
            rInfo.SetGenType(RPSysKokeshiManager::cGenType_Friend);
            RPSysKokeshiLocation& rLocation = pLocations[i];
            rInfo.SetLocation(rLocation);
            if (i == MII_SOURCE_CPU) {
                pCpuDB->SetCurrentIndex(pOrder[pCounts[i] - 1]);
            }
            pCounts[i]--;
            break;
        }
    }
}

/**
 * @brief Swaps two entries of the Mii order, if both are valid
 */
static inline void SwapEntries(u8* pOrder, const int& num, int a, int b) {
    if (a >= 0 && a < num && b >= 0 && b < num) {
        u8 temp = pOrder[a];
        pOrder[a] = pOrder[b];
        pOrder[b] = temp;
    }
}

/**
 * @brief Swaps two random entries of the Mii order
 */
static inline void SwapRandom(u8* pOrder, const int& num) {
    int a = RPUtlRandom::getU32(num);
    int b = RPUtlRandom::getU32(num);
    SwapEntries(pOrder, num, a, b);
}

/**
 * @brief Creates the people with their Miis, the pinsetters and the shadow
 * textures
 *
 * RPBowObjManagerLoadResource creates the other objects.
 *
 * @param pArg The RPBowScene
 * @param hasNpcs Whether to create the bowlers and the spectators (not in the
 * trainings)
 * @param playerNum Number of players
 *
 * MATCH: the databases must be in an array.
 */
extern "C" void RPBowObjManagerCreate(RPBowObjManager* pMgr, void* pArg,
                                      u8 hasNpcs,
                                      int playerNum) {
    int counts[MII_SOURCE_NUM];
    RPSysMiddleDB* pDBs[MII_SOURCE_NUM];

    pMgr->hasNpcs = hasNpcs;
    pMgr->pScene = pArg;
    std::memset(&pMgr->entities, 0, sizeof(SceneEntities));

    // Find the Miis: random ones of the hidden database, random ones of the
    // official database, and the CPU opponents in a random order
    {
        RPSysMiddleDBGenInfo dbInfo;
        dbInfo.SetType(RFLMiddleDBType_HiddenRandom);
        dbInfo.SetNum(34);
        pDBs[MII_SOURCE_RANDOM] = new RPSysMiddleDB(&dbInfo);
        counts[MII_SOURCE_RANDOM] = pDBs[MII_SOURCE_RANDOM]->GetStoredNum();
    }

    counts[MII_SOURCE_OFFICIAL] = RPSysKokeshiManager::GetOfficialDBValidNum();
    if (counts[MII_SOURCE_OFFICIAL] != 0) {
        RPSysMiddleDBGenInfo dbInfo;
        dbInfo.SetType(RFLMiddleDBType_Random);
        dbInfo.SetNum(counts[MII_SOURCE_OFFICIAL] + 4);
        pDBs[MII_SOURCE_OFFICIAL] = new RPSysMiddleDB(&dbInfo);
    } else {
        pDBs[MII_SOURCE_OFFICIAL] = NULL;
    }

    RPSportsCpuData* pCpuData = RPSportsBaseScene::GetInstance()->GetCpuData();
    pDBs[MII_SOURCE_CPU] = pCpuData->GetMiddleDB();
    counts[MII_SOURCE_CPU] = pCpuData->GetNum();

    u8* pOrder = new u8[counts[MII_SOURCE_CPU]];
    for (int i = 0; i < counts[MII_SOURCE_CPU]; i++) {
        pOrder[i] = i;
    }
    for (int i = 0; i < 100; i++) {
        SwapRandom(pOrder, counts[MII_SOURCE_CPU]);
    }

    RPSysKokeshiLocation locations[] = {
        RPSysKokeshiLocation(), RPSysKokeshiLocation(), RPSysKokeshiLocation()};
    locations[MII_SOURCE_OFFICIAL].SetDataSource(RFLDataSource_Official);
    locations[MII_SOURCE_OFFICIAL].SetMiddleDB(pDBs[MII_SOURCE_OFFICIAL]);
    locations[MII_SOURCE_RANDOM].SetDataSource(RFLDataSource_Middle);
    locations[MII_SOURCE_RANDOM].SetMiddleDB(pDBs[MII_SOURCE_RANDOM]);
    locations[MII_SOURCE_CPU].SetDataSource(RFLDataSource_Middle);
    locations[MII_SOURCE_CPU].SetMiddleDB(pDBs[MII_SOURCE_CPU]);

    pMgr->pClipper =
        static_cast<nw4r::math::MTX34*>(operator new(0xCC));

    // Create the players. The ones that nobody plays get another Mii. Each has
    // four models: one to play and one to wait, both with a reflection.
    RPBowPlayer* pPlayer = new RPBowPlayer();
    pMgr->entities.pPlayer = pPlayer;
    RPBowPlayerInit(pPlayer);

    for (int i = 0; i < 4; i++) {
        RPSysKokeshiGenInfo info;
        if (i < playerNum) {
            info.SetGenType(RPSysKokeshiManager::cGenType_Player);
            info.SetPlayerNo(i);
        } else {
            PickMii(info, MII_SOURCE_OFFICIAL, counts, locations,
                    pOrder, pDBs[MII_SOURCE_CPU]);
        }

        info.SetViewNum(1);
        info.SetBufferOption(MODEL_BUFFER_CULL);
        info.SetBodyType(2);
        info.SetHandType(RPSysKokeshiManager::cHandType_Sphere);
        info.SetExpressionFlag(RFLExpFlag_Normal | RFLExpFlag_Blink);
        RPSysKokeshi* pReal = new RPSysKokeshi(&info);

        info = pReal->GetGenInfo();
        info.SetGenType(RPSysKokeshiManager::cGenType_Direct);
        info.SetExpressionFlag(RFLExpFlag_Normal);
        RPSysKokeshi* pReflection = new RPSysKokeshi(&info);
        pPlayer->SetKokeshi(i, pReal, pReflection);

        info.SetBodyType(0);
        info.SetExpressionFlag(RFLExpFlag_Normal);
        info.SetResolution(RFLResolution_64);
        RPSysKokeshi* pWaitReal = new RPSysKokeshi(&info);

        info = pWaitReal->GetGenInfo();
        info.SetExpressionFlag(RFLExpFlag_Normal);
        info.SetResolution(RFLResolution_64);
        RPSysKokeshi* pWaitReflection = new RPSysKokeshi(&info);

        RPBowWaitPlayer* pWait = new RPBowWaitPlayer();
        pWait->Init(pWaitReal, pWaitReflection, i);
        pMgr->entities.pWaitPlayers[i] = pWait;
    }

    // Create the bowlers of the other lanes, and after six of them the
    // spectators
    if (pMgr->hasNpcs != 0) {
        for (int i = 0; i < 18; i++) {
            RPBowNPCPlayer* pNpc = new RPBowNPCPlayer();
            pMgr->entities.npcs[i] = pNpc;

            RPSysKokeshiGenInfo info;
            PickMii(info, MII_SOURCE_RANDOM, counts, locations,
                    pOrder, pDBs[MII_SOURCE_CPU]);
            info.SetBodyType(0);
            info.SetHandType(RPSysKokeshiManager::cHandType_Sphere);
            info.SetExpressionFlag(RFLExpFlag_Normal | RFLExpFlag_Smile);
            info.SetViewNum(1);
            info.SetBufferOption(MODEL_BUFFER_CULL);
            RPSysKokeshi* pReal = new RPSysKokeshi(&info);

            info = pReal->GetGenInfo();
            info.SetGenType(RPSysKokeshiManager::cGenType_Direct);
            info.SetResolution(RFLResolution_64);
            info.SetExpressionFlag(RFLExpFlag_Normal);
            RPSysKokeshi* pReflection = new RPSysKokeshi(&info);
            pNpc->initNpcInstance(pReal, pReflection);

            if (i == 5) {
                for (int j = 0; j < 4; j++) {
                    RPBowAudience* pAudience = new RPBowAudience();
                    pMgr->entities.pAudiences[j] = pAudience;
                    pAudience->initializeConfig(j);

                    for (int k = 0; k < 2; k++) {
                        RPSysKokeshiGenInfo audienceInfo;
                        PickMii(audienceInfo, MII_SOURCE_RANDOM, counts,
                                locations, pOrder, pDBs[MII_SOURCE_CPU]);
                        audienceInfo.SetBodyType(0);
                        audienceInfo.SetHandType(
                            RPSysKokeshiManager::cHandType_Sphere);
                        audienceInfo.SetViewNum(1);
                        audienceInfo.SetBufferOption(MODEL_BUFFER_CULL);
                        audienceInfo.SetResolution(
                            RFLResolution_64);
                        RPSysKokeshi* pAudReal =
                            new RPSysKokeshi(&audienceInfo);

                        audienceInfo = pAudReal->GetGenInfo();
                        audienceInfo.SetGenType(
                            RPSysKokeshiManager::cGenType_Direct);
                        RPSysKokeshi* pAudReflection =
                            new RPSysKokeshi(&audienceInfo);
                        pAudience->setModelGroups(k, pAudReal, pAudReflection);
                    }
                }
            }
        }
    }

    for (int i = 0; i < 7; i++) {
        pMgr->entities.setters[i] = new RPBowPinsetter();
    }

    // Draw everything
    pMgr->bDrawLane = true;
    pMgr->pad_0x1E5 = true;
    pMgr->bDrawNpcs = true;
    pMgr->bDrawBalls = true;
    pMgr->bDrawPins = true;
    pMgr->bDrawPinSetters = true;
    pMgr->bDrawGates = true;
    pMgr->bDrawBallRacks = true;
    pMgr->shadowLeanRange = 4.0f;
    pMgr->shadowLean = 0.07f;

    pMgr->pBallShadow = new RPGrpShadowTexture(256, 1, 1);
    pMgr->pPinShadow = new RPGrpShadowTexture(398, 1, 1);
    pMgr->pBallShadow->InitList();
    pMgr->pPinShadow->InitList();

    RegistShadow(0, pMgr->pBallShadow);
    RegistShadow(1, pMgr->pPinShadow);
}

// The model names of each ball color. The balls on the racks use the normal
// models and their mirrors. A lane ball has these and the pro models.
#define BALL_NAMES(suffix)                                                     \
    {"bwg_ball_blue" suffix, "bwg_ball_pink" suffix, "bwg_ball_green" suffix,  \
     "bwg_ball_yellow" suffix, "bwg_ball_blue" suffix}

/**
 * @brief Loads a model file from the common archive
 */
static inline RPGrpHandle LoadModelFile(RPGrpModelResManager* pResMgr,
                                        const char* pName) {
    return pResMgr->CreateData(
        RPGrpModelResManager::Type_ResFile,
        RPBowResourceManagerGetFile(RPBowResourceManager::sInstance, pName));
}

/**
 * @brief Gets a material's cull mode
 */
static inline GXCullMode GetCull(RPGrpModelMaterial* pMaterial) {
    RPGrpModelMaterial::GenMode mode;
    pMaterial->GetGenMode(&mode);
    return static_cast<GXCullMode>(mode.cullMode);
}

/**
 * @brief Sets a material's cull mode
 */
static inline void SetCull(RPGrpModelMaterial* pMaterial, u8 cullMode) {
    RPGrpModelMaterial::GenMode mode;
    pMaterial->GetGenMode(&mode);
    mode.cullMode = cullMode;
    pMaterial->SetGenMode(mode);
}

/**
 * @brief Sets a model's priority in both passes
 */
static inline void SetPriority(RPGrpModel* pModel, u8 priority) {
    pModel->SetPriorityOpa(priority);
    pModel->SetPriorityXlu(priority);
}

/**
 * @brief Swaps front and back face culling on a material
 */
static inline void FlipCull(RPGrpModelMaterial* pMaterial) {
    if (GetCull(pMaterial) == GX_CULL_BACK) {
        SetCull(pMaterial, GX_CULL_FRONT);
    } else if (GetCull(pMaterial) == GX_CULL_FRONT) {
        SetCull(pMaterial, GX_CULL_BACK);
    }
}

/**
 * @brief Gets one of a model's materials
 */
static inline RPGrpModelMaterial* GetMaterial(RPGrpModel* pModel, int i) {
    return pModel->GetMaterials()[i];
}

/**
 * @brief Sets up a floor reflection: it draws early, and its materials cull
 * the other side because the model is mirrored
 */
static inline void SetupReflection(RPGrpModel* pModel) {
    SetPriority(pModel, 1);

    for (int i = 0; i < pModel->GetMaterialNum(); i++) {
        FlipCull(GetMaterial(pModel, i));
    }
}

/**
 * @brief Loads a Mii and its reflection and sets up the reflection's models
 */
static inline void SetupMiiPair(RPSysKokeshi* pReal, RPSysKokeshi* pReflection,
                                const RPSysKokeshiOverloadInfo* pInfo) {
    pReal->LoadResource(pInfo);
    pReal->ApplyLightTexture(0);
    pReflection->LoadResource(&pReal->GetOverloadInfo());
    pReflection->ApplyLightTexture(0);

    for (int i = 0; i < 3; i++) {
        RPGrpModel* pModel;
        if (i == 0) {
            pModel = pReflection->GetBodyModel();
        }
        if (i == 1) {
            pModel = pReflection->GetLeftHandModel();
        }
        if (i == 2) {
            pModel = pReflection->GetRightHandModel();
        }
        SetupReflection(pModel);
    }

    pReflection->GetHeadModel()->SetPriorityOpa(1);
    pReflection->GetHeadModel()->SetPriorityXlu(1);
    pReflection->GetHeadModel()->SetOptionFlag(
        RPGrpModel::OptionFlag_HeadXluInOpa);
}

#define REGIST_ANM(pKokeshi, idx, pName)                                       \
    (pKokeshi)->GetBodyModel()->GetModelAnm()->RegistFromResFile(              \
        RPGrpModelAnm::Anm_Chr, idx, hAnm, pName)

inline RPBowPinModelNagitaoshi::RPBowPinModelNagitaoshi() {}

/**
 * @brief Loads the models and the animations, and creates the objects that
 * RPBowObjManagerCreate did not
 */
extern "C" void RPBowObjManagerLoadResource(RPBowObjManager* pMgr) {
    RPSysKokeshi* pReal;
    RPSysKokeshi* pReflection;
    RPGrpModelResManager* pResMgr = RPGrpModelResManager::GetCurrent();

    // Lights, and the cameras that project textures onto the models: one for
    // the lanes, one for the field of Power Throws
    RPGrpHandle hScene = LoadModelFile(pResMgr, "G3D/bwg_field_rsca.brres");
    RPGrpModelManager::GetCurrent()->GetModelScene(0)->GetLightManager()
        ->LoadScnLight(hScene, "RPScene");

    pMgr->pProjection = new RPGrpProjectionObject(15);
    pMgr->pProjection
        ->LoadScnCamera(hScene, "RPScene");
    RPGrpModelManager::GetCurrent()->GetModelScene(0)->AttachProjectionObject(
        pMgr->pProjection);

    RPGrpHandle hScene91 =
        LoadModelFile(pResMgr, "G3D/bwg_field_91_rsca.brres");
    pMgr->pProjection91 = new RPGrpProjectionObject(15);
    pMgr->pProjection91
        ->LoadScnCamera(hScene91, "RPScene");

    // Balls: every ball has a model for each color, normal and pro
    RPGrpHandle hBall = LoadModelFile(pResMgr, "G3D/bwg_ball.brres");
    RPGrpHandle hBallPro = LoadModelFile(pResMgr, "G3D/bwg_ball_pro.brres");
    RPGrpHandle hShadow = LoadModelFile(pResMgr, "G3D/bwg_ava_shadow.brres");

    const char* ballNames[] = BALL_NAMES("");
    const char* ballMirrorNames[] = BALL_NAMES("_mirror");
    const char* ballProNames[] = BALL_NAMES("_pro");
    const char* ballProMirrorNames[] = BALL_NAMES("_pro_mirror");

    for (int i = 0; i < 7; i++) {
        RPBowBallModel* pBall = new RPBowBallModel();
        pMgr->entities.balls[i] = pBall;
        pBall->Init();

        for (int j = 0; j < 8; j++) {
            RPGrpModel* pReal;
            RPGrpModel* pReflection;
            if (j < 4) {
                pReal = RPGrpModel::Construct(hBall, ballNames[j % 4], 1, 0,
                                              MODEL_BUFFER_BALL);
                pReflection = RPGrpModel::Construct(
                    hBall, ballMirrorNames[j % 4], 1, 0, MODEL_BUFFER_BALL);
            } else {
                pReal = RPGrpModel::Construct(hBallPro, ballProNames[j % 4], 1,
                                              0, MODEL_BUFFER_BALL);
                pReflection = RPGrpModel::Construct(
                    hBallPro, ballProMirrorNames[j % 4], 1, 0,
                    MODEL_BUFFER_BALL);
            }

            SetupReflection(pReflection);
            pBall->setModelSet(j, pReal, pReflection);
            pBall->pShadowTexture = pMgr->pBallShadow;
            pBall->disableShadow = i;
            pReal->SetPriorityOpa(15);
            pReal->SetPriorityXlu(15);
        }
    }

    RPGrpHandle hPin = LoadModelFile(pResMgr, "G3D/bwg_Pin.brres");

    // Field
    RPBowField* pField = new RPBowField();
    pMgr->entities.pField = pField;

    void* pFieldFile = RPBowResourceManagerGetFile(
        RPBowResourceManager::sInstance, "G3D/bwg_field.brres");
    void* pField91File = RPBowResourceManagerGetFile(
        RPBowResourceManager::sInstance, "G3D/bwg_field_91.brres");
    RPGrpHandle hField =
        pResMgr->CreateData(RPGrpModelResManager::Type_ResFile, pFieldFile);
    RPGrpHandle hField91 =
        pResMgr->CreateData(RPGrpModelResManager::Type_ResFile, pField91File);

    RPGrpModel* pFront =
        RPGrpModel::Construct(hField, "bwg_field_front", 1, 0, 0);
    RPGrpModel* pStaticPins =
        RPGrpModel::Construct(hField, "bwg_field_pin", 1, 0, 0);
    RPGrpModel* pRoom91 =
        RPGrpModel::Construct(hField91, "bwg_field_91", 1, 0, 0);
    RPGrpModel* pWallL = RPGrpModel::Construct(hField91, "bwg_wall_L", 1, 0, 0);
    RPGrpModel* pWallR = RPGrpModel::Construct(hField91, "bwg_wall_R", 1, 0, 0);
    RPGrpModel* pWallMirrorL =
        RPGrpModel::Construct(hField91, "bwg_wall_L_mirror", 1, 0,
                              MODEL_BUFFER_CULL);
    RPGrpModel* pWallMirrorR =
        RPGrpModel::Construct(hField91, "bwg_wall_R_mirror", 1, 0,
                              MODEL_BUFFER_CULL);
    RPGrpModel* pLounge = RPGrpModel::Construct(hField, "bwg_field", 1, 0, 0);

    SetupReflection(pWallMirrorL);
    SetupReflection(pWallMirrorR);
    pField->setModels(pFront, pRoom91, pStaticPins, pLounge, pWallL, pWallR,
                      pWallMirrorL, pWallMirrorR);

    for (int i = 0; i < 4; i++) {
        RPGrpModel* pAlphaEtc =
            RPGrpModel::Construct(hField, "lane_alpha_etc", 1, 0, 0);
        RPGrpModel* pAlpha =
            RPGrpModel::Construct(hField, "lane_alpha", 1, 0, 0);
        pField->setModelSlot(i, pAlphaEtc, pAlpha);
        SetPriority(pAlphaEtc, 0);
        SetPriority(pAlpha, 0);
    }

    SetPriority(pFront, 2);
    SetPriority(pLounge, 2);
    SetPriority(pRoom91, 2);
    pStaticPins->SetPriorityXlu(3);

    // Let the field receive the two shadow textures
    pMgr->pBallShadow->Replace(pFront, "projection_1");
    pMgr->pBallShadow->Replace(pLounge, "projection_1");
    pMgr->pBallShadow->Replace(pRoom91, "projection_1");
    pMgr->pBallShadow->Replace(pWallL, "projection_1");
    pMgr->pBallShadow->Replace(pWallR, "projection_1");
    EGG::ShadowTexture::Blur blur;
    pMgr->pBallShadow->SetDir(nw4r::math::VEC3(0.0f, -0.5f, 0.2f));
    pMgr->pBallShadow->SHORT_0x70 |= EGG::ShadowTexture::cFlag_Blur;
    pMgr->pBallShadow->SetAlpha(64);
    pMgr->pBallShadow->FLOAT_0x74 = 2.0f;
    blur = pMgr->pBallShadow->mBlur0;
    blur.radius = 3.0f;
    pMgr->pBallShadow->SetBlur0(blur);
    blur = pMgr->pBallShadow->mBlur1;
    blur.radius = 3.0f;
    pMgr->pBallShadow->SetBlur1(blur);

    pMgr->pPinShadow->Replace(pFront, "projection_2");
    pMgr->pPinShadow->Replace(pLounge, "projection_2");
    pMgr->pPinShadow->SetDir(nw4r::math::VEC3(0.0f, -1.0f, 0.0f));
    pMgr->pPinShadow->SHORT_0x70 |= EGG::ShadowTexture::cFlag_Blur;
    pMgr->pPinShadow->SetAlpha(120);
    pMgr->pPinShadow->FLOAT_0x74 = 2.0f;
    blur = pMgr->pPinShadow->mBlur0;
    blur.radius = 3.0f;
    pMgr->pPinShadow->SetBlur0(blur);
    blur = pMgr->pPinShadow->mBlur1;
    blur.radius = 3.0f;
    pMgr->pPinShadow->SetBlur1(blur);

    RPGrpHandle hAnm = LoadModelFile(pResMgr, "G3D/bwg_avatar_anim.brres");

    // Miis: the players, the waiting players, the spectators, the bowlers
    RPBowPlayer* pPlayer = pMgr->entities.pPlayer;
    for (int i = 0; i < 4; i++) {
        pReal = pPlayer->GetKokeshi(i, 0);
        pReflection = pPlayer->GetKokeshi(i, 1);
        RPSysKokeshiOverloadInfo info(4);
        SetupMiiPair(pReal, pReflection, &info);

        for (int j = 0; j < 2; j++) {
            RPSysKokeshi* pKokeshi = j == 0 ? pReal : pReflection;
            pKokeshi->GetBodyModel()->GetModelAnm()->CreateBuffer(
                RPGrpModelAnm::Anm_Chr, 6);
            REGIST_ANM(pKokeshi, 3, "bwg_wait_legR");
            REGIST_ANM(pKokeshi, 4, "bwg_throwR_tmp");
            REGIST_ANM(pKokeshi, 5, "bwg_wait_armR");
            REGIST_ANM(pKokeshi, 0, "bwg_walkR");
            REGIST_ANM(pKokeshi, 1, "bwg_throw1R");
            REGIST_ANM(pKokeshi, 2, "bwg_throw2R");
        }
    }

    RPGrpHandle hMove = pResMgr->CreateData(
        RPGrpModelResManager::Type_ResAnmChr, hAnm, "bwg_moveR");
    RPGrpHandle hWaitMove = pResMgr->CreateData(
        RPGrpModelResManager::Type_ResAnmChr, hAnm, "bwg_wait_moveR");
    pPlayer->SetResources(hMove, hWaitMove, 2,
                          RPGrpModel::Construct(hShadow, 0, 1, 0,
                                                MODEL_BUFFER_COLOR));

    for (int i = 0; i < 4; i++) {
        pReal = pMgr->entities.pWaitPlayers[i]->GetKokeshi(0);
        pReflection = pMgr->entities.pWaitPlayers[i]->GetKokeshi(1);
        RPSysKokeshiOverloadInfo info(4);
        SetupMiiPair(pReal, pReflection, &info);
        pReflection->GetHeadModel()->SetReverseCulling(true);

        for (int j = 0; j < 2; j++) {
            RPSysKokeshi* pKokeshi = j == 0 ? pReal : pReflection;
            pKokeshi->GetBodyModel()->GetModelAnm()->CreateBuffer(
                RPGrpModelAnm::Anm_Chr, 1);
            REGIST_ANM(pKokeshi, 0, "bwg_A0_wait3R");
            pKokeshi->GetBodyModel()->GetModelAnm()->SetEnableQuaternionBlend(
                true);
        }
    }

    if (pMgr->hasNpcs != 0) {
        for (int i = 0; i < 4; i++) {
            RPBowAudience* pAudience = pMgr->entities.pAudiences[i];
            for (int j = 0; j < 2; j++) {
                pReal = pAudience->GetKokeshi(j, 0);
                pReflection = pAudience->GetKokeshi(j, 1);
                SetupMiiPair(pReal, pReflection, NULL);
                pReflection->GetHeadModel()->SetReverseCulling(true);

                for (int k = 0; k < 2; k++) {
                    RPSysKokeshi* pKokeshi = k == 0 ? pReal : pReflection;
                    pKokeshi->GetBodyModel()->GetModelAnm()->CreateBuffer(
                        RPGrpModelAnm::Anm_Chr, 2);
                    REGIST_ANM(pKokeshi, 0, "bwg_A0_wait3R");
                    REGIST_ANM(pKokeshi, 1, "bwg_A0_frontR");
                    pKokeshi->GetBodyModel()
                        ->GetModelAnm()
                        ->SetEnableQuaternionBlend(true);
                }
            }
        }

        for (int i = 0; i < 18; i++) {
            RPBowNPCPlayer* pNpc = pMgr->entities.npcs[i];
            pReal = pNpc->GetKokeshi(0);
            pReflection = pNpc->GetKokeshi(1);
            RPGrpModel* pShadow =
                RPGrpModel::Construct(hShadow, 0, 1, 0, MODEL_BUFFER_COLOR);
            SetupMiiPair(pReal, pReflection, NULL);
            pNpc->initNpcBoundingBoxes(pShadow);
            pReflection->GetHeadModel()->SetReverseCulling(true);

            for (int j = 0; j < 2; j++) {
                RPSysKokeshi* pKokeshi = j == 0 ? pReal : pReflection;
                pKokeshi->GetBodyModel()->GetModelAnm()->CreateBuffer(
                    RPGrpModelAnm::Anm_Chr, 9);
                REGIST_ANM(pKokeshi, 0, "bwg_A0_walkR");
                REGIST_ANM(pKokeshi, 1, "bwg_A0_waitR");
                REGIST_ANM(pKokeshi, 2, "bwg_A0_throwR");
                REGIST_ANM(pKokeshi, 3, "bwg_A0_wait2R");
                REGIST_ANM(pKokeshi, 4, "bwg_A0_UturnR");
                REGIST_ANM(pKokeshi, 5, "bwg_A0_returnR");
                REGIST_ANM(pKokeshi, 6, "bwg_A0_wait3R");
                REGIST_ANM(pKokeshi, 7, "bwg_A0_frontR");
                REGIST_ANM(pKokeshi, 8, "bwg_A0_happyR");
                pKokeshi->GetBodyModel()
                    ->GetModelAnm()
                    ->SetEnableQuaternionBlend(true);
            }

            // Two lanes have left-handed bowlers, whose bodies are mirrored
            if (i / 3 == 2 || i / 3 == 3) {
                RPSysKokeshi* pLaneReal = pMgr->entities.npcs[i]->mpKokeshi[0];
                RPSysKokeshi* pLaneReflection =
                    pMgr->entities.npcs[i]->mpKokeshi[1];
                pLaneReal->GetBodyModel()->SetReverseCulling(true);
                pLaneReflection->GetBodyModel()->SetReverseCulling(true);
                pNpc->isRightHanded = false;
            } else {
                pNpc->isRightHanded = true;
            }
        }
    }

    // Pins of Power Throws
    {
        RPBowPinModelNagitaoshi* pPins = new RPBowPinModelNagitaoshi();
        pMgr->entities.pPins91 = pPins;
        RPGrpModel* pReal =
            RPGrpModel::Construct(hPin, "bwg_pin_438_91", 1, 0,
                                  MODEL_BUFFER_CULL);
        RPGrpModel* pReflection =
            RPGrpModel::Construct(hPin, "bwg_pin_286_91", 1, 0,
                                  MODEL_BUFFER_CULL);
        pPins->setModels(pReal, pReflection);
        SetupReflection(pReflection);
    }

    // Pins of the lanes. The models get simpler with the distance from the
    // player's lane, and the furthest have no reflection.
    RPGrpModel* pPinReal;
    RPGrpModel* pPinReflection;
    for (int i = 0; i < 7; i++) {
        RPBowPinModel* pPins = new RPBowPinModel();
        pMgr->entities.pPins[i] = pPins;

        if (i == 0) {
            pPinReal = RPGrpModel::Construct(hPin, "bwg_pin_866_10", 1, 0, 0);
            pPinReflection =
                RPGrpModel::Construct(hPin, "bwg_pin_286_10", 1, 0, 0);
        }
        if (i == 1 || i == 2) {
            pPinReal = RPGrpModel::Construct(hPin, "bwg_pin_438_10", 1, 0, 0);
            pPinReflection =
                RPGrpModel::Construct(hPin, "bwg_pin_74_10", 1, 0, 0);
        }
        if (i == 3 || i == 4) {
            pPinReal = RPGrpModel::Construct(hPin, "bwg_pin_166_10", 1, 0, 0);
            pPinReflection =
                RPGrpModel::Construct(hPin, "bwg_pin_74_10", 1, 0, 0);
        }
        if (i == 5 || i == 6) {
            pPinReal = RPGrpModel::Construct(hPin, "bwg_pin_74_10", 1, 0, 0);
            pPinReflection = NULL;
        }

        pPins->initializeModels(pPinReal, pPinReflection);
        pPins->mpShadowTexture = pMgr->pPinShadow;
        pPins->mIndex = i;
        if (pPinReflection != NULL) {
            SetupReflection(pPinReflection);
        }
    }

    // Pinsetters
    for (int i = 0; i < 7; i++) {
        RPBowPinsetter* pSetter = pMgr->entities.setters[i];
        RPGrpHandle hSetter = pResMgr->CreateData(
            RPGrpModelResManager::Type_ResFile,
            RPBowResourceManagerGetFile(RPBowResourceManager::sInstance,
                                        "G3D/bwg_conveyer.brres"));
        RPGrpModel* pReal =
            RPGrpModel::Construct(hSetter, "pin_conveyer", 1, 0,
                                  MODEL_BUFFER_CULL);
        RPGrpModel* pReflection =
            RPGrpModel::Construct(hSetter, "pin_conveyer", 1, 0,
                                  MODEL_BUFFER_CULL);

        for (int j = 0; j < 2; j++) {
            RPGrpModel* pModel = j == 0 ? pReal : pReflection;
            pModel->GetModelAnm()->CreateBuffer(RPGrpModelAnm::Anm_Chr, 1);
            pModel->GetModelAnm()->RegistFromResFile(
                RPGrpModelAnm::Anm_Chr, 0, hSetter, "pin_conveyer");
        }

        pSetter->SetModels(pReal, pReflection);
        SetupReflection(pReflection);
    }

    // Line that shows the direction of the throw
    RPGrpHandle hLine = LoadModelFile(pResMgr, "G3D/bwg_throwline.brres");
    RPBowThrowLine* pLine = new RPBowThrowLine();
    pMgr->entities.pThrowLine = pLine;
    RPGrpModel* pArrow0 = RPGrpModel::Construct(hLine, "bwg_arrow_00", 1, 0, 0);
    RPGrpModel* pArrow1 = RPGrpModel::Construct(hLine, "bwg_arrow_01", 1, 0, 0);
    pLine->SetArrowModels(pArrow1, pArrow0);
    for (int i = 0; i < 16; i++) {
        RPGrpModel* pDot =
            RPGrpModel::Construct(hLine, "bwg_throwline", 1, 0, 0);
        pLine->SetDotModel(i, pDot);
        SetPriority(pDot, 14);
    }

    // Ball racks, with four balls of random colors
    for (int i = 0; i < 4; i++) {
        RPBowNPCBall* pRack = new RPBowNPCBall();
        pMgr->entities.pBallRacks[i] = pRack;
        pRack->initBallReturnRack(i);

        for (int j = 0; j < 4; j++) {
            u32 color = RPUtlRandom::getU32() % 4;
            RPGrpModel* pReal =
                RPGrpModel::Construct(hBall, ballNames[color], 1, 0,
                                      MODEL_BUFFER_BALL);
            RPGrpModel* pReflection = RPGrpModel::Construct(
                hBall, ballMirrorNames[color], 1, 0, MODEL_BUFFER_BALL);
            SetupReflection(pReflection);
            pRack->initBall(j, pReal, pReflection, color);
        }
    }

    // Gates (the obstacles of Spin Control)
    for (int i = 0; i < 64; i++) {
        RPBowGate* pGate = new RPBowGate();
        pMgr->entities.pGates[i] = pGate;
        RPGrpHandle hGate = pResMgr->CreateData(
            RPGrpModelResManager::Type_ResFile,
            RPBowResourceManagerGetFile(RPBowResourceManager::sInstance,
                                        "G3D/bwg_gate.brres"));
        RPGrpModel* pRealL =
            RPGrpModel::Construct(hGate, "bwg_gate_frame_L", 1, 0,
                                  MODEL_BUFFER_CULL);
        RPGrpModel* pRealGate =
            RPGrpModel::Construct(hGate, "bwg_gate", 1, 0, MODEL_BUFFER_CULL);
        RPGrpModel* pRealR =
            RPGrpModel::Construct(hGate, "bwg_gate_frame_R", 1, 0,
                                  MODEL_BUFFER_CULL);
        RPGrpModel* pReflectionL =
            RPGrpModel::Construct(hGate, "bwg_gate_frame_L", 1, 0,
                                  MODEL_BUFFER_CULL);
        RPGrpModel* pReflectionGate =
            RPGrpModel::Construct(hGate, "bwg_gate", 1, 0, MODEL_BUFFER_CULL);
        RPGrpModel* pReflectionR =
            RPGrpModel::Construct(hGate, "bwg_gate_frame_R", 1, 0,
                                  MODEL_BUFFER_CULL);
        pGate->SetModels(pRealL, pRealGate, pRealR, pReflectionL,
                         pReflectionGate, pReflectionR);
        SetupReflection(pReflectionL);
        SetupReflection(pReflectionGate);
        SetupReflection(pReflectionR);
    }
}

/**
 * @brief Switches between the lanes and the field of Power Throws
 *
 * Changes the texture projection, the pins and the ball's shadow.
 */
void RPBowObjManager::setPowerThrows(u8 flag) {
    isPowerThrows = flag;

    if (isPowerThrows) {
        RPGrpModelManager::GetCurrent()
            ->GetModelScene(0)
            ->DetachProjectionObject(pProjection);
        RPGrpModelManager::GetCurrent()
            ->GetModelScene(0)
            ->AttachProjectionObject(pProjection91);
    } else {
        RPGrpModelManager::GetCurrent()
            ->GetModelScene(0)
            ->DetachProjectionObject(pProjection91);
        RPGrpModelManager::GetCurrent()
            ->GetModelScene(0)
            ->AttachProjectionObject(pProjection);
    }
}

/**
 * @brief Sets the hand that a player throws with
 *
 * The body of a left-handed Mii is mirrored.
 */
void RPBowObjManager::setPlayerHand(int playerIdx, u8 isRightHanded) {
    RPBowObjManager* pMgr = this;
    RPSysKokeshi* pReal;
    RPSysKokeshi* pReflection;
    RPBowPlayer* pHolder = pMgr->entities.pPlayer;
    pReal = pHolder->mKokeshis[playerIdx].realKokeshi;
    pReflection = pHolder->mKokeshis[playerIdx].reflectionKokeshi;

    if (!isRightHanded) {
        pReal->GetBodyModel()->SetReverseCulling(true);
        pReflection->GetBodyModel()->SetReverseCulling(true);
        pReflection->GetHeadModel()->SetReverseCulling(true);
    } else {
        pReal->GetBodyModel()->SetReverseCulling(false);
        pReflection->GetBodyModel()->SetReverseCulling(false);
        pReflection->GetHeadModel()->SetReverseCulling(true);
    }

    pHolder->mIsRightHand[playerIdx] = isRightHanded;
}

void RPBowSceneObject::Reset() {}

/**
 * @brief Resets every scene object, and the flags of the mode
 */
void RPBowObjManager::resetAllEntities() {
    RPBowEntityList* pList = reinterpret_cast<RPBowEntityList*>(this);

    for (int i = 0; i < ENTITY_NUM; i++) {
        if (pList->entities[i] != NULL) {
            pList->entities[i]->Reset();
        }
    }

    isPowerThrows = false;
    bShowLanePins = false;
    bShowPeople = false;
    bShowPinSetters = true;
    bShowPins = true;
}

/**
 * @brief Updates the clipper, which tells whether something is in view
 *
 * @return The clipper (RPUtlLytClipper in RPUtlDraw), not a matrix
 */
nw4r::math::MTX34*
RPBowObjManager::updateClipper(CameraProjection* proj,
                               RPBowCamera* transform) {
    RPUtlDrawSetupClipper(pClipper, proj, transform);
    return pClipper;
}

void RPBowSceneObject::Draw(nw4r::math::MTX34* /* pViewMtx */) {}

/**
 * @brief Gets the X position of a ball
 */
static inline f32 GetPosX(const RPBowBallModel* pBall) {
    nw4r::math::VEC3 pos(pBall->mtx._03, pBall->mtx._13, pBall->mtx._23);
    return pos.x;
}

/**
 * @brief Draws the objects that the flags allow
 */
void RPBowObjManager::renderEntities(CameraProjection* pProj,
                                     RPBowCamera* pCam) {
    RPBowObjManager* pMgr = this;
    RPBowEntityView* pList = reinterpret_cast<RPBowEntityView*>(pMgr);

    // Set the light of the balls' shadow. In Power Throws the shadow leans to
    // the side of the ball.
    if (pMgr->isPowerThrows) {
        f32 ratio = GetPosX(pMgr->entities.balls[0]) / pMgr->shadowLeanRange;

        if (ratio < -1.0f) {
            ratio = -1.0f;
        }
        if (ratio > 1.0f) {
            ratio = 1.0f;
        }

        pMgr->pBallShadow->SetDir(
            nw4r::math::VEC3(ratio * pMgr->shadowLean, -0.5f, 0.2f));
    } else {
        pMgr->pBallShadow->SetDir(nw4r::math::VEC3(0.0f, -0.5f, 0.2f));
    }

    // The balls and the pins add themselves to the shadows again
    pMgr->pBallShadow->ResetList();
    pMgr->pPinShadow->ResetList();

    RPUtlDrawSetupClipper(pMgr->pClipper, pProj, pCam);

    if (pList->pField != NULL && pMgr->bDrawLane) {
        pList->pField->Draw(pMgr->pClipper);
    }

    for (int i = 0; i < 7 && pMgr->bDrawBalls; i++) {
        if (pList->balls[i] != NULL) {
            pList->balls[i]->Draw(pMgr->pClipper);
        }
    }

    if (pMgr->bShowPeople) {
        for (int i = 0; i < 18 && pMgr->bDrawNpcs; i++) {
            if (pList->npcs[i] != NULL) {
                pList->npcs[i]->Draw(pMgr->pClipper);
            }
        }

        for (int i = 0; i < 4 && pMgr->bDrawNpcs; i++) {
            if (pList->pWaitPlayers[i] != NULL) {
                pList->pWaitPlayers[i]->Draw(pMgr->pClipper);
            }
        }

        for (int i = 0; i < 4 && pMgr->bDrawBallRacks; i++) {
            if (pList->pBallRacks[i] != NULL) {
                pList->pBallRacks[i]->Draw(pMgr->pClipper);
            }
        }

        for (int i = 0; i < 4 && pMgr->bDrawNpcs; i++) {
            if (pList->pAudiences[i] != NULL) {
                pList->pAudiences[i]->Draw(pMgr->pClipper);
            }
        }
    }

    if (pMgr->bShowPins && pMgr->bDrawPins) {
        if (pMgr->isPowerThrows) {
            if (pList->pPins91 != NULL) {
                pList->pPins91->Draw(pMgr->pClipper);
            }
        } else if (pMgr->bShowLanePins && pList->pPins[0] != NULL) {
            for (int i = 0; i < 7; i++) {
                pList->pPins[i]->Draw(pMgr->pClipper);
            }
        }
    }

    if (pMgr->bShowPinSetters) {
        for (int i = 0; i < 7 && pMgr->bDrawPinSetters; i++) {
            if (pList->setters[i] != NULL) {
                pList->setters[i]->Draw(pMgr->pClipper);
            }
        }
    }

    if (pMgr->bDrawGates) {
        for (int i = 0; i < 64; i++) {
            if (pList->pGates[i] != NULL) {
                pList->pGates[i]->Draw(pMgr->pClipper);
            }
        }
    }

    if (pList->pThrowLine != NULL) {
        pList->pThrowLine->Draw(pMgr->pClipper);
    }
}

void RPBowSceneObject::Update() {}

/**
 * @brief Runs Update of every scene object
 */
void RPBowObjManager::updateAllEntities() {
    RPBowEntityList* pList = reinterpret_cast<RPBowEntityList*>(this);

    for (int i = 0; i < ENTITY_NUM; i++) {
        if (pList->entities[i] != NULL) {
            pList->entities[i]->Update();
        }
    }
}

void RPBowSceneObject::SetVisible(bool /* visible */) {}

void RPBowSceneObject::SetDrawGroup(u8 /* group */) {}

/**
 * @brief Shows or hides the scene objects, and fades the player and its ball
 *
 * Below an alpha of 0.95 they are in draw group 1, which the XluSnap pass draws
 * with that alpha.
 *
 * @param state The objects are visible only in state 1
 * @param playerAlpha Alpha of the player and its ball
 */
void RPBowObjManager::updateVisibility(u32 state, f32 playerAlpha) {
    RPBowObjManager* pMgr = this;
    RPGrpDrawPathXluSnap* pPath;
    if (state != 1) {
        for (int i = 0; i < ENTITY_NUM; i++) {
            if (reinterpret_cast<RPBowEntityList*>(pMgr)->entities[i] !=
                NULL) {
                reinterpret_cast<RPBowEntityList*>(pMgr)
                    ->entities[i]
                    ->SetVisible(false);
            }
        }
        return;
    }

    for (int i = 0; i < ENTITY_NUM; i++) {
        if (reinterpret_cast<RPBowEntityList*>(pMgr)->entities[i] != NULL) {
            reinterpret_cast<RPBowEntityList*>(pMgr)
                ->entities[i]
                ->SetVisible(true);
            reinterpret_cast<RPBowEntityList*>(pMgr)
                ->entities[i]
                ->SetDrawGroup(0);
        }
    }

    if (state == 1 && playerAlpha < 0.95f) {
        reinterpret_cast<RPBowEntityList*>(pMgr)
            ->entities[ENTITY_PLAYER]
            ->SetDrawGroup(1);
        reinterpret_cast<RPBowEntityList*>(pMgr)
            ->entities[ENTITY_FIRST_BALL]
            ->SetDrawGroup(1);
    }

    pPath = RPGrpModelManager::GetCurrent()->GetDrawPathManager(0)
                ->GetDrawPathXluSnap();

    if (state == 1 && playerAlpha < 0.95f) {
        pPath->On();
        pPath->GetXluSnap()->setAlpha(255.0f * playerAlpha);
        pPath->GetXluSnap()->setFlag(XLU_SNAP_DRAW_LATE);
    } else {
        pPath->Off();
        pPath->GetXluSnap()->setAlpha(0);
    }
}

// No object overrides it, and nothing calls it: the purpose is unknown.
void RPBowSceneObject::fn_80316418() {}
