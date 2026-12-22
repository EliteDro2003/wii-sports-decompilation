#include <Pack/RPSports/RPTnsScene/RPTnsRuleNeraiuchi.h>

#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLayoutManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjPool.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>

#include <nw4r/math.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

// TODO: use RPTnsMiss2D.h
class RPTnsMiss2D {
public:
    void fn_80241D88(const nw4r::math::VEC3* pPos, int type, int time);
};

// TODO: use RPTnsPole.h
class RPTnsPole {
public:
    BOOL fn_8022F7A4(const nw4r::math::VEC3* pPos);
    void fn_802300E8();
};

/**
 * @brief Destructor
 */
RPTnsRuleNeraiuchi::~RPTnsRuleNeraiuchi() {}

/**
 * @brief Constructor
 */
RPTnsRuleNeraiuchi::RPTnsRuleNeraiuchi() {}

/**
 * @brief Clears the counters
 */
void RPTnsRuleNeraiuchi::OnReset() {
    mHitNum = 0;
    mServeNum = 30;
    mRemainNum = 30;
    mMissNum = 0;
    mScore = 0.0f;
    mTimer = 0;
}

/**
 * @brief Finds the balls that can't reach the poles anymore
 */
// TODO: Six instructions differ. The sound manager in the last block is in r29
// instead of r28.
void RPTnsRuleNeraiuchi::Calc() {
    RPTnsBallManager* pManager = RPTnsMain::GetInstance()->GetBallManager();
    RPTnsPole* pPole = RPTnsMain::GetInstance()->GetObjManager()->mpPole;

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

            nw4r::math::VEC3 pos;
            nw4r::math::VEC3 vel;
            pBall->Predict(480, &pos, &vel);

            if (!pPole->fn_8022F7A4(&pos)) {
                if (vel.z >= 0.0f || nw4r::math::VEC3Len(&vel) <= 0.01f) {
                    NotifyBallEvent(pBall, EEvent_MissTarget);
                }
            } else if (pBall->mBoundNum > 100) {
                NotifyBallEvent(pBall, EEvent_MissTarget);
                pBall->Stop();
            }
        } else if (pBall->mVelocity.z < 0.0f &&
                   nw4r::math::VEC3Len(&pBall->mVelocity) <= 0.01f) {
            pBall->Stop();
        }
    }

    pManager->mpPool->Rewind();
    RPTnsBall* pBall2;
    while ((pBall2 = pManager->mpPool->Next()) != NULL) {
        if (pBall2->mState == RPTnsBall::EState_Shot && pBall2->GetPos().z <= 80.0f) {
            if ((pBall2->GetPos().x >= 80.0f && pBall2->mVelocity.x >= 0.01f) ||
                (pBall2->GetPos().x <= -80.0f && pBall2->mVelocity.x <= -0.01f) ||
                (pBall2->GetPos().z >= -100.0f && pBall2->mVelocity.z >= 0.01f)) {
                NotifyBallEvent(pBall2, EEvent_MissTarget);
            }
        }
    }

    if (mState != EState_End && mTimer > 0) {
        mTimer--;
        if (mTimer == 0) {
            RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe(0x3C);
        }
    }
}

/**
 * @brief Starts the point
 */
void RPTnsRuleNeraiuchi::OnStartPoint() {
    mServerPosition = 1;
    mState = EState_Play;
    unk10 = 0;
}

void RPTnsRuleNeraiuchi::OnShot(RPTnsPlayer* /* pPlayer */, BOOL /* isAfter */) {}

/**
 * @brief Counts the balls that went between the poles
 */
void RPTnsRuleNeraiuchi::OnBallEvent(RPTnsBall* pBall, int event) {
    if (mState == EState_End) {
        return;
    }

    if (pBall->mState == RPTnsBall::EState_Practice) {
        return;
    }

    switch (event) {
    case EEvent_Net: {
        if (pBall->mpPlayer->IsTurn()) {
            RPTnsMain::GetInstance()->GetLayoutManager()->mpMiss->fn_80241D88(
                &pBall->GetPos(), 1, 160);
            NotifyBallEvent(pBall, EEvent_MissTarget);
        }
        break;
    }

    case EEvent_TwoBounce: {
        if (!pBall->mpPlayer->IsTurn() && mState == EState_Play) {
            ShowMiss(pBall, 2, 160);
            mRemainNum--;
            RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(0)->RemoveBall(
                pBall, TRUE);
            NotifyBallEvent(pBall, EEvent_End);
        }
        break;
    }

    case EEvent_Target: {
        pBall->mState = RPTnsBall::EState_Practice;
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSe("SE_TR_Common_Sports_Training_GoodLong");

        if (mState != EState_End && mTimer > 0) {
            RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe(0x37);
            mTimer = 0;
        }

        mHitNum++;
        if (mHitNum > 999) {
            mHitNum = 999;
        }

        if (RPTnsConfig::GetInstance()->unk1C != 0) {
            if (pBall->mHitHistory & (1 << 5)) {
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
        RPTnsMain::GetInstance()->GetLayoutManager()->mpMiss->fn_80241D88(
            &pBall->GetPos(), 1, 160);

        if (RPTnsConfig::GetInstance()->unk1C != 0) {
            if (mState == EState_End) {
                break;
            }

            if (pBall->mHitHistory & (1 << 5)) {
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
        pBall->mState = RPTnsBall::EState_Practice;
        RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe(0x3E);

        if (RPTnsConfig::GetInstance()->unk1C != 0) {
            mMissNum++;

            if (mState != EState_End && IsLastBall()) {
                EndTest();
            } else {
                RPTnsMain::GetInstance()->GetObjManager()->mpPole->fn_802300E8();
            }
        } else {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("SE_TR_Common_Sports_Training_NotGood");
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
        mRemainNum--;
        break;
    }
    }
}

void RPTnsRuleNeraiuchi::StartTimer() {
    mTimer = 5;
}

void RPTnsRuleNeraiuchi::EndTest() {
    f32 rate = (30 - mMissNum) / 30.0f;
    if (rate < 0.0f) {
        rate = 0.0f;
    }

    mScore *= rate * rate;
    mState = EState_End;
}
