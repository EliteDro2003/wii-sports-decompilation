#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpDrawPathManager.h>
#include <Pack/RPGraphics/RPGrpModelManager.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPGraphics/RPGrpView.h>
#include <Pack/RPKernel/RPSysAvatar.h>
#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysEffectCreator.h>
#include <Pack/RPKernel/RPSysHomeMenuMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPKernel/RPSysSystemWinMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsKokeshiMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLogoModel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytHandSelect.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytMenuFrame.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayAdvice.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsMenuBgModel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPTMenuBgModel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerNumSelectMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerSelectMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsRenderUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsRimoconEntryMgr.h>
#include <Pack/RPSystem/RPPartyPlayerData.h>
#include <Pack/RPSystem/RPSportsPlayerData.h>
#include <Pack/RPSystem/RPSysGameOption.h>
#include <Pack/RPSystem/RPSysPlayerMgr.h>
#include <Pack/RPSystem/RPSysPlayerSelectScene.h>
#include <Pack/RPSystem/RPSysProjectLocal.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSaveDataMgr.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>
#include <Pack/RPSystem/RPSysSceneMgr.h>
#include <Pack/RPSystem/RPSysSystem.h>
#include <Pack/RPUtility/RPUtlLytFrameCursor.h>
#include <Pack/RPUtility/RPUtlLytFrameCursorCircle.h>

#include <RVLFaceLib.h>

#include <egg/core.h>
#include <egg/math.h>

#include <revolution/OS.h>

// MATCH: The call below passes an archive, but the known name of the function
// has no parameters. The function does not use the archive.
extern "C" void
LoadResource__21RPSportsPTMenuBgModelFv(RPSportsPTMenuBgModel* pModel,
                                        EGG::Archive* pArchive);

/**
 * @brief Views of the scene. The renderer draws them in this order
 */
enum {
    VIEW_BG_MODEL, //!< Background model
    VIEW_LAYOUT,   //!< Layouts behind the Miis
    VIEW_MII,      //!< Models of the Miis
    VIEW_LOGO,     //!< Logo model
    VIEW_FRONT,    //!< Layouts in front of the Miis
};

// Scenes of the Party Pack. Its own build numbers them like this. In the Sports
// Pack build the values of RPSysSceneCreator::ESceneID are higher by one,
// because ESceneID_Max comes before them.
static const s32 PARTY_TITLE_SCENE = 25;
static const s32 PARTY_ROOT_SCENE = 26;

//! Seconds until the players are told to take a break
static const u32 ADVICE_INTERVAL = 15 * 60;

//! The window about a lost remote opens after more than this many frames
static const u32 DISCONNECT_WAIT = 30;

//! Time from which ADVICE_INTERVAL counts, in seconds. It is the time of the
//! first confirmation, or of the last advice to take a break. 0 before the
//! first confirmation
static u32 sLastConfirmTime;

/**
 * @brief Tests whether a player is selected for the fitness test
 */
inline bool RPSysPlayerSelectScene::IsPhysical() const {
    if (mPack == RPSysSceneCreator::EPackID_SportsPack &&
        RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID() ==
            RPSysSceneCreator::ESceneID_RPSportsPhysicalMenuScene) {
        return true;
    }

    return false;
}

/**
 * @brief Tests whether the next scene needs the A and B Button check
 * @details These are Tennis, Baseball, Boxing and the menu of the fitness test.
 */
inline bool RPSysPlayerSelectScene::IsABPressScene() const {
    if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
        s32 id = RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID();

        if (id == RPSysSceneCreator::ESceneID_RPTnsScene ||
            id == RPSysSceneCreator::ESceneID_RPBsbScene ||
            id == RPSysSceneCreator::ESceneID_RPBoxScene ||
            id == RPSysSceneCreator::ESceneID_RPSportsPhysicalMenuScene) {
            return true;
        }
    }

    return false;
}

RPSysPlayerSelectScene::~RPSysPlayerSelectScene() {}

/**
 * @brief Creates the views and the objects of the scene
 */
