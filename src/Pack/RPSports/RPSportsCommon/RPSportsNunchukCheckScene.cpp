#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysKokeshiGenInfo.h>
#include <Pack/RPKernel/RPSysKokeshiIcon.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytPicture.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPKernel/RPSysSystemWinMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytBackButton.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSystem/RPSysGameOption.h>
#include <Pack/RPSystem/RPSysNunchukCheckScene.h>
#include <Pack/RPSystem/RPSysPlayer.h>
#include <Pack/RPSystem/RPSysPlayerMgr.h>
#include <Pack/RPSystem/RPSysProjectLocal.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>

#include <egg/core.h>
#include <egg/math.h>

//! How long a remote must be without an extension to count as unplugged, in
//! frames
static const u8 CORE_FRAME = 20;
//! Wait between the last OK and the change of the scene, in frames
#define FINISH_FRAME 48

//! "Quit the Wii Fitness test?" (sports_message.bmg)
#define MSG_QUIT 7001
//! "Quitting today's fitness test." (sports_message.bmg)
#define MSG_ABORT 7002
//! Player name (common_message.bmg)
#define MSG_NAME 870
//! "OK!" (common_message.bmg)
#define MSG_OK 871

const char* RPSysNunchukCheckScene::sArchiveName = "nunchukCheck.arc";
const char* RPSysNunchukCheckScene::sLayoutName = "nunchukCheck_00.brlyt";

//! Instructions: unplug the extension (only a text), connect the Nunchuk (a
//! picture and a text)
const char* RPSysNunchukCheckScene::sPaneNames[] = {
    "N_nunchuk_01",
    "N_nunchuk_00",
};

//! Texts: connect the Nunchuk, unplug the extension
const char* RPSysNunchukCheckScene::sTextNames[] = {
    "T_nunchuk_00",
    "T_nunchuk_01",
};

//! Messages of common_message.bmg for sTextNames
const u16 RPSysNunchukCheckScene::sTextMessages[] = {850, 851};

// Left over from an older back button. Nothing uses these.
static const char* sBackPaneName = "N_backButton_00";
static const char* sBackAnmNames[] = {
    "nunchukCheck_00_activeBack_00.brlan",
    "nunchukCheck_00_pushBack_00.brlan",
};
static const char* sBackBoundingName = "B_backButton_00";
static const char* sBackTextName = "T_caption_01";

const char* RPSysLytNunchukCheck::sPaneNames[PLAYER_MAX][EPane_Max] = {
    {"N_player_00", "N_ok_00", "N_LED_00", "P_P1LED_00", "P_P2LED_00",
     "P_P3LED_00", "P_P4LED_00"},
    {"N_player_01", "N_ok_01", "N_LED_01", "P_P1LED_01", "P_P2LED_01",
     "P_P3LED_01", "P_P4LED_01"},
    {"N_player_02", "N_ok_02", "N_LED_02", "P_P1LED_02", "P_P2LED_02",
     "P_P3LED_02", "P_P4LED_02"},
    {"N_player_03", "N_ok_03", "N_LED_03", "P_P1LED_03", "P_P2LED_03",
     "P_P3LED_03", "P_P4LED_03"},
};

const char* RPSysLytNunchukCheck::sAnmNames[] = {
    "nunchukCheck_00_inOK_00.brlan",  "nunchukCheck_00_inOK_00.brlan",
    "nunchukCheck_00_outOK_00.brlan", "nunchukCheck_00_outOK_00.brlan",
    "nunchukCheck_00_LED_00.brlan",   "nunchukCheck_00_LED_00.brlan",
    "nunchukCheck_00_LED_00.brlan",   "nunchukCheck_00_LED_00.brlan",
};

const char* RPSysLytNunchukCheck::sColorNames[PLAYER_MAX][COLOR_MAX] = {
    {"P_pColor1_00", "P_pColor2_00"},
    {"P_pColor1_01", "P_pColor2_01"},
    {"P_pColor1_02", "P_pColor2_02"},
    {"P_pColor1_03", "P_pColor2_03"},
};

const char* RPSysLytNunchukCheck::sPlayerNames[] = {
    "T_pName_00",
    "T_pName_01",
    "T_pName_02",
    "T_pName_03",
};

const char* RPSysLytNunchukCheck::sOKNames[] = {
    "T_ok_00",
    "T_ok_01",
    "T_ok_02",
    "T_ok_03",
};

