#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveWalkBase.h>

#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallPredict.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>

#include <cmath>

// TODO: use RPTnsSwing.h
struct RPTnsSwingView {
    char unk0[0x8];
    int mType; // at 0x8
};

/**
 * @brief Gets the length of a vector without its height
 */
static inline f32 LenXZ(const nw4r::math::VEC3& rVec) {
    return nw4r::math::FSqrt(rVec.x * rVec.x + rVec.z * rVec.z);
}

/**
 * @brief Tests whether a path has points that a player can reach
 */
static inline BOOL IsValid(const RPTnsBallPredict* pPredict) {
    return pPredict->mpStart != NULL && pPredict->mpEnd != NULL;
}

/**
 * @brief Fills the targets from the path of a ball
 *
 * @details UpdateTargets has the same body, but the order of its locals in the
 * original is different from the inlined copies.
 */
inline void RPTnsPlayerMoveWalkBase::FillTargets(RPTnsBall* pBall) {
    RPTnsBallPredict* pPredict = pBall->mpPredict;

    if (IsValid(pPredict)) {
        Target* p = &mTargets[cTargetNum - 1];
        int i = 0;

        do {
            nw4r::math::VEC3 local;
            nw4r::math::VEC3 pos;
            f32 step;
            pPredict->GetPoint(i / 31.0f, &pos, &step);
            f32 time = step;
            mpPlayer->Mirror(&local, &pos);

            f32 reach;
            if (IsLeftSide(&local)) {
                p->side = RPTnsPlayer::ESide_Left;
                reach = 10.0f;
            } else {
                reach = -10.0f;
                p->side = RPTnsPlayer::ESide_Right;
            }
            p->pos.x = local.x + reach;
            p->pos.y = local.y;
            p->pos.z = local.z;
            p->time = time;

            i++;
        } while (--p >= &mTargets[0]);
    }
}

/**
 * @brief Constructor
 */
RPTnsPlayerMoveWalkBase::RPTnsPlayerMoveWalkBase() {}

/**
 * @brief Resets the state
 */
void RPTnsPlayerMoveWalkBase::OnReset() {
    mWalkPos = mPos;
    mStepVelocity = RPUtlDirMath::VEC3_ZERO;

    SetTargets(mPos, 0.0f, 3);
    mpTarget = &mTargets[0];

    mWalkSpeed = 0.25f;
    mLean = RPUtlDirMath::VEC3_ZERO;
    mSwingTime = 0;
    mLeanTime = 0;
    mIsReturn = FALSE;
    mIsStep = FALSE;

    mWalkPosRange.Clear();
    mVelocityRange.Clear();
    mPosRange.Clear();

    mSwingWait = 0;
}

/**
 * @brief Puts the player at the start position of a point
 */
void RPTnsPlayerMoveWalkBase::OnStartPoint() {
    mPos = RPUtlDirMath::VEC3_ZERO;
    mDir = RPUtlDirMath::DIR_IDENTITY;
    mDir.x.x = -1.0f;
    mDir.z.z = -1.0f;
    mStepVelocity = RPUtlDirMath::VEC3_ZERO;
    mWalkPos = mPos;
    mWalkSpeed = 0.25f;
    mLean = RPUtlDirMath::VEC3_ZERO;
    mSwingTime = 0;
    mIsReturn = FALSE;
    mIsStep = FALSE;
    mSwingWait = 0;

    SetTargets(mPos, 0.0f, 3);
    mpTarget = &mTargets[0];

    if (mpPlayer->mCtrlKind == RPTnsPlayerManager::ECtrl_Cpu) {
        mStamina += 0.05f;
        if (mStamina > 1.0f) {
            mStamina = 1.0f;
        }
    }
}

/**
 * @brief Fills the targets from the path of a ball
 */
