#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallPredict.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCtrlCpu.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSwing.h>
#include <Pack/RPUtility/RPUtlRand.h>

#include <nw4r/math.h>

RPTnsCtrlCpu::StateFunc RPTnsCtrlCpu::sStateFuncs[] = {
    &RPTnsCtrlCpu::StateRally, &RPTnsCtrlCpu::StateToss,
    &RPTnsCtrlCpu::StateServe, &RPTnsCtrlCpu::StateSwing};

/**
 * @brief Destructor
 */
RPTnsCtrlCpu::~RPTnsCtrlCpu() {}

/**
 * @brief Constructor
 */
RPTnsCtrlCpu::RPTnsCtrlCpu() {}

void RPTnsCtrlCpu::Reset() {
    mState = EState_Rally;
    mTimer = 0;
    mIsChase = FALSE;
    mTarget = RPUtlDirMath::VEC3_ZERO;
    mTargetDir.x = RPUtlDirMath::VEC3_ZERO.x;
    mTargetDir.y = RPUtlDirMath::VEC3_ZERO.y;
    mTargetDir.z = -1.0f;
    mLastDir = RPUtlDirMath::VEC3_ZERO;
    mLastPos = RPUtlDirMath::VEC3_ZERO;
    mDir = RPUtlDirMath::VEC3_ZERO;
    mHitPos = RPUtlDirMath::VEC3_ZERO;
    mShotDir = RPUtlDirMath::VEC3_ZERO;
    mSide = -1;
    mDelay = 0;
    mSwing = -1;
}

void RPTnsCtrlCpu::PreCalc() {
    (this->*sStateFuncs[mState])();
}

void RPTnsCtrlCpu::OnServe(RPTnsBall* pBall) {
    mPower = RPUtlRand::RandF();
    RPTnsCtrl::OnServe(pBall);
    SetState(EState_Rally);
}

void RPTnsCtrlCpu::OnHit(RPTnsBall* pBall) {
    mPower = RPUtlRand::RandF();

    if (0.0f == mShotDir.z) {
        RPTnsSwing* pSwing = mpPlayer->mpSwing;
        f32 pitch = pSwing->mHitPitch;
        CalcShotDir(&mShotDir, pSwing->mAngle, pitch, pSwing->mState,
                    &pBall->mPos);
    }

    if (RPUtlRand::RandF() >= 0.85f) {
        Shot(pBall, &mShotDir, mPower, 0.5f * RPUtlRand::RandF() + 0.5f);
    } else {
        Shot(pBall, &mShotDir, mPower, 0.5f * RPUtlRand::RandF());
    }

    RPTnsPlayer* pPlayer = mpPlayer;
    if (RPUtlRand::RandF() <= 0.3f) {
        f32 spin;
        if (RPUtlRand::RandF() >= 0.5f) {
            spin = pPlayer->mAbility.spinMax * RPUtlRand::RandF();
        } else {
            spin = -pPlayer->mAbility.spinMin * RPUtlRand::RandF();
        }
        pBall->SetSpin(spin);
    } else {
        pBall->SetSpin(0.0f);
    }
}

void RPTnsCtrlCpu::OnEnemyShot() {
    mIsChase = TRUE;
    if (mpPlayer->GetFormation() != 0) {
        SelectChase();
    } else {
        mIsChase = TRUE;
    }

    mTarget = RPUtlDirMath::VEC3_ZERO;
    mLastDir = RPUtlDirMath::VEC3_ZERO;
    mDir = RPUtlDirMath::VEC3_ZERO;
    mLastPos = RPUtlDirMath::VEC3_ZERO;
    mHitPos = RPUtlDirMath::VEC3_ZERO;
    mSide = -1;
}

void RPTnsCtrlCpu::StateRally() {
    if (mpPlayer->mState == RPTnsPlayer::EState_Serve) {
        SetState(EState_Toss);
        return;
    }

    if (!mIsChase) {
        // Go for the ball after all when the partner missed it
        RPTnsBall* pBall = mpPlayer->GetBall();
        if (pBall != NULL && pBall->mBoundNum != 0) {
            nw4r::math::VEC3 pos;
            mpPlayer->Mirror(&pos, &pBall->mPos);
            if (pos.z < 40.0f) {
                mIsChase = TRUE;
            }
        }
    }

    if (mSwing < 0) {
        mSwing = SelectSwing();

        if (mSwing >= 0) {
            if (nw4r::math::VEC3Len(&mpPlayer->GetBall()->mVelocity) > 1.1f) {
                mDelay = static_cast<int>(10.0f * mpPlayer->mAbility.timing *
                                          RPUtlRand::RandF());
                mShotDir.z = 0.0f;
            } else {
                mDelay = 0;
            }
        }
    }

    if (mSwing >= 0 && --mDelay < 0) {
        mDelay = 0;
        mpPlayer->Swing(mSwing);
        SetState(EState_Swing);
    }
}

