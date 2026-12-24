#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPBoxScene/RPBoxAudience.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBallManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCtrl.h>
#include <Pack/RPSports/RPBoxScene/RPBoxField.h>
#include <Pack/RPSports/RPBoxScene/RPBoxGlove.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMain.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMiiManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPosition.h>
#include <Pack/RPSports/RPBoxScene/RPBoxReplay.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSandbag.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>

#include <egg/gfxe/eggShadowTexture.h>

// NOTE: configure.py builds this unit with -inline deferred. Without it, the
// initial values of modes in CalcTraining and CalcMatch are pooled in the wrong
// order.

// Reset uses a variable before it is set (see there). The compiler refuses that
// unless this message is off. The functions are only compiled at the end of the
// file, so it cannot be turned on again. It does not change the code.
#pragma warning off(10185)

// NOTE: The name is a guess. Creating the objects sets it, and other units
// read it.
f32 gRPBoxScale = 1.0f;

void RPBoxObjManager::CreateObjects() {
    mpPosition = new RPBoxPosition();
    mpMiiManager = new RPBoxMiiManager();
    mpField = new RPBoxField();
    mpAudience = new RPBoxAudience();

    for (int i = 0; i < BOXER_ALL_MAX; i++) {
        mpAllBoxers[i] = new RPBoxBoxer(i);
    }

    mpCameraManager = new RPBoxCameraManager();
    mpBallManager = new RPBoxBallManager();
    mpSandbag = new RPBoxSandbag();

    gRPBoxScale = 1.0f;
}

void RPBoxObjManager::ActivateObjects() {
    mpBoxers[0] = mpAllBoxers[0];
    mpBoxers[1] = mpAllBoxers[1];

    switch (RPBoxScene::GetInstance()->GetMain()->GetMode()) {
    case RPBoxMain::EMode_None: {
        mpAudience->Activate();
        break;
    }

    case RPBoxMain::EMode_Single:
    case RPBoxMain::EMode_Versus:
    case RPBoxMain::EMode_Demo: {
        mpBoxers[0]->Activate();
        mpBoxers[1]->Activate();
        mpField->Activate();
        mpAudience->Activate();
        mpCameraManager->Activate();
        break;
    }

    case RPBoxMain::EMode_Mitt:
    case RPBoxMain::EMode_Ball:
    case RPBoxMain::EMode_Sandbag: {
        mpBoxers[1] = mpAllBoxers[BOXER_TRAINER];
        mpBoxers[0]->Activate();
        mpBoxers[1]->Activate();

        if (RPBoxScene::GetInstance()->GetMain()->GetMode() ==
            RPBoxMain::EMode_Ball) {
            mpBallManager->Activate();
        }
        if (RPBoxScene::GetInstance()->GetMain()->GetMode() ==
            RPBoxMain::EMode_Sandbag) {
            mpSandbag->Activate();
        }

        mpField->Activate();
        mpCameraManager->Activate();
        break;
    }

    case RPBoxMain::EMode_6: {
        mpBoxers[0]->Activate();
        mpField->Activate();
        mpCameraManager->Activate();
        break;
    }
    }

    mpMiiManager->Activate();
}