/**
 * @brief Destructor
 */
RPSysNunchukCheckScene::~RPSysNunchukCheckScene() {}

/**
 * @brief Prepares the check
 */
void RPSysNunchukCheckScene::Init() {
    RP_GET_INSTANCE(RPSndAudioMgr)->configureNoBgm();

    mState = EState_Start;
    mPlayerIdx = 0;
    mPlayerNum = RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayerNum();

    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
        RPSysSceneCreator::EPackID_SportsPack) {
        mIsNeedNunchuk = IsNeedNunchuk();
    } else {
        mIsNeedNunchuk = false;
    }
}

/**
 * @brief Tests whether the next game is a normal game of Wii Sports
 */
inline bool RPSysNunchukCheckScene::IsNormalGame() const {
    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
        RPSysSceneCreator::EPackID_SportsPack) {
        return RPSportsStaticMem::instance()->GetMode() ==
               RPSportsBaseScene::EMode_Normal;
    }

    return false;
}

/**
 * @brief Configures the scene
 */
void RPSysNunchukCheckScene::Configure() {
    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();

    mpScreen = new RPGrpScreen();
    mpScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    pRenderer->CreateView2D(0, mpScreen);
    pRenderer->Configure();

    // "Main Menu" or "Back"
    if (IsNormalGame()) {
        mpBackButton = new RPSportsLytBackButton(1);
    } else {
        mpBackButton = new RPSportsLytBackButton(0);
    }

    for (u8 i = 0; i < PLAYER_MAX; i++) {
        mpPanels[i] = new RPSysLytNunchukCheck();
    }

    RPGrpModelResManager::GetCurrent()->CreateResourceList(256);
    Init();

    RPSysKokeshiGenInfo info;
    info.SetWidth(128);
    info.SetHeight(128);
    info.SetIconView(static_cast<RPSysKokeshiManager::IconView>(0));
    info.SetGenType(static_cast<RPSysKokeshiManager::GenType>(0));

    for (mPlayerIdx = 0; mPlayerIdx < mPlayerNum; mPlayerIdx++) {
        info.SetPlayerNo(mPlayerIdx);
        mpIcons[mPlayerIdx] = new RPSysKokeshiIcon(&info);
    }
}

/**
 * @brief Loads the scene's resources
 */
void RPSysNunchukCheckScene::LoadResource() {
    u16 i;
    EGG::Archive* pLocal = RPSysResourceManager::LoadGameLocalArchive();
    void* pFile =
        RPSysResourceManager::GetFileFromArchive(pLocal, sArchiveName);

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(pFile, NULL);
    mpLayout = RPSysLayout::create(NULL, pAccessor, sLayoutName);

    for (i = 0; i < PANE_MAX; i++) {
        mpPanes[i] = mpLayout->findPane(sPaneNames[i]);
    }

    void* pCommonFile =
        RPSysResourceManager::GetMessageResource("common_message.bmg");
    RPSysMessage* pCommonMessage = new RPSysMessage(pCommonFile, NULL);

    for (i = 0; i < TEXT_MAX; i++) {
        mpLayout->findTextBox(sTextNames[i])
            ->setMessage(pCommonMessage, sTextMessages[i], 0);
    }

    void* pMessage;
    switch (RP_GET_INSTANCE(RPSysProjectLocal)->getPack()) {
    case RPSysSceneCreator::EPackID_SportsPack: {
        pMessage =
            RPSysResourceManager::GetMessageResource("sports_message.bmg");
        break;
    }
    }

    mpMessage = new RPSysMessage(pMessage, NULL);
    mpBackButton->Load(pLocal);

    for (i = 0; i < PLAYER_MAX; i++) {
        mpPanels[i]->Load(i, pAccessor, mpLayout, pCommonMessage);
    }

    for (mPlayerIdx = 0; mPlayerIdx < mPlayerNum; mPlayerIdx++) {
        mpIcons[mPlayerIdx]->LoadResource();
    }
}

/**
 * @brief Resets the scene
 */
void RPSysNunchukCheckScene::Reset() {
    mIsSkip = false;
    Init();

    mpPanes[1]->SetVisible(false);
    mpPanes[0]->SetVisible(false);

    mpBackButton->Reset();
    mIsBackFocus = false;

    for (u8 i = 0; i < PLAYER_MAX; i++) {
        mpPanels[i]->Reset();
        mCoreTimer[i] = 0;
    }

    mpLayout->reset();
}

