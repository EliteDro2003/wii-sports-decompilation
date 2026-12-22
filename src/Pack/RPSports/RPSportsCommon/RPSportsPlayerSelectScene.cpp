#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpDrawPathManager.h>
#include <Pack/RPGraphics/RPGrpModelManager.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPGraphics/RPGrpView.h>
#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysEffectCreator.h>
#include <Pack/RPKernel/RPSysHomeMenuMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPKernel/RPSysSystemWinMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLogoModel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsMenuBgModel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPTMenuBgModel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerSelectMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsRenderUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStateMachine.h>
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

// NOTE: The classes below live in units that are not decompiled yet. Only what
// this scene uses is declared here, and the names are guesses.

//! Menu frame layout (RPSportsLytMenuFrame)
class RPSportsLytMenuFrame {
public:
    virtual void LoadResource(EGG::Archive* pArchive); // at 0x8
    virtual void Reset();                              // at 0xC
    virtual void Calc();                               // at 0x10
    virtual void Draw();                               // at 0x14
};

//! Mii manager (RPSportsKokeshiMgr)
class RPSportsKokeshiMgr {
public:
    struct Mii {
        u8 unk0[0x68];
        RFLAdditionalInfo info; // at 0x68
    };

    struct Entry {
        Mii* pMii;     // at 0x0
        s32 group;     // at 0x4
        u16 index;     // at 0x8
        s8 dataSource; // at 0xA
        u16 dataIndex; // at 0xC
    };
};

//! Remote entry logic (RPSportsRimoconEntryMgr)
class RPSportsRimoconEntryMgr {
public:
    enum EState {
        EState_End = 11,
        EState_Back = 13,
    };

public:
    s32 unk0;
    s32 mState;     // at 0x4
    s32 unk8;       // at 0x8
    s32 mRemoteNum; // at 0xC
    s32 mPlayer;    // at 0x10
};

//! Dominant hand selection (RPSportsLytHandSelect)
class RPSportsLytHandSelect {
public:
    virtual ~RPSportsLytHandSelect();                 // at 0x8
    virtual void Init();                              // at 0xC
    virtual void Reset(RPSportsLytMenuFrame* pFrame); // at 0x10
    virtual void Calc();                              // at 0x14
    virtual void Draw();                              // at 0x18
    virtual void Exit();                              // at 0x1C

public:
    u8 unk4[0x5F0 - 0x4];
    s32 unk5F0; // at 0x5F0
};

//! Final confirmation (RPSportsPlayerNumSelectMgr)
class RPSportsPlayerNumSelectMgr {
public:
    enum EState {
        EState_Decide = 7,
        EState_End = 8,
    };

    enum EResult {
        EResult_Start,   //!< Start the game
        EResult_Restart, //!< Select the Miis again
        EResult_Back     //!< Go back to the last player
    };

    struct Arg {
        s32 playerNum;                      // at 0x0
        RPSportsKokeshiMgr::Mii* pMiis[4];  // at 0x4
        s32 channels[4];                    // at 0x14
        s32 skipAdvice;                     // at 0x24
        bool unk28;                         // at 0x28
    };

public:
    bool IsEnd() const {
        return mpStateMachine->IsState(EState_End);
    }

    bool IsDecide() const {
        return mpStateMachine->IsState(EState_Decide) || IsEnd();
    }

    s32 GetResult() const {
        return mResult;
    }

private:
    u8 unk0[0x34];
    RPSportsStateMachine<RPSportsPlayerNumSelectMgr>*
        mpStateMachine; // at 0x34
    s32 mResult;        // at 0x38
};

extern "C" RPSportsLytHandSelect* lbl_804BF700;
extern "C" RPSportsPlayerNumSelectMgr* lbl_804BF710;

// NOTE: The caller below passes an archive, so the real function most likely
// takes an (unused) EGG::Archive* parameter that its class does not declare.
extern "C" void
LoadResource__21RPSportsPTMenuBgModelFv(RPSportsPTMenuBgModel* pModel,
                                        EGG::Archive* pArchive);

extern "C" void fn_801A214C(RPSysSystemWinMgr* pWinMgr);
extern "C" void fn_801AE1B4(RPGrpModelManager* pManager, u8 scene, int, int,
                            int, int);
extern "C" void fn_801AF454(RPGrpRenderer* pRenderer);
extern "C" void fn_801AF58C(RPGrpRenderer* pRenderer, int id,
                            RPGrpScreen* pScreen);

