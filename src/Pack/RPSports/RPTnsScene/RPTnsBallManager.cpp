#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjPool.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>

#include <nw4r/math.h>

/**
 * @brief Constructor
 */
RPTnsBallManager::RPTnsBallManager() {
    switch (RPTnsConfig::GetInstance()->GetGameMode()) {
    case RPTnsConfig::EGameMode_Vs:
        mBallNum = 50;
        break;

    default:
        mBallNum = 50;
        break;
    }

    mpPool = new RPTnsObjPool<RPTnsBall>(mBallNum);

    int i = mBallNum - 1;
    do {
        mpPool->Get(i)->mpManager = this;
    } while (--i >= 0);

    mSize.radius = 1.25f;
    mSize.radiusSq = mSize.radius * mSize.radius;
    mSize.diameter = 2.5f;
    mSize.diameterSq = mSize.diameter * mSize.diameter;
    mSize.distPerDegree = 2.0f * NW4R_MATH_PI * mSize.radius / 360.0f;
    mSize.degreePerDist = 360.0f / (2.0f * NW4R_MATH_PI * mSize.radius);
    mpRecord = NULL;
}

/**
 * @brief Loads the model and the shadow of every ball
 */
void RPTnsBallManager::LoadResource() {
    int i = mBallNum - 1;
    do {
        mpPool->Get(i)->LoadResource();
    } while (--i >= 0);
}

/**
 * @brief Creates the record of the models for the replay
 *
 * @param frames Number of frames that fit in the record
 * @param pModel Model of any ball
 */
void RPTnsBallManager::CreateRecord(u16 frames, RPGrpModel* pModel) {
    mpRecord = new RPGrpModelRecord(frames, pModel);
    mpRecord->Clear();
}

/**
 * @brief Puts every ball back in the pool and resets it
 */
void RPTnsBallManager::Reset() {
    mpPool->FreeAll();

    int i = mBallNum - 1;
    do {
        mpPool->Get(i)->Reset();
    } while (--i >= 0);
}

/**
 * @brief Does the same as Reset, at the start of a point
 */
void RPTnsBallManager::ReleaseAll() {
    mpPool->FreeAll();

    int i = mBallNum - 1;
    do {
        mpPool->Get(i)->Reset();
    } while (--i >= 0);
}

void RPTnsBallManager::PreCalc() {
    RPTnsBall* pBall;
    mpPool->Rewind();
    while ((pBall = mpPool->Next()) != NULL) {
        pBall->PreCalc();
    }
}

/**
 * @brief Moves the balls in use by one step
 */
void RPTnsBallManager::SubCalc() {
    RPTnsBall* pBall;
    mpPool->Rewind();
    while ((pBall = mpPool->Next()) != NULL) {
        pBall->SubCalc();
    }

    CollideBalls();
}

/**
 * @brief Updates the balls in use, and then the model of every ball
 */
void RPTnsBallManager::Calc() {
    RPTnsBall* pBall;
    mpPool->Rewind();
    while ((pBall = mpPool->Next()) != NULL) {
        pBall->Calc();
    }

    int i = mBallNum - 1;
    do {
        mpPool->Get(i)->CalcModel();
    } while (--i >= 0);
}

/**
 * @brief Enters the models of the visible balls for drawing
 */
void RPTnsBallManager::CalcModel() {
    int i = mBallNum - 1;
    do {
        mpPool->Get(i)->Entry();
    } while (--i >= 0);
}

void RPTnsBallManager::DrawShadow() {
    int i = mBallNum - 1;
    do {
        mpPool->Get(i)->DrawShadow();
    } while (--i >= 0);
}

/**
 * @brief Calls RPTnsBall::Draw, which is empty
 */
void RPTnsBallManager::Draw() {
    RPTnsBall* pBall;
    mpPool->Rewind();
    while ((pBall = mpPool->Next()) != NULL) {
        pBall->Draw();
    }
}

/**
 * @brief Takes a ball from the pool
 * @details When every ball is in use, it takes back one of them first.
 *
 * @return New ball with the state RPTnsBall::EState_None, or NULL
 */
RPTnsBall* RPTnsBallManager::CreateBall() {
    RPTnsBall* pBall = mpPool->Alloc();

    if (pBall == NULL) {
        // Take the slow dead ball that is the farthest away. The search starts
        // with the newest ball, whatever its state.
        RPTnsBall* pIt;
        mpPool->Rewind();
        while ((pIt = mpPool->Next()) != NULL) {
            if (pBall == NULL || (pIt->mState == RPTnsBall::EState_Dead &&
                                  pIt->mSpeedRate < 0.1f &&
                                  pIt->mPos.z < pBall->mPos.z)) {
                pBall = pIt;
            }
        }

        if (pBall == NULL) {
            return NULL;
        }

        ReleaseBall(pBall);
        pBall = mpPool->Alloc();
    }

    pBall->Reset();
    pBall->mIsActive = TRUE;
    return pBall;
}

/**
 * @brief Puts a ball back in the pool, also for the players that follow it
 */
void RPTnsBallManager::ReleaseBall(RPTnsBall* pBall) {
    pBall->mIsActive = FALSE;
    RPTnsMain::GetInstance()->GetPlayerManager()->RemoveBall(pBall, FALSE);
    mpPool->Free(pBall);
}

/**
 * @brief Gets the newest ball in use, or NULL
 */
RPTnsBall* RPTnsBallManager::GetFirstBall() const {
    return mpPool->GetFirst();
}

/**
 * @brief Collides the dead balls with each other
 */
void RPTnsBallManager::CollideBalls() {
    int i = mBallNum - 1;
    do {
        mpPool->Get(i)->ClearCollision();
    } while (--i >= 0);

    i = mBallNum - 1;
    do {
        RPTnsBall* pBall = mpPool->Get(i);
        if (!pBall->mIsActive || pBall->mState != RPTnsBall::EState_Dead) {
            continue;
        }

        int j = i - 1;
        do {
            RPTnsBall* pOther = mpPool->Get(j);
            if (pOther->mIsActive &&
                pOther->mState == RPTnsBall::EState_Dead) {
                pBall->CollideBall(pOther);
            }
        } while (--j >= 0);
    } while (--i >= 1);

    i = mBallNum - 1;
    do {
        mpPool->Get(i)->ApplyCollision();
    } while (--i >= 0);
}
