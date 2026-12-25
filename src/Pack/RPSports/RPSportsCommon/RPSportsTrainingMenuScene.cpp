#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpModelManager.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytTrainingExplain.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLogoModel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytMenuFrame.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytTrainingMenu.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsMenuBgModel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsRenderUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsTrainingMenuScene/RPSportsTrainingMenuScene.h>
#include <Pack/RPSystem/RPSportsPlayerData.h>
#include <Pack/RPSystem/RPSportsSystemData.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSaveDataMgr.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>
#include <Pack/RPUtility/RPUtlLytFrameCursor.h>

#include <egg/math.h>

namespace {

//! Number of frames it takes to slide between the two screens
const int SLIDE_FRAME = 16;

//! Number of games per sport
const int GAME_NUM = 3;

/**
 * @brief Game that a button of the menu starts
 */
struct GameInfo {
    s32 sport;         // at 0x0, RPSportsBaseScene::ESport
    s32 game;          // at 0x4, training game of the sport
    const char* pName; // at 0x8, Japanese name, not used
};

} // namespace

/**
 * @brief Games in the order of RPSportsLytTrainingMenu
 */
static const GameInfo sGameInfos[] = {
    {RPSportsBaseScene::ESport_Tns, 0, "テニス ： 連続リターン"},
    {RPSportsBaseScene::ESport_Tns, 1, "テニス ： ねらい打ち"},
    {RPSportsBaseScene::ESport_Tns, 2, "テニス ： かべ打ち"},
    {RPSportsBaseScene::ESport_Bsb, 0, "野球 ： ホームラン"},
    {RPSportsBaseScene::ESport_Bsb, 1, "野球 ： 打ち分け"},
    {RPSportsBaseScene::ESport_Bsb, 2, "野球 ： 連続バッティング"},
    {RPSportsBaseScene::ESport_Bow, 0, "ボウリング ： スペアゲット"},
    {RPSportsBaseScene::ESport_Bow, 1, "ボウリング ： なぎ倒し"},
    {RPSportsBaseScene::ESport_Bow, 2, "ボウリング ： かべよけ"},
    {RPSportsBaseScene::ESport_Gol, 0, "ゴルフ ： ワンパット"},
    {RPSportsBaseScene::ESport_Gol, 1, "ゴルフ ： ニアピン"},
    {RPSportsBaseScene::ESport_Gol, 2, "ゴルフ ： ターゲット"},
    {RPSportsBaseScene::ESport_Box, 0, "ボクシング ： サンドバック"},
    {RPSportsBaseScene::ESport_Box, 1, "ボクシング ： 球よけ"},
    {RPSportsBaseScene::ESport_Box, 2, "ボクシング ： ミット打ち"},
};

RPSportsTrainingMenuScene* RPSportsTrainingMenuScene::spInstance;

RPSportsTrainingMenuScene::~RPSportsTrainingMenuScene() {}

/**
 * @brief Marks the game after the last played one as open in the save data
 * @details RPSportsResultSequence calls it after a training game. The mark
 * belongs to one game only. RPSportsLytTrainingMenu::UpdateGameOpen reads it
 * later and then remembers that the game can be played. After the third game of
 * a sport it marks that same game.
 *
 * The parameter has no use.
 */
void RPSportsTrainingMenuScene::UnlockNextGame(bool) {
    if (RPSportsStaticMem::instance()->mMode !=
        RPSportsBaseScene::EMode_Training) {
        return;
    }

    RPSysSaveDataMgr* pSaveMgr = RP_GET_INSTANCE(RPSysSaveDataMgr);
    int sport = RPSportsStaticMem::instance()->mSport;
    int game = RPSportsStaticMem::instance()->mGame;
    RPSportsSystemData data = pSaveMgr->getSportsSystemData();

    // Column of the sport in the menu
    switch (sport) {
    case RPSportsBaseScene::ESport_Bsb:
        sport = 1;
        break;
    case RPSportsBaseScene::ESport_Tns:
        sport = 0;
        break;
    case RPSportsBaseScene::ESport_Gol:
        sport = 3;
        break;
    case RPSportsBaseScene::ESport_Box:
        sport = 4;
        break;
    case RPSportsBaseScene::ESport_Bow:
        sport = 2;
        break;
    }

    if (game != GAME_NUM - 1) {
        game++;
    }

    int next = sport * GAME_NUM + game;
    for (int i = 0; i < 15; i++) {
        if (i == next) {
            data.setGameOpen(next, true);
        } else {
            data.setGameOpen(i, false);
        }
    }

    pSaveMgr->setSportsSystemData(data);
}

