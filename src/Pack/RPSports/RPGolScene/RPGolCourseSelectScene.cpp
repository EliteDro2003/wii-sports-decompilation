#include <Pack/RPSports/RPGolScene/RPGolSelectScene.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/archive/rp_Gol_sound.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytBackButton.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsRenderUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>
#include <Pack/RPUtility/RPUtlLytFrameCursor.h>

#include <egg/core.h>

#include <cstdio>

//! Frames at the start without an effect of the A, B and minus buttons
#define INPUT_WAIT_FRAME 10

// Mounts an archive by name (in RPUtility, no header yet)
extern "C" void RPUtlLayoutSimpleBaseMountArchive(
    EGG::Archive* pArchive, const char* pName, RPSysLytResAccessor* pAccessor);

RPGolCourseSelectScene::~RPGolCourseSelectScene() {}

/**
 * @brief Makes the 2D view, the frame around the selected button and the back
 * button
 */
void RPGolCourseSelectScene::Configure() {
    mpResAccessor = RPSysLytResAccessor::create(NULL);

    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();
    RPGrpScreen* pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    pRenderer->CreateView2D(0, pScreen);
    pRenderer->Configure();

    mpFrameCursor = new RPUtlLytFrameCursor();
    mpBackButton = new RPSportsLytBackButton(1);

    RP_GET_INSTANCE(RPSndAudioMgr)->configureMiniGame(1);
}

/**
 * @brief Loads the layout, its text and the sounds
 */
void RPGolCourseSelectScene::LoadResource() {
    EGG::Archive* pLocal = RPSysResourceManager::LoadGameLocalArchive();
    RPUtlLayoutSimpleBaseMountArchive(pLocal, "golf.arc", mpResAccessor);

    mpLayout =
        RPSysLayout::create(NULL, mpResAccessor, "glfSelectCourse_00.brlyt");
    mpInAnm = mpLayout->createAnmObj(NULL, mpResAccessor,
                                     "glfSelectCourse_00_in_00.brlan");
    mpBgAnm = mpLayout->createAnmObj(NULL, mpResAccessor,
                                     "glfSelectCourse_00_BG_00.brlan");
    mpBgPane = mpLayout->findPane("N_BG_00");

    for (int i = 0; i < COURSE_MAX; i++) {
        Button* pButton = &mButtons[i];
        char name[64];

        pButton->pActiveAnm = mpLayout->createAnmObj(
            NULL, mpResAccessor, "glfSelectCourse_00_active_00.brlan");
        pButton->pPushAnm = mpLayout->createAnmObj(
            NULL, mpResAccessor, "glfSelectCourse_00_push_00.brlan");

        // Pane for the pointer test, and pane that the animations move
        std::sprintf(name, "B_coButton_%02d", i);
        pButton->pBounding = mpLayout->findBounding(name);
        std::sprintf(name, "P_coButton_%02d", i);
        pButton->pPane = mpLayout->findPane(name);
    }

    void* pFile =
        RPSysResourceManager::GetMessageResource("sports_message.bmg");
    RPSysMessage* pMessage = new RPSysMessage(pFile, NULL);

    mpLayout->findTextBox("T_seCo_00")->setMessage(pMessage, 0x5A3C, 0);
    mpLayout->findTextBox("T_seCo_01")->setMessage(pMessage, 0x5A3C, 0);
    mpLayout->findTextBox("T_course_00")->setMessage(pMessage, 0x5A3D, 0);
    mpLayout->findTextBox("T_course_01")->setMessage(pMessage, 0x5A3F, 0);
    mpLayout->findTextBox("T_course_02")->setMessage(pMessage, 0x5A40, 0);
    mpLayout->findTextBox("T_course_03")->setMessage(pMessage, 0x5A41, 0);
    mpLayout->findTextBox("T_3hole_00")->setMessage(pMessage, 0x5A3E, 0);

    mpFrameCursor->Load(
        RP_GET_INSTANCE(RPSysResourceManager)->GetStaticLocalArchive());
    mpBackButton->Load(pLocal);

    RP_GET_INSTANCE(RPSndAudioMgr)->attachArchive("rp_Gol_sound.brsar", false);
    RP_GET_INSTANCE(RPSndAudioMgr)->loadGroup(0u);
}