extern "C" nw4r::lyt::Pane* fn_801D6710(RPSportsLytMenuFrame* pFrame);
extern "C" void fn_801D6718(RPSportsLytMenuFrame* pFrame,
                            RPSysMessage* pMessage, u32 id, int,
                            const wchar_t* pName);
extern "C" void fn_801D67A8(RPSportsLytMenuFrame* pFrame);
extern "C" void fn_801D67BC(RPSportsLytMenuFrame* pFrame, int player);
extern "C" void fn_801D6AE4(RPSportsLytMenuFrame* pFrame, u32 id,
                            RPSysMessage* pMessage, u32 id2, int, int, ...);
extern "C" void fn_801D715C(RPSportsLytMenuFrame* pFrame);
extern "C" EGG::Vector2f fn_801D7960(RPSportsLytMenuFrame* pFrame);
extern "C" void fn_801D79F0(RPSportsLytMenuFrame* pFrame);
extern "C" RPSportsLytMenuFrame* fn_801D8654(void* pMem, int pack);

extern "C" void fn_801D930C(RPSportsKokeshiMgr* pMgr, bool fadeIn);
extern "C" void fn_801D9584(RPSportsKokeshiMgr* pMgr);
extern "C" bool fn_801D9590(RPSportsKokeshiMgr* pMgr);
extern "C" void fn_801D95A0(RPSportsKokeshiMgr* pMgr, int channel);
extern "C" bool fn_801D95A8(RPSportsKokeshiMgr* pMgr, int channel);
extern "C" RPSportsKokeshiMgr::Entry* fn_801D973C(RPSportsKokeshiMgr* pMgr,
                                                  int player);
extern "C" void fn_801D974C(RPSportsKokeshiMgr* pMgr, s8 dataSource, u16 index,
                            int player);
extern "C" void fn_801D983C(RPSportsKokeshiMgr* pMgr, int group, u16 index,
                            int player);
extern "C" void fn_801D99C8(RPSportsKokeshiMgr* pMgr,
                            nw4r::lyt::Pane* pModelPane,
                            nw4r::lyt::Pane* pFacePane, int group, int index);
extern "C" void fn_801D9A20(RPSportsKokeshiMgr* pMgr, int, int num);
extern "C" void fn_801D9BC0(RPSportsKokeshiMgr* pMgr);
extern "C" void fn_801D9D44(RPSportsKokeshiMgr* pMgr);
extern "C" void fn_801DA100(RPSportsKokeshiMgr* pMgr, EGG::Archive* pArchive);
extern "C" RPSportsKokeshiMgr* fn_801DA48C(void* pMem, int, int);

extern "C" void fn_801DD740(RPSportsRimoconEntryMgr* pMgr);
extern "C" void fn_801DD76C(RPSportsRimoconEntryMgr* pMgr);
extern "C" void fn_801DD798(RPSportsRimoconEntryMgr* pMgr, bool isSceneDisplay);
extern "C" void fn_801DDD8C(RPSportsRimoconEntryMgr* pMgr);
extern "C" void fn_801DDE24(RPSportsRimoconEntryMgr* pMgr,
                            EGG::Archive* pArchive, RPSysMessage* pMessage);
extern "C" RPSportsRimoconEntryMgr* fn_801DDE3C(void* pMem,
                                                RPSportsLytMenuFrame* pFrame,
                                                RPUtlLytFrameCursor* pCursor);

extern "C" void fn_801E51B4(RPSportsLytHandSelect* pLyt, s32 channel,
                            s32 player);
extern "C" s32 fn_801E5348(RPSportsLytHandSelect* pLyt, int index);
extern "C" void fn_801E5358(RPSportsLytHandSelect* pLyt, int index, s32 hand);
extern "C" void fn_801E5398(RPSportsLytHandSelect* pLyt);
extern "C" bool fn_801E53D8(RPSportsLytHandSelect* pLyt);
extern "C" bool fn_801E53EC(RPSportsLytHandSelect* pLyt);
extern "C" void fn_801E6CC0(RPSportsLytHandSelect* pLyt);
extern "C" void fn_801E6EC0(RPSportsLytHandSelect* pLyt, EGG::Archive* pLocal,
                            EGG::Archive* pStaticLocal);
extern "C" void fn_801E707C();
extern "C" void fn_801E70C0();

extern "C" nw4r::lyt::Pane* fn_801E9650(RPSportsPlayerNumSelectMgr* pMgr,
                                        int player);
extern "C" void fn_801E9658(RPSportsPlayerNumSelectMgr* pMgr,
                            const RPSportsPlayerNumSelectMgr::Arg& rArg);
