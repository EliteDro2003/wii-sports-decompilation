#include <Pack/RPSports/RPTnsScene/RPTnsRuleKabeuchi.h>

#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

// TODO: use RPTnsTarget.h
class RPTnsTarget {
public:
    void fn_8023C74C();
    void fn_8023C760();
};

// TODO: use RPTnsWall.h
class RPTnsWall {
public:
    char unk0[0x18];
    int unk18; // at 0x18
};

/**
 * @brief Destructor
 */
RPTnsRuleKabeuchi::~RPTnsRuleKabeuchi() {}

/**
 * @brief Constructor
 */
RPTnsRuleKabeuchi::RPTnsRuleKabeuchi() {}

/**
 * @brief Clears the counters
 */
void RPTnsRuleKabeuchi::OnReset() {
    mHitNum = 0;
    mRemainNum = 10;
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
    unk10 = 0;
}

/**
 * @brief Starts the point when the player serves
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
 */
void RPTnsRuleKabeuchi::OnBallEvent(RPTnsBall* pBall, int event) {
    if (mState == EState_End) {
        return;
    }

    if (pBall->mState == RPTnsBall::EState_Practice) {
        return;
    }

    switch (event) {
    case EEvent_TwoBounce: {
        if (mState == EState_Play) {
            NotifyBallEvent(pBall, EEvent_End);

            if (pBall->GetPos().z > 0.0f) {
                ShowMiss(pBall, 2, 160);
            }
        }
        break;
    }

    case EEvent_In: {
        if (mState == EState_Play && pBall->GetPos().z < 0.0f) {
            NotifyBallEvent(pBall, EEvent_End);
        }
        break;
    }

    case EEvent_End: {
        if (mState == EState_End) {
            break;
        }

        mState = EState_End;
        RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe(0x3F);
        RPTnsMain::GetInstance()->GetObjManager()->mpTarget->fn_8023C74C();
        RPTnsMain::GetInstance()->GetObjManager()->mpWall->unk18 = 1;
        mShotNum++;
        mMissNum++;

        if (RPTnsConfig::GetInstance()->unk1C == 0) {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("SE_TR_Common_Sports_Training_NotGood");
        }
        break;
    }

    case EEvent_Target: {
        if (RPTnsConfig::GetInstance()->unk1C != 0) {
            if (mState == EState_End) {
                break;
            }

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

            f32 ratio = pBall->mSpeedRate / 0.5f;
            if (ratio > 1.0f) {
                ratio = 1.0f;
            }

            mScore += score * ratio;
            mShotNum = 0;
            mRemainNum--;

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
            if (mHitNum > 999) {
                mHitNum = 999;
            }
        }

        RPTnsMain::GetInstance()->GetObjManager()->mpTarget->fn_8023C760();
        break;
    }

    case EEvent_MissTarget: {
        mShotNum++;
        break;
    }
    }
}
