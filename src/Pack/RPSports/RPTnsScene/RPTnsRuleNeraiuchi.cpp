#include <Pack/RPSports/RPTnsScene/RPTnsRuleNeraiuchi.h>

#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLayoutManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMiss2D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjPool.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPole.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>

#include <nw4r/math.h>

//! Largest number of balls that the training counts
static const int HIT_NUM_MAX = 999;
//! Frames to show the text for a lost ball
static const int MISS_TEXT_TIME = 160;
//! Frames after a hit on a pole until the audience takes it as a miss
static const int POLE_TIME = 5;

//! Sounds of the audience, see rp_Tns_sound.h
static const unsigned int SE_POLE_GOAL = 0x37; //!< SE_TR_KANSEI_ODOROKI_SMALL
//! SE_TR_KANSEI_Hit_OK_Area_Pole
static const unsigned int SE_POLE_MISS = 0x3C;
//! SE_TR_KANSEI_NeraiUchi_CourtOut
static const unsigned int SE_BALL_LOST = 0x3E;

// MATCH: The functions are in reverse address order (-inline deferred).

RPTnsRuleNeraiuchi::~RPTnsRuleNeraiuchi() {}

RPTnsRuleNeraiuchi::RPTnsRuleNeraiuchi() {}

/**
 * @brief Clears the counters
 */
void RPTnsRuleNeraiuchi::OnReset() {
    mHitNum = 0;
    mServeNum = cBallNum;
    mRemainNum = cBallNum;
    mMissNum = 0;
    mScore = 0.0f;
    mTimer = 0;
}

/**
 * @brief Finds the balls that can't get into the goal anymore, and plays the
 * sound for a ball that hit a pole
 */
void RPTnsRuleNeraiuchi::Calc() {
    RPTnsBallManager* pManager = RPTnsMain::GetInstance()->GetBallManager();
    RPTnsPole* pPole = RPTnsMain::GetInstance()->GetObjManager()->GetPole();

    // Balls that bounced twice, so they are slow or roll
    pManager->mpPool->Rewind();
    RPTnsBall* pBall;
    while ((pBall = pManager->mpPool->Next()) != NULL) {
        if (pBall->mBoundNum < 2) {
            continue;
        }

        if (pBall->mState == RPTnsBall::EState_Shot) {
            if (mState == EState_End) {
                continue;
            }

            // Where is the ball in two seconds? It is a miss when it is still
            // in front of the goal then, and stands still or comes back. A ball
            // that gets behind the goal may take up to 100 bounces
            nw4r::math::VEC3 pos;
            nw4r::math::VEC3 vel;
            pBall->Predict(480, &pos, &vel);

            if (!pPole->IsBehindGoal(&pos)) {
                if (vel.z >= 0.0f || nw4r::math::VEC3Len(&vel) <= 0.01f) {
                    NotifyBallEvent(pBall, EEvent_MissTarget);
                }
            } else if (pBall->mBoundNum > 100) {
                NotifyBallEvent(pBall, EEvent_MissTarget);
                pBall->Stop();
            }
        } else if (pBall->mVelocity.z < 0.0f &&
                   nw4r::math::VEC3Len(&pBall->mVelocity) <= 0.01f) {
            // Any other ball that only creeps to the far end
            pBall->Stop();
        }
    }

    // Balls that fly out at a side, or come back before the goal, are a miss at
    // once. The part of the court where the player stands (Z = 122) is left out
    pManager->mpPool->Rewind();
    RPTnsBall* pBall2;
    while ((pBall2 = pManager->mpPool->Next()) != NULL) {
        if (pBall2->mState == RPTnsBall::EState_Shot &&
            pBall2->GetPos().z <= 80.0f) {
            if ((pBall2->GetPos().x >= 80.0f && pBall2->mVelocity.x >= 0.01f) ||
                (pBall2->GetPos().x <= -80.0f &&
                 pBall2->mVelocity.x <= -0.01f) ||
                (pBall2->GetPos().z >= -100.0f &&
                 pBall2->mVelocity.z >= 0.01f)) {
                NotifyBallEvent(pBall2, EEvent_MissTarget);
            }
        }
    }

    // The ball hit a pole and did not get into the goal in time
    if (mState != EState_End && mTimer > 0) {
        mTimer--;
        if (mTimer == 0) {
            RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe(SE_POLE_MISS);
        }
    }
}

/**
 * @brief Starts the game. The trainer serves until the end
 */
void RPTnsRuleNeraiuchi::OnStartPoint() {
    mServerPosition = 1;
    mState = EState_Play;
    // It is always the player's turn
    mTurnTeam = 0;
}

void RPTnsRuleNeraiuchi::OnShot(RPTnsPlayer* /* pPlayer */,
                                BOOL /* isAfter */) {}