/**
 * @brief User draw pass
 */
void RPSysNunchukCheckScene::UserDraw() {
    if (RPGrpRenderer::GetCurrentViewID() == 0) {
        switch (RPGrpRenderer::GetDrawPass()) {
        case RPGrpRenderer::RENDERPASS_DRAW2D: {
            if (!mIsSkip) {
                mpLayout->draw();
                mpBackButton->Draw();
            }
            break;
        }
        }
    }
}

/**
 * @brief Tests whether a player's controller is set up correctly
 * @details A Nunchuk counts at once. A remote alone counts after CORE_FRAME
 * frames, so call this once per frame.
 *
 * @param player Player index
 */
inline bool RPSysNunchukCheckScene::IsPlayerOK(u8 player) {
    if (mIsNeedNunchuk) {
        return EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                   ->getNthController(
                       RP_GET_INSTANCE(RPSysPlayerMgr)->getChannel(player))
                   ->isFreestyle() == mIsNeedNunchuk;
    }

    if (EGG_GET_INSTANCE(EGG::CoreControllerMgr)
            ->getNthController(
                RP_GET_INSTANCE(RPSysPlayerMgr)->getChannel(player))
            ->getDevType() == EGG::cDEV_CORE) {
        if (++mCoreTimer[player] >= CORE_FRAME) {
            mCoreTimer[player] = CORE_FRAME;
            return true;
        }

        return false;
    }

    mCoreTimer[player] = 0;
    return false;
}

/**
 * @brief Skips the scene when every controller is ready, or starts the check
 * @details The screen stays empty when the scene is skipped.
 */
void RPSysNunchukCheckScene::UpdateStart() {
    mState = EState_Check;
    u8 okNum = 0;

    // A remote that is alone now does not have to wait for CORE_FRAME
    for (mPlayerIdx = 0; mPlayerIdx < mPlayerNum; mPlayerIdx++) {
        if (mIsNeedNunchuk) {
            okNum += EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                         ->getNthController(RP_GET_INSTANCE(RPSysPlayerMgr)
                                                ->getChannel(mPlayerIdx))
                         ->isFreestyle() == mIsNeedNunchuk;
        } else {
            okNum += EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                         ->getNthController(RP_GET_INSTANCE(RPSysPlayerMgr)
                                                ->getChannel(mPlayerIdx))
                         ->getDevType() == EGG::cDEV_CORE;
            mCoreTimer[mPlayerIdx] = CORE_FRAME;
        }
    }

    if (mPlayerIdx == okNum) {
        mIsSkip = true;
        mState = EState_Next;
        return;
    }

    mState = EState_Check;
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->startDpdCheck();
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->createActiveCursor();

    mpPanes[0]->SetVisible(!mIsNeedNunchuk);
    mpPanes[1]->SetVisible(mIsNeedNunchuk);

    // This loop never runs, because the button is still hidden here. It slides
    // in as usual
    mpBackButton->Open();
    while (mpBackButton->IsWait()) {
        mpBackButton->Calc();
    }

    for (mPlayerIdx = 0; mPlayerIdx < mPlayerNum; mPlayerIdx++) {
        mpPanels[mPlayerIdx]->SetOK(IsPlayerOK(mPlayerIdx));

        u8 channel = RP_GET_INSTANCE(RPSysPlayerMgr)
                         ->getPlayer(mPlayerIdx)
                         ->getChannel();
        bool ok = mpPanels[mPlayerIdx]->IsOK();
        const wchar_t* pName = mpIcons[mPlayerIdx]->GetAdditionalInfo().name;
        u8 id = EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                    ->getNthController(channel)
                    ->getChannelID();
        mpPanels[mPlayerIdx]->Start(ok, id, pName);

        okNum += mpPanels[mPlayerIdx]->IsOK();
    }
}

/**
 * @brief Checks the players' controllers
 * @details A sound plays when a player becomes ready and others are not, on the
 * TV (TVSP) and on the remote of the player (CTSP).
 */