void RPSysPlayerSelectScene::Configure() {
    RPGrpModelResManager::GetCurrent()->CreateResourceList(256);

    RPGrpModelManager* pModelMgr = RPGrpModelManager::GetCurrent();
    pModelMgr->CreateModelScene(0, 0, 1);
    pModelMgr->CreateModelScene(1, 5, 1);
    pModelMgr->GetDrawPathManager(1)
        ->GetDrawPathXluSnap()
        ->GetXluSnap()
        ->setFlag(1);
    pModelMgr->CreateModelScene(2, 0, 1);
    pModelMgr->CreateModelScene(3, 0, 1);

    mState = EState_EntryStart;
    mIsDisconnect = false;
    mIsSaved = false;
    for (int i = 0; i < 4; i++) {
        mCanUseOldData[i] = true;
    }
    mIsOldData = false;
    mIsDisplayed = false;
    mPlayer = 0;
    mPack = RP_GET_INSTANCE(RPSysProjectLocal)->getPack();
    mDisconnectTimer = 0;
    mAdvice = -1;
    mpMessage = NULL;
    mpBgModel = NULL;
    mpLogoModel = NULL;

    if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
        // Background color: main menu, fitness test or training
        u16 color = 0;

        if (RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID() ==
            RPSysSceneCreator::ESceneID_RPSportsPhysicalMenuScene) {
            color = 1;
        } else if (RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID() ==
                   RPSysSceneCreator::ESceneID_RPSportsTrainingMenuScene) {
            color = 2;
        }

        mpBgModel = new RPSportsMenuBgModel(VIEW_BG_MODEL, 0, color);
        mpLogoModel = new RPSportsLogoModel(VIEW_LOGO, 2);
    } else {
        RPSportsPTMenuBgModel::CreateInstance(VIEW_BG_MODEL, 0, false);
    }

    mpBgLayout = NULL;

    mpMenuFrame = new RPSportsLytMenuFrame(mPack);

    mpCursor = new RPUtlLytFrameCursor();
    mpCursorCircle = new RPUtlLytFrameCursorCircle();

    mpEntryMgr = new RPSportsRimoconEntryMgr(mpMenuFrame, mpCursor);
    mpKokeshiMgr = new RPSportsKokeshiMgr(VIEW_MII, 1);

    mpSelectMgr = new RPSportsPlayerSelectMgr(mpMenuFrame, mpCursor,
                                              mpCursorCircle, mpKokeshiMgr);

    RPSportsLytHandSelect::CreateInstance();
    RPSportsLytHandSelect::GetInstance()->Init();
    RPSportsPlayerNumSelectMgr::CreateInstance(mPack);

    RPGrpScreen* pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    RPGrpRenderer::GetCurrent()->CreateView2D(VIEW_LAYOUT, pScreen);

    pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    RPGrpRenderer::GetCurrent()->CreateView2D(VIEW_FRONT, pScreen);
    RPGrpRenderer::GetCurrent()->GetView(VIEW_FRONT)->SetDrawScene(3);

    RPGrpRenderer::GetCurrent()->Configure();
}

/**
 * @brief Loads the messages, models, layouts and effects
 */
void RPSysPlayerSelectScene::LoadResource() {
    EGG::Archive* pLocal = RPSysResourceManager::LoadGameLocalArchive();
    EGG::Archive* pStaticLocal =
        RP_GET_INSTANCE(RPSysResourceManager)->GetStaticLocalArchive();
    EGG::Archive* pCommon = RPSysResourceManager::LoadGameCommonArchive();

    void* pBinary =
        RPSysResourceManager::GetMessageResource("common_message.bmg");
    mpMessage = new RPSysMessage(pBinary);

    if (mpBgModel != NULL) {
        mpBgModel->createData(pCommon);
        mpLogoModel->createData(pCommon);
    } else if (RPSportsPTMenuBgModel::GetInstance() != NULL) {
        LoadResource__21RPSportsPTMenuBgModelFv(
            RPSportsPTMenuBgModel::GetInstance(), pCommon);
    }

    LoadBgLayout(pLocal);

    mpMenuFrame->Load(pLocal);
    mpCursor->Load(pStaticLocal);
    mpCursorCircle->Load(pStaticLocal);
    mpEntryMgr->Load(pLocal, mpMessage);
    mpSelectMgr->Load(pLocal, mpMessage);
    mpKokeshiMgr->LoadResource(pCommon);
    RPSportsLytHandSelect::GetInstance()->Load(pLocal, pStaticLocal);
    RPSportsPlayerNumSelectMgr::GetInstance()->Load();

    void* pEffect = RPSysResourceManager::GetFileFromArchive(
        pCommon, "pack_sequence.breff", NULL);
    void* pTexture = RPSysResourceManager::GetFileFromArchive(
        pCommon, "pack_sequence.breft", NULL);
    getEffectCreator()->setEffectResource(pEffect, pTexture);
}

/**
 * @brief Starts the selection from the beginning
 * @details The fitness test has one player, so it skips the entry of the
 * remotes.
 */
void RPSysPlayerSelectScene::Reset() {
    RPSysCoreController::sceneReset();
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->startDpdCheck();

    mIsDisconnect = false;
    mIsSaved = false;
    for (int i = 0; i < 4; i++) {
        mCanUseOldData[i] = true;
    }
    mIsOldData = false;
    mIsDisplayed = false;
    mPlayer = 0;

    if (IsPhysical()) {
        mState = EState_SingleStart;
    } else {
        mState = EState_EntryStart;
    }

    mNextState = EState_None;
    mDisconnectTimer = 0;
    mAdvice = -1;

    if (mpBgModel != NULL) {
        mpBgModel->initCamera();
        mpLogoModel->initCamera();
    } else if (RPSportsPTMenuBgModel::GetInstance() != NULL) {
        RPSportsPTMenuBgModel::GetInstance()->Reset(
            RPSportsPTMenuBgModel::GAME_NUM);
    }

    mpMenuFrame->Reset();
    mpMenuFrame->OpenBack();

    if (mState == EState_EntryStart) {
        SetFrameText(0x191); // "Select Players"
    } else {
        SetFrameText(0x190); // "Select Mii"
    }

    mpCursor->Reset();
    mpCursorCircle->Reset();
    RPSportsLytHandSelect::GetInstance()->Reset(mpMenuFrame);
    RPSportsPlayerNumSelectMgr::GetInstance()->Reset(mpMenuFrame);

    RPSysCoreController::disableConnection();

    if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
        s32 id = RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID();

        if (id == RPSysSceneCreator::ESceneID_RPSportsTrainingMenuScene) {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startStreamOnce("STRM_Training_Select");
        } else if (id ==
                   RPSysSceneCreator::ESceneID_RPSportsPhysicalMenuScene) {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startStreamOnce("STRM_Measurement_Start");
        } else {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startStreamOnce("STRM_SportsPackSelect");
        }
    } else {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startBgmOnce("RP_COMMON_BGM_PARTY_MENU");
    }

    RP_GET_INSTANCE(RPSysHomeMenuMgr)->disable(true);
}