void RPTnsCtrlCpu::StateToss() {
    if ((mpPlayer->mFlags & RPTnsPlayer::EFlag_CanToss) && --mTimer <= 0 &&
        mpPlayer->Toss(1.0f)) {
        SetState(EState_Serve);
    }
}

void RPTnsCtrlCpu::StateServe() {
    if (--mTimer == 0) {
        mpPlayer->Swing(RPTnsSwing::EState_Serve);
    }
}

void RPTnsCtrlCpu::StateSwing() {
    if (--mTimer == 0) {
        SetState(EState_Rally);
    }
}

void RPTnsCtrlCpu::SetState(int state) {
    switch (state) {
    case EState_Rally:
        mSwing = -1;
        break;

    case EState_Toss:
        RPUtlRand::Rand();
        mTimer = 120;
        break;

    case EState_Serve: {
        // Chance of an early swing, which makes a fast serve
        f32 level = mpPlayer->mAbility.level;
        f32 chance;
        if (level > 1.0f) {
            chance = 0.4f * (level - 1.0f) + 0.1f;
        } else {
            chance = 0.1f * (level - 0.2f) / 0.8f;
        }

        if (RPUtlRand::RandF() < chance) {
            mTimer = 36;
        } else {
            mTimer = 50;
        }
        break;
    }

    case EState_Swing:
        mTimer = 20;
        break;
    }

    mState = state;
}

int RPTnsCtrlCpu::SelectSwing() {
    if (RPTnsMain::GetInstance()->GetSequenceManager()->GetRule()->mState !=
        2) {
        return -1;
    }
    if (!mpPlayer->IsTurn()) {
        return -1;
    }

    RPTnsBall* pBall = mpPlayer->GetBall();
    if (pBall == NULL) {
        return -1;
    }
    if (mpPlayer->GetFormation() != 0 &&
        pBall->mState == RPTnsBall::EState_Serve) {
        return -1;
    }
    if (!mIsChase) {
        return -1;
    }

    mLastDir = mDir;
    mLastPos = mHitPos;
    SelectTarget();
    SimulateShot();

    f32 lastDot = mTargetDir.x * mLastDir.x + mTargetDir.y * mLastDir.y +
                  mTargetDir.z * mLastDir.z;
    f32 dot = mTargetDir.x * mDir.x + mTargetDir.y * mDir.y +
              mTargetDir.z * mDir.z;

    if (0.0f != lastDot) {
        // Swing as soon as the shot starts to get worse
        if (0.0f == dot || lastDot > dot) {
            if (lastDot > 0.99f) {
                mShotDir = mTargetDir;
            } else {
                if (mpPlayer->GetFormation() != 0) {
                    return -1;
                }
                mShotDir = mLastDir;
            }
            return mSide;
        }
        return -1;
    }

    mShotDir = RPUtlDirMath::VEC3_ZERO;

    // Swing at a ball that is about to pass the player
    nw4r::math::VEC3 pos;
    mpPlayer->Mirror(&pos, &pBall->mPos);
    if (pos.z - mpPlayer->GetPos()->z >= 0.0f) {
        return -1;
    }

    nw4r::math::VEC3 next;
    pBall->Predict(5, &next, NULL);
    mpPlayer->Mirror(&next, &next);
    if (next.z - mpPlayer->GetPos()->z < 0.0f) {
        return -1;
    }
    return next.x - mpPlayer->GetPos()->x >= 0.0f ? 0 : 1;
}

