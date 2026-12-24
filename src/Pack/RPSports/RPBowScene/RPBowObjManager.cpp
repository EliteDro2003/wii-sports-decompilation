#include <Pack/RPSports/RPBowScene/RPBowObjManager.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPBowScene/RPBowAudience.h>
#include <Pack/RPSports/RPBowScene/RPBowBallModel.h>
#include <Pack/RPSports/RPBowScene/RPBowCamera.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugObject.h>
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

// Updates the render matrix (in RPUtlLytBase)
extern "C" void fn_801C3574(nw4r::math::MTX34* pMtx, CameraProjection* pProj,
                            RPBowCamera* pCam);

// Gets a file from the common archive
extern "C" void* fn_80320D9C(RPBowResourceManager* pData, const char* pName);
// Resets the players (in RPBowPlayer)
extern "C" void fn_80320968(RPBowPlayer* pPlayer);

namespace {

// Every scene entity derives from IRPSysHostIOSocket and updates through
// its first own virtual
class RPBowSceneEntity : public IRPSysHostIOSocket {
public:
    virtual void Update();             // at 0x14
    virtual void fn_18();              // at 0x18
    virtual void SetActive(bool on);   // at 0x1C
    virtual void SetXluDraw(bool on);  // at 0x20
};

// Every scene entity seen through its draw virtual
class RPBowDrawable {
public:
    virtual ~RPBowDrawable();                      // at 0x8
    virtual void VF_0x0C();                        // at 0xC
    virtual void Draw(nw4r::math::MTX34* pViewMtx); // at 0x10
};

// SceneEntities with every entity as a drawable
struct RPBowDrawableEntities {
    void* vtable;                        // at 0x0
    RPBowDrawable* alleyModels;          // at 0x4
    RPBowDrawable* laneData;             // at 0x8
    RPBowDrawable* trajectoryGuide;      // at 0xC
    RPBowDrawable* primaryProp;          // at 0x10
    RPBowDrawable* pinManagers[7];       // at 0x14
    RPBowDrawable* balls[7];             // at 0x30
    RPBowDrawable* npcs[18];             // at 0x4C
    RPBowDrawable* playerLaneNpcs[4];    // at 0x94
    RPBowDrawable* setters[7];           // at 0xA4
    RPBowDrawable* environmentProps[64]; // at 0xC0
    RPBowDrawable* ballReturns[4];       // at 0x1C0
    RPBowDrawable* backgroundNpcs[4];    // at 0x1D0
};

// The scene's pan camera; its vtable sits after 0x14 bytes of members
class RPBowPanCamera {
public:
    u8 pad_0x0[0x14];
    virtual ~RPBowPanCamera(); // at 0x8
    virtual void VF_0x0C();
    virtual void VF_0x10();
    virtual void VF_0x14();
    virtual void VF_0x18();
    virtual void Update();     // at 0x1C
    u8 pad_0x18[0x60];
    nw4r::math::VEC3 offset;   // at 0x78
};

// The private XluSnap pointers of the draw path manager and its path
struct RPBowDrawPathManagerView {
    u8 pad_0x0[0x20];
    RPGrpDrawPath* pXluSnap; // at 0x20
};

// The fade fields of EGG::DrawPathXluSnap, which are private there
struct RPBowXluSnapView {
    u8 pad_0x0[0x7C];
    u8 flags; // at 0x7C
    u8 alpha; // at 0x7D
};

struct RPBowXluSnapPathView {
    u8 pad_0x0[0xC];
    RPBowXluSnapView* pXluSnap; // at 0xC
};

// The same entities seen through their reset virtual
class RPBowResettableEntity {
public:
    virtual ~RPBowResettableEntity(); // at 0x8
    virtual void Reset();             // at 0xC
};

struct RPBowResettableList {
    void* vtable;                         // at 0x0
    RPBowResettableEntity* entities[120]; // at 0x4
};

// The entity pointers in SceneEntities, as one array
struct RPBowSceneEntityList {
    void* vtable;                    // at 0x0
    RPBowSceneEntity* entities[120]; // at 0x4
};

// A blur setting of the shadow textures
struct RPBowShadowBlur {
    f32 radius; // at 0x0
    u8 unk4;    // at 0x4
};

// The settings of EGG::ShadowTexture, which are unnamed there
struct RPBowShadowView {
    u8 pad_0x0[0x70];
    u16 flags;             // at 0x70
    u8 alpha;              // at 0x72
    f32 field_0x74;        // at 0x74
    nw4r::math::VEC3 dir;  // at 0x78
    u8 pad_0x84[0xEC - 0x84];
    RPBowShadowBlur blurA; // at 0xEC
    RPBowShadowBlur blurB; // at 0xF4