/**
 * @brief Updates the current step of the selection
 */
void RPSysPlayerSelectScene::Calculate() {
    if (!mIsDisplayed && isSceneDisplay()) {
        mIsDisplayed = true;
        mpMenuFrame->OpenFrame();
    }

    mpMenuFrame->Calc();

    // Background. The logo follows its place in the menu frame
    if (mpBgModel != NULL) {
        mpBgModel->calcView();
        EGG::Vector2f pos = mpMenuFrame->GetLogoPos();
        mpLogoModel->setScreenPos(pos);
        mpLogoModel->calcView();
    } else if (RPSportsPTMenuBgModel::GetInstance() != NULL) {
        RPSportsPTMenuBgModel::GetInstance()->Update();
    }

    // Current step. The selection stops when a remote is lost
    if (RPSysCoreController::isDisconnectOccurred()) {
        CalcDisconnect();
    } else if (mState == EState_EntryStart) {
        RP_GET_INSTANCE(RPSysCursorDrawMgr)->createActiveCursor();
        mpEntryMgr->Reset();
        RP_GET_INSTANCE(RPSysPlayerMgr)->reset();
        mState = EState_Entry;
    } else if (mState == EState_Entry) {
        CalcEntry();
    } else if (mState == EState_SingleStart) {
        // One player with one remote
        mpEntryMgr->Reset();
        RP_GET_INSTANCE(RPSysPlayerMgr)->reset();
        RP_GET_INSTANCE(RPSysPlayerMgr)->setPlayerNum(1);
        RP_GET_INSTANCE(RPSysPlayerMgr)->setRemoteNum(1);
        mPlayer = 0;

        mIsOldData = RestoreOldData();
        if (mIsOldData) {
            mState = EState_OldData;
        } else {
            mState = EState_MiiStart;
        }

        SetFrameText(0x190); // "Select Mii"

        bool isErased = mpKokeshiMgr->IsErased();
        mpKokeshiMgr->ClearErased();
        if (isErased) {
            SetState(mState, EWindow_Erased);
        }
    } else if (mState == EState_MiiStart || mState == EState_MiiNext ||
               mState == EState_MiiBack) {
        StartMiiSelect();
    } else if (mState == EState_Mii) {
        CalcMiiSelect();
    } else if (mState == EState_OldData) {
        CalcOldData();
    } else if (mState == EState_HandStart || mState == EState_HandBack) {
        StartHandSelect();
    } else if (mState == EState_Hand) {
        CalcHandSelect();
    } else if (mState == EState_ConfirmStart) {
        StartConfirm();
    } else if (mState == EState_Confirm) {
        CalcConfirm();
    } else if (mState == EState_ChangeScene) {
        CalcChangeScene();
    } else if (mState == EState_BackScene) {
        // Go back to the main menu, or to the title of the Party Pack
        if (isSceneChangeEnable()) {
            if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
                s32 id = RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID();

                if (id == RPSysSceneCreator::
                              ESceneID_RPSportsTrainingMenuScene ||
                    id == RPSysSceneCreator::
                              ESceneID_RPSportsPhysicalMenuScene) {
                    RP_GET_INSTANCE(RPSndAudioMgr)->stopStream(30);
                }

                RP_GET_INSTANCE(RPSysSceneCreator)
                    ->changeSceneAfterFade(
                        RPSysSceneCreator::ESceneID_RPSportsMainScene);
            } else {
                RP_GET_INSTANCE(RPSndAudioMgr)->stopBgm(35);
                RP_GET_INSTANCE(RPSysSceneCreator)
                    ->changeSceneAfterFade(PARTY_TITLE_SCENE);
            }
        }
    } else if (mState == EState_Restart) {
        mPlayer = 0;
        mState = EState_MiiStart;
        StartChangeSe(mPlayer, true, false);
    } else if (mState == EState_Window) {
        // Go on when the player closes the window
        if (RP_GET_INSTANCE(RPSysSystemWinMgr)->getResult() ==
            RPSysSystemWinMgr::RESULT_CONTINUE) {
            if (mNextState == EState_ConfirmStart) {
                StartChangeSe(mPlayer, true, true);
            }

            mState = mNextState;
        }

        mpKokeshiMgr->Calc();
    }

    if (mpBgLayout != NULL) {
        mpBgLayout->calc();
    }

    mpCursor->Calc();
    mpCursorCircle->Calc();
}

/**
 * @brief Draws the layouts and cursors into their views
 */
void RPSysPlayerSelectScene::UserDraw() {
    if (RPSportsRenderUtility::GetCurrentViewID() == VIEW_LAYOUT) {
        if (RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
            if (mpBgLayout != NULL) {
                mpBgLayout->draw();
            }

            mpEntryMgr->Draw();
            mpSelectMgr->Draw();
            if (mState == EState_Hand) {
                RPSportsLytHandSelect::GetInstance()->Draw();
            }
            RPSportsPlayerNumSelectMgr::GetInstance()->Draw();

            mpMenuFrame->Draw();

            mpEntryMgr->DrawCursor();
            if (mState == EState_Hand) {
                RPSportsLytHandSelect::GetInstance()->DrawCursor();
            }
            RPSportsPlayerNumSelectMgr::GetInstance()->DrawCursor();
        }
    } else if (RPSportsRenderUtility::GetCurrentViewID() == VIEW_FRONT) {
        if (RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
            mpSelectMgr->DrawFront();
            RPSportsPlayerNumSelectMgr::GetInstance()->DrawFront();
        }
    }
}