extern "C" void fn_801E9710(RPSportsPlayerNumSelectMgr* pMgr);
extern "C" void fn_801E9784(RPSportsPlayerNumSelectMgr* pMgr);
extern "C" void fn_801E97C4(RPSportsPlayerNumSelectMgr* pMgr);
extern "C" void fn_801E9F14(RPSportsPlayerNumSelectMgr* pMgr);
extern "C" void fn_801E9FF8(RPSportsPlayerNumSelectMgr* pMgr,
                            RPSportsLytMenuFrame* pFrame);
extern "C" void fn_801EA0D8(RPSportsPlayerNumSelectMgr* pMgr);
extern "C" void fn_801EA378();
extern "C" void fn_801EA414(s32 pack);
extern "C" void fn_801EA458(RPSportsPlayerNumSelectMgr::Arg* pArg);

//! Seconds that the play advice stays hidden after it was shown
static const u32 ADVICE_INTERVAL = 15 * 60;

//! Time of the last confirmation, in seconds
static u32 sLastConfirmTime;

/**
 * @brief Tests whether the players are selected for the physical test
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
 * @brief Tests whether the next scene has the flag of the final confirmation
 */
inline bool RPSysPlayerSelectScene::IsFlagScene() const {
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

/**
 * @brief Destructor
 */
RPSysPlayerSelectScene::~RPSysPlayerSelectScene() {}

/**
 * @brief Initializes the scene's state for the first time
 */
void RPSysPlayerSelectScene::Configure() {
    RPGrpModelResManager::GetCurrent()->CreateResourceList(256);

    RPGrpModelManager* pModelMgr = RPGrpModelManager::GetCurrent();
    fn_801AE1B4(pModelMgr, 0, 0, 1, 0, 0);
    fn_801AE1B4(pModelMgr, 1, 5, 1, 0, 0);
    pModelMgr->GetDrawPathManager(1)
        ->GetDrawPathXluSnap()
        ->GetXluSnap()
        ->setFlag(1);
    fn_801AE1B4(pModelMgr, 2, 0, 1, 0, 0);
    fn_801AE1B4(pModelMgr, 3, 0, 1, 0, 0);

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
    mSkipAdvice = -1;
    mpMessage = NULL;
    mpBgModel = NULL;
    mpLogoModel = NULL;

    if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
        u16 color = 0;

        if (RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID() ==
            RPSysSceneCreator::ESceneID_RPSportsPhysicalMenuScene) {
            color = 1;
        } else if (RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID() ==
                   RPSysSceneCreator::ESceneID_RPSportsTrainingMenuScene) {
            color = 2;
        }

        mpBgModel = new RPSportsMenuBgModel(0, 0, color);
        mpLogoModel = new RPSportsLogoModel(3, 2);
    } else {
        RPSportsPTMenuBgModel::CreateInstance(0, 0, false);
    }

    mpBgLayout = NULL;

    void* pMem = operator new(0x288);
    if (pMem != NULL) {
        pMem = fn_801D8654(pMem, mPack);
    }
    mpMenuFrame = static_cast<RPSportsLytMenuFrame*>(pMem);

    mpCursor = new RPUtlLytFrameCursor();
    mpCursorCircle = new RPUtlLytFrameCursorCircle();

    pMem = operator new(0x28);
    if (pMem != NULL) {
        pMem = fn_801DDE3C(pMem, mpMenuFrame, mpCursor);
    }
    mpEntryMgr = static_cast<RPSportsRimoconEntryMgr*>(pMem);

    pMem = operator new(0xB8);
    if (pMem != NULL) {
        pMem = fn_801DA48C(pMem, 2, 1);
    }
    mpKokeshiMgr = static_cast<RPSportsKokeshiMgr*>(pMem);

    mpSelectMgr = new RPSportsPlayerSelectMgr(mpMenuFrame, mpCursor,
                                              mpCursorCircle, mpKokeshiMgr);

    fn_801E70C0();
    lbl_804BF700->Init();
    fn_801EA414(mPack);

    RPGrpScreen* pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    fn_801AF58C(RPGrpRenderer::GetCurrent(), 1, pScreen);

    pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    fn_801AF58C(RPGrpRenderer::GetCurrent(), 4, pScreen);
    RPGrpRenderer::GetCurrent()->GetView(4)->SetDrawScene(3);

    fn_801AF454(RPGrpRenderer::GetCurrent());
}