void RPSysNunchukCheckScene::UpdateCheck() {
    u8 okNum = 0;
    bool isNew0 = true;
    bool isNew1 = true;
    bool isNew2 = true;
    bool isNew3 = true;
    u32 remote = 0; // Bit mask of the remotes that play the sound
    bool isNewOK = false;

    for (mPlayerIdx = 0; mPlayerIdx < mPlayerNum; mPlayerIdx++) {
        bool ok = IsPlayerOK(mPlayerIdx);

        if (!mpPanels[mPlayerIdx]->IsOK() && ok) {
            isNewOK = true;
            // Players can share a remote. Add each remote only once
            switch (RP_GET_INSTANCE(RPSysPlayerMgr)->getChannel(mPlayerIdx)) {
            case 0: {
                if (isNew0) {
                    isNew0 = false;
                    remote += 1 << 0;
                }
                break;
            }
            case 1: {
                if (isNew1) {
                    isNew1 = false;
                    remote += 1 << 1;
                }
                break;
            }
            case 2: {
                if (isNew2) {
                    isNew2 = false;
                    remote += 1 << 2;
                }
                break;
            }
            case 3: {
                if (isNew3) {
                    isNew3 = false;
                    remote += 1 << 3;
                }
                break;
            }
            }
        }

        mpPanels[mPlayerIdx]->SetOK(ok);
        okNum += ok;
    }

    if (mPlayerIdx == okNum) {
        Finish();
    } else if (isNewOK) {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSeWithRemote("RP_COMMON_SE_MESS_OK_01_CTSP",
                                      remote);
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSeWithRemote("RP_COMMON_SE_MESS_OK_01_TVSP",
                                      remote);
    }
}

/**
 * @brief Finishes the check when every player is ready, with a sound on all
 * remotes in use
 */
void RPSysNunchukCheckScene::Finish() {
    u32 remote = 0;
    bool isNew0 = true;
    bool isNew1 = true;
    bool isNew2 = true;
    bool isNew3 = true;

    for (mPlayerIdx = 0; mPlayerIdx < mPlayerNum; mPlayerIdx++) {
        switch (RP_GET_INSTANCE(RPSysPlayerMgr)->getChannel(mPlayerIdx)) {
        case 0: {
            if (isNew0) {
                isNew0 = false;
                remote += 1 << 0;
            }
            break;
        }
        case 1: {
            if (isNew1) {
                isNew1 = false;
                remote += 1 << 1;
            }
            break;
        }
        case 2: {
            if (isNew2) {
                isNew2 = false;
                remote += 1 << 2;
            }
            break;
        }
        case 3: {
            if (isNew3) {
                isNew3 = false;
                remote += 1 << 3;
            }
            break;
        }
        }
    }

    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startSystemSeWithRemote("RP_COMMON_SE_MESS_OK_02_CTSP", remote);
    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startSystemSeWithRemote("RP_COMMON_SE_MESS_OK_02_TVSP", remote);

    mState = EState_Finish;
    mWaitTimer = FINISH_FRAME;
}

/**
 * @brief Changes to the game
 * @details A normal game was chosen by its scene ID, training games and the
 * events of the fitness test by their sport.
 */
void RPSysNunchukCheckScene::ChangeNextScene() {
    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
        RPSysSceneCreator::EPackID_SportsPack) {
        if (RPSportsStaticMem::instance()->GetMode() ==
            RPSportsBaseScene::EMode_Normal) {
            RP_GET_INSTANCE(RPSysSceneCreator)
                ->changeSceneAfterFade(
                    RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID());
        } else if (RPSportsStaticMem::instance()->GetMode() ==
                   RPSportsBaseScene::EMode_Physical) {
            RP_GET_INSTANCE(RPSysSceneCreator)
                ->changeSceneAfterFade(
                    RP_GET_INSTANCE(RPSysSceneCreator)
                        ->getSceneID(static_cast<RPSysSceneCreator::ESportID>(
                            RPSportsStaticMem::instance()->mSport)));
        } else if (RPSportsStaticMem::instance()->GetMode() ==
                   RPSportsBaseScene::EMode_Training) {
            s32 id = RP_GET_INSTANCE(RPSysSceneCreator)
                         ->getSceneID(static_cast<RPSysSceneCreator::ESportID>(
                             RPSportsStaticMem::instance()->mSport));
            RP_GET_INSTANCE(RPSysSceneCreator)->changeSceneAfterFade(id);
        }
    } else {
        RP_GET_INSTANCE(RPSysSceneCreator)
            ->changeSceneAfterFade(
                RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID());
    }
}

