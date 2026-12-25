#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraBase.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraChanger.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraNormal.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCurve.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMain.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

/**
 * @brief Gets the default color
 */
inline GXColor GetDefaultColor() {
    GXColor color = {128, 128, 128, 128};
    return color;
}

//! Scene of the replay camera for each replay
static const u8 REPLAY_SCENES[] = {
    RPBoxCameraReplay::EScene_First, RPBoxCameraReplay::EScene_Second,
    RPBoxCameraDemo::EScene_None, RPBoxCameraDemo::EScene_None};

/**
 * @brief Gets how far a value is between two others
 */
inline f32 GetRatio(f32 value, f32 start, f32 end) {
    if (value <= start) {
        return 0.0f;
    }
    if (value >= end) {
        return 1.0f;
    }
    return (value - start) / (end - start);
}

/**
 * @brief Turns the views on that a split needs, and all others off
 * @details The layouts over the whole screen are always on.
 */
void RPBoxCameraChanger::SetSplit(ESplit split) {
    if (mSplit == split) {
        return;
    }

    RPGrpRenderer::GetCurrent()
        ->GetView(RPBoxScene::EView_Audience)
        ->DisableSysCalc();
    RPGrpRenderer::GetCurrent()
        ->GetView(RPBoxScene::EView_HallScreen)
        ->DisableSysCalc();
    RPGrpRenderer::GetCurrent()
        ->GetView(RPBoxScene::EView_Main)
        ->DisableSysCalc();
    RPGrpRenderer::GetCurrent()
        ->GetView(RPBoxScene::EView_Left)
        ->DisableSysCalc();
    RPGrpRenderer::GetCurrent()
        ->GetView(RPBoxScene::EView_Right)
        ->DisableSysCalc();
    RPGrpRenderer::GetCurrent()
        ->GetView(RPBoxScene::EView_2DLeft)
        ->DisableSysCalc();
    RPGrpRenderer::GetCurrent()
        ->GetView(RPBoxScene::EView_2DRight)
        ->DisableSysCalc();
    RPGrpRenderer::GetCurrent()
        ->GetView(RPBoxScene::EView_2D)
        ->DisableSysCalc();

    RPGrpRenderer::GetCurrent()->GetView(RPBoxScene::EView_2D)->EnableSysCalc();

    // Views of the split, with their cameras
    switch (split) {
    case ESplit_None: {
        break;
    }

    case ESplit_Capture: {
        RPGrpRenderer::GetCurrent()
            ->GetView(RPBoxScene::EView_Audience)
            ->EnableSysCalc();
        break;
    }

    case ESplit_Manager: {
        // The slide of RPSportsWipeText3D turns the halves on
        RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();

        for (u8 i = 0; i < 2; i++) {
            u8 view = RPBoxScene::EView_Left + i;

            pRenderer->GetView(view)->AttachCamera(RPBoxScene::GetInstance()
                                                       ->GetObjManager()
                                                       ->GetCameraManager()
                                                       ->mpSplits[i]);
            RPBoxScene::GetInstance()
                ->GetObjManager()
                ->GetCameraManager()
                ->mpSplits[i]
                ->SetScreen(pRenderer->GetView(view)->GetScreen());
        }
        break;
    }

    case ESplit_Whole: {
        RPGrpRenderer::GetCurrent()
            ->GetView(RPBoxScene::EView_HallScreen)
            ->EnableSysCalc();
        RPGrpRenderer::GetCurrent()
            ->GetView(RPBoxScene::EView_Main)
            ->EnableSysCalc();

        RPGrpRenderer::GetCurrent()
            ->GetView(RPBoxScene::EView_Main)
            ->AttachCamera(mViews[0].pCamera);
        mViews[0].pScreen =
            RPBoxScene::GetInstance()->GetScreen(RPBoxScene::EView_Main);
        mViews[0].pFrom->SetScreen(mViews[0].pScreen);
        break;
    }

    case ESplit_Half: {
        RPGrpRenderer::GetCurrent()
            ->GetView(RPBoxScene::EView_Left)
            ->EnableSysCalc();
        RPGrpRenderer::GetCurrent()
            ->GetView(RPBoxScene::EView_Right)
            ->EnableSysCalc();
        RPGrpRenderer::GetCurrent()
            ->GetView(RPBoxScene::EView_2DLeft)
            ->EnableSysCalc();
        RPGrpRenderer::GetCurrent()
            ->GetView(RPBoxScene::EView_2DRight)
            ->EnableSysCalc();

        RPGrpRenderer::GetCurrent()
            ->GetView(RPBoxScene::EView_Left)
            ->AttachCamera(mViews[0].pCamera);
        mViews[0].pScreen =
            RPBoxScene::GetInstance()->GetScreen(RPBoxScene::EView_Left);
        mViews[0].pFrom->SetScreen(mViews[0].pScreen);

        RPGrpRenderer::GetCurrent()
            ->GetView(RPBoxScene::EView_Right)
            ->AttachCamera(mViews[1].pCamera);
        mViews[1].pScreen =
            RPBoxScene::GetInstance()->GetScreen(RPBoxScene::EView_Right);
        mViews[1].pFrom->SetScreen(mViews[1].pScreen);
        break;
    }

    case ESplit_Training: {
        RPGrpRenderer::GetCurrent()
            ->GetView(RPBoxScene::EView_Main)
            ->EnableSysCalc();

        RPGrpRenderer::GetCurrent()
            ->GetView(RPBoxScene::EView_Main)
            ->AttachCamera(mViews[0].pCamera);
        mViews[0].pScreen =
            RPBoxScene::GetInstance()->GetScreen(RPBoxScene::EView_Main);
        mViews[0].pFrom->SetScreen(mViews[0].pScreen);
        break;
    }
    }

    mSplit = split;
}