/**
 * @brief Loads the scene's required assets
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

    mpMenuFrame->LoadResource(pLocal);
    mpCursor->Load(pStaticLocal);
    mpCursorCircle->Load(pStaticLocal);
    fn_801DDE24(mpEntryMgr, pLocal, mpMessage);
    mpSelectMgr->Load(pLocal, mpMessage);
    fn_801DA100(mpKokeshiMgr, pCommon);
    fn_801E6EC0(lbl_804BF700, pLocal, pStaticLocal);
    fn_801EA0D8(lbl_804BF710);

    void* pEffect = RPSysResourceManager::GetFileFromArchive(
        pCommon, "pack_sequence.breff", NULL);
    void* pTexture = RPSysResourceManager::GetFileFromArchive(
        pCommon, "pack_sequence.breft", NULL);
    getEffectCreator()->setEffectResource(pEffect, pTexture);
}

/**
 * @brief Re-initializes the scene's state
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
    mSkipAdvice = -1;

    if (mpBgModel != NULL) {
        mpBgModel->initCamera();
        mpLogoModel->initCamera();
    } else if (RPSportsPTMenuBgModel::GetInstance() != NULL) {
        RPSportsPTMenuBgModel::GetInstance()->Reset(9);
    }

    mpMenuFrame->Reset();
    fn_801D715C(mpMenuFrame);

    if (mState == EState_EntryStart) {
        SetFrameText(0x191);
    } else {
        SetFrameText(0x190);
    }

    mpCursor->Reset();
    mpCursorCircle->Reset();
    lbl_804BF700->Reset(mpMenuFrame);
    fn_801E9FF8(lbl_804BF710, mpMenuFrame);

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
 * @brief Updates the scene's state
 */
void RPSysPlayerSelectScene::Calculate() {
    if (!mIsDisplayed && isSceneDisplay()) {
        mIsDisplayed = true;
        fn_801D79F0(mpMenuFrame);
    }

    mpMenuFrame->Calc();

    if (mpBgModel != NULL) {
        mpBgModel->calcView();
        EGG::Vector2f pos = fn_801D7960(mpMenuFrame);
        mpLogoModel->setScreenPos(pos);
        mpLogoModel->calcView();
    } else if (RPSportsPTMenuBgModel::GetInstance() != NULL) {
        RPSportsPTMenuBgModel::GetInstance()->Update();
    }

    if (RPSysCoreController::isDisconnectOccurred()) {
        CalcDisconnect();
    } else if (mState == EState_EntryStart) {
        RP_GET_INSTANCE(RPSysCursorDrawMgr)->createActiveCursor();
        fn_801DDD8C(mpEntryMgr);
        RP_GET_INSTANCE(RPSysPlayerMgr)->reset();
        mState = EState_Entry;
    } else if (mState == EState_Entry) {
        CalcEntry();
    } else if (mState == EState_SingleStart) {
        fn_801DDD8C(mpEntryMgr);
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

        SetFrameText(0x190);

        bool isError = fn_801D9590(mpKokeshiMgr);
        fn_801D9584(mpKokeshiMgr);
        if (isError) {
            SetState(mState, EWindow_LoadError);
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
        mIsSaved = false;
        RP_GET_INSTANCE(RPSysCursorDrawMgr)->createActiveCursor();

        int i;
        RPSportsPlayerNumSelectMgr::Arg arg;
        fn_801EA458(&arg);

        // TODO: The pointer that walks over arg is in r27 in the original (r29)
        arg.playerNum = RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayerNum();
        for (i = 0; i < arg.playerNum; i++) {
            arg.pMiis[i] = fn_801D973C(mpKokeshiMgr, i)->pMii;
            arg.channels[i] = RP_GET_INSTANCE(RPSysPlayerMgr)->getChannel(i);
        }

        if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
            if (sLastConfirmTime == 0) {
                mSkipAdvice = 1;
            } else if (RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID() ==
                       RPSysSceneCreator::ESceneID_RPSportsPhysicalMenuScene) {
                mSkipAdvice = 1;
            } else if (static_cast<u32>(OS_TICKS_TO_SEC(OSGetTime())) -
                           sLastConfirmTime <
                       ADVICE_INTERVAL) {
                mSkipAdvice = 1;
            } else {
                mSkipAdvice = 0;
            }
        } else {
            mSkipAdvice = -1;
        }

        arg.skipAdvice = mSkipAdvice;
        arg.unk28 = IsFlagScene();

        fn_801E9658(lbl_804BF710, arg);

        fn_801D9D44(mpKokeshiMgr);
        fn_801D9A20(mpKokeshiMgr, 2,
                    RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayerNum());
        fn_801D930C(mpKokeshiMgr, true);

        for (i = 0; i < RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayerNum();
             i++) {
            RPSportsPlayerNumSelectMgr* pMgr = lbl_804BF710;
            fn_801D99C8(mpKokeshiMgr, fn_801E9650(pMgr, i), NULL,
                        fn_801D973C(mpKokeshiMgr, i)->group,
                        fn_801D973C(mpKokeshiMgr, i)->index);
        }

        fn_801D67A8(mpMenuFrame);
        mState = EState_Confirm;
    } else if (mState == EState_Confirm) {
        CalcConfirm();
    } else if (mState == EState_ChangeScene) {
        CalcChangeScene();
    } else if (mState == EState_BackScene) {
        if (isSceneChangeEnable()) {
            if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
                s32 id = RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID();

                if (id ==
                        RPSysSceneCreator::ESceneID_RPSportsTrainingMenuScene ||
                    id ==
                        RPSysSceneCreator::ESceneID_RPSportsPhysicalMenuScene) {
                    RP_GET_INSTANCE(RPSndAudioMgr)->stopStream(30);
                }

                RP_GET_INSTANCE(RPSysSceneCreator)
                    ->changeSceneAfterFade(
                        RPSysSceneCreator::ESceneID_RPSportsMainScene);
            } else {
                RP_GET_INSTANCE(RPSndAudioMgr)->stopBgm(35);
                RP_GET_INSTANCE(RPSysSceneCreator)->changeSceneAfterFade(25);
            }
        }
    } else if (mState == EState_Restart) {
        mPlayer = 0;
        mState = EState_MiiStart;
        StartChangeSe(mPlayer, true, false);
    } else if (mState == EState_Window) {
        if (RP_GET_INSTANCE(RPSysSystemWinMgr)->getResult() ==
            RPSysSystemWinMgr::RESULT_CONTINUE) {
            if (mNextState == EState_ConfirmStart) {
                StartChangeSe(mPlayer, true, true);
            }

            mState = mNextState;
        }

        fn_801D9BC0(mpKokeshiMgr);
    }

    if (mpBgLayout != NULL) {
        mpBgLayout->calc();
    }

    mpCursor->Calc();
    mpCursorCircle->Calc();
}