void RPTnsCtrlCpu::SelectChase() {
    RPTnsBall* pBall = mpPlayer->GetBall();
    if (pBall == NULL) {
        mIsChase = FALSE;
        return;
    }

    nw4r::math::VEC3 hitPos;
    f32 step;
    pBall->mpPredict->GetPoint(1.0f, &hitPos, &step);

    nw4r::math::VEC3 diff;
    RPTnsPlayer* pPartner = mpPlayer->GetPlayerXor2();
    diff.x = hitPos.x - pPartner->mPos.x;
    diff.z = hitPos.z - pPartner->mPos.z;
    f32 partnerRate =
        nw4r::math::FSqrt(diff.x * diff.x + diff.z * diff.z) / 80.0f;
    if (partnerRate > 1.0f) {
        partnerRate = 1.0f;
    } else if (partnerRate < 0.0f) {
        partnerRate = 0.0f;
    }

    f32 chance = 0.425f * partnerRate + 0.075f;
    chance *= mpPlayer->mAbility.reach;
    diff.z = pBall->mPos.z - mpPlayer->mPos.z;
    f32 ballRate = (nw4r::math::FAbs(diff.z) - 40.0f) / 80.0f;
    if (ballRate > 1.0f) {
        ballRate = 1.0f;
    } else if (ballRate < 0.0f) {
        ballRate = 0.0f;
    }
    chance *= 0.8f * ballRate + 0.2f;

    if (RPUtlRand::RandF() >= chance) {
        mIsChase = FALSE;
    } else {
        mIsChase = TRUE;
    }
}

void RPTnsCtrlCpu::SelectTarget() {
    nw4r::math::VEC3 target(0.0f, 0.0f, -125.0f);

    RPTnsPlayer* pEnemy = mpPlayer->GetPlayerXor1();
    if (pEnemy->GetFormation() != 0) {
        pEnemy = mpPlayer->GetPlayerXor3();
    }

    if (RPUtlRand::RandF() >= 0.5f) {
        target.x = 53.825f * RPUtlRand::RandSignedF();
    } else if (pEnemy->GetPos()->x >= 12.5f) {
        target.x = (53.825f - 25.0f) * RPUtlRand::RandF() + 25.0f;
    } else if (pEnemy->GetPos()->x <= -12.5f) {
        target.x = -25.0f - (53.825f - 25.0f) * RPUtlRand::RandF();
    } else {
        target.x = (53.825f - 25.0f) * RPUtlRand::RandF() + 25.0f;
        if (RPUtlRand::RandB()) {
            target.x = -target.x;
        }
    }

    mTarget = target;
    mTargetDir.x = mTarget.x - mLastPos.x;
    mTargetDir.y = 0.0f;
    mTargetDir.z = mTarget.z - mLastPos.z;
    if (!RPUtlDirMath::Normalize(&mTargetDir, mTargetDir)) {
        mTargetDir.x = mTargetDir.y = 0.0f;
        mTargetDir.z = -1.0f;
    }
}

void RPTnsCtrlCpu::SimulateShot() {
    int side;
    f32 angle;
    f32 pitch;

    if (mpPlayer->mpSwing->Simulate(RPTnsSwing::EState_Forehand, &angle,
                                    &mHitPos, &pitch, 4) != NULL) {
        CalcShotDir(&mDir, angle * RPUtlDirMath::DEG_TO_RAD, pitch,
                    RPTnsPlayer::ESide_0, &mHitPos);
        side = RPTnsPlayer::ESide_0;
    } else if (mpPlayer->mpSwing->Simulate(RPTnsSwing::EState_Backhand, &angle,
                                           &mHitPos, &pitch, 4) != NULL) {
        CalcShotDir(&mDir, angle * RPUtlDirMath::DEG_TO_RAD, pitch,
                    RPTnsPlayer::ESide_1, &mHitPos);
        side = RPTnsPlayer::ESide_1;
    } else {
        mDir = RPUtlDirMath::VEC3_ZERO;
        mHitPos = RPUtlDirMath::VEC3_ZERO;
        side = -1;
    }

    if (mSide != side) {
        mSide = side;
        mLastDir = RPUtlDirMath::VEC3_ZERO;
        mLastPos = RPUtlDirMath::VEC3_ZERO;
    }
}

/**
 * @brief Random choice with a small chance
 * @note Nothing calls this, so it is not in the game. Its constants are still
 * there, before the ones of the other functions. The body is a guess.
 */
BOOL RPTnsCtrlCpu::RandomRare() {
    return RPUtlRand::RandF() < 0.1f;
}