/**
 * @brief Changes to the menu, or asks first in the fitness test
 */
void RPSysNunchukCheckScene::ChangePrevScene() {
    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
        RPSysSceneCreator::EPackID_SportsPack) {
        if (RPSportsStaticMem::instance()->GetMode() ==
            RPSportsBaseScene::EMode_Normal) {
            RP_GET_INSTANCE(RPSysSceneCreator)
                ->changeSceneAfterFade(
                    RPSysSceneCreator::ESceneID_RPSportsMainScene);
        } else if (RPSportsStaticMem::instance()->GetMode() ==
                   RPSportsBaseScene::EMode_Physical) {
            mState = EState_QuitWindow;
        } else if (RPSportsStaticMem::instance()->GetMode() ==
                   RPSportsBaseScene::EMode_Training) {
            RP_GET_INSTANCE(RPSysSceneCreator)
                ->changeSceneAfterFade(
                    RPSysSceneCreator::ESceneID_RPSportsTrainingMenuScene);
        }
    } else {
        RP_GET_INSTANCE(RPSysSceneCreator)
            ->changeSceneAfterFade(
                RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID());
    }
}

/**
 * @brief Updates the back button
 * @details The player can point at it and press A, or press B or the - Button
 * anywhere.
 */
void RPSysNunchukCheckScene::UpdateBackButton() {
    const EGG::Vector2f& rPos =
        RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPos();
    EGG::Vector2f pos;
    pos.x = rPos.x;
    pos.y = rPos.y;
    s32 player = RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPlayer();

    if (mpBackButton->IsInside(pos)) {
        if (!mIsBackFocus) {
            mpBackButton->Focus(player);
            mIsBackFocus = true;
        }

        if (EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                ->getNthController(player)
                ->downTrigger(EGG::cCORE_BUTTON_A)) {
            mpBackButton->Push();
            mState = EState_PushBack;
        }
    } else if (mIsBackFocus) {
        mpBackButton->Unfocus();
        mIsBackFocus = false;
    }

    if (EGG_GET_INSTANCE(EGG::CoreControllerMgr)
            ->getNthController(player)
            ->downTrigger(EGG::cCORE_BUTTON_B | EGG::cCORE_BUTTON_MINUS) &&
        mState == EState_Check) {
        mpBackButton->Push();
        mState = EState_PushBack;
    }
}

/**
 * @brief Tests whether the next game needs the Nunchuk
 */
bool RPSysNunchukCheckScene::IsNeedNunchuk() const {
    if (RPSportsStaticMem::instance()->GetMode() ==
        RPSportsBaseScene::EMode_Normal) {
        return GetSportID(RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID()) ==
               RPSysSceneCreator::ESportID_Box;
    }

    return RPSportsStaticMem::instance()->mSport ==
           RPSysSceneCreator::ESportID_Box;
}

/**
 * @brief Gets the sport of a scene
 *
 * @param scene Scene ID
 * @return Sport ID, or -1 if the scene is not a game
 */
int RPSysNunchukCheckScene::GetSportID(s32 scene) const {
    switch (scene) {
    case RPSysSceneCreator::ESceneID_RPBsbScene: {
        return RPSysSceneCreator::ESportID_Bsb;
    }
    case RPSysSceneCreator::ESceneID_RPTnsScene: {
        return RPSysSceneCreator::ESportID_Tns;
    }
    case RPSysSceneCreator::ESceneID_RPGolScene:
    case RPSysSceneCreator::ESceneID_RPGolCourseSelectScene: {
        return RPSysSceneCreator::ESportID_Gol;
    }
    case RPSysSceneCreator::ESceneID_RPBoxScene: {
        return RPSysSceneCreator::ESportID_Box;
    }
    case RPSysSceneCreator::ESceneID_RPBowScene: {
        return RPSysSceneCreator::ESportID_Bow;
    }
    default: {
        return -1;
    }
    }
}

/**
 * @brief Updates the scene
 */