    RPBowShadowBlur& GetBlurA() {
        return blurA;
    }
    void SetBlurA(const RPBowShadowBlur& rBlur) {
        blurA = rBlur;
    }
    RPBowShadowBlur& GetBlurB() {
        return blurB;
    }
    void SetBlurB(const RPBowShadowBlur& rBlur) {
        blurB = rBlur;
    }
    void SetDir(const nw4r::math::VEC3& rDir) {
        dir = rDir;
    }
    void SetFlag(u16 flag) {
        flags |= flag;
    }
    void SetAlpha(u8 value) {
        alpha = value;
    }
    void SetField0x74(f32 value) {
        field_0x74 = value;
    }
};

} // namespace

// The two shadow textures: the players' and the balls'
#define SHADOW_A reinterpret_cast<RPGrpShadowTexture*>(pMgr->cameraData)
#define SHADOW_B static_cast<RPGrpShadowTexture*>(pMgr->pPanController)
#define SHADOW_VIEW_A reinterpret_cast<RPBowShadowView*>(pMgr->cameraData)
#define SHADOW_VIEW_B static_cast<RPBowShadowView*>(pMgr->pPanController)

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
 * @brief Creates the database of the official Miis, if there are any
 */
static inline RPSysMiddleDB* CreateOfficialDB(int num) {
    RPSysMiddleDB* pDB;
    if (num != 0) {
        RPSysMiddleDBGenInfo dbInfo;
        dbInfo.SetType(RFLMiddleDBType_Random);
        dbInfo.SetNum(num + 4);
        pDB = new RPSysMiddleDB(&dbInfo);
    } else {
        pDB = NULL;
    }
    return pDB;
}

/**
 * @brief Creates every scene entity and the Miis they use
 * @details TODO: The instructions match. The original keeps the random database
 * in r15, the first random index in r16 and the official database in r17; here
 * they are in r17, r16 and r15 (16 lines; 34 lines and r16, r17, r15 before the
 * named local in RPUtlRandom::getRandU32(u32), on which the tables below were
 * made). Returning from both branches of
 * CreateOfficialDB puts the random database in r15, but moves the NULL case.
 * About 800 forms of the helpers, types and declarations tried, and two
 * searches. What moves the three registers (random, official, index):
 * - this form: r16, r15, r17
 * - u32 indices in SwapRandom: r17, r16, r15
 * - the official database made in place, or returned through a reference:
 *   r15, r24, r16 (the other two are right)
 * - an s16 or u16 first index: r17, r15, r16, but it adds an extsh or clrlwi
 * No effect: the order of the declarations, more levels of inlines, a void*
 * result, inlines for the random database and for the locations.
 * Also about 10000 combinations, perhaps not every pair, of index and count types
 * with typed getters and setters for the order, the counts, the random number
 * and the locations, shared loop counters, and the databases returned, made in
 * place or written through a reference. The three registers never came out right
 * together. CreateOfficialDB with an inline that makes the database and returns
 * it, or with a return in each branch, gives 27 lines, but copies the pointer
 * before the constructor call.
 * Later table of the registers of all values of the first part (270 more forms):
 * the random database, the official database and the first index take the
 * lowest free of r15 to r17 in the order in which they are coloured, and the
 * hoisted constants of the random number, the count and the counter of the
 * 100 loop follow. Only two things change that order:
 * - how the official database is made: a named local of an inline is coloured
 *   first of all (this form); a return in each branch comes after the random
 *   database (r15, r16, r17, but with the extra copy); a local of this
 *   function comes after the hoisted constants, in declaration order (r24)
 * - the type of the first index: int comes after both forms above, u32 comes
 *   before everything
 * The original needs the official database after an int index and before the
 * hoisted constants. No form found puts it there. Without effect: getters
 * that return a named local for each of the three values, the inline depth of
 * either database (0 to 4 levels), void*, const and u32 holders, a copy of the
 * pointer after the loop, the loop in an inline (it only moves the counter).
 * Round 6 (250 more forms, rigs w1.py to w8.py in build/scratch):
 * - The value to place is the seed of the first random number, not the first
 *   index. The index only follows the seed into its register. With the second
 *   index from another call, the first index comes after the hoisted constants.
 * - The CPU database and the order keep r19 and r21 in every form. The other
 *   values fill the free registers around them.
 * - The official database has three places only: before everything (a
 *   variable of an inline, set in both branches or set to NULL first), after
 *   the random database (the return value of an inline, also with a ternary,
 *   an early return or a void* result), after the count (a variable of this
 *   function, also when it is shared with the random database, a parameter,
 *   or set to NULL first). None is between the seed and the constants.
 * - Without effect: the order in which the inlines are defined, `T* const`
 *   and `const T&` locals for either database, a `const T&` parameter at the
 *   store into the location (in this function or in a helper), the random
 *   database from an inline, `opt_lifetimes off`, a `const int&` count,
 *   a parameter or a u32 of the inline as the holder, six inline levels
 *   around the official database (nine reach the inline limit).
 * Follow-up with the header of the random numbers (120 forms, h1.py to h4.py):
 * - The Wii Play decompilation (Nikman800/wiiplay) has the same inlines. Its
 *   getRandF32 calls getRandU32() and casts the u16 to f32: no effect here.
 * - calcRand in one statement or with a named seed adds a reload of the seed.
 * - A named local in getRandU32(u32) (our guess, now in the header) colours the
 *   index after the official database and before the random one: the index
 *   is right, the two databases are swapped. A named local of an inline is
 *   coloured in the order in which the inlines are expanded level by level:
 *   with four inlines around CreateOfficialDB the official database comes after
 *   the index (r15 index, r16 official, r17 random).
 * - The random database always comes after these named locals: an inline, a
 *   `T* const` local in it, a void* in between and a NULL first change nothing.
 *   The match needs it before the index, with the official database after.
 * - A second use of the official database's variable (before or after) does
 *   not move it.
 * Round 6, last part (about 300 forms, rigs x1.py to x9.py):
 * - Colouring order found: named locals of inlines by inline level (level 1
 *   first; the local of getRandU32(u32) is at level 3), then the temporaries
 *   (the random database, then an inline's return value), then the seed, the
 *   hoisted constants and the count, then the locals of this function in
 *   declaration order.
 * - The random database is the temporary of its new expression. It becomes a
 *   variable only when two assignments survive. Diagnostic, not natural: with
 *   an if/else on a runtime flag in an inline for the random database and
 *   three inlines around CreateOfficialDB (level 4), all registers are right
 *   (r15, r16, r17). The same if/else on a constant is folded and the random
 *   database is a temporary again.
 * - So the match needs the random database as a real variable of an inline at
 *   level 3 or less, and the official database below the local of
 *   getRandU32(u32). Without effect on the random database: an assignment
 *   inside the expression, a reference result, a result parameter, a count
 *   getter with a `const T&` parameter, a `const T&` local after the block,
 *   its address taken, a NULL first, a ternary, a do-while, inlines defined
 *   after this function.
 */