/**
 * @brief Destroys the singletons that the scene created
 */
void RPSysPlayerSelectScene::Exit() {
    RPSportsLytHandSelect::GetInstance()->Exit();
    RPSportsLytHandSelect::DestroyInstance();
    RPSportsPlayerNumSelectMgr::DestroyInstance();

    if (RPSportsPTMenuBgModel::GetInstance() != NULL) {
        RPSportsPTMenuBgModel::DestroyInstance();
    }

    RPSysCoreController::disableConnection();
}

/**
 * @brief Updates the entry of the remotes
 * @details After it the players of the last game are restored if possible,
 * otherwise the first player selects a Mii.
 */
void RPSysPlayerSelectScene::CalcEntry() {
    mpEntryMgr->Calc(isSceneDisplay());

    if (mpEntryMgr->GetState() == RPSportsRimoconEntryMgr::EState_End) {
        RP_GET_INSTANCE(RPSysPlayerMgr)
            ->setPlayerNum(mpEntryMgr->GetPlayerNum());
        RP_GET_INSTANCE(RPSysPlayerMgr)
            ->setRemoteNum(mpEntryMgr->GetRemoteNum());
        mPlayer = 0;

        mIsOldData = RestoreOldData();
        if (mIsOldData) {
            mState = EState_OldData;
        } else {
            mState = EState_MiiStart;
        }

        bool isErased = mpKokeshiMgr->IsErased();
        mpKokeshiMgr->ClearErased();
        if (isErased) {
            SetState(mState, EWindow_Erased);
        }

        if (mState == EState_MiiStart) {
            StartChangeSe(mPlayer, true, false);
        }
    } else if (mpEntryMgr->GetState() ==
               RPSportsRimoconEntryMgr::EState_BackEnd) {
        mState = EState_BackScene;
    }
}

/**
 * @brief Sets up the Mii selection of the current, next or previous player
 */
void RPSysPlayerSelectScene::StartMiiSelect() {
    if (mState == EState_MiiStart) {
        ;
    } else if (mState == EState_MiiNext) {
        RP_GET_INSTANCE(RPSysCursorDrawMgr)
            ->fadePlayerCursor(
                static_cast<RPSysCursorDrawMgr::EPlayer>(mPlayer));
        mPlayer++;
        StartChangeSe(mPlayer, false, false);
    } else if (mState == EState_MiiBack) {
        RP_GET_INSTANCE(RPSysCursorDrawMgr)
            ->fadePlayerCursor(
                static_cast<RPSysCursorDrawMgr::EPlayer>(mPlayer));
        mPlayer--;
        StartChangeSe(mPlayer, false, false);
    }

    RP_GET_INSTANCE(RPSysCursorDrawMgr)
        ->createPlayerCursor(static_cast<RPSysCursorDrawMgr::EPlayer>(mPlayer));

    mpKokeshiMgr->Reset();
    mpKokeshiMgr->SetLayout(RPSportsKokeshiMgr::ELayout_Icon, 1);
    mpSelectMgr->Reset(mPlayer);
    mState = EState_Mii;
}

/**
 * @brief Updates the Mii selection
 * @details After it the Sports Pack asks for the hands of the player. The other
 * packs go on to the next player or to the confirmation.
 */
void RPSysPlayerSelectScene::CalcMiiSelect() {
    mpSelectMgr->Calc(isSceneDisplay());
    mpKokeshiMgr->Calc();

    s32 state = mpSelectMgr->GetState();
    if (state == RPSportsPlayerSelectMgr::EState_DecideEnd) {
        RPSportsPlayerSelectMgr::Selection selection =
            mpSelectMgr->GetSelection();
        mpKokeshiMgr->SetEntry(selection.group, selection.index, mPlayer);

        RPSportsKokeshiMgr::Entry entry = *mpKokeshiMgr->GetEntry(mPlayer);
        RFLCreateID createID = entry.pHead->GetAdditionalInfo().createID;
        RP_GET_INSTANCE(RPSysPlayerMgr)
            ->setAvatar(entry.dataSource, entry.dbIndex, createID, mPlayer);
        RP_GET_INSTANCE(RPSysPlayerMgr)->loadData(mPlayer);

        if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
            mState = EState_HandStart;
        } else if (mPlayer + 1 >= mpEntryMgr->GetPlayerNum()) {
            SetState(EState_ConfirmStart, EWindow_NewPlayer);
        } else {
            SetState(EState_MiiNext, EWindow_NewPlayer);
        }
    } else if (state == RPSportsPlayerSelectMgr::EState_BackEnd) {
        if (mPlayer == 0) {
            if (IsPhysical()) {
                mState = EState_BackScene;
            } else {
                mState = EState_EntryStart;
            }
        } else if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
            mState = EState_HandBack;
        } else {
            mState = EState_MiiBack;
        }
    }
}

/**
 * @brief Waits for the Miis of the last game, then opens the confirmation
 */
