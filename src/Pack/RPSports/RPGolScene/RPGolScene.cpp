#include <Pack/RPSports/RPGolScene/RPGolScene.h>

#include <Pack/RPSports/RPGolScene/RPGolMain.h>

RPGolScene::~RPGolScene() {}

/**
 * @brief Creates RPGolMain, which owns the parts of the game
 */
void RPGolScene::OnConfigure() {
    RPGolMain::CreateInstance();
    mpMain = RPGolMain::GetInstance();
    mpMain->Configure();
    mpMain->SetScene(this);
}

void RPGolScene::OnLoadResource() {
    mpMain->LoadResource();
}

void RPGolScene::OnReset() {
    mpMain->Reset();
    mpMain->SetupFirst();
}

void RPGolScene::OnCalculate() {
    mpMain->Calc();
}

void RPGolScene::OnExit() {
    mpMain->Exit();
    RPGolMain::DestroyInstance();
}

void RPGolScene::OnUserDraw() {
    mpMain->UserDraw();
}

void RPGolScene::OnDebugDraw() {}
