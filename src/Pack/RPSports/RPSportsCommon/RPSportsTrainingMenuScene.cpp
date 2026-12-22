#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpModelManager.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLogoModel.h>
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

// NOTE: The classes below live in units that are not decompiled yet
// (RPSportsLytTrainingExplain, RPSportsLytMenuFrame). Only what this scene
// uses is declared here.

//! Training explanation layout (RPSportsLytTrainingExplain)
class RPSportsLytTrainingExplain {
public:
    virtual void Create();                                         // at 0x8
    virtual void Load(EGG::Archive* pLocal, EGG::Archive* pStatic); // at 0xC
    virtual void Reset();                                          // at 0x10
    virtual void Calc();                                           // at 0x14
    virtual void Draw();                                           // at 0x18

    void SetMenuFrame(RPSportsLytMenuFrame* pFrame) {
        mpMenuFrame = pFrame;
    }

    void DrawCursor() {
        mCursor.Draw();
    }

private:
    u8 _04[0x90 - 0x4];
    RPSportsLytMenuFrame* mpMenuFrame; // at 0x90
    u8 _94[0x98 - 0x94];
    RPUtlLytFrameCursor mCursor; // at 0x98
    u8 _2F0[0x2FC - 0x2F0];
};

//! Menu frame layout (RPSportsLytMenuFrame)
class RPSportsLytMenuFrame {
public:
    virtual void Load(EGG::Archive* pArchive); // at 0x8
    virtual void Reset();                      // at 0xC
    virtual void Calc();                       // at 0x10
    virtual void Draw();                       // at 0x14
};

extern "C" void fn_801FD3C8(RPSportsLytTrainingExplain* pExplain);
extern "C" void fn_801FD6E8(RPSportsLytTrainingExplain* pExplain);
extern "C" bool fn_801FD708(RPSportsLytTrainingExplain* pExplain);
extern "C" bool fn_801FD71C(RPSportsLytTrainingExplain* pExplain);
extern "C" void fn_801FD730(RPSportsLytTrainingExplain* pExplain, int game);
extern "C" void fn_801FD8E0(RPSportsLytTrainingExplain* pExplain,
                            nw4r::math::VEC2 pos);

extern "C" RPSportsLytMenuFrame* fn_801D8654(void* pMem, int);
extern "C" EGG::Vector2f fn_801D7960(RPSportsLytMenuFrame* pFrame);

extern "C" void fn_801AE1B4(RPGrpModelManager* pManager, u8 scene, int, int,
                            int, int);
extern "C" void fn_801AF58C(RPGrpRenderer* pRenderer, int id,
                            RPGrpScreen* pScreen);
extern "C" void fn_801AF454(RPGrpRenderer* pRenderer);

namespace {

//! Number of frames it takes to slide between the two screens
const int SLIDE_FRAME = 16;

//! Number of games per sport
const int GAME_NUM = 3;

/**
 * @brief Sport IDs used by RPSportsStaticMem
 */
enum ESport {
    ESport_Bsb,
    ESport_Tns,
    ESport_Gol,
    ESport_Box,
    ESport_Bow,
};

/**
 * @brief Game started by a menu button
 */
struct GameInfo {
    s32 sport;         // at 0x0
    s32 game;          // at 0x4
    const char* pName; // at 0x8
};

} // namespace

static const GameInfo sGameInfos[] = {
    {ESport_Tns, 0, "テニス ： 連続リターン"},
    {ESport_Tns, 1, "テニス ： ねらい打ち"},
    {ESport_Tns, 2, "テニス ： かべ打ち"},
    {ESport_Bsb, 0, "野球 ： ホームラン"},
    {ESport_Bsb, 1, "野球 ： 打ち分け"},
    {ESport_Bsb, 2, "野球 ： 連続バッティング"},
    {ESport_Bow, 0, "ボウリング ： スペアゲット"},
    {ESport_Bow, 1, "ボウリング ： なぎ倒し"},
    {ESport_Bow, 2, "ボウリング ： かべよけ"},
    {ESport_Gol, 0, "ゴルフ ： ワンパット"},
    {ESport_Gol, 1, "ゴルフ ： ニアピン"},
    {ESport_Gol, 2, "ゴルフ ： ターゲット"},
    {ESport_Box, 0, "ボクシング ： サンドバック"},
    {ESport_Box, 1, "ボクシング ： 球よけ"},
    {ESport_Box, 2, "ボクシング ： ミット打ち"},
};

RPSportsTrainingMenuScene* RPSportsTrainingMenuScene::spInstance;

RPSportsTrainingMenuScene::~RPSportsTrainingMenuScene() {}

/**
 * @brief Opens the game after the one that was just played
 */
