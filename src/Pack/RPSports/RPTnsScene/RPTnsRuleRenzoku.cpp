#include <Pack/RPSports/RPTnsScene/RPTnsRuleRenzoku.h>

#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>

#include <nw4r/math.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

// TODO: use RPTnsCtrlCpuTrainer.h
class RPTnsCtrlCpuTrainer {
public:
    void fn_8022DF20();
};

// TODO: use RPTnsPlayerMoveTraining.h
class RPTnsPlayerMoveTraining {
public:
    void fn_8022EF18();
};

/**
 * RPTnsRuleRenzokubrief Destructor
 */
RPTnsRuleRenzoku::~RPTnsRuleRenzoku() {}

/**
 * RPTnsRuleRenzokubrief Constructor
 */
RPTnsRuleRenzoku::RPTnsRuleRenzoku() {}

/**
 * RPTnsRuleRenzokubrief Clears the counters
 */
void RPTnsRuleRenzoku::OnReset() {
    mHitNum = 0;
    mServeNum = 50;
    mRemainNum = 50;
    mMissNum = 0;
    mCombo = 0;
    mMaxCombo = 0;
    mScore = 0.0f;
    mSideCount = 0;
}

void RPTnsRuleRenzoku::Calc() {}

/**
 * RPTnsRuleRenzokubrief Starts the point
 */
void RPTnsRuleRenzoku::OnStartPoint() {
    mServerPosition = 1;
    mState = EState_Play;
    unk10 = 0;
}

void RPTnsRuleRenzoku::OnShot(RPTnsPlayer* /* pPlayer */, BOOL /* isAfter */) {}

/**
 * RPTnsRuleRenzokubrief Counts the returned balls
 */
void RPTnsRuleRenzoku::OnBallEvent(RPTnsBall* pBall, int event) {
    if (mState == EState_End) {
        return;
    }

    if (pBall->mState == RPTnsBall::EState_Practice) {
        return;
    }

    switch (event) {
    case EEvent_Out: {
        if (pBall->mpPlayer->IsTurn()) {
            NotifyBallEvent(pBall, EEvent_End);
            mScore += 0.008f;
            ShowMiss(pBall, 0, 160);
        }
        break;
    }

    case EEvent_Net: {
        if (pBall->mpPlayer->IsTurn()) {
            NotifyBallEvent(pBall, EEvent_End);
            mScore += 0.008f;
        }
        break;
    }

    case EEvent_TwoBounce: {
        if (!pBall->mpPlayer->IsTurn() && mState == EState_Play) {
            ShowMiss(pBall, 2, 160);
            FinishBall();
            RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(0)->RemoveBall(
                pBall, TRUE);
            NotifyBallEvent(pBall, EEvent_End);
        }
        break;
    }

    case EEvent_In: {
        mHitNum++;
        if (mHitNum > 999) {
            mHitNum = 999;
        }

        pBall->mState = RPTnsBall::EState_Practice;
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSe("SE_TR_Common_Sports_Training_GoodLong");

        if (RPTnsConfig::GetInstance()->unk1C != 0) {
            mCombo++;
            if (mCombo > mMaxCombo) {
                mMaxCombo = mCombo;
            }

            mScore += 0.02f;
            if (mState != EState_End && IsLastBall()) {
                EndTest();
            }
        }
        break;
    }

    case EEvent_End: {
        pBall->mState = RPTnsBall::EState_Practice;
        RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe(0x26);
        RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe(0x3D);

        if (RPTnsConfig::GetInstance()->unk1C != 0) {
            mMissNum++;
            mCombo = 0;

            if (mState != EState_End && IsLastBall()) {
                EndTest();
            } else {
                RPTnsMain::GetInstance()
                    ->GetPlayerManager()
                    ->mpCtrlCpuTrainers[1]
                    ->fn_8022DF20();
            }
        } else {
            mState = EState_End;
        }
        break;
    }

    case EEvent_Serve: {
        if (RPTnsConfig::GetInstance()->unk1C != 0) {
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

void RPTnsRuleRenzoku::FinishBall() {
    mRemainNum--;
    mSideCount++;

    if (!(mPositions[0] & 2)) {
        if (mSideCount < 10) {
            return;
        }
    } else {
        if (mSideCount < 5) {
            return;
        }
    }

    mSideCount = 0;

    int temp = mPositions[0];
    mPositions[0] = mPositions[2];
    mPositions[2] = temp;
    UpdatePlayers();

    RPTnsMain::GetInstance()
        ->GetPlayerManager()
        ->mpMoveTrainings[0]
        ->fn_8022EF18();
}

void RPTnsRuleRenzoku::EndTest() {
    f32 combo = nw4r::math::FSqrt(mMaxCombo / 50.0f);

    f32 rate = (50 - mMissNum) / 50.0f;
    if (rate < 0.0f) {
        rate = 0.0f;
    }

    mScore *= rate * combo;
    mState = EState_End;
}