/**
 * @brief User-level draw pass
 */
void RPSysPlayerSelectScene::UserDraw() {
    if (RPSportsRenderUtility::GetCurrentViewID() == 1) {
        if (RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
            if (mpBgLayout != NULL) {
                mpBgLayout->draw();
            }

            fn_801DD76C(mpEntryMgr);
            mpSelectMgr->Draw();
            if (mState == EState_Hand) {
                lbl_804BF700->Draw();
            }
            fn_801E97C4(lbl_804BF710);

            mpMenuFrame->Draw();

            fn_801DD740(mpEntryMgr);
            if (mState == EState_Hand) {
                fn_801E6CC0(lbl_804BF700);
            }
            fn_801E9784(lbl_804BF710);
        }
    } else if (RPSportsRenderUtility::GetCurrentViewID() == 4) {
        if (RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
            mpSelectMgr->DrawFront();
            fn_801E9710(lbl_804BF710);
        }
    }
}

/**
 * @brief Exits the scene
 */
void RPSysPlayerSelectScene::Exit() {
    lbl_804BF700->Exit();
    fn_801E707C();
    fn_801EA378();

    if (RPSportsPTMenuBgModel::GetInstance() != NULL) {
        RPSportsPTMenuBgModel::DestroyInstance();
    }

    RPSysCoreController::disableConnection();
}

/**
 * @brief Updates the remote entry
 */
void RPSysPlayerSelectScene::CalcEntry() {
    fn_801DD798(mpEntryMgr, isSceneDisplay());

    if (mpEntryMgr->mState == RPSportsRimoconEntryMgr::EState_End) {
        RP_GET_INSTANCE(RPSysPlayerMgr)->setPlayerNum(mpEntryMgr->mPlayer + 1);
        RP_GET_INSTANCE(RPSysPlayerMgr)->setRemoteNum(mpEntryMgr->mRemoteNum);
        mPlayer = 0;

        mIsOldData = RestoreOldData();
        if (mIsOldData) {
            mState = EState_OldData;
        } else {
            mState = EState_MiiStart;
        }

        bool isError = fn_801D9590(mpKokeshiMgr);
        fn_801D9584(mpKokeshiMgr);
        if (isError) {
            SetState(mState, EWindow_LoadError);
        }

        if (mState == EState_MiiStart) {
            StartChangeSe(mPlayer, true, false);
        }
    } else if (mpEntryMgr->mState == RPSportsRimoconEntryMgr::EState_Back) {
        mState = EState_BackScene;
    }
}