void RPSysPlayerSelectScene::CalcOldData() {
    bool isLoaded = true;

    for (int i = 0; i < RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayerNum(); i++) {
        if (RP_GET_INSTANCE(RPSysPlayerMgr)->isCtrlOldData(i)) {
            s32 channel = RP_GET_INSTANCE(RPSysPlayerMgr)->getChannel(i);

            if (!mpKokeshiMgr->IsFinish(
                    RP_GET_CORE_CTRL(channel)->getChannelID())) {
                isLoaded = false;
            }
        }
    }

    if (isLoaded) {
        for (int i = 0; i < RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayerNum();
             i++) {
            s8 dataSource;
            u16 index;
            RP_GET_INSTANCE(RPSysPlayerMgr)->getOldData(&dataSource, &index, i);
            mpKokeshiMgr->SetEntry(dataSource, index, i);

            RPSportsKokeshiMgr::Entry entry = *mpKokeshiMgr->GetEntry(i);
            RFLCreateID createID = entry.pHead->GetAdditionalInfo().createID;
            RP_GET_INSTANCE(RPSysPlayerMgr)
                ->setAvatar(entry.dataSource, entry.dbIndex, createID, i);
            RP_GET_INSTANCE(RPSysPlayerMgr)->loadData(i);
        }

        mPlayer = RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayerNum() - 1;
        mState = EState_ConfirmStart;
    }
}

/**
 * @brief Sets up the hand selection of the current or previous player
 */
void RPSysPlayerSelectScene::StartHandSelect() {
    if (mState == EState_HandStart) {
        ;
    } else if (mState == EState_HandBack) {
        RP_GET_INSTANCE(RPSysCursorDrawMgr)
            ->fadePlayerCursor(
                static_cast<RPSysCursorDrawMgr::EPlayer>(mPlayer));
        mPlayer--;
        StartChangeSe(mPlayer, false, false);
    }

    RP_GET_INSTANCE(RPSysCursorDrawMgr)
        ->createPlayerCursor(static_cast<RPSysCursorDrawMgr::EPlayer>(mPlayer));

    RPSportsPlayerData* pData = RP_GET_INSTANCE(RPSysPlayerMgr)
                                    ->getPlayer(mPlayer)
                                    ->getSportsPlayerData();
    RPSportsLytHandSelect* pLyt = RPSportsLytHandSelect::GetInstance();
    pLyt->SetHand(RPSportsLytHandSelect::ERow_Tennis,
                  pData->getHandPrimary(RPSportsPlayerData::ESport_Tns));
    pLyt->SetHand(RPSportsLytHandSelect::ERow_BaseThrow,
                  pData->getHandPrimary(RPSportsPlayerData::ESport_Bsb));
    pLyt->SetHand(RPSportsLytHandSelect::ERow_BaseHit,
                  pData->getHandSecondary(RPSportsPlayerData::ESport_Bsb));
    pLyt->SetHand(RPSportsLytHandSelect::ERow_Bowling,
                  pData->getHandPrimary(RPSportsPlayerData::ESport_Bow));
    pLyt->SetHand(RPSportsLytHandSelect::ERow_Golf,
                  pData->getHandPrimary(RPSportsPlayerData::ESport_Gol));
    pLyt->SetHand(RPSportsLytHandSelect::ERow_Boxing,
                  pData->getHandPrimary(RPSportsPlayerData::ESport_Box));

    s32 player = mPlayer;
    pLyt->SetPlayer(RP_GET_INSTANCE(RPSysPlayerMgr)->getChannel(player),
                    player);

    // MATCH: The game has four branches that all store ESport_All. The first
    // store of a branch keeps it, but the compiler removes the store itself. So
    // the values of the first stores are guesses.
    s32 id = RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID();
    if (id == RPSysSceneCreator::ESceneID_RPTnsScene) {
        pLyt->SetSport(RPSportsLytHandSelect::ESport_Tennis);
        pLyt->SetSport(RPSportsLytHandSelect::ESport_All);
    } else if (id == RPSysSceneCreator::ESceneID_RPBsbScene) {
        pLyt->SetSport(RPSportsLytHandSelect::ESport_Baseball);
        pLyt->SetSport(RPSportsLytHandSelect::ESport_All);
    } else if (id == RPSysSceneCreator::ESceneID_RPBowScene) {
        pLyt->SetSport(RPSportsLytHandSelect::ESport_Bowling);
        pLyt->SetSport(RPSportsLytHandSelect::ESport_All);
    } else {
        pLyt->SetSport(RPSportsLytHandSelect::ESport_All);
    }
    pLyt->Start();

    mpKokeshiMgr->Reset();
    mpKokeshiMgr->SetLayout(RPSportsKokeshiMgr::ELayout_Hand, 1);
    mpKokeshiMgr->SetVisible(true);
    mpKokeshiMgr->Show(mpMenuFrame->GetModelPane(), NULL,
                mpKokeshiMgr->GetEntry(mPlayer)->group,
                mpKokeshiMgr->GetEntry(mPlayer)->index);

    mpMenuFrame->SetPlayer(mPlayer);
    mpMenuFrame->SetPlayerName(mpMessage, 0x1C7, 0,
                               mpKokeshiMgr->GetEntry(mPlayer)
                                   ->pHead->GetAdditionalInfo()
                                   .name);
    mState = EState_Hand;
}

/**
 * @brief Updates the hand selection, and stores the hands at its end
 */