void RPSysNunchukCheckScene::Calculate() {
    // These states do not wait for the fade-in: a skipped scene leaves at once
    switch (mState) {
    case EState_Start: {
        UpdateStart();
        break;
    }
    case EState_Back: {
        ChangePrevScene();
        break;
    }
    case EState_Next: {
        ChangeNextScene();
        break;
    }
    }

    // The others start when the scene is fully visible
    if (isSceneDisplay()) {
        switch (mState) {
        case EState_Check: {
            UpdateCheck();
            UpdateBackButton();
            break;
        }
        case EState_Finish: {
            if (mWaitTimer == 0) {
                mState = EState_Next;
            } else if (mWaitTimer > 0) {
                mWaitTimer--;
            }
            break;
        }
        case EState_PushBack: {
            // The pressed animation has ended
            if (mpBackButton->IsActive()) {
                mState = EState_Back;
            }
            break;
        }
        case EState_QuitWindow: {
            RP_GET_INSTANCE(RPSysSystemWinMgr)
                ->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT,
                                  MSG_QUIT, mpMessage, 0);
            RP_GET_INSTANCE(RPSysSystemWinMgr)->setCursors();
            mState = EState_QuitSelect;
            break;
        }
        case EState_QuitSelect: {
            switch (RP_GET_INSTANCE(RPSysSystemWinMgr)->getResult()) {
            case RPSysSystemWinMgr::RESULT_YES: {
                mState = EState_AbortWindow;
                break;
            }
            case RPSysSystemWinMgr::RESULT_NO: {
                mState = EState_Check;
                break;
            }
            }
            break;
        }
        case EState_AbortWindow: {
            RP_GET_INSTANCE(RPSysSystemWinMgr)
                ->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT,
                                  MSG_ABORT, mpMessage, 0);
            RP_GET_INSTANCE(RPSysSystemWinMgr)->setCursors();
            mState = EState_AbortWait;
            break;
        }
        case EState_AbortWait: {
            if (RP_GET_INSTANCE(RPSysSystemWinMgr)->getResult() !=
                RPSysSystemWinMgr::RESULT_WAIT) {
                RP_GET_INSTANCE(RPSysSceneCreator)
                    ->changeSceneAfterFade(
                        RPSysSceneCreator::ESceneID_RPSportsMainScene);
            }
            break;
        }
        }
    }

    // Layouts
    mpBackButton->Calc();

    for (u8 i = 0; i < PLAYER_MAX; i++) {
        mpPanels[i]->Calc();
    }

    mpLayout->calc();
}

/**
 * @brief Exits the scene
 */
void RPSysNunchukCheckScene::Exit() {
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->fadeActiveCursor();
}

/**
 * @brief Gets the panes, the texts and the animations of the panel
 *
 * @param player Player index
 * @param pAccessor Layout resource accessor
 * @param pLayout Scene layout
 * @param pMessage Messages of common_message.bmg
 */
void RPSysLytNunchukCheck::Load(u16 player, RPSysLytResAccessor* pAccessor,
                                RPSysLayout* pLayout, RPSysMessage* pMessage) {
    mpLayout = pLayout;
    mpMessage = pMessage;

    for (u16 i = 0; i < EAnm_Max; i++) {
        mpAnms[i] = pLayout->createAnmObj(NULL, pAccessor, sAnmNames[i]);
    }

    for (u16 i = 0; i < EPane_Max; i++) {
        mpPanes[i] = pLayout->findPane(sPaneNames[player][i]);
    }

    for (u16 i = 0; i < COLOR_MAX; i++) {
        mpPictures[i] = pLayout->findPicture(sColorNames[player][i]);
        mpPictures[i]->applyPlayerColor(player);
    }

    mpLayout->findTextBox(sOKNames[player])->setMessage(pMessage, MSG_OK, 0);
    mpPlayerName = pLayout->findTextBox(sPlayerNames[player]);
}

/**
 * @brief Hides the panel
 */
inline void RPSysLytNunchukCheck::Reset() {
    mIsActive = false;
    mIsOK = false;
    mIsPrevOK = false;
    mChannel = 0;
    mTimer = 0;
    mpPanes[EPane_Player]->SetVisible(false);
}

/**
 * @brief Plays an animation from the start
 *
 * @return Animation length, in frames
 */
inline int RPSysLytNunchukCheck::PlayAnm(nw4r::lyt::Pane* pPane,
                                         RPSysLytAnmObj* pAnm) {
    mpLayout->unbindAnmObj(pAnm);
    pAnm->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    pAnm->play();
    RPSysLayout::forceBindAnmObjToPane(pAnm, pPane, true);
    return pAnm->getEndFrame() - pAnm->getStartFrame();
}

