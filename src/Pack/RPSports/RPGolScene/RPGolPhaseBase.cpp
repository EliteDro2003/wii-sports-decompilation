#include <Pack/RPSports/RPGolScene/RPGolPhaseBase.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPGolScene/RPGolMain.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPSportsCommon.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytGameStart.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerIntro.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsScore.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>

#include <climits>

static inline GXColor GetWhite() {
    return (GXColor){255, 255, 255, 255};
}

RPGolPhaseBase::~RPGolPhaseBase() {}

void RPGolPhaseBase::Reset() {
    mStep = 0;
    mStepInit = true;
}

void RPGolPhaseBase::BeginStep() {
    mStepIndex = 0;
}

BOOL RPGolPhaseBase::IsStep() const {
    return mStepIndex == mStep;
}

BOOL RPGolPhaseBase::Step() {
    return mStepIndex++ == mStep;
}

BOOL RPGolPhaseBase::NextStep() {
    mStepInit = true;
    mStep++;
    return TRUE;
}

BOOL RPGolPhaseBase::StepFrame(int frame, bool end) {
    BOOL active;

    if (!Step()) {
        active = FALSE;
    } else {
        if (mStepInit) {
            mStepTimer = frame;
            mStepInit = false;
        }

        if (--mStepTimer < 0) {
            mStepInit = true;
            mStep++;
            active = FALSE;
        } else {
            if (end) {
                mStepTimer = -1;
            }
            active = TRUE;
        }
    }

    return active;
}

BOOL RPGolPhaseBase::StepWhile(bool condition, bool end) {
    BOOL active;

    if (!Step()) {
        active = FALSE;
    } else {
        if (mStepInit) {
            mStepInit = false;
            mStepTimer = INT_MAX;
        }

        if (--mStepTimer < 0 || !condition) {
            mStepInit = true;
            mStep++;
            active = FALSE;
        } else {
            if (end) {
                mStepTimer = -1;
            }
            active = TRUE;
        }
    }

    return active;
}

void RPGolPhaseBase::StartWipe() {
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();
    pWipe->StartFade(2, 0, GetWhite());
}

BOOL RPGolPhaseBase::IsWipeEnd() {
    return RPSportsBaseScene::GetInstance()->GetWipeText3D()->IsFadeEnd();
}

void RPGolPhaseBase::OpenPlayerIntro() {
    RPSportsBaseScene::GetInstance()->GetLytPlayerIntro()->Open();
}

bool RPGolPhaseBase::IsPlayerIntroClosed() {
    return RPSportsBaseScene::GetInstance()->GetLytPlayerIntro()->IsClosed();
}

void RPGolPhaseBase::StartGameStart(u32 type) {
    RPSportsBaseScene::GetInstance()->GetLytGameStart()->Start(type);
}

bool RPGolPhaseBase::IsGameStartEnd() {
    return !RPSportsBaseScene::GetInstance()->GetLytGameStart()->IsPlaying();
}

void RPGolPhaseBase::EndGameStart() {
    RPSportsBaseScene::GetInstance()->GetLytGameStart()->End();
}

bool RPGolPhaseBase::IsGameStartEnd2() {
    return !RPSportsBaseScene::GetInstance()->GetLytGameStart()->IsPlaying();
}

bool RPGolPhaseBase::IsPressA() {
    return RPGolPlayerManager::GetInstance()
        ->GetCurrentPlayer()
        ->GetController()
        ->downTrigger(EGG::cCORE_BUTTON_A);
}

void RPGolPhaseBase::EndTraining(int physicalScore, int score0, int score1) {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();

    RPGolMain::GetInstance()->SetStop(true);
    RPGolMain::GetInstance()->SetUnk11(true);

    RPGrpModelManager::GetCurrent()
        ->GetDrawPathManager(0)
        ->GetDrawPathSV()
        ->Off();

    if (pStaticMem->GetMode() != RPSportsBaseScene::EMode_Physical) {
        RPSportsScore score;
        score.SetValue(0, score0);
        score.SetValue(1, score1);
        RPSportsPlayerMgr::GetInstance()->SetScore(score, -1);
        RPSportsBaseScene::GetInstance()->StartTrainingResult();
    } else {
        pStaticMem->SetCurrentPhysicalScore(physicalScore);
        pStaticMem->ChangePhysicalScene();
    }
}