/**
 * @brief Starts the scene for the result, and waits for its end
 * @details The scene of a draw ends only when another one starts.
 */
void RPBoxCameraChanger::CalcResult() {
    RPBoxCameraDemo* pDemo = RPBoxScene::GetInstance()
                                 ->GetObjManager()
                                 ->GetCameraManager()
                                 ->mpEvent;

    if (mTime == 0.0f) {
        SetSplit(ESplit_Whole);
        RPBoxScene::GetInstance()->SetXluSnap(FALSE);
        mViews[0].pTo = pDemo;
        mViews[0].ratio = 1.0f;

        RPBoxMain* pMain = RPBoxScene::GetInstance()->GetMain();
        if (pMain->mResult == RPBoxMain::EResult_Draw) {
            pDemo->StartScene(RPBoxCameraEvent::EScene_Draw);
        } else if (pMain->mResult == RPBoxMain::EResult_Win0 ||
                   (pMain->GetMode() == RPBoxMain::EMode_Versus &&
                    pMain->mResult == RPBoxMain::EResult_Win1)) {
            pDemo->StartScene(RPBoxCameraEvent::EScene_Win);
        } else {
            pDemo->StartScene(RPBoxCameraEvent::EScene_Lose);
        }
    } else if (pDemo->GetScene() == RPBoxCameraDemo::EScene_None) {
        mStateMgr.ChangeState(EState_Normal);
    }
}

/**
 * @brief Gives the matrix and the angle of view of its cameras to a view
 */
void RPBoxCameraChanger::CalcView(int view) {
    View& rView = mViews[view];

    if (rView.pScreen == NULL) {
        return;
    }

    const nw4r::math::MTX34* pTo = &rView.pTo->GetViewMtx();
    const nw4r::math::MTX34* pFrom = &rView.pFrom->GetViewMtx();
    nw4r::math::MTX34 mtx;

    // MATCH: The matrix is at the start of the camera, so this tests the camera
    if (pTo != NULL && rView.ratio > 0.0f) {
        f32 ratio = RPBoxCurve::Calc(rView.ratio, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f,
                                     0.0f);

        if (ratio <= 0.0f) {
            PSMTXCopy(*pFrom, mtx);
        } else if (ratio >= 1.0f) {
            PSMTXCopy(*pTo, mtx);
        } else {
            RPBoxMtxLerp(&mtx, ratio, pFrom, pTo);
        }

        rView.pScreen->SetFovy(RPBoxLerp(rView.ratio, rView.pFrom->GetFovy(),
                                         rView.pTo->GetFovy()));
    } else {
        PSMTXCopy(*pFrom, mtx);
        rView.pScreen->SetFovy(rView.pFrom->GetFovy());
    }

    rView.pCamera->SetAnmViewMtx(mtx);
    rView.pCamera->CalcMatrix();
}

void RPBoxCameraChanger::SetState(EState state) {
    mStateMgr.ChangeState(state);
}

void RPBoxCameraChanger::UserDraw() {}

/**
 * @brief Updates the views after everything else has moved
 */
void RPBoxCameraChanger::CalcCamera() {
    for (int i = 0; i < VIEW_MAX; i++) {
        CalcView(i);
    }
}

/**
 * @brief Runs the state: picks the views and starts the scenes
 */
