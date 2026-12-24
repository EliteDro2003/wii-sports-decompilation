#include <Pack/RPSports/RPTnsScene/RPTnsScene.h>

#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>

#include <revolution/WPAD.h>

RPTnsScene::~RPTnsScene() {}

/**
 * @brief Creates the managers of the game
 */
void RPTnsScene::OnConfigure() {
    RPTnsMain::CreateInstance();
    mpMain = RPTnsMain::GetInstance();
    mpMain->Configure();
}

void RPTnsScene::OnLoadResource() {
    mpMain->LoadArchive();
    mpMain->LoadResource();
}

void RPTnsScene::OnReset() {
    mpMain->Reset();
}

/**
 * @brief Updates the game for one frame, with four ball steps
 *
 * @details In a pause only the views, the models and the layouts are updated.
 */
void RPTnsScene::OnCalculate() {
    if (mpMain->IsPause()) {
        mpMain->CalcView();
        return;
    }

    mpMain->PreCalc();
    for (int i = 3; i >= 0; i--) {
        mpMain->SubCalc();
    }
    mpMain->Calc();
    mpMain->CalcView();
}

/**
 * @brief Deletes the managers and stops the rumble of every remote
 */
void RPTnsScene::OnExit() {
    RPTnsMain::DestroyInstance();

    for (int i = WPAD_MAX_CONTROLLERS - 1; i >= 0; i--) {
        WPADControlMotor(i, WPAD_MOTOR_STOP);
    }
}

void RPTnsScene::OnUserDraw() {
    mpMain->UserDraw();
}

void RPTnsScene::OnDebugDraw() {}

void RPTnsScene::pauseCallBack(bool enter) {
    mpMain->PauseCallBack(enter);
}