void RPSysPlayerSelectScene::CalcHandSelect() {
    RPSportsLytHandSelect* pLyt = RPSportsLytHandSelect::GetInstance();
    pLyt->Calc();

    mpMenuFrame->SetPlayer(mPlayer);
    mpKokeshiMgr->Calc();

    if (pLyt->IsEnd()) {
        RPSportsPlayerData* pData = RP_GET_INSTANCE(RPSysPlayerMgr)
                                        ->getPlayer(mPlayer)
                                        ->getSportsPlayerData();

        pData->setHandPrimary(
            static_cast<RPSportsPlayerData::EHand>(
                pLyt->GetHand(RPSportsLytHandSelect::ERow_Tennis)),
            RPSportsPlayerData::ESport_Tns);
        pData->setHandPrimary(
            static_cast<RPSportsPlayerData::EHand>(
                pLyt->GetHand(RPSportsLytHandSelect::ERow_BaseThrow)),
            RPSportsPlayerData::ESport_Bsb);
        pData->setHandSecondary(
            static_cast<RPSportsPlayerData::EHand>(
                pLyt->GetHand(RPSportsLytHandSelect::ERow_BaseHit)),
            RPSportsPlayerData::ESport_Bsb);
        pData->setHandPrimary(
            static_cast<RPSportsPlayerData::EHand>(
                pLyt->GetHand(RPSportsLytHandSelect::ERow_Bowling)),
            RPSportsPlayerData::ESport_Bow);
        pData->setHandPrimary(
            static_cast<RPSportsPlayerData::EHand>(
                pLyt->GetHand(RPSportsLytHandSelect::ERow_Golf)),
            RPSportsPlayerData::ESport_Gol);
        pData->setHandPrimary(
            static_cast<RPSportsPlayerData::EHand>(
                pLyt->GetHand(RPSportsLytHandSelect::ERow_Boxing)),
            RPSportsPlayerData::ESport_Box);

        if (mPlayer + 1 >= mpEntryMgr->GetPlayerNum()) {
            SetState(EState_ConfirmStart, EWindow_NewPlayer);
        } else {
            SetState(EState_MiiNext, EWindow_NewPlayer);
        }
    } else if (pLyt->IsBack()) {
        mState = EState_MiiStart;
    }
}

/**
 * @brief Sets up the final confirmation
 * @details Only the Sports Pack gives advice. The players are told to take a
 * break when ADVICE_INTERVAL is over, but never before the fitness test.
 * Otherwise the advice is to use the remote jacket and to keep enough room.
 */
inline void RPSysPlayerSelectScene::StartConfirm() {
    mIsSaved = false;
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->createActiveCursor();

    RPSportsPlayerNumSelectMgr::Arg arg;

    arg.num = RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayerNum();
    for (int i = 0; i < arg.num; i++) {
        arg.pAvatars[i] = mpKokeshiMgr->GetEntry(i)->pHead;
        arg.controllers[i] = RP_GET_INSTANCE(RPSysPlayerMgr)->getChannel(i);
    }

    if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
        if (sLastConfirmTime == 0) {
            mAdvice = RPSportsLytPlayAdvice::EAdvice_Range;
        } else if (RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID() ==
                   RPSysSceneCreator::ESceneID_RPSportsPhysicalMenuScene) {
            mAdvice = RPSportsLytPlayAdvice::EAdvice_Range;
        } else if (static_cast<u32>(OS_TICKS_TO_SEC(OSGetTime())) -
                       sLastConfirmTime <
                   ADVICE_INTERVAL) {
            mAdvice = RPSportsLytPlayAdvice::EAdvice_Range;
        } else {
            mAdvice = RPSportsLytPlayAdvice::EAdvice_Break;
        }
    } else {
        mAdvice = -1;
    }

    arg.advice = mAdvice;
    arg.isABPress = IsABPressScene();

    RPSportsPlayerNumSelectMgr::GetInstance()->Start(arg);

    mpKokeshiMgr->Reset();
    mpKokeshiMgr->SetLayout(RPSportsKokeshiMgr::ELayout_Confirm,
                            RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayerNum());
    mpKokeshiMgr->SetVisible(true);

    for (int i = 0; i < RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayerNum();
         i++) {
        mpKokeshiMgr->Show(
            RPSportsPlayerNumSelectMgr::GetInstance()->Get3DPane(i), NULL,
            mpKokeshiMgr->GetEntry(i)->group,
            mpKokeshiMgr->GetEntry(i)->index);
    }

    mpMenuFrame->HidePlayer();
    mState = EState_Confirm;
}

/**
 * @brief Updates the final confirmation
 * @details "OK" saves the players and starts the game. "Change" starts over
 * with the first player. The back button goes back one step. If the players of
 * the last game were restored, that is the entry of the remotes, or the main
 * menu for the fitness test.
 */
void RPSysPlayerSelectScene::CalcConfirm() {
    RPSportsPlayerNumSelectMgr* pMgr =
        RPSportsPlayerNumSelectMgr::GetInstance();
    pMgr->Calc();

    if (RPSportsPlayerNumSelectMgr::GetInstance()->IsDecide() &&
        pMgr->GetResult() != RPSportsPlayerNumSelectMgr::EResult_Decide) {
        mpKokeshiMgr->SetVisible(false);
    }

    mpMenuFrame->HidePlayer();
    mpKokeshiMgr->Calc();

    if (!mIsSaved &&
        pMgr->GetResult() == RPSportsPlayerNumSelectMgr::EResult_Decide) {
        mIsSaved = true;
        RP_GET_INSTANCE(RPSysPlayerMgr)->saveAllData();
        RP_GET_INSTANCE(RPSysPlayerMgr)->calcOldData();
        RP_GET_INSTANCE(RPSysPlayerMgr)->saveOldData();
        RP_GET_INSTANCE(RPSysSaveDataMgr)->saveAsync();
    } else if (RPSportsPlayerNumSelectMgr::GetInstance()->IsEnd() &&
               RP_GET_INSTANCE(RPSysSaveDataMgr)->isAsyncFinish()) {
        s32 result = RPSportsPlayerNumSelectMgr::GetInstance()->GetResult();

        if (mIsSaved && result == RPSportsPlayerNumSelectMgr::EResult_Decide) {
            if (sLastConfirmTime == 0 ||
                mAdvice == RPSportsLytPlayAdvice::EAdvice_Break) {
                sLastConfirmTime = OS_TICKS_TO_SEC(OSGetTime());
            }

            mState = EState_ChangeScene;
        } else if (result == RPSportsPlayerNumSelectMgr::EResult_Cancel) {
            mIsOldData = false;
            mState = EState_Restart;
        } else if (mIsOldData) {
            if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
                if (RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID() ==
                    RPSysSceneCreator::ESceneID_RPSportsPhysicalMenuScene) {
                    mState = EState_BackScene;
                } else {
                    mState = EState_EntryStart;
                }
            } else {
                mState = EState_EntryStart;
            }
        } else {
            if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
                mState = EState_HandStart;
            } else {
                mState = EState_MiiStart;
            }

            StartChangeSe(mPlayer, true, false);
        }
    }
}