/**
 * @brief Selects the beginner course, and starts the screen
 * @details The data that the scenes share starts again for a normal game.
 */
void RPGolCourseSelectScene::Reset() {
    unk44 = 0;

    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    pStaticMem->Reset();
    pStaticMem->mMode = RPSportsBaseScene::EMode_Normal;

    mpLayout->reset();
    mIsHide = false;
    mState = EState_Start;
    mIsDecided = false;
    mCursor = 1;
    mLastCursor = 1;
    mTimer = 0;

    RP_GET_INSTANCE(RPSysCursorDrawMgr)->startDpdCheck();
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->createActiveCursor();

    mpFrameCursor->Reset();
    mpFrameCursor->SetFrame(0);

    mpBackButton->Reset();
    mBackState = EBackState_Start;
    mIsBack = false;

    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startStreamOnce(static_cast<unsigned int>(BGM_CourseSelect));
}

/**
 * @brief Handles the input, and updates the buttons
 * @details The player selects a course with the pointer or with the direction
 * buttons. mCursor is -1 while the pointer selects.
 */
void RPGolCourseSelectScene::Calculate() {
    // Remote speaker of the player that holds the pointer
    u32 remote = 0;
    if (RPSysCoreController::getActiveController()->getPlayerNo() == 0) {
        remote = 1 << 0;
    }
    if (RPSysCoreController::getActiveController()->getPlayerNo() == 1) {
        remote = 1 << 1;
    }
    if (RPSysCoreController::getActiveController()->getPlayerNo() == 2) {
        remote = 1 << 2;
    }
    if (RPSysCoreController::getActiveController()->getPlayerNo() == 3) {
        remote = 1 << 3;
    }

    if (mIsHide) {
        return;
    }

    // Play the animation of the screen
    if (mState == EState_Start) {
        mpLayout->unbindAllAnmObj();
        mpLayout->bindAnmObj(mpInAnm);
        mState = EState_In;
        mpInAnm->play();

        RPSysLayout::bindAnmObjToPane(mpBgAnm, mpBgPane);
        mpBgAnm->play();

        for (int i = 0; i < COURSE_MAX; i++) {
            mButtons[i].state = EButtonState_Off;
            mButtons[i].prevState = -1;
        }
    }

    if (mState == EState_In) {
        if (mpInAnm->isFinished()) {
            mState = EState_Wait;
        }
    }

    // Go back with the B or the minus button
    bool isBackKey = false;
    if ((mBackState == EBackState_Wait || mBackState == EBackState_Focus) &&
        !mIsDecided && mTimer > INPUT_WAIT_FRAME &&
        RPSysCoreController::getActiveController()->downTrigger(
            EGG::cCORE_BUTTON_B | EGG::cCORE_BUTTON_MINUS)) {
        isBackKey = true;
        mIsDecided = true;
        mIsBack = true;
        mBackState = EBackState_Push;
        mpBackButton->Push();

        for (int i = 0; i < COURSE_MAX; i++) {
            mButtons[i].state = EButtonState_Off;
        }

        RP_GET_INSTANCE(RPSysCursorDrawMgr)->fadeActiveCursor();
        RP_GET_INSTANCE(RPSysCursorDrawMgr)->finishDpdCheck();
    }

    // Back button on the screen
    switch (mBackState) {
    case EBackState_Start: {
        mpBackButton->Open();
        mBackState = EBackState_In;
        break;
    }

    case EBackState_In: {
        if (mpBackButton->IsWait()) {
            mBackState = EBackState_Wait;
        }
        break;
    }

    case EBackState_Wait: {
        if (mpBackButton->IsInside(
                RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPos())) {
            mpBackButton->Focus(
                RPSysCoreController::getActiveController()->getPlayerNo());
            mBackState = EBackState_Focus;
        } else {
            mpBackButton->Unfocus();
        }
        break;
    }

    case EBackState_Focus: {
        if (!mpBackButton->IsInside(
                RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPos())) {
            mpBackButton->Unfocus();
            mBackState = EBackState_Wait;
        } else {
            mpBackButton->Focus(
                RPSysCoreController::getActiveController()->getPlayerNo());
        }

        mCursor = -1;

        if (RPSysCoreController::getActiveController()->downTrigger(
                EGG::cCORE_BUTTON_A)) {
            mIsDecided = true;
            mIsBack = true;
            mBackState = EBackState_Push;
            mpBackButton->Push();
        }
        break;
    }

    case EBackState_Push: {
        // The back button starts its animation in Calc below, so it is still at
        // rest in the frame of the key
        if (mpBackButton->IsActive() && !isBackKey) {
            mBackState = EBackState_End;
        }
        break;
    }

    case EBackState_End: {
        break;
    }
    }

    // Select a course with the pointer. Without it, mCursor stays selected
    bool isPointed = false;
    if (!mIsDecided) {
        for (int i = 0; i < COURSE_MAX; i++) {
            Button* pButton = &mButtons[i];
            pButton->prevState = pButton->state;

            bool isInside = false;
            if (pButton->pBounding->isInsideBounding(
                    *mpLayout->getDrawInfo(),
                    RP_GET_INSTANCE(RPSysCursorDrawMgr)
                        ->getActiveCursorPos())) {
                isInside = true;
            }

            if (isInside) {
                mCursor = -1;
                isPointed = true;
                pButton->state = EButtonState_On;
                mLastCursor = i;
            } else {
                pButton->state = EButtonState_Off;

                if (mCursor >= 0 && mCursor == i) {
                    pButton->state = EButtonState_On;
                }
            }
        }
    }

    // Decide with the A button
    if (!mIsDecided && mTimer > INPUT_WAIT_FRAME &&
        RPSysCoreController::getActiveController()->downTrigger(
            EGG::cCORE_BUTTON_A)) {
        for (int i = 0; i < COURSE_MAX; i++) {
            Button* pButton = &mButtons[i];
            if (pButton->state == EButtonState_On) {
                pButton->state = EButtonState_Push;
                mIsDecided = true;

                RP_GET_INSTANCE(RPSysCursorDrawMgr)->fadeActiveCursor();
                RP_GET_INSTANCE(RPSysCursorDrawMgr)->finishDpdCheck();
                RP_GET_INSTANCE(RPSndAudioMgr)->stopStream(40);
                break;
            }
        }
    }

    // Move the selection with the direction buttons. After the pointer, the
    // first press only shows the last selection again
    if (!mIsDecided) {
        if (RPSysCoreController::getActiveController()->getCursorTrig() &
                (EGG::cCORE_BUTTON_UP | EGG::cCORE_FSSTICK_UP) ||
            RPSysCoreController::getActiveController()->getCursorTrig() &
                (EGG::cCORE_BUTTON_DOWN | EGG::cCORE_FSSTICK_DOWN) ||
            RPSysCoreController::getActiveController()->getCursorTrig() &
                (EGG::cCORE_BUTTON_LEFT | EGG::cCORE_FSSTICK_LEFT) ||
            RPSysCoreController::getActiveController()->getCursorTrig() &
                (EGG::cCORE_BUTTON_RIGHT | EGG::cCORE_FSSTICK_RIGHT)) {
            if (mCursor == -1) {
                if (!isPointed) {
                    mCursor = mLastCursor;
                }
            } else {
                if (RPSysCoreController::getActiveController()
                        ->getCursorTrig() &
                    (EGG::cCORE_BUTTON_UP | EGG::cCORE_FSSTICK_UP)) {
                    mCursor--;
                }

                if (RPSysCoreController::getActiveController()
                        ->getCursorTrig() &
                    (EGG::cCORE_BUTTON_DOWN | EGG::cCORE_FSSTICK_DOWN)) {
                    mCursor++;
                }

                if (mCursor < 0) {
                    mCursor = COURSE_MAX - 1;
                }

                if (mCursor >= COURSE_MAX) {
                    mCursor = 0;
                }

                mLastCursor = mCursor;
            }

            if (mCursor >= 0) {
                mButtons[mCursor].state = EButtonState_On;
            }
        }
    }

    // Animations and sounds of the buttons that changed
    for (int i = 0; i < COURSE_MAX; i++) {
        Button* pButton = &mButtons[i];
        if (pButton->prevState != pButton->state) {
            mpLayout->unbindAnmObj(pButton->pActiveAnm);
            mpLayout->unbindAnmObj(pButton->pPushAnm);

            if (pButton->state == EButtonState_On) {
                RPSysLayout::forceBindAnmObjToPane(pButton->pActiveAnm,
                                                   pButton->pPane);
                pButton->pActiveAnm->play();
                pButton->pActiveAnm->setRate(1.0f);

                if (mTimer != 0) {
                    RP_GET_INSTANCE(RPSndAudioMgr)
                        ->startSystemSeWithRemote(
                            static_cast<unsigned int>(SE_TR_Gol_Cursol),
                            remote);
                }

                // Only the pointer rumbles
                if (mCursor == -1) {
                    RPSysCoreController::getActiveController()->rumble(
                        RPSysCoreController::cRumblePattern_Cursor);
                }
            }

            if (pButton->state == EButtonState_Off) {
                RPSysLayout::forceBindAnmObjToPane(pButton->pActiveAnm,
                                                   pButton->pPane);
                pButton->pActiveAnm->playFromEnd();
                pButton->pActiveAnm->setRate(-1.0f);
            }

            if (pButton->state == EButtonState_Push) {
                RPSysLayout::forceBindAnmObjToPane(pButton->pPushAnm,
                                                   pButton->pPane);
                pButton->pPushAnm->play();

                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSeWithRemote(
                        static_cast<unsigned int>(
                            SE_TR_Common_Sports_DecideBig),
                        remote);
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSeWithRemote(
                        static_cast<unsigned int>(
                            SE_TR_Common_Sports_DecideBig_TVSP),
                        remote);
            }

            pButton->prevState = pButton->state;
        }
    }

    // Change the scene after the animation of the button
    if (mIsDecided) {
        if (mIsBack) {
            if (mBackState == EBackState_End) {
                RP_GET_INSTANCE(RPSysSceneCreator)
                    ->changeSceneAfterFade(
                        RPSysSceneCreator::ESceneID_RPSportsMainScene);
            }
        } else {
            for (int i = 0; i < COURSE_MAX; i++) {
                Button* pButton = &mButtons[i];
                if (pButton->state == EButtonState_Push &&
                    pButton->pPushAnm->isFinished()) {
                    // Nine holes, beginner, intermediate or expert
                    if (i == 0) {
                        RPSportsStaticMem::instance()->SetGolCourse(0);
                    }
                    if (i == 1) {
                        RPSportsStaticMem::instance()->SetGolCourse(1);
                    }
                    if (i == 2) {
                        RPSportsStaticMem::instance()->SetGolCourse(2);
                    }
                    if (i == 3) {
                        RPSportsStaticMem::instance()->SetGolCourse(3);
                    }

                    RPSportsStaticMem::instance()->mNextHole = 0;
                    RP_GET_INSTANCE(RPSysSceneCreator)
                        ->changeSceneAfterFade(
                            RPSysSceneCreator::ESceneID_RPGolScene);
                    break;
                }
            }
        }
    }

    // Frame around the course that the direction buttons selected
    if (mCursor >= 0 && !mIsDecided) {
        mpFrameCursor->SetTarget(mButtons[mCursor].pBounding);

        if (mButtons[mCursor].state == EButtonState_Push) {
            mpFrameCursor->SetEnable(false);
        } else {
            mpFrameCursor->SetEnable(true);
        }
    } else {
        mpFrameCursor->SetEnable(false);
    }

    mpFrameCursor->Calc();
    mpBackButton->Calc();
    mpLayout->calc();
    mTimer++;
}

/**
 * @brief Draws the layouts, in the 2D pass of the first view
 */
void RPGolCourseSelectScene::UserDraw() {
    if (RPSportsRenderUtility::GetCurrentViewID() == 0 &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D &&
        !mIsHide) {
        mpLayout->draw();
        mpBackButton->Draw();
        mpFrameCursor->Draw();
    }
}

void RPGolCourseSelectScene::Exit() {
    mpBackButton->VF_0x18();
    RP_GET_INSTANCE(RPSndAudioMgr)->changeScene();
}
