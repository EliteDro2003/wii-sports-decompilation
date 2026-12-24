#include <Pack/RPSports/RPTnsScene/RPTnsRuleRenzoku.h>

#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCtrlCpuTrainer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMiss2D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveTraining.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>

#include <nw4r/math.h>

//! Largest number of balls that the training counts
static const int HIT_NUM_MAX = 999;
//! Frames to show the text for a lost ball
static const int MISS_TEXT_TIME = 160;
//! Balls until the player changes the place
static const int BASELINE_BALL_NUM = 10;
static const int NET_BALL_NUM = 5;

//! Sounds for a lost ball, see rp_Tns_sound.h: SE_TR_RenzokuReturn_CourtOut and
//! the audience, SE_TR_KANSEI_RenzokuReturn_CourtOut
static const unsigned int SE_BALL_LOST = 0x26;
static const unsigned int SE_BALL_LOST_AUDIENCE = 0x3D;

// MATCH: The functions are in reverse address order (-inline deferred).

RPTnsRuleRenzoku::~RPTnsRuleRenzoku() {}

RPTnsRuleRenzoku::RPTnsRuleRenzoku() {}

/**
 * @brief Clears the counters
 */
void RPTnsRuleRenzoku::OnReset() {
    mHitNum = 0;
    mServeNum = cBallNum;
    mRemainNum = cBallNum;
    mMissNum = 0;
    mCombo = 0;
    mMaxCombo = 0;
    mScore = 0.0f;
    mPlaceCount = 0;
}

void RPTnsRuleRenzoku::Calc() {}

/**
 * @brief Starts the game. The trainer serves until the end
 */
void RPTnsRuleRenzoku::OnStartPoint() {
    mServerPosition = 1;
    mState = EState_Play;
    // It is always the player's turn
    mTurnTeam = 0;
}

void RPTnsRuleRenzoku::OnShot(RPTnsPlayer* /* pPlayer */, BOOL /* isAfter */) {}

/**
 * @brief Counts the returned and the lost balls, and ends the game
 *
 * @details A lost ball sends EEvent_End, which makes it dead. In the training
 * it also ends the game.
 *
 * @param pBall Ball
 * @param event Event, see EEvent
 */
void RPTnsRuleRenzoku::OnBallEvent(RPTnsBall* pBall, int event) {
    if (mState == EState_End) {
        return;
    }

    if (pBall->mState == RPTnsBall::EState_Dead) {
        return;
    }

    switch (event) {
    case EEvent_Out: {
        // The player hit the ball, so it still gives a part of the points. For
        // the last ball EndTest runs before that
        if (pBall->mpPlayer->IsTurn()) {
            NotifyBallEvent(pBall, EEvent_End);
            mScore += 0.008f;
            ShowMiss(pBall, RPTnsMiss2D::EMessage_Out, MISS_TEXT_TIME);
        }
        break;
    }

    case EEvent_Net: {
        // The same, for a ball into the own half
        if (pBall->mpPlayer->IsTurn()) {
            NotifyBallEvent(pBall, EEvent_End);
            mScore += 0.008f;
        }
        break;
    }

    case EEvent_TwoBounce: {
        // The player did not get the ball of the trainer
        if (!pBall->mpPlayer->IsTurn() && mState == EState_Play) {
            ShowMiss(pBall, RPTnsMiss2D::EMessage_TwoBounce, MISS_TEXT_TIME);
            FinishBall();
            RPTnsMain::GetInstance()
                ->GetPlayerManager()
                ->GetPlayer(0)
                ->RemoveBall(pBall, TRUE);
            NotifyBallEvent(pBall, EEvent_End);
        }
        break;
    }

    case EEvent_In: {
        mHitNum++;
        if (mHitNum > HIT_NUM_MAX) {
            mHitNum = HIT_NUM_MAX;
        }

        pBall->mState = RPTnsBall::EState_Dead;
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSe("SE_TR_Common_Sports_Training_GoodLong");

        if (RPTnsConfig::GetInstance()->mIsPhysical != 0) {
            mCombo++;
            if (mCombo > mMaxCombo) {
                mMaxCombo = mCombo;
            }

            // 50 good balls give 1
            mScore += 0.02f;
            if (mState != EState_End && IsLastBall()) {
                EndTest();
            }
        }
        break;
    }

    case EEvent_End: {
        pBall->mState = RPTnsBall::EState_Dead;
        RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe(SE_BALL_LOST);
        RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe(SE_BALL_LOST_AUDIENCE);

        if (RPTnsConfig::GetInstance()->mIsPhysical != 0) {
            mMissNum++;
            mCombo = 0;

            // The test goes on, and the trainer gets easier
            if (mState != EState_End && IsLastBall()) {
                EndTest();
            } else {
                RPTnsMain::GetInstance()
                    ->GetPlayerManager()
                    ->mpCtrlCpuTrainers[1]
                    ->LowerLevel();
            }
        } else {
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
        FinishBall();
        break;
    }
    }
}

/**
 * @brief Counts a ball that the player hit or missed, and moves the player
 * between the baseline and the net
 */
void RPTnsRuleRenzoku::FinishBall() {
    mRemainNum--;
    mPlaceCount++;

    if (!(mPositions[0] & 2)) {
        if (mPlaceCount < BASELINE_BALL_NUM) {
            return;
        }
    } else {
        if (mPlaceCount < NET_BALL_NUM) {
            return;
        }
    }

    mPlaceCount = 0;

    // Change places with player 2, who is not active
    int temp = mPositions[0];
    mPositions[0] = mPositions[2];
    mPositions[2] = temp;
    UpdatePlayers();

    RPTnsMain::GetInstance()
        ->GetPlayerManager()
        ->mpMoveTrainings[0]
        ->Return();
}

/**
 * @brief Ends the fitness test and calculates its result
 *
 * @details The sum of all balls gets lower with the number of misses, and when
 * the longest row of good balls is short.
 */
void RPTnsRuleRenzoku::EndTest() {
    f32 combo = nw4r::math::FSqrt(mMaxCombo / 50.0f);

    f32 rate = (cBallNum - mMissNum) / 50.0f;
    if (rate < 0.0f) {
        rate = 0.0f;
    }

    mScore *= rate * combo;
    mState = EState_End;
}