/**
 * @brief Changes to the selected game or menu
 * @details The sports come after the scene with the Nunchuk check.
 */
void RPSysPlayerSelectScene::CalcChangeScene() {
    mpKokeshiMgr->Calc();

    if (isSceneChangeEnable()) {
        if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
            s32 id = RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID();

            if (id == RPSysSceneCreator::ESceneID_RPSportsTrainingMenuScene) {
                RP_GET_INSTANCE(RPSysSceneCreator)
                    ->changeSceneAfterFade(id);
            } else if (id ==
                       RPSysSceneCreator::ESceneID_RPSportsPhysicalMenuScene) {
                RP_GET_INSTANCE(RPSysSceneCreator)
                    ->changeSceneAfterFade(id);
            } else if (id == PARTY_ROOT_SCENE) {
                RP_GET_INSTANCE(RPSysSceneCreator)
                    ->changeSceneAfterFade(PARTY_ROOT_SCENE);
            } else {
                RP_GET_INSTANCE(RPSysSceneCreator)
                    ->changeSceneAfterFade(
                        RPSysSceneCreator::ESceneID_RPSysNunchukCheckScene);
            }
        } else {
            RP_GET_INSTANCE(RPSysSceneCreator)
                ->changeSceneAfterFade(PARTY_ROOT_SCENE);
        }
    }
}

/**
 * @brief Changes the state, after a system window if one is needed
 * @details EWindow_Erased always opens a window. EWindow_NewPlayer registers
 * the current player, and opens a window only for a new player with a Mii of
 * the console. The debut time is set each time, also for a known player.
 *
 * @param state Next state
 * @param window Kind of window
 */
void RPSysPlayerSelectScene::SetState(s32 state, s32 window) {
    RPSysSystemWinMgr* pWinMgr = RP_GET_INSTANCE(RPSysSystemWinMgr);

    if (window == EWindow_Erased) {
        if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
            pWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT,
                                     0x122, NULL, 0);
        } else {
            pWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT,
                                     0x123, NULL, 0);
        }

        pWinMgr->setCursors();
        mNextState = state;
        mState = EState_Window;
    } else if (window == EWindow_NewPlayer) {
        bool isRegistered = false;

        const RPSysPlayer* pPlayer =
            RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayer(mPlayer);
        RPSportsPlayerData* pSportsData = pPlayer->getSportsPlayerData();
        RPPartyPlayerData* pPartyData = pPlayer->getPartyPlayerData();

        RPSportsKokeshiMgr::Entry entry = *mpKokeshiMgr->GetEntry(mPlayer);
        RFLCreateID createID = entry.pHead->GetAdditionalInfo().createID;

        if (pSportsData != NULL) {
            isRegistered = pSportsData->isRegistered();
            pSportsData->setRegistered(true);
            pSportsData->setDebutTime(
                RP_GET_INSTANCE(RPSysSystem)->getCalendarTime32());
            pSportsData->setCreateID(&createID);
        } else if (pPartyData != NULL) {
            isRegistered = pPartyData->isRegistered();
            pPartyData->setRegistered(true);
            pPartyData->setDebutTime(
                RP_GET_INSTANCE(RPSysSystem)->getCalendarTime32());
            pPartyData->setCreateID(&createID);
        }

        if (!isRegistered &&
            entry.group == RPSportsKokeshiMgr::EGroup_Official) {
            if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
                pWinMgr->setSystemWindow(
                    RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT, 0x118, NULL, 1,
                    entry.pHead->GetAdditionalInfo().name);
            } else {
                pWinMgr->setSystemWindow(
                    RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT, 0x119, NULL, 1,
                    entry.pHead->GetAdditionalInfo().name);
            }

            pWinMgr->setPlayerSeparate(
                static_cast<RPSysCursorDrawMgr::EPlayer>(mPlayer));
            mNextState = state;
            mState = EState_Window;
        } else {
            if (state == EState_ConfirmStart) {
                StartChangeSe(mPlayer, true, true);
            }

            mState = state;
        }
    }
}

/**
 * @brief Opens a window about a lost remote, and restarts the scene after it
 */