/**
 * @brief Creates the views, the models and the layouts
 * @details View 0 shows the background model, view 1 the layouts, view 2 the
 * logo model and view 3 the effects of draw scene 2.
 */
void RPSportsTrainingMenuScene::Configure() {
    spInstance = this;
    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();

    RPGrpModelResManager::GetCurrent()->CreateResourceList(256);

    RPGrpModelManager* pModelMgr = RPGrpModelManager::GetCurrent();
    pModelMgr->CreateModelScene(0, 0, 1);
    pModelMgr->CreateModelScene(1, 0, 1);
    pModelMgr->CreateModelScene(2, 0, 1);

    mpScreen = new RPGrpScreen();
    mpScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    pRenderer->CreateView2D(1, mpScreen);

    mpResAccessor = RPSysLytResAccessor::create(NULL);

    mpMenuFrame = new RPSportsLytMenuFrame(0);

    mpBgModel = new RPSportsMenuBgModel(0, 0, 2);
    mpLogoModel = new RPSportsLogoModel(2, 1);
    mpExplain = new RPSportsLytTrainingExplain();
    mpMenu = new RPSportsLytTrainingMenu();

    mpExplain->Create();
    mpMenu->Create();

    new RPGrpCamera();
    RPGrpScreen* pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    RPGrpRenderer::GetCurrent()->CreateView2D(3, pScreen);
    RPGrpRenderer::GetCurrent()->GetView(3)->SetDrawScene(2);

    pRenderer->Configure();
}

/**
 * @brief Loads the layouts and the models
 */
void RPSportsTrainingMenuScene::LoadResource() {
    EGG::Archive* pCommon = RPSysResourceManager::LoadGameCommonArchive();
    EGG::Archive* pLocal = RPSysResourceManager::LoadGameLocalArchive();
    EGG::Archive* pStaticLocal =
        RP_GET_INSTANCE(RPSysResourceManager)->GetStaticLocalArchive();

    mpExplain->Load(pLocal, pStaticLocal);
    mpMenu->Load(pLocal, pStaticLocal, pCommon);

    mpMenu->SetMenuFrame(mpMenuFrame);
    mpExplain->SetMenuFrame(mpMenuFrame);
    mpMenuFrame->Load(pLocal);

    mpBgModel->createData(NULL);
    mpLogoModel->createData(pCommon);

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pLocal, "menuCommon.arc",
                                                 NULL),
        NULL);
    mpBgLayout = RPSysLayout::create(NULL, pAccessor, "menuBg_00.brlyt");
}

/**
 * @brief Gets the current TV mode
 */
EGG::Screen::TVMode RPSportsTrainingMenuScene::GetTVMode() {
    return EGG::Screen::GetTVMode();
}

/**
 * @brief Starts with the game select screen
 */
void RPSportsTrainingMenuScene::Reset() {
    mpMenuFrame->Reset();
    mpMenu->Reset();
    mpExplain->Reset();

    RPSportsStaticMem::instance()->mMode = RPSportsBaseScene::EMode_Training;

    mUnk44 = 0;
    mUnk48 = 0;
    mState = EState_Start;
    mWidth = EGG::Screen::GetSizeXMax(GetTVMode());

    RP_GET_INSTANCE(RPSysCursorDrawMgr)->startDpdCheck();
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->createActiveCursor();

    mpBgModel->initCamera();
    mpLogoModel->initCamera();

    RP_GET_INSTANCE(RPSndAudioMgr)->startStreamOnce("STRM_Training_Select");
}

/**
 * @brief Updates the models, the state and the layouts
 */
void RPSportsTrainingMenuScene::Calculate() {
    mpBgModel->calcView();

    // The logo follows its place in the menu frame
    EGG::Vector2f pos = mpMenuFrame->GetLogoPos();
    mpLogoModel->setScreenPos(pos);
    mpLogoModel->calcView();

    mpBgLayout->calc();

    CalcState();

    mpExplain->Calc();
    mpMenu->Calc();
    mpMenuFrame->Calc();
}

/**
 * @brief Draws the layouts and the cursors into view 1
 */
void RPSportsTrainingMenuScene::UserDraw() {
    if (RPSportsRenderUtility::GetCurrentViewID() == 1 &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
        mpBgLayout->draw();
        mpExplain->Draw();
        mpMenu->Draw();
        mpMenuFrame->Draw();
        mpMenu->DrawCursor();
        mpExplain->DrawCursor();
    }
}