void RPTnsPlayerMoveWalkBase::UpdateTargets(RPTnsBall* pBall) {
    RPTnsBallPredict* pPredict = pBall->mpPredict;

    if (IsValid(pPredict)) {
        Target* p = &mTargets[cTargetNum - 1];
        int i = 0;

        do {
            nw4r::math::VEC3 pos;
            nw4r::math::VEC3 local;
            f32 step;
            pPredict->GetPoint(i / 31.0f, &pos, &step);
            f32 time = step;
            mpPlayer->Mirror(&local, &pos);

            f32 reach;
            if (IsLeftSide(&local)) {
                p->side = RPTnsPlayer::ESide_Left;
                reach = 10.0f;
            } else {
                reach = -10.0f;
                p->side = RPTnsPlayer::ESide_Right;
            }
            p->pos.x = local.x + reach;
            p->pos.y = local.y;
            p->pos.z = local.z;
            p->time = time;

            i++;
        } while (--p >= &mTargets[0]);
    }
}

/**
 * @brief Tests which side of the player a point is on
 */
BOOL RPTnsPlayerMoveWalkBase::IsLeftSide(const nw4r::math::VEC3* pPos) {
    if (pPos->x >= 30.0f) {
        return FALSE;
    }
    if (pPos->x <= -30.0f) {
        return TRUE;
    }
    return mpPlayer->GetPos()->x > pPos->x;
}

/**
 * @brief Updates the timers, once per frame
 */
void RPTnsPlayerMoveWalkBase::PreCalc() {
    mSlideSpeed = 0.0f;

    mSwingWait--;
    if (mSwingWait < 0) {
        mSwingWait = 0;
    }
}

/**
 * @brief Updates the movement for one ball step
 */
void RPTnsPlayerMoveWalkBase::SubCalc() {
    if (mpPlayer->IsTurn() && !mpPlayer->mpBalls->IsEmpty()) {
        RPTnsBall* pBall = mpPlayer->GetBall();
        if (pBall != NULL) {
            FillTargets(pBall);
        }
    }

    Step(1);
}

/**
 * @brief Updates the side and the direction, once per frame
 */
void RPTnsPlayerMoveWalkBase::Calc() {
    if (mpTarget->side == RPTnsPlayer::ESide_Right) {
        mpPlayer->mSide = RPTnsPlayer::ESide_Right;
    } else if (mpTarget->side == RPTnsPlayer::ESide_Left) {
        mpPlayer->mSide = RPTnsPlayer::ESide_Left;
    } else {
        mpPlayer->mSide = RPTnsPlayer::ESide_None;
    }

    CalcDir();

    if (mpPlayer->mCtrlKind == RPTnsPlayerManager::ECtrl_Cpu) {
        CalcTired();
    }
}

/**
 * @brief Moves the player
 */
