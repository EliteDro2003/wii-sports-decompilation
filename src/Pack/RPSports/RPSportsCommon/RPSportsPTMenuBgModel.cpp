#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPTMenuBgModel.h>
#include <Pack/RPSystem/RPPartySystemData.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSaveDataMgr.h>

#include <egg/gfxe.h>
#include <egg/math.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

// Defined in RPSportsPTUtility.cpp
extern "C" s32 RPSportsPTUtilityGetSlot(s32 game);
extern "C" s32 RPSportsPTUtilityGetGame(s32 slot);

//! Frames of the TV animation from one menu slot to the next
#define TV_SLOT_FRAME 40.0f
//! Frames of the TV animation for all nine slots
#define TV_LOOP_FRAME 360.0f

//! TV animation rate while no game is selected
static f32 sTvRateIdle = 0.3f;
//! TV animation rate while it turns to the selected game
static f32 sTvRateTurn = 0.3f;

RPSportsPTMenuBgModel* RPSportsPTMenuBgModel::spInstance = NULL;

// MATCH: The original inlines the base destructor here.
inline RPSportsUtlModel::~RPSportsUtlModel() {}

/**
 * @brief Creates the singleton instance
 *
 * @param viewNo Renderer view to create
 * @param drawScene Model scene to draw into
 * @param hasTv Whether to also draw the TV model
 */
void RPSportsPTMenuBgModel::CreateInstance(u8 viewNo, u8 drawScene,
                                           bool hasTv) {
    spInstance = new RPSportsPTMenuBgModel(viewNo, drawScene, hasTv);
}

RPSportsPTMenuBgModel::~RPSportsPTMenuBgModel() {}

void RPSportsPTMenuBgModel::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

/**
 * @brief Constructor
 *
 * @param viewNo Renderer view to create
 * @param drawScene Model scene to draw into
 * @param hasTv Whether to also draw the TV model
 */
RPSportsPTMenuBgModel::RPSportsPTMenuBgModel(u8 viewNo, u8 drawScene,
                                             bool hasTv)
    : mViewNo(viewNo), mDrawScene(drawScene), mHasTv(hasTv) {
    mpModel = NULL;

    mpCamera = new RPGrpCamera();
    mpCamera->SetCameraType(RPGrpCamera::ECameraType_LookAt);

    RPGrpScreen* pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(EGG::Frustum::CANVAS_CC);
    pScreen->SetNearZ(20.0f);

    RPGrpRenderer::GetCurrent()->CreateView3D(mViewNo, mpCamera, pScreen);
    RPGrpRenderer::GetCurrent()->GetView(mViewNo)->SetDrawScene(mDrawScene);
}

/**
 * @brief Loads the models and their animations
 * @details The player select scene also passes an archive, which is ignored.
 */
void RPSportsPTMenuBgModel::LoadResource() {
    EGG::Archive* pArchive =
        RP_GET_INSTANCE(RPSysResourceManager)->GetStaticCommonArchive();
    RPGrpModelResManager* pResMgr = RPGrpModelResManager::GetCurrent();

    RPGrpHandle bgHandle = pResMgr->CreateData(
        RPGrpModelResManager::Type_ResFile,
        RPSysResourceManager::GetFileFromArchive(
            pArchive, "G3D/PT_menu_BG_model.brres"));

    mpBgModel = RPGrpModel::Construct(bgHandle, "PT_menu_BG_model", 1, 0, 0);
    mpBgModel->SetDrawScene(mDrawScene);

    mpBgModel->GetModelAnm()->CreateBuffer(RPGrpModelAnm::Anm_Chr, 1);
    mpBgModel->GetModelAnm()->CreateBuffer(RPGrpModelAnm::Anm_Clr, 1);
    mpBgModel->GetModelAnm()->CreateBuffer(RPGrpModelAnm::Anm_TexSrt, 1);

    // The animation depends on the screen format
    if (EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_STD) {
        mpBgModel->GetModelAnm()->RegistFromResFile(
            RPGrpModelAnm::Anm_Chr, 0, bgHandle, "PT_menu_BG_4_3");
    } else {
        mpBgModel->GetModelAnm()->RegistFromResFile(
            RPGrpModelAnm::Anm_Chr, 0, bgHandle, "PT_menu_BG_16_9");
    }

    mpBgModel->GetModelAnm()->RegistFromResFile(RPGrpModelAnm::Anm_Clr, 0,
                                                bgHandle, "PT_menu_BG_model");
    mpBgModel->GetModelAnm()->RegistFromResFile(RPGrpModelAnm::Anm_TexSrt, 0,
                                                bgHandle, "PT_menu_BG_model");

    if (mHasTv) {
        RPGrpHandle tvHandle = pResMgr->CreateData(
            RPGrpModelResManager::Type_ResFile,
            RPSysResourceManager::GetFileFromArchive(
                pArchive, "G3D/PT_menu_TV_model.brres"));

        mpTvModel =
            RPGrpModel::Construct(tvHandle, "PT_menu_TV_model", 1, 0, 0);
        mpTvModel->SetDrawScene(mDrawScene);

        mpTvModel->GetModelAnm()->CreateBuffer(RPGrpModelAnm::Anm_Chr, 1);
        mpTvModel->GetModelAnm()->CreateBuffer(RPGrpModelAnm::Anm_Clr, 1);

        mpTvModel->GetModelAnm()->RegistFromResFile(
            RPGrpModelAnm::Anm_Chr, 0, tvHandle, "PT_menu_TV_model");
        mpTvModel->GetModelAnm()->RegistFromResFile(
            RPGrpModelAnm::Anm_Clr, 0, tvHandle, "PT_menu_TV_model");
    }
}

