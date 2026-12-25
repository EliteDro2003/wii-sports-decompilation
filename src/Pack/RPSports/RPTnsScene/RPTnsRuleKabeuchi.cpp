#include <Pack/RPSports/RPTnsScene/RPTnsRuleKabeuchi.h>

#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMiss2D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsTarget.h>
#include <Pack/RPSports/RPTnsScene/RPTnsWall.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>

//! Targets in the fitness test
static const int TARGET_NUM = 10;
//! Largest number of targets that the training counts
static const int HIT_NUM_MAX = 999;
//! Frames to show the text for a second bounce
static const int MISS_TEXT_TIME = 160;
//! SE_TR_KANSEI_KabeUchi_CourtOut of rp_Tns_sound.h
static const unsigned int SE_BALL_LOST = 0x3F;

// MATCH: The functions are in reverse address order (-inline deferred).

RPTnsRuleKabeuchi::~RPTnsRuleKabeuchi() {}

RPTnsRuleKabeuchi::RPTnsRuleKabeuchi() {}

/**
 * @brief Clears the counters
 */
void RPTnsRuleKabeuchi::OnReset() {
    mHitNum = 0;
    mRemainNum = TARGET_NUM;
    mShotNum = 0;
    mMissNum = 0;
    mScore = 0.0f;
}

void RPTnsRuleKabeuchi::Calc() {}

/**
 * @brief Waits for the next serve
 */
void RPTnsRuleKabeuchi::OnStartPoint() {
    mState = EState_Ready;
    // It is always the player's turn
    mTurnTeam = 0;
}

/**
 * @brief Starts the point when the player serves
 *
 * @param pPlayer Player
 * @param isAfter See NotifyShot. FALSE is only sent for a serve
 */
void RPTnsRuleKabeuchi::OnShot(RPTnsPlayer* pPlayer, BOOL isAfter) {
    switch (isAfter) {
    case FALSE: {
        pPlayer->mState = RPTnsPlayer::EState_Rally;
        mState = EState_Play;
        break;
    }

    case TRUE: {
        break;
    }
    }
}

/**
 * @brief Counts the targets and ends the point when the ball is lost
 *
 * @param pBall Ball
 * @param event Event, see EEvent
 */
void RPTnsRuleKabeuchi::OnBallEvent(RPTnsBall* pBall, int event) {
    if (mState == EState_End) {
        return;
    }

    if (pBall->mState == RPTnsBall::EState_Dead) {
        return;
    }

    switch (event) {
    case EEvent_TwoBounce: {
        // Lost. The text is only for a ball on the player's side of the wall
        if (mState == EState_Play) {
            NotifyBallEvent(pBall, EEvent_End);

            if (pBall->GetPos().z > 0.0f) {
                ShowMiss(pBall, RPTnsMiss2D::EMessage_TwoBounce,
                         MISS_TEXT_TIME);
            }
        }
        break;
    }

    case EEvent_In: {
        // A bounce at the far end: the ball got past the wall
        if (mState == EState_Play && pBall->GetPos().z < 0.0f) {
            NotifyBallEvent(pBall, EEvent_End);
        }
        break;
    }

    case EEvent_End: {
        if (mState == EState_End) {
            break;
        }

        // Put the next targets closer to the middle again. The wall sends a
        // player who is close to it to a place 20 units away
        mState = EState_End;
        RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe(SE_BALL_LOST);
        RPTnsMain::GetInstance()->GetObjManager()->mpTarget->ReduceRange();
        RPTnsMain::GetInstance()->GetObjManager()->mpWall->mIsMovePlayer = TRUE;
        mShotNum++;
        mMissNum++;

        if (RPTnsConfig::GetInstance()->mIsPhysical == 0) {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("SE_TR_Common_Sports_Training_NotGood");
        }
        break;
    }

    case EEvent_Target: {
        if (RPTnsConfig::GetInstance()->mIsPhysical != 0) {
            if (mState == EState_End) {
                break;
            }

            // Each target gives up to 0.1. With one or two shots it gives all
            // of it. With more shots it gets less, down to 81% from nine on
            mHitNum++;
            int num = mShotNum + 1;
            f32 score = 0.1f;
            f32 rate = 0.9f;
            rate *= rate;

            if (num > 2) {
                if (num >= 9) {
                    score *= rate;
                } else {
                    score *= rate + (1.0f - rate) * (9 - num) / 7.0f;
                }
            }

            // A slow ball gives less
            f32 ratio = pBall->mSpeedRate / 0.5f;
            if (ratio > 1.0f) {
                ratio = 1.0f;
            }

            mScore += score * ratio;
            mShotNum = 0;
            mRemainNum--;

            // The last target ends the test. Lost balls lower the whole score
            if (mRemainNum <= 0) {
                f32 miss = (10 - mMissNum) / 10.0f;
                if (miss < 0.0f) {
                    miss = 0.0f;
                }

                mScore *= miss * miss;
                mRemainNum = 0;
                mState = EState_End;
                break;
            }
        } else {
            mHitNum++;
            if (mHitNum > HIT_NUM_MAX) {
                mHitNum = HIT_NUM_MAX;
            }
        }

        RPTnsMain::GetInstance()->GetObjManager()->mpTarget->PlaceNext();
        break;
    }

    case EEvent_MissTarget: {
        mShotNum++;
        break;
    }
    }
}