void RPTnsPlayerMoveWalkBase::Step(int arg0) {
    CalcWalkSpeed();

    mSwingTime--;
    if (mSwingTime < -1) {
        mSwingTime = -1;
    }

    SelectTarget();

    nw4r::math::VEC3 walk;
    nw4r::math::VEC3 diff;
    diff.x = mpTarget->pos.x - mWalkPos.x;
    diff.y = 0.0f;
    diff.z = mpTarget->pos.z - mWalkPos.z;

    RPTnsBall* pBall = mpPlayer->GetBall();
    int step = pBall != NULL ? pBall->mStep : 0;
    f32 time = mpTarget->time - step;
    time -= 180.0f;
    if (time < 1.0f) {
        time = 1.0f;
    }
    if (mIsReturn) {
        time = 1.0f;
    }

    f32 len = LenXZ(diff);
    f32 speed = len / time;
    if (speed > mWalkSpeed) {
        speed = mWalkSpeed;
    }

    if (len == 0.0f) {
        walk = RPUtlDirMath::VEC3_ZERO;
    } else {
        speed /= len;
        walk.x = diff.x * speed;
        walk.y = 0.0f;
        walk.z = diff.z * speed;
    }

    mStepVelocity.x *= 0.995f;
    mStepVelocity.y *= 0.995f;
    mStepVelocity.z *= 0.995f;
    mStepVelocity.y += -0.005f;

    mWalkPos.x += walk.x + mStepVelocity.x;
    mWalkPos.y += walk.y + mStepVelocity.y;
    mWalkPos.z += walk.z + mStepVelocity.z;

    nw4r::math::VEC3 old = mPos;
    mPos.x += mStepVelocity.x;
    mPos.y += mStepVelocity.y;
    mPos.z += mStepVelocity.z;

    CalcCollision(arg0);

    if (mWalkPos.z < 8.0f) {
        mWalkPos.z = 8.0f;
    }
    if (mPos.z < 8.0f) {
        mPos.z = 8.0f;
    }

    if (mpPlayer->GetFormation() && RPTnsConfig::GetInstance()->GetGameMode() ==
                                        RPTnsConfig::EGameMode_Vs) {
        nw4r::math::VEC3 partner = *mpPlayer->GetPartner()->GetPos();
        f32 limit = 0.5f * partner.z;
        if (mWalkPos.z > limit) {
            mWalkPos.z = limit;
        }
        // @bug Should probably limit mPos
        if (mPos.z > limit) {
            mWalkPos.z = limit;
        }
    }

    nw4r::math::VEC3 rest;
    rest.x = mWalkPos.x - mPos.x;
    rest.y = mWalkPos.y - mPos.y;
    rest.z = mWalkPos.z - mPos.z;

    nw4r::math::VEC3 move;
    move.x = 0.01f * rest.x;
    move.y = rest.y;
    move.z = 0.01f * rest.z;

    f32 moveLen = LenXZ(move);
    if (moveLen < 0.075f) {
        if (0.075f >= LenXZ(rest)) {
            move.x = mWalkPos.x - mPos.x;
            move.z = mWalkPos.z - mPos.z;
        } else {
            f32 scale = 0.075f / moveLen;
            move.x *= scale;
            move.z *= scale;
        }
    }

    f32 total = nw4r::math::VEC3Len(&move);
    if (total > 0.4f) {
        f32 scale = 0.4f / total;
        move.x *= scale;
        move.y *= scale;
        move.z *= scale;
    }

    mPos.x += move.x;
    mPos.y += move.y;
    mPos.z += move.z;

    mVelocity.x = mPos.x - old.x;
    mVelocity.y = mPos.y - old.y;
    mVelocity.z = mPos.z - old.z;
}

/**
 * @brief Reacts to a surface that a part of the player touches
 */
void RPTnsPlayerMoveWalkBase::Collide(const nw4r::math::VEC3* pNormal, int part,
                                      f32 depth, f32 friction, f32 bounce) {
    nw4r::math::VEC3 vec;

    switch (part) {
    case 0: {
        vec.x = pNormal->x * depth;
        vec.y = pNormal->y * depth;
        vec.z = pNormal->z * depth;
        mWalkPosRange.Add(vec);

        f32 speed = -pNormal->x * mStepVelocity.x -
                    pNormal->y * mStepVelocity.y - pNormal->z * mStepVelocity.z;
        if (speed > 0.0f) {
            // Part of the velocity along the surface
            nw4r::math::VEC3 slide;
            slide.x = pNormal->x * speed + mStepVelocity.x;
            slide.y = pNormal->y * speed + mStepVelocity.y;
            slide.z = pNormal->z * speed + mStepVelocity.z;

            f32 len = nw4r::math::VEC3Len(&slide);
            f32 max = speed * friction;
            if (len > max) {
                f32 scale = max / len;
                slide.x *= scale;
                slide.y *= scale;
                slide.z *= scale;
                len = max;
            }
            if (len > mSlideSpeed) {
                mSlideSpeed = len;
            }

            speed *= 1.0f + bounce;
            vec.x = pNormal->x * speed - slide.x;
            vec.y = pNormal->y * speed - slide.y;
            vec.z = pNormal->z * speed - slide.z;
            mVelocityRange.Add(vec);
        }
        break;
    }

    case 1: {
        vec.x = pNormal->x * depth;
        vec.y = pNormal->y * depth;
        vec.z = pNormal->z * depth;
        mPosRange.Add(vec);
        mIsStep = FALSE;
        break;
    }
    }
}

/**
 * @brief Collides the player with the court
 */
