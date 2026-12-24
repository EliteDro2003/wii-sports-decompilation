#include <Pack/RPSports/RPSportsCommon.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallScore2D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLayoutManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytCamera.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytPosSelect.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytText.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytTrainingPoint.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytTrainingRemains.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytVsScore.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMiss2D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsNameIcon2D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsServerIcon2D.h>

RPTnsLayoutManager::~RPTnsLayoutManager() {}

/**
 * @brief Creates the layouts that the game needs
 */
RPTnsLayoutManager::RPTnsLayoutManager() {
    mpMiss = NULL;
    mpServerIcon = NULL;
    mpBallScore = NULL;
    mpLytVsScore = NULL;
    mpLytPosSelect = NULL;
    mpLytTrainingPoint = NULL;
    mpLytTrainingRemains = NULL;
    mpLytText = NULL;
    mpNameIcon = NULL;
    mpLytCamera = NULL;

    mpLayouts = new RPTnsRingList<RPTnsLytBase*>(LAYOUT_MAX);

    // Layouts of the game mode
    switch (RPTnsConfig::GetInstance()->GetGameMode()) {
    case RPTnsConfig::EGameMode_Vs: {
        mpNameIcon = new RPTnsNameIcon2D();
        mpLayouts->PushBack(mpNameIcon);
        mpServerIcon = new RPTnsServerIcon2D();
        mpLayouts->PushBack(mpServerIcon);
        mpMiss = new RPTnsMiss2D();
        mpLayouts->PushBack(mpMiss);
        mpBallScore = new RPTnsBallScore2D();
        mpLayouts->PushBack(mpBallScore);
        mpLytVsScore = new RPTnsLytVsScore();
        mpLayouts->PushBack(mpLytVsScore);
        mpLytPosSelect = new RPTnsLytPosSelect();
        mpLayouts->PushBack(mpLytPosSelect);
        mpLytText = new RPTnsLytText();
        mpLayouts->PushBack(mpLytText);
        mpLytCamera = new RPTnsLytCamera();
        mpLayouts->PushBack(mpLytCamera);
        break;
    }

    case RPTnsConfig::EGameMode_Renzoku: {
        mpMiss = new RPTnsMiss2D();
        mpLayouts->PushBack(mpMiss);
        break;
    }

    case RPTnsConfig::EGameMode_Neraiuchi: {
        mpMiss = new RPTnsMiss2D();
        mpLayouts->PushBack(mpMiss);
        break;
    }

    case RPTnsConfig::EGameMode_Kabeuchi: {
        mpServerIcon = new RPTnsServerIcon2D();
        mpLayouts->PushBack(mpServerIcon);
        mpMiss = new RPTnsMiss2D();
        mpLayouts->PushBack(mpMiss);
        break;
    }
    }

    // The training and the fitness test share their game modes, but not this
    // layout
    switch (RPSportsBaseScene::GetInstance()->GetMode()) {
    case RPSportsBaseScene::EMode_Training: {
        mpLytTrainingPoint = new RPTnsLytTrainingPoint();
        mpLayouts->PushBack(mpLytTrainingPoint);
        break;
    }

    case RPSportsBaseScene::EMode_Physical: {
        mpLytTrainingRemains = new RPTnsLytTrainingRemains();
        mpLayouts->PushBack(mpLytTrainingRemains);
        break;
    }
    }
}

/**
 * @brief Loads the files of every layout
 */
void RPTnsLayoutManager::LoadResource() {
    mpLayouts->Rewind();

    RPTnsLytBase* pLayout;
    while ((pLayout = mpLayouts->Next()) != NULL) {
        pLayout->LoadResource();
    }
}

/**
 * @brief Resets every layout
 */
void RPTnsLayoutManager::Reset() {
    mpLayouts->Rewind();

    RPTnsLytBase* pLayout;
    while ((pLayout = mpLayouts->Next()) != NULL) {
        pLayout->Reset();
    }
}

/**
 * @brief Runs the game logic of every layout
 * @details It stops together with the rest of the game logic. See RPTnsLytBase.
 */
void RPTnsLayoutManager::Calc() {
    mpLayouts->Rewind();

    RPTnsLytBase* pLayout;
    while ((pLayout = mpLayouts->Next()) != NULL) {
        pLayout->Calculate();
    }
}

/**
 * @brief Updates the animations and panes of every layout, in every frame
 */
void RPTnsLayoutManager::CalcView() {
    mpLayouts->Rewind();

    RPTnsLytBase* pLayout;
    while ((pLayout = mpLayouts->Next()) != NULL) {
        pLayout->Update();
    }
}

/**
 * @brief Draws every layout
 */
void RPTnsLayoutManager::UserDraw() {
    mpLayouts->Rewind();

    RPTnsLytBase* pLayout;
    while ((pLayout = mpLayouts->Next()) != NULL) {
        pLayout->Draw();
    }
}

/**
 * @brief Tells every layout that the game is paused or continued
 *
 * @param enter Whether the pause starts
 */
void RPTnsLayoutManager::PauseCallBack(bool enter) {
    mpLayouts->Rewind();

    RPTnsLytBase* pLayout;
    while ((pLayout = mpLayouts->Next()) != NULL) {
        pLayout->OnPause(enter);
    }
}