void RPBoxCameraChanger::Calc() {
    mStateMgr.Calc();
    mTime = static_cast<int>(mStateMgr.GetFrame()) *
            RPUtlDohObjMgrBase::GetFrameStep();

    if (mTime == 0.0f) {
        mPhase.Reset(0);
    }

    if (mTime == 0.0f && mStateMgr.GetState() != EState_Normal) {
        mIsDone = false;
    } else {
        mIsDone |= mStateMgr.GetNextState() == EState_Normal ||
                   mStateMgr.GetState() == EState_Normal;
    }

    mPhase.Calc();

    switch (mStateMgr.GetState()) {
    case EState_Normal:
    case EState_5:
    case EState_6: {
        break;
    }

    case EState_Intro: {
        if (mTime == 0.0f) {
            mViews[0].ratio = 1.0f;
            SetSplit(ESplit_Manager);
            RPBoxScene::GetInstance()->SetXluSnap(FALSE);
            RPBoxScene::GetInstance()
                ->GetObjManager()
                ->GetCameraManager()
                ->mpSplits[0]
                ->StartScene(RPBoxCameraSplit::EScene_Intro);
            RPBoxScene::GetInstance()
                ->GetObjManager()
                ->GetCameraManager()
                ->mpSplits[1]
                ->StartScene(RPBoxCameraSplit::EScene_Intro);
        }
        break;
    }

    case EState_RoundStart:
    case EState_3: {
        RPBoxCameraDemo* pDemo = RPBoxScene::GetInstance()
                                     ->GetObjManager()
                                     ->GetCameraManager()
                                     ->mpEvent;

        if (mTime == 0.0f) {
            mViews[0].pTo = pDemo;
            mViews[0].ratio = 1.0f;
            pDemo->StartScene(RPBoxCameraEvent::EScene_RoundStart);
            SetSplit(ESplit_Whole);
            RPBoxScene::GetInstance()->SetXluSnap(FALSE);
        } else if (pDemo->IsFinishScene(
                       RPBoxCameraEvent::EScene_RoundStart)) {
            mStateMgr.ChangeState(EState_Normal);
        }
        break;
    }

    case EState_Ready: {
        if (mTime == 0.0f) {
            if (RPBoxScene::GetInstance()->GetMain()->GetMode() ==
                RPBoxMain::EMode_Versus) {
                SetSplit(ESplit_Half);
            } else {
                SetSplit(ESplit_Whole);
            }

            RPBoxScene::GetInstance()->SetXluSnap(TRUE);
            mViews[0].ratio = 0.0f;
            mViews[1].ratio = 0.0f;
        }

        mStateMgr.ChangeState(EState_Normal);
        break;
    }

    case EState_Judge: {
        RPBoxCameraDemo* pDemo = RPBoxScene::GetInstance()
                                     ->GetObjManager()
                                     ->GetCameraManager()
                                     ->mpEvent;

        if (mTime == 0.0f) {
            SetSplit(ESplit_Whole);
            RPBoxScene::GetInstance()->SetXluSnap(FALSE);
            pDemo->StartScene(RPBoxCameraEvent::EScene_Judge);
            mViews[0].pTo = pDemo;
            mViews[0].ratio = 1.0f;
        }

        if (pDemo->IsFinishScene(RPBoxCameraEvent::EScene_Judge)) {
            mStateMgr.ChangeState(EState_Normal);
        }
        break;
    }

    case EState_Result: {
        CalcResult();
        break;
    }

    case EState_Winner: {
        RPBoxCameraDemo* pDemo = RPBoxScene::GetInstance()
                                     ->GetObjManager()
                                     ->GetCameraManager()
                                     ->mpEvent;

        if (mTime == 0.0f) {
            SetSplit(ESplit_Whole);
            RPBoxScene::GetInstance()->SetXluSnap(FALSE);
            mViews[0].pTo = pDemo;
            mViews[0].ratio = 1.0f;
            pDemo->StartScene(RPBoxCameraEvent::EScene_Winner);
        } else if (pDemo->GetScene() == RPBoxCameraDemo::EScene_None) {
            mStateMgr.ChangeState(EState_Normal);
        }
        break;
    }

    case EState_Replay: {
        RPBoxCameraDemo* pReplay = RPBoxScene::GetInstance()
                                       ->GetObjManager()
                                       ->GetCameraManager()
                                       ->mpReplay;

        if (mTime == 0.0f) {
            SetSplit(ESplit_Whole);
            pReplay->StartScene(REPLAY_SCENES[RPBoxScene::GetInstance()
                                                  ->GetMain()
                                                  ->mReplayIndex]);
            RPBoxScene::GetInstance()->SetXluSnap(FALSE);
            mViews[0].pTo = pReplay;
            mViews[0].ratio = 1.0f;
        } else {
            mStateMgr.ChangeState(EState_Normal);
        }
        break;
    }

    case EState_TrainingIntro: {
        RPBoxCameraDemo* pDemo = RPBoxScene::GetInstance()
                                     ->GetObjManager()
                                     ->GetCameraManager()
                                     ->mpEvent;

        if (mTime == 0.0f) {
            SetSplit(ESplit_Training);
            pDemo->StartScene(RPBoxCameraEvent::EScene_Training);
            RPBoxScene::GetInstance()->SetXluSnap(FALSE);
            mViews[0].pTo = pDemo;
            mViews[0].ratio = 1.0f;
        } else if (pDemo->IsFinishScene(
                       RPBoxCameraEvent::EScene_Training)) {
            mStateMgr.ChangeState(EState_Normal);
        }
        break;
    }

    case EState_Training: {
        if (mTime == 0.0f) {
            SetSplit(ESplit_Whole);
            RPBoxScene::GetInstance()->SetXluSnap(TRUE);
            mViews[0].ratio = 0.0f;
        }

        mStateMgr.ChangeState(EState_Normal);
        break;
    }

    case EState_ResultScreen: {
        RPBoxCameraDemo* pDemo = RPBoxScene::GetInstance()
                                     ->GetObjManager()
                                     ->GetCameraManager()
                                     ->mpEvent;

        if (mTime == 0.0f) {
            SetSplit(ESplit_Whole);
            pDemo->StartScene(RPBoxCameraEvent::EScene_Turn);
            RPBoxScene::GetInstance()->SetXluSnap(FALSE);
            mViews[0].pTo = pDemo;
            mViews[0].ratio = 1.0f;
        }
        break;
    }
    }

    // Move the picture to the side while the controls are explained, then back
    if (RPBoxScene::GetInstance()->GetMain()->IsExplaining()) {
        if (static_cast<u32>(
                RPBoxScene::GetInstance()->GetMain()->mState.GetFrame()) == 0) {
            mExplainFrame = 0;
        } else {
            mExplainFrame++;
            if (mExplainFrame >= 60) {
                mExplainFrame = 60;
            }
        }
    } else if (mExplainFrame != 0) {
        mExplainFrame--;
    }

    RPBoxScene::GetInstance()
        ->GetView(RPBoxScene::EView_Main)
        ->GetScreen()
        ->SetOffsetX(70.0f * GetRatio(mExplainFrame, 0.0f, 60.0f));

    // The cameras need the screen to convert positions
    for (int i = 0; i < VIEW_MAX; i++) {
        if (mViews[i].pFrom != NULL) {
            mViews[i].pFrom->SetScreen(mViews[i].pScreen);
        }
        if (mViews[i].pTo != NULL) {
            mViews[i].pTo->SetScreen(mViews[i].pScreen);
        }
    }
}

