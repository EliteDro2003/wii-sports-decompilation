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

/**
 * @brief Goes back to the first step
 */
void RPGolPhaseBase::Reset() {
    mStep = 0;
    mStepInit = true;
}

/**
 * @brief Goes back to the start of the list, at the start of Calc
 */
void RPGolPhaseBase::BeginStep() {
    mStepIndex = 0;
}

/**
 * @brief Tests whether the next step is active, but stays at its place in the
 * list
 */
BOOL RPGolPhaseBase::IsStep() const {
    return mStepIndex == mStep;
}

/**
 * @brief Tests whether the next step is active, and moves on in the list
 */
BOOL RPGolPhaseBase::Step() {
    return mStepIndex++ == mStep;
}

/**
 * @brief Ends the active step
 *
 * @return Always TRUE, so that a condition can call it after Step
 */
BOOL RPGolPhaseBase::NextStep() {
    mStepInit = true;
    mStep++;
    return TRUE;
}

/**
 * @brief Keeps the next step active for a number of frames
 *
 * @param frame Length of the step. With 0 it ends at once
 * @param end Whether to end the step early, in the next frame
 * @return Whether the step is active. FALSE also in the frame in which it ends,
 * so that the next step can start
 */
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

/**
 * @brief Keeps the next step active while a condition holds
 *
 * @param condition Whether the step goes on. FALSE ends it at once
 * @param end Whether to end the step in the next frame anyway
 * @return Whether the step is active. FALSE also in the frame in which it ends,
 * so that the next step can start
 */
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

/**
 * @brief Starts a fade from the current picture to the next one
 * @details The first frame of the fade captures the picture. The sequences wait
 * for it with StepFrame(1, false) before they change the scene.
 */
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

/**
 * @brief Shows the "Start" caption, and starts the music after a delay
 *
 * @param bgmID Sound ID of the music
 */
void RPGolPhaseBase::StartGameStart(u32 bgmID) {
    RPSportsBaseScene::GetInstance()->GetLytGameStart()->Start(bgmID);
}

/**
 * @brief Tests whether the "Start" caption is gone
 */
bool RPGolPhaseBase::IsGameStartEnd() {
    return !RPSportsBaseScene::GetInstance()->GetLytGameStart()->IsPlaying();
}

/**
 * @brief Shows the "Finish" caption
 */
void RPGolPhaseBase::StartFinish() {
    RPSportsBaseScene::GetInstance()->GetLytGameStart()->End();
}

/**
 * @brief Tests whether the "Finish" caption is gone
 */
bool RPGolPhaseBase::IsFinishEnd() {
    return !RPSportsBaseScene::GetInstance()->GetLytGameStart()->IsPlaying();
}

/**
 * @brief Tests whether the current player pressed the A Button in this frame
 */
bool RPGolPhaseBase::IsPressA() {
    return RPGolPlayerManager::GetInstance()
        ->GetCurrentPlayer()
        ->GetController()
        ->downTrigger(EGG::cCORE_BUTTON_A);
}

/**
 * @brief Stops the game, and shows the result of a training game or goes on
 * with the fitness test
 * @details The fitness test changes to the preview of the next event, or to the
 * results after the last one.
 *
 * @param physicalScore Score of the fitness test. The training does not use it
 * @param score0 Result of the training: points, distance or cleared holes
 * @param score1 Second value of the training score. Only Onepat sets it: 1 for
 * a perfect game of a player without a platinum medal, otherwise 0
 */
void RPGolPhaseBase::EndTraining(int physicalScore, int score0, int score1) {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();

    RPGolMain::GetInstance()->SetStop(true);
    RPGolMain::GetInstance()->SetHideGauge(true);

    // Shadow volumes, the shadows of the balls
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