void RPTnsPlayerMoveWalkBase::CalcCollision(int arg0) {
    mWalkPosRange.Clear();
    mVelocityRange.Clear();
    mPosRange.Clear();

    RPTnsObjManager* pObjManager = RPTnsMain::GetInstance()->GetObjManager();

    nw4r::math::VEC3 pos;
    pos = mWalkPos;
    pos.y += 5.75f;
    mpPlayer->Mirror(&pos, &pos);
    pObjManager->CollidePlayer(this, &pos, 0, reinterpret_cast<void*>(arg0),
                               5.75f);

    pos = mPos;
    pos.y += 5.75f;
    mpPlayer->Mirror(&pos, &pos);
    pObjManager->CollidePlayer(this, &pos, 1, reinterpret_cast<void*>(arg0),
                               5.75f);

    pos = mPos;
    pos.x += 11.5f * mDir.y.x;
    pos.y += 11.5f * mDir.y.y;
    pos.z += 11.5f * mDir.y.z;
    mpPlayer->Mirror(&pos, &pos);
    pObjManager->CollidePlayer(this, &pos, 1, reinterpret_cast<void*>(arg0),
                               4.0f);

    nw4r::math::VEC3 add;

    add = RPUtlDirMath::VEC3_ZERO;
    add.x += mWalkPosRange.min.x + mWalkPosRange.max.x;
    add.y += mWalkPosRange.min.y + mWalkPosRange.max.y;
    add.z += mWalkPosRange.min.z + mWalkPosRange.max.z;
    mpPlayer->Mirror(&add, &add);
    mWalkPos += add;

    add = RPUtlDirMath::VEC3_ZERO;
    add.x += mVelocityRange.min.x + mVelocityRange.max.x;
    add.y += mVelocityRange.min.y + mVelocityRange.max.y;
    add.z += mVelocityRange.min.z + mVelocityRange.max.z;
    mpPlayer->Mirror(&add, &add);
    mStepVelocity += add;

    add = RPUtlDirMath::VEC3_ZERO;
    add.x += mPosRange.min.x + mPosRange.max.x;
    add.y += mPosRange.min.y + mPosRange.max.y;
    add.z += mPosRange.min.z + mPosRange.max.z;
    mpPlayer->Mirror(&add, &add);
    mPos += add;
}

/**
 * @brief Called when the player swings
 */
void RPTnsPlayerMoveWalkBase::OnSwing() {
    StartSwing();
}

/**
 * @brief Called when a player of the same team hits a ball
 */
void RPTnsPlayerMoveWalkBase::OnTeamShot(RPTnsBall* pBall) {
    VF_0x4C();
    mpPlayer->RemoveBall(pBall, TRUE);
}

/**
 * @brief Called when the path of a ball of the other team changes
 */
void RPTnsPlayerMoveWalkBase::OnEnemyBallPath(RPTnsBall* pBall) {
    FillTargets(pBall);
}

/**
 * @brief Walks to a point between the position and the target
 */
void RPTnsPlayerMoveWalkBase::SetTargetRate(const nw4r::math::VEC3* pOffset,
                                            f32 rate) {
    nw4r::math::VEC3 pos = *mpPlayer->GetPos();
    if (pOffset != NULL) {
        pos.x += pOffset->x;
        pos.z += pOffset->z;
    }

    pos.x += rate * (mpTarget->pos.x - pos.x);
    pos.y = 0.0f;
    pos.z += rate * (mpTarget->pos.z - pos.z);

    Target* p = &mTargets[cTargetNum - 1];
    do {
        p->pos = pos;
        p->time = 0.0f;
        p->side = 3;
    } while (--p >= &mTargets[0]);
    mpTarget = &mTargets[0];
}

/**
 * @brief Picks the first target that the player can reach in time
 */