// @bug Mode 6 passes the flags to the boxer without setting them.
void RPBoxObjManager::Reset() {
    RP_DEBUG_STUB_7::Reset();
    mpPosition->Reset();

    u16 flags;

    switch (RPBoxScene::GetInstance()->GetMain()->GetMode()) {
    case RPBoxMain::EMode_Single:
    case RPBoxMain::EMode_Versus:
    case RPBoxMain::EMode_Demo: {
        bool isPlayer;
        s8 view3D;
        s8 view2D;

        for (int i = 0; i < BOXER_MAX; i++) {
            if (RPBoxScene::GetInstance()->GetMain()->GetMode() ==
                    RPBoxMain::EMode_Single ||
                RPBoxScene::GetInstance()->GetMain()->GetMode() ==
                    RPBoxMain::EMode_Demo) {
                if (i == 0) {
                    isPlayer = true;
                    view3D = RPBoxScene::EView_Main;
                    view2D = RPBoxScene::EView_2D;
                } else {
                    isPlayer = false;
                    view3D = -1;
                    view2D = -1;
                }
            } else {
                isPlayer = true;
                view3D = RPBoxScene::EView_Left + i;
                view2D = RPBoxScene::EView_2DLeft + i;
            }

            mpBoxers[i]->SetView(view3D, view2D, isPlayer,
                                 RPBoxBoxer::EFlag_CanDodge |
                                     RPBoxBoxer::EFlag_CanDamage |
                                     RPBoxBoxer::EFlag_UseStamina |
                                     RPBoxBoxer::EFlag_CanPunch);
        }

        mpBoxers[0]->mpOpponent = mpBoxers[1];
        mpBoxers[1]->mpOpponent = mpBoxers[0];
        break;
    }

    case RPBoxMain::EMode_Mitt:
    case RPBoxMain::EMode_Ball:
    case RPBoxMain::EMode_Sandbag: {
        switch (RPBoxScene::GetInstance()->GetMain()->GetMode()) {
        case RPBoxMain::EMode_Mitt: {
            flags = RPBoxBoxer::EFlag_CanPunch | RPBoxBoxer::EFlag_Training;
            break;
        }

        case RPBoxMain::EMode_Ball: {
            flags = RPBoxBoxer::EFlag_ShowHands | RPBoxBoxer::EFlag_Training |
                    RPBoxBoxer::EFlag_SmallGloves;
            break;
        }

        case RPBoxMain::EMode_Sandbag: {
            flags = RPBoxBoxer::EFlag_CanPunch | RPBoxBoxer::EFlag_Training;
            break;
        }
        }

        mpBoxers[0]->SetView(RPBoxScene::EView_Main, RPBoxScene::EView_2D, true,
                             flags);

        if (RPBoxScene::GetInstance()->GetMain()->GetMode() ==
            RPBoxMain::EMode_Sandbag) {
            mpBoxers[0]->mpSandbag = mpSandbag;
        } else {
            mpBoxers[0]->mpOpponent = mpBoxers[1];
        }

        mpBoxers[1]->SetView(-1, -1, false, RPBoxBoxer::EFlag_Training);
        mpBoxers[1]->mpOpponent = mpBoxers[0];

        if (RPBoxScene::GetInstance()->GetMain()->GetMode() ==
            RPBoxMain::EMode_Ball) {
            mpBoxers[1]->mpBallManager = mpBallManager;
        } else if (RPBoxScene::GetInstance()->GetMain()->GetMode() ==
                   RPBoxMain::EMode_Sandbag) {
            mpBoxers[1]->mpSandbag = mpSandbag;
        }
        break;
    }

    case RPBoxMain::EMode_6: {
        mpBoxers[0]->SetView(RPBoxScene::EView_Main, RPBoxScene::EView_2D, true,
                             flags);
        break;
    }

    case RPBoxMain::EMode_None: {
        break;
    }
    }

    for (int i = 0; i < BOXER_MAX; i++) {
        if (mpBoxers[i]->IsActive()) {
            mpBoxers[i]->ResetLate();
        }
    }
}

void RPBoxObjManager::Calc() {
    if (RPBoxScene::GetInstance()->GetReplay()->IsPlay()) {
        return;
    }

    mpPosition->Calc();

    switch (RPBoxScene::GetInstance()->GetMain()->GetMode()) {
    case RPBoxMain::EMode_Single:
    case RPBoxMain::EMode_Versus:
    case RPBoxMain::EMode_Demo: {
        CalcMatch();
        break;
    }

    case RPBoxMain::EMode_Mitt:
    case RPBoxMain::EMode_Ball:
    case RPBoxMain::EMode_Sandbag: {
        CalcTraining();
        break;
    }

    case RPBoxMain::EMode_None: {
        break;
    }
    }

    RP_DEBUG_STUB_7::Calc();
}