void RPSportsTrainingMenuScene::UnlockNextGame(bool) {
    if (RPSportsStaticMem::instance()->mMode != 0) {
        return;
    }

    RPSysSaveDataMgr* pSaveMgr = RP_GET_INSTANCE(RPSysSaveDataMgr);
    int sport = RPSportsStaticMem::instance()->mUnk4;
    int game = RPSportsStaticMem::instance()->mUnkC;
    RPSportsSystemData data = pSaveMgr->getSportsSystemData();

    switch (sport) {
    case ESport_Bsb:
        sport = 1;
        break;
    case ESport_Tns:
        sport = 0;
        break;
    case ESport_Gol:
        sport = 3;
        break;
    case ESport_Box:
        sport = 4;
        break;
    case ESport_Bow:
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

void RPSportsTrainingMenuScene::Configure() {
    spInstance = this;
    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();

    RPGrpModelResManager::GetCurrent()->CreateResourceList(256);

    RPGrpModelManager* pModelMgr = RPGrpModelManager::GetCurrent();
    fn_801AE1B4(pModelMgr, 0, 0, 1, 0, 0);
    fn_801AE1B4(pModelMgr, 1, 0, 1, 0, 0);
    fn_801AE1B4(pModelMgr, 2, 0, 1, 0, 0);

    mpScreen = new RPGrpScreen();
    mpScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    fn_801AF58C(pRenderer, 1, mpScreen);

    mpResAccessor = RPSysLytResAccessor::create(NULL);

    void* pFrame = operator new(0x288);
    if (pFrame != NULL) {
        pFrame = fn_801D8654(pFrame, 0);
    }
    mpMenuFrame = static_cast<RPSportsLytMenuFrame*>(pFrame);

    mpBgModel = new RPSportsMenuBgModel(0, 0, 2);
    mpLogoModel = new RPSportsLogoModel(2, 1);
    mpExplain = new RPSportsLytTrainingExplain();
    mpMenu = new RPSportsLytTrainingMenu();

    mpExplain->Create();
    mpMenu->Create();

    new RPGrpCamera();
    RPGrpScreen* pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    fn_801AF58C(RPGrpRenderer::GetCurrent(), 3, pScreen);
    RPGrpRenderer::GetCurrent()->GetView(3)->SetDrawScene(2);

    fn_801AF454(pRenderer);
}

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

EGG::Screen::TVMode RPSportsTrainingMenuScene::GetTVMode() {
    return EGG::Screen::GetTVMode();
}

void RPSportsTrainingMenuScene::Reset() {
    mpMenuFrame->Reset();
    mpMenu->Reset();
    mpExplain->Reset();

    RPSportsStaticMem::instance()->mMode = 0;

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

void RPSportsTrainingMenuScene::Calculate() {
    mpBgModel->calcView();

    EGG::Vector2f pos = fn_801D7960(mpMenuFrame);
    mpLogoModel->setScreenPos(pos);
    mpLogoModel->calcView();

    mpBgLayout->calc();

    CalcState();

    mpExplain->Calc();
    mpMenu->Calc();
    mpMenuFrame->Calc();
}

void RPSportsTrainingMenuScene::UserDraw() {
    if (RPSportsRenderUtility::GetCurrentViewID() == 1 &&
        RPSportsRenderUtility::GetDrawPass() == 5) {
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
 * @param sport Sport ID
 * @param game Game index
 */
static inline void SetNextGame(s32 sport, s32 game) {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    pStaticMem->mUnk4 = sport;
    pStaticMem->mUnkC = game;
}

// NOTE: The first value of x below is never used. The original's stack slots
// for the int to float conversions show one more conversion in each function
// than the code needs. What it converted is a guess.

/**
 * @brief Slides the game select screen out and the explanation in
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
    f32 x = frame;
    x = step * SLIDE_FRAME - step * frame;
    nw4r::math::VEC2 pos(x, zero);
    if (timer <= 0) {
        pos.x = zero;
    }
    fn_801FD8E0(mpExplain, pos);
}

/**
 * @brief Slides the explanation out and the game select screen back in
 */
inline void RPSportsTrainingMenuScene::CalcSlideOut() {
    int step = mWidth / SLIDE_FRAME;
    mTimer--;
    int timer = mTimer;
    int frame = SLIDE_FRAME - timer;
    nw4r::math::VEC2 explainPos(step * frame, 0.0f);
    fn_801FD8E0(mpExplain, explainPos);

    f32 zero = 0.0f;
    f32 x = frame;
    x = step * (frame - SLIDE_FRAME);
    nw4r::math::VEC2 pos(x, zero);
    if (timer <= 0) {
        pos.x = zero;
    }
    mpMenu->SetPos(pos);
}

/**
 * @brief Moves between the game select screen and the explanation
 */
void RPSportsTrainingMenuScene::CalcState() {
    switch (mState) {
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
        if (mTimer < 0) {
            mpMenu->CalcInput();

            if (mpMenu->IsDecided()) {
                mState = EState_SlideIn;
                mTimer = SLIDE_FRAME;
                fn_801FD730(mpExplain, mpMenu->GetSelect());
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
            fn_801FD6E8(mpExplain);
        } else {
            CalcSlideOut();
        }
        break;
    }

    case EState_Explain: {
        fn_801FD3C8(mpExplain);

        if (fn_801FD71C(mpExplain)) {
            mState = EState_ChangeScene;
        } else if (fn_801FD708(mpExplain)) {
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