void RPTnsPlayerMoveWalkBase::SelectTarget() {
    bool isBack = mpPlayer->GetFormation() == 0;
    if (isBack) {
        return;
    }

    if (!mIsReturn) {
        RPTnsBall* pBall = mpPlayer->GetBall();
        int step = pBall != NULL ? pBall->mStep : 0;

        Target* pLast = &mTargets[21];
        mpTarget = &mTargets[cTargetNum - 1];
        do {
            f32 time = mpTarget->time - step;
            if (time <= 0.0f) {
                continue;
            }

            nw4r::math::VEC3 diff;
            diff.x = mpTarget->pos.x - mPos.x;
            diff.z = mpTarget->pos.z - mPos.z;
            if (0.25f * time > LenXZ(diff)) {
                break;
            }
        } while (--mpTarget >= pLast);

        if (mpTarget < pLast) {
            mpTarget = pLast;
        }
    } else {
        mpTarget = &mTargets[cTargetNum - 1];
    }
}

/**
 * @brief Starts the step or the jump of a swing
 */
void RPTnsPlayerMoveWalkBase::StartSwing() {
    mSwingDistRate = 0.0f;

    if (!mpPlayer->IsTurn()) {
        return;
    }
    if (mSwingWait > 0) {
        return;
    }
    if (mIsStep) {
        return;
    }
    mIsStep = TRUE;

    switch (reinterpret_cast<RPTnsSwingView*>(mpPlayer->mpSwing)->mType) {
    case 2: {
        nw4r::math::VEC3 ball;
        mpPlayer->Mirror(&ball, mpPlayer->GetBallPos());

        nw4r::math::VEC3 diff;
        diff.x = ball.x - mPos.x;
        diff.y = ball.y - mPos.y;
        diff.z = ball.z - mPos.z;

        if (diff.y > 10.0f) {
            f32 rate = (diff.y - 10.0f) / 20.0f;
            if (rate > 1.0f) {
                rate = 1.0f;
            } else if (rate < 0.0f) {
                rate = 0.0f;
            }
            mStepVelocity.x = 0.0f;
            mStepVelocity.y = 0.44f * rate;
            mStepVelocity.z = 0.0f;
        }

        mSwingTime = 120;
        mLean = RPUtlDirMath::VEC3_ZERO;
        break;
    }

    case 0:
    case 1: {
        RPTnsBall* pBall = mpPlayer->GetBall();
        if (pBall == NULL || pBall->mState == RPTnsBall::EState_Toss) {
            break;
        }

        f32 time = mpTarget->time - pBall->mStep;
        if (time > 150.0f || time < -150.0f) {
            break;
        }

        nw4r::math::VEC3 ball;
        pBall->Predict(20, &ball, NULL);
        mpPlayer->Mirror(&ball, &ball);

        nw4r::math::VEC3 diff;
        diff.x = ball.x - mPos.x;
        diff.y = ball.y - mPos.y;
        diff.z = ball.z - mPos.z;

        if (reinterpret_cast<RPTnsSwingView*>(mpPlayer->mpSwing)->mType == 0) {
            if (diff.x < -0.5f) {
                break;
            }
        } else {
            if (diff.x > 0.5f) {
                break;
            }
        }

        f32 len = LenXZ(diff);
        f32 rate = (len - 10.0f) / 20.0f;
        if (rate > 0.0f) {
            if (rate > 1.0f) {
                rate = 1.0f;
            }
            f32 speed = 0.25f * rate / len;
            mStepVelocity.x = diff.x * speed;
            mStepVelocity.y = 0.2f * rate;
            mStepVelocity.z = diff.z * speed;
        }
        mSwingDistRate = rate;

        f32 height = (diff.y - 10.0f) / 20.0f;
        if (height > 0.0f) {
            if (height > 1.0f) {
                height = 1.0f;
            }
            f32 speed = 0.46f * height;
            if (speed > mStepVelocity.y) {
                mStepVelocity.y = speed;
            }
        }

        f32 lean = LenXZ(diff);
        if (0.0f < lean) {
            f32 t = (lean - 7.5f) / 32.5f;
            if (t < 0.0f) {
                t = 0.0f;
            } else if (t > 1.0f) {
                t = 1.0f;
            }

            f32 scale = (0.0125f + 0.0625f * t) / lean;
            f32 swingTime = 112.0f * t;
            if (swingTime < 90.0f) {
                swingTime = 90.0f;
            }

            mSwingTime = swingTime;
            mLeanTime = 10.0f * t;
            mLean.x = diff.x * scale;
            mLean.y = 0.0f;
            mLean.z = diff.z * scale;
        }

        mSwingWait = 30;
        break;
    }
    }

    f32 speed = (0.5f + 0.5f * mStamina) * mpPlayer->mAbility.dashSpeed;
    mStepVelocity.x *= speed;
    mStepVelocity.z *= speed;
}

