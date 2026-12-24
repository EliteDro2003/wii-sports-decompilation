#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/archive/rp_Tns_sound.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCtrlCpuTrainer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSwing.h>
#include <Pack/RPUtility/RPUtlRand.h>

#include <nw4r/math.h>

RPTnsCtrlCpuTrainer::StateFunc RPTnsCtrlCpuTrainer::sStateFuncs[] = {
    &RPTnsCtrlCpuTrainer::StateWait, &RPTnsCtrlCpuTrainer::StateToss,
    &RPTnsCtrlCpuTrainer::StateServe};

RPTnsCtrlCpuTrainer::Param RPTnsCtrlCpuTrainer::sParams[] = {
    {FALSE, 0.024f, 0.0f, 15.0f}, {TRUE, 0.0f, 0.0f, 0.0f}};
RPTnsCtrlCpuTrainer::Param* RPTnsCtrlCpuTrainer::spParam =
    &sParams[EParam_Renzoku];

/**
 * @brief Updates the settings that depend on the level
 */
inline void RPTnsCtrlCpuTrainer::UpdateLevel() {
    mSpeed.Update(mLevel);
    mTossRange.Update(mLevel);
    mAngleRange.Update(mLevel);
    mSpin.Update(mLevel);
}

/**
 * @brief Picks whether to make a longer pause before the next serve
 *
 * @details A long pause comes after 10 serves and a short one after 5 more.
 * Then the count starts again.
 */
inline int RPTnsCtrlCpuTrainer::SelectPause() {
    if (!spParam->isConstant) {
        if (mServeNum <= 10) {
            if (mServeNum < 10) {
                return EPause_None;
            }
            return EPause_Long;
        }
        if (mServeNum < 15) {
            return EPause_None;
        }
        mServeNum = 0;
        return EPause_Short;
    }
    return EPause_None;
}

/**
 * @brief Destructor
 */
RPTnsCtrlCpuTrainer::~RPTnsCtrlCpuTrainer() {}

/**
 * @brief Constructor
 *
 * @details The arguments of a setting are the levels where its change starts
 * and ends, and the values there. The angle range stays at 0.5, because the
 * level is never above 1.
 */
RPTnsCtrlCpuTrainer::RPTnsCtrlCpuTrainer()
    : mSpeed(0.0f, 1.0f, 0.0f, 1.0f),
      mTossRange(0.0f, 0.3f, 0.0f, 1.0f),
      mAngleRange(1.0f, 1.0f, 0.5f, 1.0f),
      mSpin(0.3f, 1.0f, 0.0f, 0.5f) {}

/**
 * @brief Goes back to the first level. The first toss comes without a wait
 */
void RPTnsCtrlCpuTrainer::Reset() {
    mHitHeight = 19.0f;
    mAngle = 0.0f;
    mServeTime = 150;
    mTossHeight = 0.22f;
    mServeNum = 0;
    mIsPause = FALSE;
    mLevel = 0.0f;
    UpdateLevel();
    SetState(EState_Wait);
}

void RPTnsCtrlCpuTrainer::OnStartPoint() {
    Reset();
}

/**
 * @brief Halves the level, after a miss of the player in the fitness test
 */
void RPTnsCtrlCpuTrainer::LowerLevel() {
    mLevel *= 0.5f;
    UpdateLevel();
}

void RPTnsCtrlCpuTrainer::PreCalc() {
    UpdateLevel();
    mServeTime++;
    (this->*sStateFuncs[mState])();
}

/**
 * @brief Serves the tossed ball in a direction that is close to the last one
 */