/**
 * @brief Goes back to the cameras behind the boxers, and shows only layouts
 * @details Before the mode is known, the textures of the spectators are drawn
 * too.
 */
void RPBoxCameraChanger::Reset() {
    mViews[0].ratio = 0.0f;
    mViews[0].pFrom =
        RPBoxScene::GetInstance()->GetObjManager()->GetBoxer(0)->mpCamera;
    mViews[0].pTo = NULL;
    mViews[0].pScreen = NULL;

    mViews[1].ratio = 0.0f;
    mViews[1].pFrom =
        RPBoxScene::GetInstance()->GetObjManager()->GetBoxer(1)->mpCamera;
    mViews[1].pTo = NULL;
    mViews[1].pScreen = NULL;

    switch (RPBoxScene::GetInstance()->GetMain()->GetMode()) {
    case RPBoxMain::EMode_None: {
        SetSplit(ESplit_Capture);
        break;
    }

    case RPBoxMain::EMode_Single:
    case RPBoxMain::EMode_Versus:
    case RPBoxMain::EMode_Mitt:
    case RPBoxMain::EMode_Ball:
    case RPBoxMain::EMode_Sandbag:
    case RPBoxMain::EMode_6:
    case RPBoxMain::EMode_Demo: {
        SetSplit(ESplit_None);
        break;
    }

    case RPBoxMain::EMode_8: {
        SetSplit(ESplit_None);
        break;
    }
    }

    RPGrpRenderer::GetCurrent()
        ->GetView(RPBoxScene::EView_HallScreen)
        ->AttachCamera(RPBoxScene::GetInstance()
                           ->GetObjManager()
                           ->GetCameraManager()
                           ->mpHallScreen);

    mStateMgr.Reset(EState_Normal);
    mPhase.Reset(0);
    mTime = 0.0f;
    mColor = GetDefaultColor();
    mIsDone = false;
    mExplainFrame = 0;
}

RPBoxCameraChanger::RPBoxCameraChanger() : mSplit(ESplit_None), unk64(0) {
    for (int i = 0; i < VIEW_MAX; i++) {
        mViews[i].pCamera = new RPGrpCamera();
        mViews[i].pCamera->SetCameraType(RPGrpCamera::ECameraType_Anm);
        mViews[i].ratio = 0.0f;
        mViews[i].pFrom = NULL;
        mViews[i].pTo = NULL;
        mViews[i].pScreen = NULL;
    }
}