void RPSportsTrainingMenuScene::Exit() {}

/**
 * @brief Sets the game to start
 *
 * @param sport Sport (RPSportsBaseScene::ESport)
 * @param game Training game of the sport
 */
static inline void SetNextGame(s32 sport, s32 game) {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    pStaticMem->mSport = sport;
    pStaticMem->mGame = game;
}

/**
 * @brief Moves the game select screen out to the left and the explanation in
 * from the right
 */
inline void RPSportsTrainingMenuScene::CalcSlideIn() {
    int frame;
    int step = mWidth / SLIDE_FRAME;
    mTimer--;
    int timer = mTimer;
    frame = SLIDE_FRAME - timer;
    nw4r::math::VEC2 menuPos(step * -frame, 0.0f);
    mpMenu->SetPos(menuPos);

    f32 zero = 0.0f;
    // MATCH: not used, but the original converts one more int to float here
    f32 x = frame;
    x = step * SLIDE_FRAME - step * frame;
    nw4r::math::VEC2 pos(x, zero);
    if (timer <= 0) {
        pos.x = zero;
    }
    mpExplain->SetPosition(pos);
}

/**
 * @brief Moves the explanation out to the right and the game select screen
 * back in from the left
 */
inline void RPSportsTrainingMenuScene::CalcSlideOut() {
    int step = mWidth / SLIDE_FRAME;
    mTimer--;
    int timer = mTimer;
    int frame = SLIDE_FRAME - timer;
    nw4r::math::VEC2 explainPos(step * frame, 0.0f);
    mpExplain->SetPosition(explainPos);

    f32 zero = 0.0f;
    // MATCH: not used, but the original converts one more int to float here
    f32 x = frame;
    x = step * (frame - SLIDE_FRAME);
    nw4r::math::VEC2 pos(x, zero);
    if (timer <= 0) {
        pos.x = zero;
    }
    mpMenu->SetPos(pos);
}

/**
 * @brief Updates the current state
 */
void RPSportsTrainingMenuScene::CalcState() {
    switch (mState) {
    // Nothing sets the first two states. RPSportsResultSequence and Reset of
    // the menu do their work
    case EState_WaitOpen: {
        if (mTimer < 0) {
            mState = EState_LoadOpen;
            mTimer = 30;
            UnlockNextGame(false);
        } else {
            mTimer--;
        }
        break;
    }

    case EState_LoadOpen: {
        if (mpMenu->UpdateGameOpen()) {
            mState = EState_Start;
        }
        break;
    }

    case EState_Start: {
        mpMenu->Start();
        mState = EState_Select;
        mTimer = 30;
        break;
    }

    case EState_Back: {
        RP_GET_INSTANCE(RPSysSceneCreator)
            ->changeSceneAfterFade(
                RPSysSceneCreator::ESceneID_RPSportsMainScene, false);
        break;
    }

    case EState_Select: {
        // The first time it waits a moment for the fade of the menu
        if (mTimer < 0) {
            mpMenu->CalcInput();

            if (mpMenu->IsDecided()) {
                mState = EState_SlideIn;
                mTimer = SLIDE_FRAME;
                mpExplain->SetEvent(mpMenu->GetSelect());
            } else if (mpMenu->IsBack()) {
                mState = EState_Back;
            }
        } else {
            mTimer--;
        }
        break;
    }

    case EState_SlideIn: {
        if (mTimer < 0) {
            mState = EState_Explain;
            mpMenu->Hide();
        } else {
            CalcSlideIn();
        }
        break;
    }

    case EState_SlideOut: {
        if (mTimer < 0) {
            mState = EState_Select;
            mpExplain->Hide();
        } else {
            CalcSlideOut();
        }
        break;
    }

    // Until the player starts the game or goes back
    case EState_Explain: {
        mpExplain->UpdateButton();

        if (mpExplain->IsEnd()) {
            mState = EState_ChangeScene;
        } else if (mpExplain->IsBack()) {
            mState = EState_SlideOut;
            mTimer = SLIDE_FRAME;
            mpMenu->Show();
        }
        break;
    }

    case EState_ChangeScene: {
        int select = mpMenu->GetSelect();
        SetNextGame(sGameInfos[select].sport, sGameInfos[select].game);
        RP_GET_INSTANCE(RPSysSceneCreator)
            ->changeSceneAfterFade(
                RPSysSceneCreator::ESceneID_RPSysNunchukCheckScene, false);
        break;
    }
    }
}