/**
 * @brief Skips to the end of an animation
 * @details MATCH: Not marked inline, because the constants show that the linker
 * stripped a copy.
 */
void RPSysLytNunchukCheck::PlayAnmEnd(nw4r::lyt::Pane* pPane,
                                      RPSysLytAnmObj* pAnm) {
    mpLayout->unbindAnmObj(pAnm);
    pAnm->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    pAnm->playFromEnd();
    RPSysLayout::forceBindAnmObjToPane(pAnm, pPane, true);
}

/**
 * @brief Shows one frame of an animation
 */
inline void RPSysLytNunchukCheck::StopAnm(nw4r::lyt::Pane* pPane,
                                          RPSysLytAnmObj* pAnm, int frame) {
    mpLayout->unbindAnmObj(pAnm);
    pAnm->init(frame, frame, RPSysFrameCtrl::cPlayMode_OneTime);
    pAnm->stop();
    RPSysLayout::forceBindAnmObjToPane(pAnm, pPane, true);
}

/**
 * @brief Shows the OK mark and hides the LEDs of the controller
 */
inline void RPSysLytNunchukCheck::StartIn() {
    mTimer = PlayAnm(mpPanes[EPane_OK], mpAnms[EAnm_InOK]);
    PlayAnm(mpPanes[EPane_LED], mpAnms[EAnm_InLED]);
}

/**
 * @brief Hides the OK mark and shows the LEDs of the controller
 */
inline void RPSysLytNunchukCheck::StartOut() {
    mTimer = PlayAnm(mpPanes[EPane_OK], mpAnms[EAnm_OutOK]);
    PlayAnm(mpPanes[EPane_LED], mpAnms[EAnm_OutLED]);
}

/**
 * @brief Lights the LED of the player's controller
 * @details The frame of the animation is the number of the controller.
 */
inline void RPSysLytNunchukCheck::UpdateLED() {
    StopAnm(mpPanes[EPane_LED1], mpAnms[EAnm_LED1], mChannel);
    StopAnm(mpPanes[EPane_LED2], mpAnms[EAnm_LED2], mChannel);
    StopAnm(mpPanes[EPane_LED3], mpAnms[EAnm_LED3], mChannel);
    StopAnm(mpPanes[EPane_LED4], mpAnms[EAnm_LED4], mChannel);
}

/**
 * @brief Shows the panel
 *
 * @param ok Whether the controller is set up correctly
 * @param channel Controller channel
 * @param pName Player name
 */
inline void RPSysLytNunchukCheck::Start(bool ok, u8 channel,
                                        const wchar_t* pName) {
    mIsActive = true;
    mIsOK = ok;
    mIsPrevOK = ok;
    mChannel = channel;

    if (ok) {
        PlayAnmEnd(mpPanes[EPane_OK], mpAnms[EAnm_InOK]);
        mTimer = 0;
        PlayAnmEnd(mpPanes[EPane_LED], mpAnms[EAnm_InLED]);
    } else {
        StartOut();
    }

    UpdateLED();
    mpPlayerName->setMessage(mpMessage, MSG_NAME, 0, pName);
    mpPanes[EPane_Player]->SetVisible(true);
}

/**
 * @brief Updates the panel
 * @details When the controller changes, the next animation waits for the end of
 * the last one.
 */
inline void RPSysLytNunchukCheck::Calc() {
    if (!mIsActive) {
        return;
    }

    if (mTimer > 0) {
        mTimer--;
    } else if (mTimer == 0 && mIsOK != mIsPrevOK) {
        mIsPrevOK = mIsOK;

        if (mIsOK) {
            StartIn();
        } else {
            StartOut();
        }

        UpdateLED();
    }
}

// MATCH: Nothing uses the next two functions, but the original keeps their
// strings.

/**
 * @brief Plays the cursor sound effect of the back button
 */
void RPSysNunchukCheckScene::PlayCursorSe() {
    RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe("RP_COMMON_SE_KEY_CURSOR_01");
}

/**
 * @brief Plays the push sound effect of the back button
 */
void RPSysNunchukCheckScene::PlayBackSe() {
    RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe("RP_COMMON_SE_KEY_BACK_01");
}