/**
 * @brief Updates the direction of the player
 */
void RPTnsPlayerMoveWalkBase::CalcDir() {
    if (mSwingTime < mLeanTime && !mIsStep) {
        mDir.y.x += 0.1f * -mDir.y.x;
        mDir.y.y += 0.1f * (1.0f - mDir.y.y);
        mDir.y.z += 0.1f * -mDir.y.z;
    } else {
        mDir.y.x += mLean.x;
        mDir.y.y += mLean.y;
        mDir.y.z += mLean.z;
    }
    if (!RPUtlDirMath::Normalize(&mDir.y, mDir.y)) {
        mDir.y = RPUtlDirMath::VEC3_Y;
    }

    nw4r::math::VEC3 dir;
    if (RPTnsMain::GetInstance()->GetSequenceManager()->GetRule()->mState ==
        1) {
        nw4r::math::VEC3 ball;
        RPTnsBall* pBall = mpPlayer->GetBall();
        if (pBall != NULL) {
            ball = pBall->GetPos();
        } else {
            int server = RPTnsMain::GetInstance()
                             ->GetSequenceManager()
                             ->GetRule()
                             ->GetServer();
            ball = RPTnsMain::GetInstance()
                       ->GetPlayerManager()
                       ->GetPlayer(server)
                       ->mPos;
        }
        mpPlayer->Mirror(&ball, &ball);

        dir.x = ball.x - mPos.x;
        dir.y = 0.0f;
        dir.z = ball.z - mPos.z;
        if (!RPUtlDirMath::Normalize(&dir, dir)) {
            dir.x = dir.y = 0.0f;
            dir.z = -1.0f;
        }

        if (dir.z > 1.0f) {
            dir.z = 1.0f;
        } else if (dir.z < -1.0f) {
            dir.z = -1.0f;
        }
    } else {
        dir.x = dir.y = 0.0f;
        dir.z = -1.0f;
    }

    f32 angle = 57.29578f * std::acosf(-dir.z);
    if (dir.x < 0.0f) {
        angle = -angle;
    }
    if (angle > 30.0f) {
        angle = 30.0f;
    } else if (angle < -30.0f) {
        angle = -30.0f;
    }

    dir.z = -nw4r::math::CosDeg(angle);
    dir.x = nw4r::math::SinDeg(angle);

    mDir.z.x += 0.05f * dir.x;
    mDir.z.z += 0.05f * dir.z;
    nw4r::math::VEC3Normalize(&mDir.z, &mDir.z);

    nw4r::math::VEC3Cross(&mDir.x, &mDir.y, &mDir.z);
    if (!RPUtlDirMath::Normalize(&mDir.x, mDir.x)) {
        mDir.x = RPUtlDirMath::VEC3_X;
    }
    nw4r::math::VEC3Cross(&mDir.z, &mDir.x, &mDir.y);
}

/**
 * @brief Slows a CPU down as it walks
 */
void RPTnsPlayerMoveWalkBase::CalcTired() {
    if (RPTnsMain::GetInstance()->GetSequenceManager()->GetRule()->mState ==
        2) {
        mStamina -= 0.001f * LenXZ(mVelocity);
        if (mStamina < 0.0f) {
            mStamina = 0.0f;
        }
    }
}

/**
 * @brief Changes how the player moves
 *
 * @param arg0 0 to restore mStamina, 1 to walk a part of the way to the target
 */
void RPTnsPlayerMoveWalkBase::SetMode(int arg0) {
    switch (arg0) {
    case 0:
        mStamina = 1.0f;
        break;

    case 1:
        SetTargetRate(NULL, 0.3f);
        break;
    }
}