void RPTnsCtrlCpuTrainer::OnServe(RPTnsBall* pBall) {
    mPower = RPUtlRand::RandF();

    f32 height = pBall->mPos.y / 29.0f;
    if (height > 1.0f) {
        height = 1.0f;
    } else if (height < 0.0f) {
        height = 0.0f;
    }

    // 30% of the serves have a topspin or backspin and change their direction
    // less. The spin is 0 up to level 0.3
    f32 range = mAngleRange.value * (spParam->angleMax - spParam->angleMin) +
                spParam->angleMin;
    f32 spin;
    if (RPUtlRand::RandF() <= 0.3f) {
        if (RPUtlRand::RandB()) {
            spin = mSpin.value;
        } else {
            spin = -mSpin.value;
        }
        range *= 0.5f;
    } else {
        spin = 0.0f;
    }

    // Change the direction less when it is close to the limit of 12 degrees
    // already
    f32 rate = (12.0f - mAngle) / 12.0f;
    if (rate < 0.0f) {
        rate = 0.0f;
    } else if (rate > 1.0f) {
        rate = 1.0f;
    }
    f32 max = range * rate + mAngle;

    rate = (12.0f + mAngle) / 12.0f;
    if (rate < 0.0f) {
        rate = 0.0f;
    } else if (rate > 1.0f) {
        rate = 1.0f;
    }
    f32 min = mAngle - range * rate;

    if (max > 12.0f) {
        max = 12.0f;
    }
    if (min < -12.0f) {
        min = -12.0f;
    }
    mAngle = (max - min) * RPUtlRand::RandF() + min;
    f32 angle = mAngle * RPUtlDirMath::DEG_TO_RAD;

    // The same as in RPTnsCtrl::OnServe, with other speeds: a ball that is hit
    // higher flies faster and flatter
    nw4r::math::VEC3 velocity;
    if (RPTnsMain::GetInstance()
            ->GetSequenceManager()
            ->GetRule()
            ->mServeSide == 0) {
        velocity.x = -nw4r::math::SinRad(angle);
    } else {
        velocity.x = nw4r::math::SinRad(angle);
    }
    velocity.z = -nw4r::math::CosRad(angle);

    f32 speedY = -0.652f * height + 0.415f;
    f32 speed = 1.7f * height + 0.36f;
    velocity.x *= speed;
    velocity.y = speedY;
    velocity.z *= speed;

    mpPlayer->Mirror(&velocity, &velocity);
    pBall->Serve(&velocity, mpPlayer);
    pBall->SetSpin(spin);

    if (!spParam->isConstant) {
        mServeNum++;
    }
    SetState(EState_Wait);
    pBall->mFlags |= RPTnsBall::EFlag_Trainer;
}

/**
 * @brief Waits for the next toss
 */
void RPTnsCtrlCpuTrainer::StateWait() {
    if (mpPlayer->mState == RPTnsPlayer::EState_Serve && --mTimer == 0) {
        SetState(EState_Toss);
    }
}

/**
 * @brief Tosses the ball to a random height that is close to the last one
 */
void RPTnsCtrlCpuTrainer::StateToss() {
    f32 toss;
    f32 low;
    f32 high;
    f32 max = 0.78f * mTossRange.value + 0.22f;
    f32 min = -0.145f * mTossRange.value + 0.22f;
    toss = mTossHeight;
    low = toss - 0.15f;
    if (low < min) {
        low = min;
    }
    high = toss;
    high += 0.15f;
    if (high > max) {
        high = max;
    }
    mTossHeight = (high - low) * RPUtlRand::RandF() + low;

    if (mpPlayer->Toss(0.6f * mTossHeight)) {
        SetState(EState_Serve);
        mHitHeight = 12.0f * mTossHeight + 7.0f;
    }
}

/**
 * @brief Swings when the ball falls below the hit height
 */
void RPTnsCtrlCpuTrainer::StateServe() {
    RPTnsBall* pBall;
    RPTnsPlayer* pPlayer = mpPlayer;
    pBall = pPlayer->mpTossBall;
    if (pBall == NULL) {
        SetState(EState_Wait);
        return;
    }

    if (mTimer > 0 && pBall->mVelocity.y < 0.0f &&
        pBall->mPos.y < mHitHeight) {
        pPlayer->Swing(RPTnsSwing::EState_Serve);
        mTimer = 0;
    }
}

/**
 * @brief Changes the state
 *
 * @param state New state, see EState
 */
void RPTnsCtrlCpuTrainer::SetState(int state) {
    switch (state) {
    case EState_Wait:
        // From 150 frames between two tosses at level 0 to 70 at level 1. The
        // time since the last toss counts
        mTimer = static_cast<int>(80.0f * (1.0f - mSpeed.value)) + 70;

        switch (SelectPause()) {
        case EPause_Long:
            mIsPause = TRUE;
            mTimer += 100;
            break;

        case EPause_Short:
            mIsPause = TRUE;
            mTimer += 40;
            break;
        }

        mTimer -= mServeTime;
        if (mTimer < 1) {
            mTimer = 1;
        }
        break;

    case EState_Toss:
        // In the pause the player changed between the baseline and the net, see
        // RPTnsRuleRenzoku::FinishBall
        if (mIsPause) {
            if (mpPlayer->mFlags & RPTnsPlayer::EFlag_CanToss) {
                RPSndAudioMgr::GetInstance()->startSystemSe(
                    SE_TR_ZeneiKoueiChange);
            }
            mIsPause = FALSE;
        }

        mLevel += spParam->levelStep;
        if (mLevel > 1.0f) {
            mLevel = 1.0f;
        }
        break;

    case EState_Serve:
        mServeTime = 0;
        mTimer = 50;
        break;
    }

    mState = state;
}

/**
 * @brief Random ratio
 * @note Nothing calls this, so it is not in the game. Its constants are still
 * there, before the ones of the other functions. The body is a guess.
 */
f32 RPTnsCtrlCpuTrainer::RandomRate() {
    return RPUtlRand::RandF();
}