void RPSysPlayerSelectScene::CalcDisconnect() {
    if (!RP_GET_INSTANCE(RPSysSceneMgr)->isShutDownReserved() &&
        mDisconnectTimer > DISCONNECT_WAIT) {
        RPSysSystemWinMgr* pWinMgr = RP_GET_INSTANCE(RPSysSystemWinMgr);

        if (!mIsDisconnect) {
            pWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT,
                                     0x10F, NULL, 0);
            pWinMgr->setCursors();

            if ((mState >= EState_MiiStart && mState <= EState_OldData) ||
                (mState == EState_Window && mNextState >= EState_MiiStart &&
                 mNextState <= EState_ConfirmStart)) {
                StartChangeSe(mPlayer, true, true);
            }
        } else if (pWinMgr->getResult() == RPSysSystemWinMgr::RESULT_CONTINUE) {
            RP_GET_INSTANCE(RPSysSceneCreator)->changeSceneAfterFade(-1, true);
        }

        mIsDisconnect = RPSysCoreController::isDisconnectOccurred();
    }

    mpKokeshiMgr->Calc();
    mDisconnectTimer++;
}

/**
 * @brief Tries to use the players of the last game
 * @details This succeeds only once for each number of players, so that the
 * players can go back and select other Miis.
 *
 * @return Whether the players can be used
 */
bool RPSysPlayerSelectScene::RestoreOldData() {
    bool success = false;
    s32 num = RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayerNum();
    s32 index = num - 1;

    if (mCanUseOldData[index]) {
        RP_GET_INSTANCE(RPSysPlayerMgr)->loadOldData();
        success = RP_GET_INSTANCE(RPSysPlayerMgr)->isValidOldData();

        if (success) {
            for (int i = 0; i < num; i++) {
                if (RP_GET_INSTANCE(RPSysPlayerMgr)->isCtrlOldData(i)) {
                    s32 channel =
                        RP_GET_INSTANCE(RPSysPlayerMgr)->getChannel(i);

                    if (RP_GET_CORE_CTRL(channel)->isCoreBaseDevice()) {
                        mpKokeshiMgr->RequestCreate(
                            RP_GET_CORE_CTRL(channel)->getChannelID());
                    } else {
                        success = false;
                    }
                }
            }
        }
    }

    if (success) {
        mCanUseOldData[index] = false;
    }

    return success;
}

/**
 * @brief Loads the background layout of the Sports Pack
 *
 * @param pArchive Local archive
 */
void RPSysPlayerSelectScene::LoadBgLayout(EGG::Archive* pArchive) {
    if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
        RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
        pAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
                                    pArchive, "menuCommon.arc", NULL),
                                NULL);
        mpBgLayout = RPSysLayout::create(NULL, pAccessor, "menuBg_00.brlyt");
    }
}

/**
 * @brief Sets the text of the menu frame
 * @details The Sports Pack shows the name of the next sport or menu instead.
 *
 * @param id Message ID, for packs other than the Sports Pack
 */
void RPSysPlayerSelectScene::SetFrameText(u32 id) {
    if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
        s32 scene = RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID();

        if (scene == RPSysSceneCreator::ESceneID_RPTnsScene) {
            mpMenuFrame->SetCaption(0x192, mpMessage, 0x192, 0, 0);
        } else if (scene == RPSysSceneCreator::ESceneID_RPBsbScene) {
            mpMenuFrame->SetCaption(0x193, mpMessage, 0x193, 0, 0);
        } else if (scene == RPSysSceneCreator::ESceneID_RPBowScene) {
            mpMenuFrame->SetCaption(0x194, mpMessage, 0x194, 0, 0);
        } else if (scene ==
                   RPSysSceneCreator::ESceneID_RPGolCourseSelectScene) {
            mpMenuFrame->SetCaption(0x195, mpMessage, 0x195, 0, 0);
        } else if (scene == RPSysSceneCreator::ESceneID_RPBoxScene) {
            mpMenuFrame->SetCaption(0x196, mpMessage, 0x196, 0, 0);
        } else if (scene ==
                   RPSysSceneCreator::ESceneID_RPSportsTrainingMenuScene) {
            mpMenuFrame->SetCaption(0x197, mpMessage, 0x197, 0, 0);
        } else if (scene ==
                   RPSysSceneCreator::ESceneID_RPSportsPhysicalMenuScene) {
            mpMenuFrame->SetCaption(0x198, mpMessage, 0x198, 0, 0);
        }
    } else {
        mpMenuFrame->SetCaption(id, mpMessage, id, 0, 0);
    }
}

/**
 * @brief Tells with a sound and rumble that another remote has control now
 * @details Does nothing if there is only one remote.
 *
 * @param player Player index
 * @param checkChannel Whether to do nothing if the player has the active remote
 * @param toActive Whether to use the active remote instead of the player's
 */
void RPSysPlayerSelectScene::StartChangeSe(s32 player, bool checkChannel,
                                           bool toActive) {
    s32 remoteNum = RP_GET_INSTANCE(RPSysPlayerMgr)->getRemoteNum();
    s32 channel = RP_GET_INSTANCE(RPSysPlayerMgr)->getChannel(player);
    s32 active = RPSysCoreController::getActiveController()->getPlayerNo();

    if (remoteNum > 1 && (!checkChannel || channel != active)) {
        if (toActive) {
            channel = active;
        }

        switch (channel) {
        case 0: {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSeWithRemote("RP_COMMON_SE_CON_Change_01", 1 << 0);
            break;
        }
        case 1: {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSeWithRemote("RP_COMMON_SE_CON_Change_01", 1 << 1);
            break;
        }
        case 2: {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSeWithRemote("RP_COMMON_SE_CON_Change_01", 1 << 2);
            break;
        }
        case 3: {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSeWithRemote("RP_COMMON_SE_CON_Change_01", 1 << 3);
            break;
        }
        }

        RP_GET_CORE_CTRL(channel)->rumble(
            RPSysCoreController::cRumblePattern_Change);
    }
}
