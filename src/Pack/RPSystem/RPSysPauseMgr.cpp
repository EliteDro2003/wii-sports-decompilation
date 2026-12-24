#include <Pack/RPSystem/RPSysPauseMgr.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPKernel/RPSysPauseMenu.h>
#include <Pack/RPSystem/RPSysPlayerMgr.h>
#include <Pack/RPSystem/RPSysScene.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>
#include <Pack/RPSystem/RPSysSceneMgr.h>

#if defined(PACK_SPORTS)
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#endif

RP_SINGLETON_IMPL_EX(RPSysPauseMgr);

/**
 * @brief Loads the pause menu layout
 */
void RPSysPauseMgr::createLayout() {
    mpPauseMenu->createLayout();
}

/**
 * @brief Resets the manager state
 */
void RPSysPauseMgr::init() {
    mFlags.makeAllZero();
    mAccSampleIdx = 0;

    for (int i = 0; i < RP_MAX_CONTROLLERS; i++) {
        for (int j = 0; j < cAccSampleNum; j++) {
            mAccSpeed[i][j] = 0.0f;
        }
    }
}

/**
 * @brief Updates the pause state
 */
void RPSysPauseMgr::update() {
    // Record how much each remote moves
    for (int i = 0; i < RP_GET_INSTANCE(RPSysPlayerMgr)->getRemoteNum(); i++) {
        mAccSpeed[i][mAccSampleIdx] =
            RP_GET_CORE_CTRL(i)->getCoreStatus()->acc_speed;
    }

    if (++mAccSampleIdx >= cAccSampleNum) {
        mAccSampleIdx = 0;
    }

    if (isPause()) {
        // The choice was made, and the scene is about to change
        if (!RP_GET_INSTANCE(RPSysSceneMgr)
                 ->getCurrentSceneRP()
                 ->isSceneChangeEnable()) {
            return;
        }

        switch (mpPauseMenu->update()) {
        case RPSysPauseMenu::EButton_Continue: {
            RP_GET_INSTANCE(RPSysSceneMgr)
                ->getCurrentSceneRP()
                ->pauseCallBack(false);
            RP_GET_INSTANCE(RPSndAudioMgr)->exitPause();
            mFlags.resetBit(cFlag_Pause);
            break;
        }

        case RPSysPauseMenu::EButton_Retry: {
            RP_GET_INSTANCE(RPSysSceneMgr)
                ->getCurrentSceneRP()
                ->pauseCallBack(false);
            RP_GET_INSTANCE(RPSndAudioMgr)->exitPause();

#if defined(PACK_SPORTS)
            s32 mode = RPSportsStaticMem::instance()->GetMode();
            s32 scene = RP_GET_INSTANCE(RPSysSceneMgr)->getCurrentSceneID();

            if (mode == RPSportsBaseScene::EMode_Normal &&
                scene == RPSysSceneCreator::ESceneID_RPGolScene) {

                // In Golf, the players choose the course again
                RP_GET_INSTANCE(RPSysSceneCreator)
                    ->changeSceneAfterFade(
                        RPSysSceneCreator::ESceneID_RPGolCourseSelectScene);
                break;
            }
#endif
            // Start the same scene again
            RP_GET_INSTANCE(RPSysSceneCreator)->changeSceneAfterFade(-1, true);
            break;
        }

        case RPSysPauseMenu::EButton_Quit: {
            RP_GET_INSTANCE(RPSysSceneMgr)
                ->getCurrentSceneRP()
                ->pauseCallBack(false);
            RP_GET_INSTANCE(RPSndAudioMgr)->exitPause();

            // Leave for the menu that the game was started from
#if defined(PACK_SPORTS)
            if (RPSportsStaticMem::instance()->GetMode() ==
                RPSportsBaseScene::EMode_Training) {

                RP_GET_INSTANCE(RPSysSceneCreator)
                    ->changeSceneAfterFade(
                        RPSysSceneCreator::ESceneID_RPSportsTrainingMenuScene);
            } else {
                RP_GET_INSTANCE(RPSysSceneCreator)
                    ->changeSceneAfterFade(
                        RPSysSceneCreator::ESceneID_RPSportsMainScene);
            }
#elif defined(PACK_PARTY)
            RP_GET_INSTANCE(RPSysSceneCreator)
                ->changeSceneAfterFade(
                    RPSysSceneCreator::ESceneID_RPPartyMainScene);
#endif
            break;
        }
        }
    } else {
        checkPauseStart();
    }
}