/**
 * @brief Sets up the Mii selection of the next player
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

    fn_801D9D44(mpKokeshiMgr);
    fn_801D9A20(mpKokeshiMgr, 0, 1);
    mpSelectMgr->Reset(mPlayer);
    mState = EState_Mii;
}

/**
 * @brief Updates the Mii selection
 */
void RPSysPlayerSelectScene::CalcMiiSelect() {
    mpSelectMgr->Calc(isSceneDisplay());
    fn_801D9BC0(mpKokeshiMgr);

    s32 state = mpSelectMgr->GetState();
    if (state == RPSportsPlayerSelectMgr::EState_DecideEnd) {
        RPSportsPlayerSelectMgr::Selection selection =
            mpSelectMgr->GetSelection();
        fn_801D983C(mpKokeshiMgr, selection.group, selection.index, mPlayer);

        RPSportsKokeshiMgr::Entry entry = *fn_801D973C(mpKokeshiMgr, mPlayer);
        RFLCreateID createID = entry.pMii->info.createID;
        RP_GET_INSTANCE(RPSysPlayerMgr)
            ->setAvatar(entry.dataSource, entry.dataIndex, createID, mPlayer);
        RP_GET_INSTANCE(RPSysPlayerMgr)->loadData(mPlayer);

        if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
            mState = EState_HandStart;
        } else if (mPlayer + 1 >= mpEntryMgr->mPlayer + 1) {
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
 * @brief Waits for the Miis of the last game, then registers the players
 */
void RPSysPlayerSelectScene::CalcOldData() {
    bool isLoaded = true;

    for (int i = 0; i < RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayerNum(); i++) {
        if (RP_GET_INSTANCE(RPSysPlayerMgr)->isCtrlOldData(i)) {
            s32 channel = RP_GET_INSTANCE(RPSysPlayerMgr)->getChannel(i);

            if (!fn_801D95A8(mpKokeshiMgr,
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
            fn_801D974C(mpKokeshiMgr, dataSource, index, i);

            RPSportsKokeshiMgr::Entry entry = *fn_801D973C(mpKokeshiMgr, i);
            RFLCreateID createID = entry.pMii->info.createID;
            RP_GET_INSTANCE(RPSysPlayerMgr)
                ->setAvatar(entry.dataSource, entry.dataIndex, createID, i);
            RP_GET_INSTANCE(RPSysPlayerMgr)->loadData(i);
        }

        mPlayer = RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayerNum() - 1;
        mState = EState_ConfirmStart;
    }
}

/**
 * @brief Sets up the hand selection of the current player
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
    RPSportsLytHandSelect* pLyt = lbl_804BF700;
    fn_801E5358(pLyt, 0, pData->getHandPrimary(RPSportsPlayerData::ESport_Tns));
    fn_801E5358(pLyt, 1, pData->getHandPrimary(RPSportsPlayerData::ESport_Bsb));
    fn_801E5358(pLyt, 2,
                pData->getHandSecondary(RPSportsPlayerData::ESport_Bsb));
    fn_801E5358(pLyt, 3, pData->getHandPrimary(RPSportsPlayerData::ESport_Box));
    fn_801E5358(pLyt, 4, pData->getHandPrimary(RPSportsPlayerData::ESport_Gol));
    fn_801E5358(pLyt, 5, pData->getHandPrimary(RPSportsPlayerData::ESport_Bow));

    s32 player = mPlayer;
    fn_801E51B4(pLyt, RP_GET_INSTANCE(RPSysPlayerMgr)->getChannel(player),
                player);

    // TODO: The compiler merges the last three branches here. The original
    // keeps all four
    s32 id = RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID();
    if (id == RPSysSceneCreator::ESceneID_RPTnsScene) {
        pLyt->unk5F0 = 5;
    } else if (id == RPSysSceneCreator::ESceneID_RPBsbScene) {
        pLyt->unk5F0 = 5;
    } else if (id == RPSysSceneCreator::ESceneID_RPBowScene) {
        pLyt->unk5F0 = 5;
    } else {
        pLyt->unk5F0 = 5;
    }
    fn_801E5398(pLyt);

    fn_801D9D44(mpKokeshiMgr);
    fn_801D9A20(mpKokeshiMgr, 1, 1);
    fn_801D930C(mpKokeshiMgr, true);
    fn_801D99C8(mpKokeshiMgr, fn_801D6710(mpMenuFrame), NULL,
                fn_801D973C(mpKokeshiMgr, mPlayer)->group,
                fn_801D973C(mpKokeshiMgr, mPlayer)->index);

    fn_801D67BC(mpMenuFrame, mPlayer);
    fn_801D6718(mpMenuFrame, mpMessage, 0x1C7, 0,
                fn_801D973C(mpKokeshiMgr, mPlayer)->pMii->info.name);
    mState = EState_Hand;
}

/**
 * @brief Updates the hand selection
 */
void RPSysPlayerSelectScene::CalcHandSelect() {
    RPSportsLytHandSelect* pLyt = lbl_804BF700;
    pLyt->Calc();

    fn_801D67BC(mpMenuFrame, mPlayer);
    fn_801D9BC0(mpKokeshiMgr);

    if (fn_801E53EC(pLyt)) {
        RPSportsPlayerData* pData = RP_GET_INSTANCE(RPSysPlayerMgr)
                                        ->getPlayer(mPlayer)
                                        ->getSportsPlayerData();

        pData->setHandPrimary(
            static_cast<RPSportsPlayerData::EHand>(fn_801E5348(pLyt, 0)),
            RPSportsPlayerData::ESport_Tns);
        pData->setHandPrimary(
            static_cast<RPSportsPlayerData::EHand>(fn_801E5348(pLyt, 1)),
            RPSportsPlayerData::ESport_Bsb);
        pData->setHandSecondary(
            static_cast<RPSportsPlayerData::EHand>(fn_801E5348(pLyt, 2)),
            RPSportsPlayerData::ESport_Bsb);
        pData->setHandPrimary(
            static_cast<RPSportsPlayerData::EHand>(fn_801E5348(pLyt, 3)),
            RPSportsPlayerData::ESport_Box);
        pData->setHandPrimary(
            static_cast<RPSportsPlayerData::EHand>(fn_801E5348(pLyt, 4)),
            RPSportsPlayerData::ESport_Gol);
        pData->setHandPrimary(
            static_cast<RPSportsPlayerData::EHand>(fn_801E5348(pLyt, 5)),
            RPSportsPlayerData::ESport_Bow);

        if (mPlayer + 1 >= mpEntryMgr->mPlayer + 1) {
            SetState(EState_ConfirmStart, EWindow_NewPlayer);
        } else {
            SetState(EState_MiiNext, EWindow_NewPlayer);
        }
    } else if (fn_801E53D8(pLyt)) {
        mState = EState_MiiStart;
    }
}

/**
 * @brief Updates the final confirmation
 */
void RPSysPlayerSelectScene::CalcConfirm() {
    RPSportsPlayerNumSelectMgr* pMgr = lbl_804BF710;
    fn_801E9F14(pMgr);

    if (lbl_804BF710->IsDecide() &&
        pMgr->GetResult() != RPSportsPlayerNumSelectMgr::EResult_Start) {
        fn_801D930C(mpKokeshiMgr, false);
    }

    fn_801D67A8(mpMenuFrame);
    fn_801D9BC0(mpKokeshiMgr);

    if (!mIsSaved &&
        pMgr->GetResult() == RPSportsPlayerNumSelectMgr::EResult_Start) {
        mIsSaved = true;
        RP_GET_INSTANCE(RPSysPlayerMgr)->saveAllData();
        RP_GET_INSTANCE(RPSysPlayerMgr)->calcOldData();
        RP_GET_INSTANCE(RPSysPlayerMgr)->saveOldData();
        RP_GET_INSTANCE(RPSysSaveDataMgr)->saveAsync();
    } else if (lbl_804BF710->IsEnd() &&
               RP_GET_INSTANCE(RPSysSaveDataMgr)->isAsyncFinish()) {
        s32 result = lbl_804BF710->GetResult();

        if (mIsSaved && result == RPSportsPlayerNumSelectMgr::EResult_Start) {
            if (sLastConfirmTime == 0 || mSkipAdvice == 0) {
                sLastConfirmTime = OS_TICKS_TO_SEC(OSGetTime());
            }

            mState = EState_ChangeScene;
        } else if (result == RPSportsPlayerNumSelectMgr::EResult_Restart) {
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
 * @brief Changes to the selected game
 */
void RPSysPlayerSelectScene::CalcChangeScene() {
    fn_801D9BC0(mpKokeshiMgr);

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
            } else if (id == 26) {
                RP_GET_INSTANCE(RPSysSceneCreator)->changeSceneAfterFade(26);
            } else {
                RP_GET_INSTANCE(RPSysSceneCreator)
                    ->changeSceneAfterFade(
                        RPSysSceneCreator::ESceneID_RPSysNunchukCheckScene);
            }
        } else {
            RP_GET_INSTANCE(RPSysSceneCreator)->changeSceneAfterFade(26);
        }
    }
}

/**
 * @brief Changes the state, after a system window if one is needed
 *
 * @param state Next state
 * @param window Kind of window
 */
void RPSysPlayerSelectScene::SetState(s32 state, s32 window) {
    RPSysSystemWinMgr* pWinMgr = RP_GET_INSTANCE(RPSysSystemWinMgr);

    if (window == EWindow_LoadError) {
        if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
            pWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT,
                                     0x122, NULL, 0);
        } else {
            pWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT,
                                     0x123, NULL, 0);
        }

        fn_801A214C(pWinMgr);
        mNextState = state;
        mState = EState_Window;
    } else if (window == EWindow_NewPlayer) {
        bool isRegistered = false;

        const RPSysPlayer* pPlayer =
            RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayer(mPlayer);
        RPSportsPlayerData* pSportsData = pPlayer->getSportsPlayerData();
        RPPartyPlayerData* pPartyData = pPlayer->getPartyPlayerData();

        RPSportsKokeshiMgr::Entry entry = *fn_801D973C(mpKokeshiMgr, mPlayer);
        RFLCreateID createID = entry.pMii->info.createID;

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

        if (!isRegistered && entry.group == 0) {
            if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
                pWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT,
                                         0x118, NULL, 1,
                                         entry.pMii->info.name);
            } else {
                pWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT,
                                         0x119, NULL, 1,
                                         entry.pMii->info.name);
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
 * @brief Handles a disconnected controller
 */
void RPSysPlayerSelectScene::CalcDisconnect() {
    if (!RP_GET_INSTANCE(RPSysSceneMgr)->isShutDownReserved() &&
        mDisconnectTimer > 30) {
        RPSysSystemWinMgr* pWinMgr = RP_GET_INSTANCE(RPSysSystemWinMgr);

        if (!mIsDisconnect) {
            pWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT,
                                     0x10F, NULL, 0);
            fn_801A214C(pWinMgr);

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

    fn_801D9BC0(mpKokeshiMgr);
    mDisconnectTimer++;
}

/**
 * @brief Tries to use the players of the last game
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
                        fn_801D95A0(mpKokeshiMgr,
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
 *
 * @param id Message ID, for packs other than the Sports Pack
 */
void RPSysPlayerSelectScene::SetFrameText(u32 id) {
    if (mPack == RPSysSceneCreator::EPackID_SportsPack) {
        s32 scene = RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID();

        if (scene == RPSysSceneCreator::ESceneID_RPTnsScene) {
            fn_801D6AE4(mpMenuFrame, 0x192, mpMessage, 0x192, 0, 0);
        } else if (scene == RPSysSceneCreator::ESceneID_RPBsbScene) {
            fn_801D6AE4(mpMenuFrame, 0x193, mpMessage, 0x193, 0, 0);
        } else if (scene == RPSysSceneCreator::ESceneID_RPBowScene) {
            fn_801D6AE4(mpMenuFrame, 0x194, mpMessage, 0x194, 0, 0);
        } else if (scene ==
                   RPSysSceneCreator::ESceneID_RPGolCourseSelectScene) {
            fn_801D6AE4(mpMenuFrame, 0x195, mpMessage, 0x195, 0, 0);
        } else if (scene == RPSysSceneCreator::ESceneID_RPBoxScene) {
            fn_801D6AE4(mpMenuFrame, 0x196, mpMessage, 0x196, 0, 0);
        } else if (scene ==
                   RPSysSceneCreator::ESceneID_RPSportsTrainingMenuScene) {
            fn_801D6AE4(mpMenuFrame, 0x197, mpMessage, 0x197, 0, 0);
        } else if (scene ==
                   RPSysSceneCreator::ESceneID_RPSportsPhysicalMenuScene) {
            fn_801D6AE4(mpMenuFrame, 0x198, mpMessage, 0x198, 0, 0);
        }
    } else {
        fn_801D6AE4(mpMenuFrame, id, mpMessage, id, 0, 0);
    }
}

/**
 * @brief Plays the controller change sound on a player's controller
 *
 * @param player Player index
 * @param checkChannel Whether to skip the active controller
 * @param toActive Whether to use the active controller instead of the player's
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