/**
 * @brief Counts the goals and the misses, and ends the game
 *
 * @details A miss sends EEvent_End, which makes the ball dead. In the training
 * it also ends the game.
 *
 * @param pBall Ball
 * @param event Event, see EEvent
 */
void RPTnsRuleNeraiuchi::OnBallEvent(RPTnsBall* pBall, int event) {
    if (mState == EState_End) {
        return;
    }

    if (pBall->mState == RPTnsBall::EState_Dead) {
        return;
    }

    switch (event) {
    case EEvent_Net: {
        // The player hit the ball into the own half
        if (pBall->mpPlayer->IsTurn()) {
            RPTnsMain::GetInstance()->GetLayoutManager()->mpMiss->Show(
                &pBall->GetPos(), RPTnsMiss2D::EMessage_Miss, MISS_TEXT_TIME);
            NotifyBallEvent(pBall, EEvent_MissTarget);
        }
        break;
    }

    case EEvent_TwoBounce: {
        // The player did not get the ball of the trainer
        if (!pBall->mpPlayer->IsTurn() && mState == EState_Play) {
            ShowMiss(pBall, RPTnsMiss2D::EMessage_TwoBounce, MISS_TEXT_TIME);
            mRemainNum--;
            RPTnsMain::GetInstance()
                ->GetPlayerManager()
                ->GetPlayer(0)
                ->RemoveBall(pBall, TRUE);
            NotifyBallEvent(pBall, EEvent_End);
        }
        break;
    }

    case EEvent_Target: {
        pBall->mState = RPTnsBall::EState_Dead;
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSe("SE_TR_Common_Sports_Training_GoodLong");

        // It hit a pole just before
        if (mState != EState_End && mTimer > 0) {
            RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe(SE_POLE_GOAL);
            mTimer = 0;
        }

        mHitNum++;
        if (mHitNum > HIT_NUM_MAX) {
            mHitNum = HIT_NUM_MAX;
        }

        if (RPTnsConfig::GetInstance()->mIsPhysical != 0) {
            // Each of the 30 balls gives up to 1/30. A ball that touched a pole
            // gives a bit less here, but more than others after a miss
            if (pBall->mHitHistory & RPTnsBall::EHit_Pole) {
                mScore += 0.8f / 30.0f;
            } else {
                mScore += 1.0f / 30.0f;
            }

            if (mState != EState_End && IsLastBall()) {
                EndTest();
            }
        }
        break;
    }

    case EEvent_MissTarget: {
        RPTnsMain::GetInstance()->GetLayoutManager()->mpMiss->Show(
            &pBall->GetPos(), RPTnsMiss2D::EMessage_Miss, MISS_TEXT_TIME);

        if (RPTnsConfig::GetInstance()->mIsPhysical != 0) {
            if (mState == EState_End) {
                break;
            }

            if (pBall->mHitHistory & RPTnsBall::EHit_Pole) {
                mScore += 0.4f / 30.0f;
            } else {
                mScore += 0.1f / 30.0f;
            }

            NotifyBallEvent(pBall, EEvent_End);
        } else {
            NotifyBallEvent(pBall, EEvent_End);
        }
        break;
    }

    case EEvent_End: {
        pBall->mState = RPTnsBall::EState_Dead;
        RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe(SE_BALL_LOST);

        if (RPTnsConfig::GetInstance()->mIsPhysical != 0) {
            mMissNum++;

            // The test goes on, and the goal gets easier to hit
            if (mState != EState_End && IsLastBall()) {
                EndTest();
            } else {
                RPTnsMain::GetInstance()->GetObjManager()->GetPole()->Widen();
            }
        } else {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("SE_TR_Common_Sports_Training_NotGood");
            mState = EState_End;
        }
        break;
    }

    case EEvent_Serve: {
        // After the last serve of the fitness test the trainer stops
        if (RPTnsConfig::GetInstance()->mIsPhysical != 0) {
            mServeNum--;

            if (mServeNum <= 0) {
                mServeNum = 0;
                RPTnsMain::GetInstance()
                    ->GetPlayerManager()
                    ->GetPlayer(1)
                    ->mFlags &= ~RPTnsPlayer::EFlag_CanToss;
            }
        }
        break;
    }

    case EEvent_Hit: {
        mRemainNum--;
        break;
    }
    }
}

/**
 * @brief Called when a ball hits a pole
 *
 * @details The sound of the audience depends on whether the ball gets into the
 * goal after that, so it waits a few frames.
 */
void RPTnsRuleNeraiuchi::StartTimer() {
    mTimer = POLE_TIME;
}

/**
 * @brief Ends the fitness test and calculates its result
 *
 * @details The sum of all balls is multiplied by the square of the part of the
 * balls that were not a miss.
 */
void RPTnsRuleNeraiuchi::EndTest() {
    f32 rate = (cBallNum - mMissNum) / 30.0f;
    if (rate < 0.0f) {
        rate = 0.0f;
    }

    mScore *= rate * rate;
    mState = EState_End;
}