/**
 * @brief Resets the camera and the transform, and starts the animations
 *
 * @param game Game whose slot the TV animation starts at (GAME_NUM for none)
 */
void RPSportsPTMenuBgModel::Reset(s32 game) {
    nw4r::math::VEC3 pos(0.0f, 0.0f, 65.0f);
    nw4r::math::VEC3 target(0.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 up(0.0f, 1.0f, 0.0f);

    mpCamera->SetPosition(pos);
    mpCamera->SetTarget(target);
    mpCamera->SetUp(up);

    mPos = EGG::Vector3f::zero;

    mpBgModel->GetModelAnm()->Start(RPGrpModelAnm::Anm_Chr, 0, 0.0f);
    mpBgModel->GetModelAnm()->Start(RPGrpModelAnm::Anm_Clr, 0, 0.0f);
    mpBgModel->GetModelAnm()->Start(RPGrpModelAnm::Anm_TexSrt, 0, 0.0f);

    if (mHasTv) {
        mGame = game;

        RPPartySystemData data =
            RP_GET_INSTANCE(RPSysSaveDataMgr)->getPartySystemData();

        // The colors of the TV depend on how many games are open. The frame is
        // the slot before the first closed one
        f32 clrFrame = 8.0f;
        for (int i = 0; i < GAME_NUM; i++) {
            if (!data.isGameOpen(RPSportsPTUtilityGetGame(i))) {
                clrFrame = i - 1.0f;
                break;
            }
        }

        mpTvModel->GetModelAnm()->Start(RPGrpModelAnm::Anm_Clr, 0, clrFrame);
        mpTvModel->GetModelAnm()->SetUpdateRate(RPGrpModelAnm::Anm_Clr, 0,
                                                0.0f);

        mTvFrame = 0.0f;
        if (mGame != GAME_NUM) {
            mTvFrame = TV_SLOT_FRAME * RPSportsPTUtilityGetSlot(mGame);
        }

        mpTvModel->GetModelAnm()->Start(RPGrpModelAnm::Anm_Chr, 0, mTvFrame);

        mTvRate = sTvRateIdle;
        mpTvModel->GetModelAnm()->SetUpdateRate(RPGrpModelAnm::Anm_Chr, 0,
                                                mTvRate);
    }
}

/**
 * @brief Updates the camera and the models, and enters the models to be drawn
 */
void RPSportsPTMenuBgModel::Update() {
    mpCamera->CalcMatrix();

    EGG::Matrix34f mtx;
    mtx.makeIdentity();
    mtx(0, 3) = mPos.x;
    mtx(1, 3) = mPos.y;
    mtx(2, 3) = mPos.z;

    if (mpBgModel->GetScnObj() != NULL) {
        mpBgModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &mtx);
    }

    mpBgModel->SetBaseScale(1.0f);
    mpBgModel->UpdateFrame();
    mpBgModel->Calc();
    mpBgModel->Entry();

    if (mHasTv) {
        UpdateTv();
    }
}

/**
 * @brief Updates the TV model and enters it to be drawn
 * @details The TV animation stops at the slot of the selected game. Without a
 * game nothing stops it.
 */
void RPSportsPTMenuBgModel::UpdateTv() {
    f32 frame =
        mpTvModel->GetModelAnm()->GetFrame(RPGrpModelAnm::Anm_Chr, 0);

    if (mGame != GAME_NUM) {
        f32 target = TV_SLOT_FRAME * RPSportsPTUtilityGetSlot(mGame);

        // Stop on the target when it is at most one step ahead. The margin of
        // 1% covers rounding
        if ((frame <= target && frame >= target - 1.01f * mTvRate) ||
            (frame <= target + TV_LOOP_FRAME &&
             frame >= target + TV_LOOP_FRAME - 1.01f * mTvRate)) {
            mTvRate = 0.0f;
            mpTvModel->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_Chr, 0,
                                               target);
        } else {
            mTvRate = sTvRateTurn;
        }
    } else {
        mTvRate = sTvRateIdle;
    }

    mpTvModel->GetModelAnm()->SetUpdateRate(RPGrpModelAnm::Anm_Chr, 0,
                                            mTvRate);

    EGG::Matrix34f mtx;
    mtx.makeIdentity();
    mtx(0, 3) = mPos.x;
    mtx(1, 3) = mPos.y;
    mtx(2, 3) = mPos.z;

    if (mpTvModel->GetScnObj() != NULL) {
        mpTvModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &mtx);
    }

    mpTvModel->SetBaseScale(1.0f);
    mpTvModel->UpdateFrame();
    mpTvModel->Calc();
    mpTvModel->Entry();
}
