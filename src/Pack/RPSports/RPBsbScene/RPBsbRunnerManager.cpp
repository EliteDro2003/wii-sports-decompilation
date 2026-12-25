#include <Pack/RPSports/RPBsbScene/RPBsbRunnerManager.h>

#include <Pack/RPSports/RPBsbScene/RPBsbField.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielder.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSequenceVs.h>
#include <Pack/RPUtility/RPUtlMath.h>

// MATCH: The original has an empty static initializer. What it is for is a
// guess.
static nw4r::math::VEC3 sUnused[2] = {nw4r::math::VEC3(), nw4r::math::VEC3()};

//! Frames until the end of the play, once IsRunning is false for all runners. It
//! is still true for a moment after a runner reaches his base.
static f32 END_DELAY = 50.0f;

RPBsbRunnerManager::RPBsbRunnerManager()
    : mStep(cStep_Wait),
      mTeam(0),
      mTimer(0.0f),
      mIsRunning(false),
      mpField(NULL),
      mpSequence(NULL) {
    for (int i = 0; i < cRunnerNum; i++) {
        mpRunners[i] = NULL;
    }
}

RPBsbRunnerManager::~RPBsbRunnerManager() {}

void RPBsbRunnerManager::SetField(RPBsbField* pField) {
    mpField = pField;
}

/**
 * @brief Sets one of the nine runners. The first parameter (team) is not used.
 */
void RPBsbRunnerManager::SetRunner(int, int no, RPBsbFielder* pRunner) {
    mpRunners[no] = pRunner;
}

void RPBsbRunnerManager::Reset() {
    mStep = cStep_Wait;
}

/**
 * @brief Clears the state of all runners and turns their gravity off
 */
void RPBsbRunnerManager::ResetRunners() {
    RPUtlVec3 zero(0.0f, 0.0f, 0.0f);

    for (int i = 0; i < cRunnerNum; i++) {
        RPBsbFielder* pRunner = mpRunners[i];
        pRunner->Reset();
        pRunner->mAccel = zero;
    }

    mIsRunning = false;
}

/**
 * @brief Moves all runners and ends the play when they have arrived
 *
 * @param step Time in frames
 */
void RPBsbRunnerManager::Calc(f32 step) {
    BOOL running = FALSE;

    for (int i = 0; i < cRunnerNum; i++) {
        RPBsbFielder* pRunner = mpRunners[i];
        pRunner->MoveRunner(step);

        if (pRunner->IsRunning()) {
            running = TRUE;
        }
    }

    switch (mStep) {
    case cStep_Wait: {
        if (running) {
            mpSequence->StartRunCamera();
            mStep++;
        }
        break;
    }

    case cStep_Run: {
        if (!running) {
            mStep++;
            mTimer = 0.0f;
        }
        break;
    }

    case cStep_End: {
        if (mTimer > END_DELAY) {
            mpSequence->EndPlay();
            mIsRunning = false;
            mStep = cStep_Wait;
        }
        break;
    }
    }

    mTimer += step;
}

/**
 * @brief Draws the players who are on a base or between the bases
 */
void RPBsbRunnerManager::CalcView() {
    for (int i = 0; i < cRunnerNum; i++) {
        RPBsbFielder* pRunner = mpRunners[i];

        if (pRunner != NULL && pRunner->IsRunner()) {
            pRunner->CalcRunnerFace();
        }
    }
}

/**
 * @brief Puts all runners at the bench of their team
 */
void RPBsbRunnerManager::ResetPosition() {
    RPUtlVec3 pos = mpField->GetBenchPos(mTeam);

    EGG::Matrix34f mtx;
    RPUtlMath::Identity(&mtx);
    mtx._03 = pos.x;
    mtx._13 = pos.y;
    mtx._23 = pos.z;

    for (int i = 0; i < cRunnerNum; i++) {
        RPBsbFielder* pRunner = mpRunners[i];
        pRunner->SetMtx(mtx);
        pRunner->ResetLastPos();
    }
}

/**
 * @brief Sends the batter and the runners to the next bases
 *
 * @param batter RPBsbAvatar::mPlayerNo of the batter
 * @param num Number of bases to run
 * @param forced Whether only the runners that the batter pushes on run, for a
 * walk. Otherwise all runners run.
 */
void RPBsbRunnerManager::StartRun(int batter, int num, BOOL forced) {
    mIsRunning = true;
    FindRunner(batter)->StartBaseRun(num);

    if (forced) {
        // From first base up to the first base that is free
        for (int base = 1; base <= 3; base++) {
            BOOL found = FALSE;

            for (int i = 0; i < cRunnerNum; i++) {
                RPBsbFielder* pRunner = mpRunners[i];

                if (base == pRunner->mBase) {
                    pRunner->StartBaseRun(num);
                    found = TRUE;
                    break;
                }
            }

            if (!found) {
                break;
            }
        }
    } else {
        for (int i = 0; i < cRunnerNum; i++) {
            RPBsbFielder* pRunner = mpRunners[i];

            if (pRunner->IsRunner()) {
                pRunner->StartBaseRun(num);
            }
        }
    }
}

/**
 * @brief Tests whether a run scores in this frame
 * @details TRUE for one frame per run, while the runner is on the way from
 * third base to the home base.
 */
bool RPBsbRunnerManager::IsRunScored() {
    RPBsbFielder* pRunner;

    for (int i = 0; i < cRunnerNum; i++) {
        pRunner = mpRunners[i];

        if (pRunner->IsRunning() && pRunner->mIsRunScored) {
            return true;
        }
    }

    return false;
}