void RPBoxObjManager::CalcPhysics() {
    RP_DEBUG_STUB_7::CalcPhysics();

    if (RPBoxScene::GetInstance()->GetReplay()->IsPlay()) {
        return;
    }

    for (int step = 0; step < GetStepNum(); step++) {
        for (int i = 0; i < BOXER_MAX; i++) {
            if (mpBoxers[i]->IsActive()) {
                mpBoxers[i]->CalcCollision();
                mpBoxers[i]->ClearHits();
            }
        }

        if (mpBallManager->IsActive()) {
            mpBallManager->CalcCollision();
        }
        if (mpSandbag->IsActive()) {
            mpSandbag->CalcCollision();
        }
        if (mpField->IsActive()) {
            mpField->CalcCollision();
        }

        if (mpBoxers[0]->IsActive() && mpBoxers[1]->IsActive()) {
            mpBoxers[0]->CollideBoxer(mpBoxers[1], TRUE);
            mpBoxers[1]->CollideBoxer(mpBoxers[0], FALSE);
        }

        for (int i = 0; i < BOXER_MAX; i++) {
            if (mpBoxers[i]->IsActive()) {
                if (mpBoxers[i]->GetNo() == 0) {
                    if (mpSandbag->IsActive()) {
                        mpSandbag->CollideBoxer(mpBoxers[i]);
                    }
                    if (mpBallManager->IsActive()) {
                        mpBallManager->CollideBoxer(mpBoxers[i]);
                    }
                }

                if (mpField->IsActive()) {
                    mpBoxers[i]->CollideField(mpField);
                }
                mpBoxers[i]->CollideSelf();
            }
        }

        if (mpSandbag->IsActive()) {
            mpSandbag->CollideBags();
        }
        if (mpBallManager->IsActive() && step == GetStepNum() - 1) {
            mpBallManager->CollideBalls();
        }

        if (mpField->IsActive()) {
            if (mpSandbag->IsActive()) {
                mpSandbag->CollideField(mpField);
            }
            if (mpBallManager->IsActive()) {
                mpBallManager->CollideField(mpField);
            }
        }

        for (int i = 0; i < BOXER_MAX; i++) {
            if (mpBoxers[i]->IsActive()) {
                mpBoxers[i]->ApplyCollision();
            }
        }

        if (mpField->IsActive()) {
            mpField->ApplyCollision();
        }
        if (mpBallManager->IsActive()) {
            mpBallManager->ApplyCollision();
        }
        if (mpSandbag->IsActive()) {
            mpSandbag->ApplyCollision();
        }
    }
}

void RPBoxObjManager::Entry() {
    RP_DEBUG_STUB_7::Entry();

    // NOTE: The original has code after the call that compiles to nothing. What
    // it tested is a guess.
    if (RPBoxScene::GetInstance()->GetReplay()->IsPlay()) {
        return;
    }
}

void RPBoxObjManager::Exit() {
    RP_DEBUG_STUB_7::Exit();
}

void RPBoxObjManager::CalcMatch() {
    RPBoxBoxer::EMode modes[BOXER_MAX] = {
        static_cast<RPBoxBoxer::EMode>(-1), static_cast<RPBoxBoxer::EMode>(-1)};

    RPBoxMain* pMain = RPBoxScene::GetInstance()->GetMain();
    int frame = pMain->mState.GetFrame();

    switch (pMain->mState.GetState()) {
    case 0: {
        modes[1] = RPBoxBoxer::EMode_Intro;
        modes[0] = RPBoxBoxer::EMode_Intro;
        break;
    }

    case 1: {
        modes[1] = RPBoxBoxer::EMode_RoundStart;
        modes[0] = RPBoxBoxer::EMode_RoundStart;
        break;
    }

    case 2: {
        modes[1] = RPBoxBoxer::EMode_Ready;
        modes[0] = RPBoxBoxer::EMode_Ready;
        break;
    }

    case 3:
    case 4: {
        modes[1] = RPBoxBoxer::EMode_Fight;
        modes[0] = RPBoxBoxer::EMode_Fight;
        break;
    }

    case 6: {
        modes[0] = RPBoxBoxer::EMode_Down;
        modes[1] = RPBoxBoxer::EMode_Down;
        break;
    }

    case 5: {
        modes[1] = RPBoxBoxer::EMode_RoundEnd;
        modes[0] = RPBoxBoxer::EMode_RoundEnd;
        break;
    }

    case 8: {
        modes[1] = RPBoxBoxer::EMode_Judge;
        modes[0] = RPBoxBoxer::EMode_Judge;
        break;
    }

    case 9: {
        if (pMain->mState.GetPrevState() == 8 &&
            pMain->mResult == RPBoxMain::EResult_Draw) {
            break;
        }

        switch (pMain->mResult) {
        case RPBoxMain::EResult_Win0: {
            modes[0] = RPBoxBoxer::EMode_Win;
            modes[1] = RPBoxBoxer::EMode_Lose;
            break;
        }

        case RPBoxMain::EResult_Win1: {
            modes[0] = RPBoxBoxer::EMode_Lose;
            modes[1] = RPBoxBoxer::EMode_Win;
            break;
        }

        case RPBoxMain::EResult_Draw: {
            modes[0] = RPBoxBoxer::EMode_Win;
            modes[1] = RPBoxBoxer::EMode_Win;
            break;
        }
        }
        break;
    }
    }

    if (frame == 0) {
        for (int i = 0; i < BOXER_MAX; i++) {
            if (modes[i] != -1) {
                mpBoxers[i]->mStateMgr.ChangeState(modes[i]);
            }
        }
    }
}

