#include <Pack/RPSports/RPSportsCommon.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLayoutManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytCamera.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytPosSelect.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytText.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytTrainingPoint.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytTrainingRemains.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytVsScore.h>
#include <Pack/RPSports/RPTnsScene/RPTnsServerIcon2D.h>

// TODO: use RPTnsMiss2D.h
class RPTnsMiss2D : public RPTnsLytBase {
public:
    RPTnsMiss2D();

private:
    u8 mData[0xC - sizeof(RPTnsLytBase)]; // at 0x8
};

// TODO: use RPTnsBallScore2D.h
class RPTnsBallScore2D : public RPTnsLytBase {
public:
    RPTnsBallScore2D();

private:
    u8 mData[0x14 - sizeof(RPTnsLytBase)]; // at 0x8
};

// TODO: use RPTnsNameIcon2D.h
class RPTnsNameIcon2D : public RPTnsLytBase {
public:
    RPTnsNameIcon2D();

private:
    u8 mData[0x20 - sizeof(RPTnsLytBase)]; // at 0x8
};

RPTnsLayoutManager::~RPTnsLayoutManager() {}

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

void RPTnsLayoutManager::LoadResource() {
    mpLayouts->Rewind();

    RPTnsLytBase* pLayout;
    while ((pLayout = mpLayouts->Next()) != NULL) {
        pLayout->LoadResource();
    }
}

void RPTnsLayoutManager::Reset() {
    mpLayouts->Rewind();

    RPTnsLytBase* pLayout;
    while ((pLayout = mpLayouts->Next()) != NULL) {
        pLayout->Reset();
    }
}

void RPTnsLayoutManager::Calc() {
    mpLayouts->Rewind();

    RPTnsLytBase* pLayout;
    while ((pLayout = mpLayouts->Next()) != NULL) {
        pLayout->Calculate();
    }
}

void RPTnsLayoutManager::CalcView() {
    mpLayouts->Rewind();

    RPTnsLytBase* pLayout;
    while ((pLayout = mpLayouts->Next()) != NULL) {
        pLayout->Update();
    }
}

void RPTnsLayoutManager::UserDraw() {
    mpLayouts->Rewind();

    RPTnsLytBase* pLayout;
    while ((pLayout = mpLayouts->Next()) != NULL) {
        pLayout->Draw();
    }
}

void RPTnsLayoutManager::PauseCallBack(bool enter) {
    mpLayouts->Rewind();

    RPTnsLytBase* pLayout;
    while ((pLayout = mpLayouts->Next()) != NULL) {
        pLayout->OnDebugDraw(enter);
    }
}