extern "C" void fn_80318EB0(RPBowObjManager* pMgr, void* pArg, u8 hasNpcs,
                            int playerNum) {
    int counts[MII_SOURCE_NUM];
    RPSysMiddleDB* pRandomDB;
    RPSysMiddleDB* pOfficialDB;
    RPSysMiddleDB* pCpuDB;

    pMgr->pad_0x204[0] = hasNpcs;
    pMgr->unkPtr_0x200 = pArg;
    std::memset(&pMgr->entities, 0, sizeof(SceneEntities));

    {
        RPSysMiddleDBGenInfo dbInfo;
        dbInfo.SetType(RFLMiddleDBType_HiddenRandom);
        dbInfo.SetNum(34);
        pRandomDB = new RPSysMiddleDB(&dbInfo);
        counts[MII_SOURCE_RANDOM] = pRandomDB->GetStoredNum();
    }

    counts[MII_SOURCE_OFFICIAL] = RPSysKokeshiManager::GetOfficialDBValidNum();
    pOfficialDB = CreateOfficialDB(counts[MII_SOURCE_OFFICIAL]);

    RPSportsCpuData* pCpuData = RPSportsBaseScene::GetInstance()->GetCpuData();
    pCpuDB = pCpuData->GetMiddleDB();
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
    locations[MII_SOURCE_OFFICIAL].SetMiddleDB(pOfficialDB);
    locations[MII_SOURCE_RANDOM].SetDataSource(RFLDataSource_Middle);
    locations[MII_SOURCE_RANDOM].SetMiddleDB(pRandomDB);
    locations[MII_SOURCE_CPU].SetDataSource(RFLDataSource_Middle);
    locations[MII_SOURCE_CPU].SetMiddleDB(pCpuDB);

    pMgr->renderMatrix =
        static_cast<nw4r::math::MTX34*>(operator new(0xCC));

    RPBowPlayer* pPlayer = new RPBowPlayer();
    pMgr->entities.laneData = pPlayer;
    fn_80320968(pPlayer);

    for (int i = 0; i < 4; i++) {
        RPSysKokeshiGenInfo info;
        if (i < playerNum) {
            info.SetGenType(RPSysKokeshiManager::cGenType_Player);
            info.SetPlayerNo(i);
        } else {
            PickMii(info, MII_SOURCE_OFFICIAL, counts, locations,
                    pOrder, pCpuDB);
        }

        info.SetViewNum(1);
        info.SetBufferOption(0x10);
        info.SetBodyType(2);
        info.SetHandType(1);
        info.SetExpressionFlag(0x21);
        RPSysKokeshi* pReal = new RPSysKokeshi(&info);

        info = pReal->GetGenInfo();
        info.SetGenType(RPSysKokeshiManager::cGenType_Direct);
        info.SetExpressionFlag(1);
        RPSysKokeshi* pReflection = new RPSysKokeshi(&info);
        pPlayer->registerGroups(i, pReal, pReflection);

        info.SetBodyType(0);
        info.SetExpressionFlag(1);
        info.SetResolution(RFLResolution_64);
        RPSysKokeshi* pWaitReal = new RPSysKokeshi(&info);

        info = pWaitReal->GetGenInfo();
        info.SetExpressionFlag(1);
        info.SetResolution(RFLResolution_64);
        RPSysKokeshi* pWaitReflection = new RPSysKokeshi(&info);

        RPBowWaitPlayer* pWait = new RPBowWaitPlayer();
        pWait->init(pWaitReal, pWaitReflection, i);
        pMgr->entities.playerLaneNpcs[i] = pWait;
    }

    if (pMgr->pad_0x204[0] != 0) {
        for (int i = 0; i < 18; i++) {
            RPBowNPCPlayer* pNpc = new RPBowNPCPlayer();
            pMgr->entities.npcs[i] = pNpc;

            RPSysKokeshiGenInfo info;
            PickMii(info, MII_SOURCE_RANDOM, counts, locations,
                    pOrder, pCpuDB);
            info.SetBodyType(0);
            info.SetHandType(1);
            info.SetExpressionFlag(3);
            info.SetViewNum(1);
            info.SetBufferOption(0x10);
            RPSysKokeshi* pReal = new RPSysKokeshi(&info);

            info = pReal->GetGenInfo();
            info.SetGenType(RPSysKokeshiManager::cGenType_Direct);
            info.SetResolution(RFLResolution_64);
            info.SetExpressionFlag(1);
            RPSysKokeshi* pReflection = new RPSysKokeshi(&info);
            pNpc->initNpcInstance(pReal, pReflection);

            if (i == 5) {
                for (int j = 0; j < 4; j++) {
                    RPBowAudience* pAudience = new RPBowAudience();
                    pMgr->entities.backgroundNpcs[j] = pAudience;
                    pAudience->initializeConfig(j);

                    for (int k = 0; k < 2; k++) {
                        RPSysKokeshiGenInfo audienceInfo;
                        PickMii(audienceInfo, MII_SOURCE_RANDOM, counts,
                                locations, pOrder, pCpuDB);
                        audienceInfo.SetBodyType(0);
                        audienceInfo.SetHandType(1);
                        audienceInfo.SetViewNum(1);
                        audienceInfo.SetBufferOption(0x10);
                        audienceInfo.SetResolution(
                            RFLResolution_64);
                        RPSysKokeshi* pAudReal = new RPSysKokeshi(&audienceInfo);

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

    pMgr->bDrawLane = true;
    pMgr->pad_0x1E5 = true;
    pMgr->bDrawNpcs = true;
    pMgr->bDrawBalls = true;
    pMgr->bDrawProps = true;
    pMgr->bDrawPinSetters = true;
    pMgr->bDrawEnv = true;
    pMgr->bDrawBallReturns = true;
    pMgr->panBoundary = 4.0f;
    pMgr->panScale = 0.07f;

    pMgr->cameraData =
        reinterpret_cast<Obj208Data*>(new RPGrpShadowTexture(256, 1, 1));
    pMgr->pPanController = new RPGrpShadowTexture(398, 1, 1);
    SHADOW_A->InitList();
    SHADOW_B->InitList();

    RegistShadow(0, SHADOW_A);
    RegistShadow(1, SHADOW_B);
}

// The model names of each ball color. Lane balls and rack balls use the first
// two lists, the last four balls of a lane use the other two.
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
        fn_80320D9C(RPBowResourceManager::sInstance, pName));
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
    pModel->SetUnk4(priority);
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
    pReflection->GetHeadModel()->SetUnk4(1);
    pReflection->GetHeadModel()->SetUnkFlag(0x20);
}

#define REGIST_ANM(pKokeshi, idx, pName)                                       \
    (pKokeshi)->GetBodyModel()->GetModelAnm()->RegistFromResFile(              \
        RPGrpModelAnm::Anm_Chr, idx, hAnm, pName)

inline RPBowPinModelNagitaoshi::RPBowPinModelNagitaoshi() {}

/**
 * @brief Loads the scene's models and animations and gives them to the entities
 */
extern "C" void fn_80316C7C(RPBowObjManager* pMgr) {
    RPSysKokeshi* pReal;
    RPSysKokeshi* pReflection;
    RPGrpModelResManager* pResMgr = RPGrpModelResManager::GetCurrent();

    RPGrpHandle hScene = LoadModelFile(pResMgr, "G3D/bwg_field_rsca.brres");
    RPGrpModelManager::GetCurrent()->GetModelScene(0)->GetLightManager()
        ->LoadScnLight(hScene, "RPScene");

    pMgr->pRenderViewA = new RPGrpProjectionObject(15);
    static_cast<RPGrpProjectionObject*>(pMgr->pRenderViewA)
        ->LoadScnCamera(hScene, "RPScene");
    RPGrpModelManager::GetCurrent()->GetModelScene(0)->AttachProjectionObject(
        static_cast<RPGrpProjectionObject*>(pMgr->pRenderViewA));

    RPGrpHandle hScene91 =
        LoadModelFile(pResMgr, "G3D/bwg_field_91_rsca.brres");
    pMgr->pRenderViewB = new RPGrpProjectionObject(15);
    static_cast<RPGrpProjectionObject*>(pMgr->pRenderViewB)
        ->LoadScnCamera(hScene91, "RPScene");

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
        pBall->fn_8032ADF4();

        for (int j = 0; j < 8; j++) {
            RPGrpModel* pReal;
            RPGrpModel* pReflection;
            if (j < 4) {
                pReal = RPGrpModel::Construct(hBall, ballNames[j % 4], 1, 0,
                                              0x118);
                pReflection = RPGrpModel::Construct(
                    hBall, ballMirrorNames[j % 4], 1, 0, 0x118);
            } else {
                pReal = RPGrpModel::Construct(hBallPro, ballProNames[j % 4], 1,
                                              0, 0x118);
                pReflection = RPGrpModel::Construct(
                    hBallPro, ballProMirrorNames[j % 4], 1, 0, 0x118);
            }

            SetupReflection(pReflection);
            pBall->setModelSet(j, pReal, pReflection);
            pBall->pShadowTexture =
                reinterpret_cast<RPGrpShadowTexture*>(pMgr->cameraData);
            pBall->disableShadow = i;
            pReal->SetPriorityOpa(15);
            pReal->SetUnk4(15);
        }
    }

    RPGrpHandle hPin = LoadModelFile(pResMgr, "G3D/bwg_Pin.brres");

    RPBowField* pField = new RPBowField();
    pMgr->entities.alleyModels = pField;

    void* pFieldFile =
        fn_80320D9C(RPBowResourceManager::sInstance, "G3D/bwg_field.brres");
    void* pField91File =
        fn_80320D9C(RPBowResourceManager::sInstance, "G3D/bwg_field_91.brres");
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
        RPGrpModel::Construct(hField91, "bwg_wall_L_mirror", 1, 0, 0x10);
    RPGrpModel* pWallMirrorR =
        RPGrpModel::Construct(hField91, "bwg_wall_R_mirror", 1, 0, 0x10);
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
    pStaticPins->SetUnk4(3);

    SHADOW_A->Replace(pFront, "projection_1");
    SHADOW_A->Replace(pLounge, "projection_1");
    SHADOW_A->Replace(pRoom91, "projection_1");
    SHADOW_A->Replace(pWallL, "projection_1");
    SHADOW_A->Replace(pWallR, "projection_1");
    RPBowShadowBlur blur;
    SHADOW_VIEW_A->SetDir(nw4r::math::VEC3(0.0f, -0.5f, 0.2f));
    SHADOW_VIEW_A->SetFlag(2);
    SHADOW_VIEW_A->SetAlpha(64);
    SHADOW_VIEW_A->SetField0x74(2.0f);
    blur = SHADOW_VIEW_A->GetBlurA();
    blur.radius = 3.0f;
    SHADOW_VIEW_A->SetBlurA(blur);
    blur = SHADOW_VIEW_A->GetBlurB();
    blur.radius = 3.0f;
    SHADOW_VIEW_A->SetBlurB(blur);

    SHADOW_B->Replace(pFront, "projection_2");
    SHADOW_B->Replace(pLounge, "projection_2");
    SHADOW_VIEW_B->SetDir(nw4r::math::VEC3(0.0f, -1.0f, 0.0f));
    SHADOW_VIEW_B->SetFlag(2);
    SHADOW_VIEW_B->SetAlpha(120);
    SHADOW_VIEW_B->SetField0x74(2.0f);
    blur = SHADOW_VIEW_B->GetBlurA();
    blur.radius = 3.0f;
    SHADOW_VIEW_B->SetBlurA(blur);
    blur = SHADOW_VIEW_B->GetBlurB();
    blur.radius = 3.0f;
    SHADOW_VIEW_B->SetBlurB(blur);

    RPGrpHandle hAnm = LoadModelFile(pResMgr, "G3D/bwg_avatar_anim.brres");

    RPBowPlayer* pPlayer = pMgr->entities.laneData;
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

    RPGrpHandle hMove = pResMgr->CreateData(RPGrpModelResManager::Type_ResAnmChr,
                                            hAnm, "bwg_moveR");
    RPGrpHandle hWaitMove = pResMgr->CreateData(
        RPGrpModelResManager::Type_ResAnmChr, hAnm, "bwg_wait_moveR");
    pPlayer->setModelData(hMove, hWaitMove, 2,
                          RPGrpModel::Construct(hShadow, 0, 1, 0, 0x100));

    for (int i = 0; i < 4; i++) {
        pReal = pMgr->entities.playerLaneNpcs[i]->GetKokeshi(0);
        pReflection = pMgr->entities.playerLaneNpcs[i]->GetKokeshi(1);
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

    if (pMgr->pad_0x204[0] != 0) {
        for (int i = 0; i < 4; i++) {
            RPBowAudience* pAudience = pMgr->entities.backgroundNpcs[i];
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
                RPGrpModel::Construct(hShadow, 0, 1, 0, 0x100);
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

    {
        RPBowPinModelNagitaoshi* pPins = new RPBowPinModelNagitaoshi();
        pMgr->entities.primaryProp = pPins;
        RPGrpModel* pReal =
            RPGrpModel::Construct(hPin, "bwg_pin_438_91", 1, 0, 0x10);
        RPGrpModel* pReflection =
            RPGrpModel::Construct(hPin, "bwg_pin_286_91", 1, 0, 0x10);
        pPins->setModels(pReal, pReflection);
        SetupReflection(pReflection);
    }

    RPGrpModel* pPinReal;
    RPGrpModel* pPinReflection;
    for (int i = 0; i < 7; i++) {
        RPBowPinModel* pPins = new RPBowPinModel();
        pMgr->entities.pinManagers[i] = pPins;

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
        pPins->mpShadowTexture = SHADOW_B;
        pPins->mUseShadows = i;
        if (pPinReflection != NULL) {
            SetupReflection(pPinReflection);
        }
    }

    for (int i = 0; i < 7; i++) {
        RPBowPinsetter* pSetter = pMgr->entities.setters[i];
        RPGrpHandle hSetter = pResMgr->CreateData(
            RPGrpModelResManager::Type_ResFile,
            fn_80320D9C(RPBowResourceManager::sInstance,
                        "G3D/bwg_conveyer.brres"));
        RPGrpModel* pReal =
            RPGrpModel::Construct(hSetter, "pin_conveyer", 1, 0, 0x10);
        RPGrpModel* pReflection =
            RPGrpModel::Construct(hSetter, "pin_conveyer", 1, 0, 0x10);

        for (int j = 0; j < 2; j++) {
            RPGrpModel* pModel = j == 0 ? pReal : pReflection;
            pModel->GetModelAnm()->CreateBuffer(RPGrpModelAnm::Anm_Chr, 1);
            pModel->GetModelAnm()->RegistFromResFile(
                RPGrpModelAnm::Anm_Chr, 0, hSetter, "pin_conveyer");
        }

        pSetter->setModels(pReal, pReflection);
        SetupReflection(pReflection);
    }

    RPGrpHandle hLine = LoadModelFile(pResMgr, "G3D/bwg_throwline.brres");
    RPBowThrowLine* pLine = new RPBowThrowLine();
    pMgr->entities.trajectoryGuide = pLine;
    RPGrpModel* pArrow0 = RPGrpModel::Construct(hLine, "bwg_arrow_00", 1, 0, 0);
    RPGrpModel* pArrow1 = RPGrpModel::Construct(hLine, "bwg_arrow_01", 1, 0, 0);
    pLine->setMainModels(pArrow1, pArrow0);
    for (int i = 0; i < 16; i++) {
        RPGrpModel* pDot =
            RPGrpModel::Construct(hLine, "bwg_throwline", 1, 0, 0);
        pLine->setDotModel(i, pDot);
        SetPriority(pDot, 14);
    }

    for (int i = 0; i < 4; i++) {
        RPBowNPCBall* pRack = new RPBowNPCBall();
        pMgr->entities.ballReturns[i] = pRack;
        pRack->initBallReturnRack(i);

        for (int j = 0; j < 4; j++) {
            u32 color = RPUtlRandom::getU32() % 4;
            RPGrpModel* pReal =
                RPGrpModel::Construct(hBall, ballNames[color], 1, 0, 0x118);
            RPGrpModel* pReflection = RPGrpModel::Construct(
                hBall, ballMirrorNames[color], 1, 0, 0x118);
            SetupReflection(pReflection);
            pRack->initBallSlotResources(j, pReal, pReflection, color);
        }
    }

    for (int i = 0; i < 64; i++) {
        RPBowGate* pGate = new RPBowGate();
        pMgr->entities.environmentProps[i] = pGate;
        RPGrpHandle hGate = pResMgr->CreateData(
            RPGrpModelResManager::Type_ResFile,
            fn_80320D9C(RPBowResourceManager::sInstance,
                        "G3D/bwg_gate.brres"));
        RPGrpModel* pRealL =
            RPGrpModel::Construct(hGate, "bwg_gate_frame_L", 1, 0, 0x10);
        RPGrpModel* pRealGate =
            RPGrpModel::Construct(hGate, "bwg_gate", 1, 0, 0x10);
        RPGrpModel* pRealR =
            RPGrpModel::Construct(hGate, "bwg_gate_frame_R", 1, 0, 0x10);
        RPGrpModel* pReflectionL =
            RPGrpModel::Construct(hGate, "bwg_gate_frame_L", 1, 0, 0x10);
        RPGrpModel* pReflectionGate =
            RPGrpModel::Construct(hGate, "bwg_gate", 1, 0, 0x10);
        RPGrpModel* pReflectionR =
            RPGrpModel::Construct(hGate, "bwg_gate_frame_R", 1, 0, 0x10);
        pGate->setBlurModels(pRealL, pRealGate, pRealR, pReflectionL,
                             pReflectionGate, pReflectionR);
        SetupReflection(pReflectionL);
        SetupReflection(pReflectionGate);
        SetupReflection(pReflectionR);
    }
}

/**
 * @brief Swaps which render view the main model scene uses
 */
void RPBowObjManager::setAlternateMode(u8 flag) {
    isAlternateMode = flag;

    if (isAlternateMode) {
        RPGrpModelManager::GetCurrent()->GetModelScene(0)->DetachProjectionObject(
            static_cast<RPGrpProjectionObject*>(pRenderViewA));
        RPGrpModelManager::GetCurrent()->GetModelScene(0)->AttachProjectionObject(
            static_cast<RPGrpProjectionObject*>(pRenderViewB));
    } else {
        RPGrpModelManager::GetCurrent()->GetModelScene(0)->DetachProjectionObject(
            static_cast<RPGrpProjectionObject*>(pRenderViewB));
        RPGrpModelManager::GetCurrent()->GetModelScene(0)->AttachProjectionObject(
            static_cast<RPGrpProjectionObject*>(pRenderViewA));
    }
}

/**
 * @brief Sets reverse culling on a lane NPC's Mii models and stores the flag
 */
void RPBowObjManager::setLaneGroupVisibility(int idx, u8 value) {
    RPBowObjManager* pMgr = this;
    RPSysKokeshi* pReal;
    RPSysKokeshi* pReflection;
    RPBowPlayer* pHolder = pMgr->entities.laneData;
    pReal = pHolder->mGroups[idx].realKokeshi;
    pReflection = pHolder->mGroups[idx].reflectionKokeshi;

    if (!value) {
        pReal->GetBodyModel()->SetReverseCulling(true);
        pReflection->GetBodyModel()->SetReverseCulling(true);
        pReflection->GetHeadModel()->SetReverseCulling(true);
    } else {
        pReal->GetBodyModel()->SetReverseCulling(false);
        pReflection->GetBodyModel()->SetReverseCulling(false);
        pReflection->GetHeadModel()->SetReverseCulling(true);
    }

    pHolder->mFlags[idx] = value;
}

void RPBowDebugObject::Reset() {}

/**
 * @brief Resets every scene entity and the draw flags
 */
void RPBowObjManager::resetAllEntities() {
    RPBowResettableList* pList = reinterpret_cast<RPBowResettableList*>(this);

    for (int i = 0; i < 120; i++) {
        if (pList->entities[i] != NULL) {
            pList->entities[i]->Reset();
        }
    }

    isAlternateMode = false;
    bDrawPropsActive = false;
    bDrawGroupA = false;
    bDrawGroupB = true;
    bDrawGroupC = true;
}

/**
 * @brief Updates the render matrix
 */
nw4r::math::MTX34*
RPBowObjManager::processCamera(CameraProjection* proj,
                                       RPBowCamera* transform) {
    fn_801C3574(renderMatrix, proj, transform);
    return renderMatrix;
}

void RPBowDebugObject::Draw(nw4r::math::MTX34* /* pViewMtx */) {}

/**
 * @brief Gets the X position of a ball
 */
static inline f32 GetPosX(const RPBowBallModel* pBall) {
    nw4r::math::VEC3 pos(pBall->mtx._03, pBall->mtx._13, pBall->mtx._23);
    return pos.x;
}

/**
 * @brief Pans the camera with the first ball, then draws each entity group
 * whose draw flags are set
 *
 */
void RPBowObjManager::renderEntities(CameraProjection* pProj,
                                             RPBowCamera* pCam) {
    RPBowObjManager* pMgr = this;
    RPBowDrawableEntities* pList =
        reinterpret_cast<RPBowDrawableEntities*>(pMgr);

    if (pMgr->isAlternateMode) {
        f32 ratio = GetPosX(pMgr->entities.balls[0]) / pMgr->panBoundary;

        if (ratio < -1.0f) {
            ratio = -1.0f;
        }
        if (ratio > 1.0f) {
            ratio = 1.0f;
        }

        reinterpret_cast<RPBowPanCamera*>(pMgr->cameraData)->offset =
            nw4r::math::VEC3(ratio * pMgr->panScale, -0.5f, 0.2f);
    } else {
        reinterpret_cast<RPBowPanCamera*>(pMgr->cameraData)->offset =
            nw4r::math::VEC3(0.0f, -0.5f, 0.2f);
    }

    reinterpret_cast<RPBowPanCamera*>(pMgr->cameraData)->Update();
    static_cast<RPBowPanCamera*>(pMgr->pPanController)->Update();

    fn_801C3574(pMgr->renderMatrix, pProj, pCam);

    if (pList->alleyModels != NULL && pMgr->bDrawLane) {
        pList->alleyModels->Draw(pMgr->renderMatrix);
    }

    for (int i = 0; i < 7 && pMgr->bDrawBalls; i++) {
        if (pList->balls[i] != NULL) {
            pList->balls[i]->Draw(pMgr->renderMatrix);
        }
    }

    if (pMgr->bDrawGroupA) {
        for (int i = 0; i < 18 && pMgr->bDrawNpcs; i++) {
            if (pList->npcs[i] != NULL) {
                pList->npcs[i]->Draw(pMgr->renderMatrix);
            }
        }

        for (int i = 0; i < 4 && pMgr->bDrawNpcs; i++) {
            if (pList->playerLaneNpcs[i] != NULL) {
                pList->playerLaneNpcs[i]->Draw(pMgr->renderMatrix);
            }
        }

        for (int i = 0; i < 4 && pMgr->bDrawBallReturns; i++) {
            if (pList->ballReturns[i] != NULL) {
                pList->ballReturns[i]->Draw(pMgr->renderMatrix);
            }
        }

        for (int i = 0; i < 4 && pMgr->bDrawNpcs; i++) {
            if (pList->backgroundNpcs[i] != NULL) {
                pList->backgroundNpcs[i]->Draw(pMgr->renderMatrix);
            }
        }
    }

    if (pMgr->bDrawGroupC && pMgr->bDrawProps) {
        if (pMgr->isAlternateMode) {
            if (pList->primaryProp != NULL) {
                pList->primaryProp->Draw(pMgr->renderMatrix);
            }
        } else if (pMgr->bDrawPropsActive && pList->pinManagers[0] != NULL) {
            for (int i = 0; i < 7; i++) {
                pList->pinManagers[i]->Draw(pMgr->renderMatrix);
            }
        }
    }

    if (pMgr->bDrawGroupB) {
        for (int i = 0; i < 7 && pMgr->bDrawPinSetters; i++) {
            if (pList->setters[i] != NULL) {
                pList->setters[i]->Draw(pMgr->renderMatrix);
            }
        }
    }

    if (pMgr->bDrawEnv) {
        for (int i = 0; i < 64; i++) {
            if (pList->environmentProps[i] != NULL) {
                pList->environmentProps[i]->Draw(pMgr->renderMatrix);
            }
        }
    }

    if (pList->trajectoryGuide != NULL) {
        pList->trajectoryGuide->Draw(pMgr->renderMatrix);
    }
}

void RPBowDebugObject::Update() {}

/**
 * @brief Updates every scene entity
 */
void RPBowObjManager::updateAllEntities() {
    RPBowSceneEntityList* pList =
        reinterpret_cast<RPBowSceneEntityList*>(this);

    for (int i = 0; i < 120; i++) {
        if (pList->entities[i] != NULL) {
            pList->entities[i]->Update();
        }
    }
}

void RPBowDebugObject::SetVisible(bool /* visible */) {}

void RPBowDebugObject::SetDrawGroup(u8 /* group */) {}

/**
 * @brief Switches the scene between normal and fading draw. While fading,
 * the lane and the first ball draw translucent, and the XluSnap pass gets
 * the fade alpha.
 */
void RPBowObjManager::updateRenderModeAlpha(u32 state, f32 rate) {
    RPBowObjManager* pMgr = this;
    RPGrpDrawPath* pPath;
    if (state != 1) {
        for (int i = 0; i < 120; i++) {
            if (reinterpret_cast<RPBowSceneEntityList*>(pMgr)->entities[i] != NULL) {
                reinterpret_cast<RPBowSceneEntityList*>(pMgr)->entities[i]->SetActive(false);
            }
        }
        return;
    }

    for (int i = 0; i < 120; i++) {
        if (reinterpret_cast<RPBowSceneEntityList*>(pMgr)->entities[i] != NULL) {
            reinterpret_cast<RPBowSceneEntityList*>(pMgr)->entities[i]->SetActive(true);
            reinterpret_cast<RPBowSceneEntityList*>(pMgr)->entities[i]->SetXluDraw(false);
        }
    }

    if (state == 1 && rate < 0.95f) {
        reinterpret_cast<RPBowSceneEntityList*>(pMgr)->entities[1]->SetXluDraw(true);
        reinterpret_cast<RPBowSceneEntityList*>(pMgr)->entities[11]->SetXluDraw(true);
    }

    pPath = reinterpret_cast<RPBowDrawPathManagerView*>(
        RPGrpModelManager::GetCurrent()->GetDrawPathManager(0))->pXluSnap;

    if (state == 1 && rate < 0.95f) {
        pPath->On();
        reinterpret_cast<RPBowXluSnapPathView*>(pPath)->pXluSnap->alpha =
            255.0f * rate;
        reinterpret_cast<RPBowXluSnapPathView*>(pPath)->pXluSnap->flags |= 4;
    } else {
        pPath->Off();
        reinterpret_cast<RPBowXluSnapPathView*>(pPath)->pXluSnap->alpha = 0;
    }
}

void RPBowDebugObject::fn_80316418() {}
