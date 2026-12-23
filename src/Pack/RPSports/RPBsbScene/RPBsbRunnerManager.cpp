#include <Pack/RPSports/RPBsbScene/RPBsbRunnerManager.h>

#include <Pack/RPSports/RPBsbScene/RPBsbField.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielder.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSequenceVs.h>
#include <Pack/RPUtility/RPUtlMath.h>

// The original has an empty static initializer. What it is for is a guess.
static nw4r::math::VEC3 sUnused[2] = {nw4r::math::VEC3(), nw4r::math::VEC3()};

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

void RPBsbRunnerManager::SetRunner(int, int no, RPBsbFielder* pRunner) {
    mpRunners[no] = pRunner;
}

void RPBsbRunnerManager::Reset() {
    mStep = cStep_Wait;
}

void RPBsbRunnerManager::ResetRunners() {
    RPUtlVec3 zero(0.0f, 0.0f, 0.0f);

    for (int i = 0; i < cRunnerNum; i++) {
        RPBsbFielder* pRunner = mpRunners[i];
        pRunner->Reset();
        pRunner->unk170 = zero;
    }

    mIsRunning = false;
}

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

void RPBsbRunnerManager::CalcView() {
    for (int i = 0; i < cRunnerNum; i++) {
        RPBsbFielder* pRunner = mpRunners[i];

        if (pRunner != NULL && pRunner->IsRunner()) {
            pRunner->CalcRunnerFace();
        }
    }
}

void RPBsbRunnerManager::ResetPosition() {
    nw4r::math::VEC3 pos = mpField->GetBatterPos(mTeam);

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

void RPBsbRunnerManager::StartRun(int batter, int num, BOOL forced) {
    mIsRunning = true;
    FindRunner(batter)->StartBaseRun(num);

    if (forced) {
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

bool RPBsbRunnerManager::IsMarkedRunning() {
    RPBsbFielder* pRunner;

    for (int i = 0; i < cRunnerNum; i++) {
        pRunner = mpRunners[i];

        if (pRunner->IsRunning() && pRunner->unk3FF) {
            return true;
        }
    }

    return false;
}