void RPBoxObjManager::CalcTraining() {
    RPBoxBoxer::EMode modes[BOXER_MAX] = {
        static_cast<RPBoxBoxer::EMode>(-1), static_cast<RPBoxBoxer::EMode>(-1)};

    RPBoxScene* pScene = RPBoxScene::GetInstance();
    RPBoxMain* pMain = pScene->GetMain();
    int frame = pMain->mState.GetFrame();

    switch (pMain->mState.GetState()) {
    case RPBoxMain::ETrainingState_Ready: {
        modes[0] = RPBoxBoxer::EMode_Intro;
        modes[1] = RPBoxBoxer::EMode_TrainerWait;
        break;
    }

    case RPBoxMain::ETrainingState_Play: {
        modes[0] = RPBoxBoxer::EMode_Fight;

        switch (pMain->GetMode()) {
        case RPBoxMain::EMode_Mitt: {
            modes[1] = RPBoxBoxer::EMode_Mitt;
            break;
        }

        case RPBoxMain::EMode_Ball: {
            modes[1] = RPBoxBoxer::EMode_Ball;
            break;
        }

        case RPBoxMain::EMode_Sandbag: {
            modes[1] = RPBoxBoxer::EMode_Sandbag;
            break;
        }
        }

        if (frame == 0) {
            GetTraining(pScene->GetMain()->GetMode())->Start();
        }
        break;
    }

    case RPBoxMain::ETrainingState_End: {
        if (frame == 0) {
            modes[0] = RPBoxBoxer::EMode_TrainingEnd;
            if (pMain->GetMode() == RPBoxMain::EMode_Sandbag) {
                modes[1] = RPBoxBoxer::EMode_TrainerWait;
            }
        }
        break;
    }
    }

    if (frame == 0) {
        for (int i = 0; i < BOXER_MAX; i++) {
            if (modes[i] != -1) {
                mpBoxers[i]->mStateMgr.ChangeState(modes[i]);
            }
        }
    }
}

void RPBoxObjManager::Draw() {
    mpAudience->UserDraw();

    switch (RPBoxScene::GetInstance()->GetMain()->GetMode()) {
    case RPBoxMain::EMode_None: {
        mpAudience->UserDrawDemo();
        break;
    }

    case RPBoxMain::EMode_Single:
    case RPBoxMain::EMode_Versus:
    case RPBoxMain::EMode_Mitt:
    case RPBoxMain::EMode_Ball:
    case RPBoxMain::EMode_Sandbag:
    case RPBoxMain::EMode_6:
    case RPBoxMain::EMode_Demo: {
        UserDraw();
        break;
    }
    }

    mpField->UserDraw();
}

void RPBoxObjManager::UserDraw() {
    switch (RPGrpRenderer::GetCurrentViewID()) {
    case RPBoxScene::EView_Main:
    case RPBoxScene::EView_Left:
    case RPBoxScene::EView_Right: {
        switch (RPGrpRenderer::GetDrawPass()) {
        case RPGrpRenderer::RENDERPASS_3DXLU: {
            EGG::ShadowTexture::BeginDrawQuad(EGG::ShadowTexture::Blend_0);

            for (int i = 0; i < BOXER_MAX; i++) {
                if (mpBoxers[i]->IsActive()) {
                    mpBoxers[i]->mpGlove->DrawShadow();
                }
            }

            if (mpSandbag->IsActive()) {
                mpSandbag->UserDraw();
            }
            break;
        }

        case RPGrpRenderer::RENDERPASS_SVBEFORE: {
            break;
        }

        case RPGrpRenderer::RENDERPASS_SV: {
            break;
        }
        }

        if (RPGrpRenderer::GetCurrentViewID() == RPBoxScene::EView_Right) {
            mpBoxers[0]->UserDraw();
            mpBoxers[1]->UserDraw();
        } else {
            mpBoxers[1]->UserDraw();
            mpBoxers[0]->UserDraw();
        }
        break;
    }

    case RPBoxScene::EView_2DLeft:
    case RPBoxScene::EView_2DRight:
    case RPBoxScene::EView_2D: {
        for (int i = 0; i < BOXER_MAX; i++) {
            mpBoxers[i]->UserDraw2D();
        }
        break;
    }
    }
}

RPBoxTraining* RPBoxObjManager::GetTraining(u8 mode) {
    switch (mode) {
    case RPBoxMain::EMode_Mitt: {
        return mpBoxers[1]->mpCtrl;
    }

    case RPBoxMain::EMode_Ball: {
        return mpBallManager;
    }

    case RPBoxMain::EMode_Sandbag: {
        return mpSandbag;
    }

    default: {
        return NULL;
    }
    }
}