/**
 * @brief Draws the pause menu
 */
void RPSysPauseMgr::draw() {
    if (isPause()) {
        mpPauseMenu->draw();
    }
}

/**
 * @brief Tests whether the specified controller has been held still for the
 * last half second
 *
 * @param chan Controller channel
 */
bool RPSysPauseMgr::isStable(s32 chan) const {
    for (int i = 0; i < cAccSampleNum; i++) {
        if (mAccSpeed[chan][i] > 0.2f) {
            return false;
        }
    }

    return true;
}

/**
 * @brief Tests whether the specified controller can open the pause menu
 *
 * @param chan Controller channel
 */
inline bool RPSysPauseMgr::isPauseEnable(s32 chan) const {
#if defined(PACK_SPORTS)
    if (RPSportsBaseScene::GetInstance() != NULL &&
        !RPSportsBaseScene::GetInstance()->IsPauseEnable()) {

        return false;
    }
#endif

    return isStable(chan);
}

/**
 * @brief Opens the pause menu if a player has requested it
 * @details If several players press the Plus button in the same frame, only the
 * first one in player order counts. The scene must be a game or the course
 * select of Golf (EExitType_Standard).
 */
void RPSysPauseMgr::checkPauseStart() {
    if (!RP_GET_INSTANCE(RPSysSceneMgr)
             ->getCurrentSceneRP()
             ->isSceneChangeEnable()) {
        return;
    }

    s32 player = -1;
    s32 chan = -1;

    for (int i = 0; i < RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayerNum(); i++) {
        s32 playerChan = RP_GET_INSTANCE(RPSysPlayerMgr)->getChannel(i);

        if (RP_GET_CORE_CTRL(playerChan)->isCoreBaseDevice() &&
            RP_GET_CORE_CTRL(playerChan)->downTrigger(WPAD_BUTTON_PLUS)) {

            player = i;
            chan = playerChan;
            break;
        }
    }

    if (player >= 0 && chan >= 0 &&
        RP_GET_INSTANCE(RPSysSceneCreator)
                ->getExitType(
                    RP_GET_INSTANCE(RPSysSceneMgr)->getCurrentSceneID()) ==
            RPSysSceneCreator::EExitType_Standard &&
        isPauseEnable(chan)) {

        RP_GET_INSTANCE(RPSysSceneMgr)
            ->getCurrentSceneRP()
            ->pauseCallBack(true);
        RPSysCoreController::stopMotorAll();
        RP_GET_INSTANCE(RPSndAudioMgr)->enterPause();

        mFlags.setBit(cFlag_Pause);
        mpPauseMenu->start();
        mpPauseMenu->setPlayer(player);

        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startPauseSe("RP_COM_GAME_SE_PAUSE_01_CTSP",
                           "RP_COM_GAME_SE_PAUSE_01_TVSP", true, player);
    }
}

/**
 * @brief Constructor
 *
 * @param pHeap Parent heap
 */
RPSysPauseMgr::RPSysPauseMgr(EGG::Heap* pHeap)
    : mpParentHeap(pHeap), mpPauseMenu(new RPSysPauseMenu()) {

    init();
}

/**
 * @brief Destructor
 */
RPSysPauseMgr::~RPSysPauseMgr() {
    delete mpPauseMenu;
}
