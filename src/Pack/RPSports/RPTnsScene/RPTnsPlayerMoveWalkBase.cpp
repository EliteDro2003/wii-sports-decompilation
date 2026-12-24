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
#include <Pack/RPSports/RPTnsScene/RPTnsSwing.h>

#include <cmath>

//! Normal walking speed (units per ball step)
static const f32 WALK_SPEED = 0.25f;
//! Distance to the side of the ball at which the player stands to hit it
static const f32 HIT_DISTANCE = 10.0f;
//! The walk aims to be at the target this many ball steps before the ball
static const f32 EARLY_TIME = 180.0f;
//! A player does not come closer to the net than this
static const f32 NET_DISTANCE = 8.0f;
//! Smallest and largest speed at which mPos follows mWalkPos (per ball step)
static const f32 FOLLOW_SPEED_MIN = 0.075f;
static const f32 FOLLOW_SPEED_MAX = 0.4f;

/**
 * @brief Gets the length of a vector without its height
 */
static inline f32 LenXZ(const nw4r::math::VEC3& rVec) {
    return nw4r::math::FSqrt(rVec.x * rVec.x + rVec.z * rVec.z);
}

/**
 * @brief Tests whether the path of a ball was calculated
 */
static inline BOOL IsValid(const RPTnsBallPredict* pPredict) {
    return pPredict->mpStart != NULL && pPredict->mpEnd != NULL;
}

/**
 * @brief Fills the targets from the path of a ball
 *
 * @details The targets are spread evenly over the part of the path that is in
 * reach. Each one is next to the ball, on the side that IsLeftSide picks.
 *
 * MATCH: UpdateTargets has the same body, but its locals are in another order
 * than in the inlined copies of this function.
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
                reach = HIT_DISTANCE;
            } else {
                reach = -HIT_DISTANCE;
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

    SetTargets(mPos, 0.0f, cNoSide);
    mpTarget = &mTargets[0];

    mWalkSpeed = WALK_SPEED;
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
 * @brief Stops every movement for a new point
 *
 * @details The derived classes set the start position after this. A CPU gets a
 * little of mStamina back.
 */
void RPTnsPlayerMoveWalkBase::OnStartPoint() {
    mPos = RPUtlDirMath::VEC3_ZERO;
    mDir = RPUtlDirMath::DIR_IDENTITY;
    mDir.x.x = -1.0f;
    mDir.z.z = -1.0f;
    mStepVelocity = RPUtlDirMath::VEC3_ZERO;
    mWalkPos = mPos;
    mWalkSpeed = WALK_SPEED;
    mLean = RPUtlDirMath::VEC3_ZERO;
    mSwingTime = 0;
    mIsReturn = FALSE;
    mIsStep = FALSE;
    mSwingWait = 0;

    SetTargets(mPos, 0.0f, cNoSide);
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
 *
 * @see FillTargets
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
                reach = HIT_DISTANCE;
            } else {
                reach = -HIT_DISTANCE;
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
 * @brief Tests whether the player takes a ball on the left side of the body
 *
 * @details When the ball is 30 units or more from the middle of the court, the
 * player stands between it and the middle. Everywhere else the side is the one
 * that the ball is on.
 *
 * @param pPos Position of the ball, in the player's own half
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
 * @brief Counts mSwingWait down, once per frame before the ball steps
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
 *
 * @details It makes the targets again while the player has to hit the ball,
 * because the side of the ball depends on where the player is.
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
 * @brief Updates the side and the direction, once per frame after the ball
 * steps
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
 * @brief Moves the player by one ball step
 *
 * @param isReal Whether this is not a simulated swing of RPTnsSwing
 */
void RPTnsPlayerMoveWalkBase::Step(int isReal) {
    CalcWalkSpeed();

    mSwingTime--;
    if (mSwingTime < -1) {
        mSwingTime = -1;
    }

    SelectTarget();

    // Walk to the target, just fast enough to be there before the ball. The
    // way back is always at full speed
    nw4r::math::VEC3 walk;
    nw4r::math::VEC3 diff;
    diff.x = mpTarget->pos.x - mWalkPos.x;
    diff.y = 0.0f;
    diff.z = mpTarget->pos.z - mWalkPos.z;

    RPTnsBall* pBall = mpPlayer->GetBall();
    int step = pBall != NULL ? pBall->mStep : 0;
    f32 time = mpTarget->time - step;
    time -= EARLY_TIME;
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

    // Step or jump of a swing: drag and gravity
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

    CalcCollision(isReal);

    // Stay away from the net
    if (mWalkPos.z < NET_DISTANCE) {
        mWalkPos.z = NET_DISTANCE;
    }
    if (mPos.z < NET_DISTANCE) {
        mPos.z = NET_DISTANCE;
    }

    // In a match, the player at the net stays in the front half of the way
    // between the net and the partner
    if (mpPlayer->GetFormation() && RPTnsConfig::GetInstance()->GetGameMode() ==
                                        RPTnsConfig::EGameMode_Vs) {
        nw4r::math::VEC3 partner = *mpPlayer->GetPartner()->GetPos();
        f32 limit = 0.5f * partner.z;
        if (mWalkPos.z > limit) {
            mWalkPos.z = limit;
        }
        // @bug This should limit mPos, like the test for the net above. When
        // the partner runs to the net, mPos stays behind the limit for a while.
        // Until it gets there, mWalkPos can't go closer to the net than the
        // limit
        if (mPos.z > limit) {
            mWalkPos.z = limit;
        }
    }

    // Let mPos follow mWalkPos: 1% of the way in each step, but not slower than
    // FOLLOW_SPEED_MIN. The height takes the whole way
    nw4r::math::VEC3 rest;
    rest.x = mWalkPos.x - mPos.x;
    rest.y = mWalkPos.y - mPos.y;
    rest.z = mWalkPos.z - mPos.z;

    nw4r::math::VEC3 move;
    move.x = 0.01f * rest.x;
    move.y = rest.y;
    move.z = 0.01f * rest.z;

    f32 moveLen = LenXZ(move);
    if (moveLen < FOLLOW_SPEED_MIN) {
        if (FOLLOW_SPEED_MIN >= LenXZ(rest)) {
            move.x = mWalkPos.x - mPos.x;
            move.z = mWalkPos.z - mPos.z;
        } else {
            f32 scale = FOLLOW_SPEED_MIN / moveLen;
            move.x *= scale;
            move.z *= scale;
        }
    }

    f32 total = nw4r::math::VEC3Len(&move);
    if (total > FOLLOW_SPEED_MAX) {
        f32 scale = FOLLOW_SPEED_MAX / total;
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
 *
 * @details The changes go into the ranges of this ball step, which
 * CalcCollision applies.
 *
 * @bug The normal is on the court, but mStepVelocity is in the player's own
 * half. For a player at the far end, X and Z have the wrong sign, so friction
 * on the ground makes a step faster, not slower. It is too weak to notice: at
 * most 1% of the speed into the ground.
 *
 * @param pNormal Normal of the surface, on the court
 * @param part What touches the surface, see EPart
 * @param depth How deep the part is in the surface
 * @param friction Largest friction, as a part of the speed into the surface
 * @param bounce Part of the speed that comes back
 */
void RPTnsPlayerMoveWalkBase::Collide(const nw4r::math::VEC3* pNormal, int part,
                                      f32 depth, f32 friction, f32 bounce) {
    nw4r::math::VEC3 vec;

    switch (part) {
    case EPart_WalkPos: {
        vec.x = pNormal->x * depth;
        vec.y = pNormal->y * depth;
        vec.z = pNormal->z * depth;
        mWalkPosRange.Add(vec);

        // Speed into the surface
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

    case EPart_Body: {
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
 * @brief Collides the player with the objects of the court
 *
 * @param isReal Whether this is not a simulated swing of RPTnsSwing
 */
void RPTnsPlayerMoveWalkBase::CalcCollision(int isReal) {
    mWalkPosRange.Clear();
    mVelocityRange.Clear();
    mPosRange.Clear();

    // The player is three spheres on the court: one at mWalkPos, and two for
    // the lower and the upper part of the body at mPos
    RPTnsObjManager* pObjManager = RPTnsMain::GetInstance()->GetObjManager();

    nw4r::math::VEC3 pos;
    pos = mWalkPos;
    pos.y += 5.75f;
    mpPlayer->Mirror(&pos, &pos);
    pObjManager->CollidePlayer(this, &pos, EPart_WalkPos,
                               reinterpret_cast<void*>(isReal), 5.75f);

    pos = mPos;
    pos.y += 5.75f;
    mpPlayer->Mirror(&pos, &pos);
    pObjManager->CollidePlayer(this, &pos, EPart_Body,
                               reinterpret_cast<void*>(isReal), 5.75f);

    pos = mPos;
    pos.x += 11.5f * mDir.y.x;
    pos.y += 11.5f * mDir.y.y;
    pos.z += 11.5f * mDir.y.z;
    mpPlayer->Mirror(&pos, &pos);
    pObjManager->CollidePlayer(this, &pos, EPart_Body,
                               reinterpret_cast<void*>(isReal), 4.0f);

    // Collide filled the ranges. Apply them in the player's own half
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
    StartReturn();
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
 *
 * @param pOffset Offset to add to the position first (optional)
 * @param rate Ratio, 0 for the position and 1 for the target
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
        p->side = cNoSide;
    } while (--p >= &mTargets[0]);
    mpTarget = &mTargets[0];
}

/**
 * @brief Picks the target for this ball step
 *
 * @details The player at the baseline keeps mTargets[0], the last one on a
 * path. The player at the net takes the first one that it can reach before the
 * ball, but only from the first third of the path.
 */
void RPTnsPlayerMoveWalkBase::SelectTarget() {
    bool isBack = mpPlayer->GetFormation() == 0;
    if (isBack) {
        return;
    }

    if (!mIsReturn) {
        RPTnsBall* pBall = mpPlayer->GetBall();
        int step = pBall != NULL ? pBall->mStep : 0;

        // The first 11 targets of the path: 31 down to 21
        Target* pLast = &mTargets[21];
        mpTarget = &mTargets[cTargetNum - 1];
        do {
            f32 time = mpTarget->time - step;
            if (time <= 0.0f) {
                // The ball is past it
                continue;
            }

            nw4r::math::VEC3 diff;
            diff.x = mpTarget->pos.x - mPos.x;
            diff.z = mpTarget->pos.z - mPos.z;
            if (WALK_SPEED * time > LenXZ(diff)) {
                break;
            }
        } while (--mpTarget >= pLast);

        if (mpTarget < pLast) {
            mpTarget = pLast;
        }
    } else {
        // StartReturn puts the waiting position here
        mpTarget = &mTargets[cTargetNum - 1];
    }
}

/**
 * @brief Starts the step or the jump of a swing
 *
 * @details For a forehand or a backhand, mSwingDistRate becomes the distance to
 * the ball: 0 at 10 units, 1 from 30 units on, and negative below 10 units. It
 * stays 0 when the function does not get that far.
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

    switch (mpPlayer->mpSwing->mState) {
    case RPTnsSwing::EState_Serve: {
        // Jump straight up to a high ball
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

    case RPTnsSwing::EState_Forehand:
    case RPTnsSwing::EState_Backhand: {
        RPTnsBall* pBall = mpPlayer->GetBall();
        if (pBall == NULL || pBall->mState == RPTnsBall::EState_Toss) {
            break;
        }

        // Only step when the ball is near the target
        f32 time = mpTarget->time - pBall->mStep;
        if (time > 150.0f || time < -150.0f) {
            break;
        }

        // From the player to where the ball will be in five frames
        nw4r::math::VEC3 ball;
        pBall->Predict(20, &ball, NULL);
        mpPlayer->Mirror(&ball, &ball);

        nw4r::math::VEC3 diff;
        diff.x = ball.x - mPos.x;
        diff.y = ball.y - mPos.y;
        diff.z = ball.z - mPos.z;

        // No step when the ball is on the other side of the body
        if (mpPlayer->mpSwing->mState == RPTnsSwing::EState_Forehand) {
            if (diff.x < -0.5f) {
                break;
            }
        } else {
            if (diff.x > 0.5f) {
                break;
            }
        }

        // Step to a ball that is far away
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

        // Jump to a high ball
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

        // Lean to the ball. A ball further away needs more, and can need a
        // longer pause before the player walks again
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

    // A player without stamina steps at half the speed. If there was no new
    // step, this scales what is left of the last one
    f32 speed = (0.5f + 0.5f * mStamina) * mpPlayer->mAbility.dashSpeed;
    mStepVelocity.x *= speed;
    mStepVelocity.z *= speed;
}

/**
 * @brief Updates the direction of the player, once per frame
 */
void RPTnsPlayerMoveWalkBase::CalcDir() {
    // Up axis: lean in a swing, and stand up at the end of it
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

    // Direction to look in: to the ball or the server while waiting for the
    // serve, otherwise straight to the net
    nw4r::math::VEC3 dir;
    if (RPTnsMain::GetInstance()->GetSequenceManager()->GetRule()->mState ==
        RPTnsRuleBase::EState_Ready) {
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

    // Angle to the net in degrees, positive to the right. The limit is 30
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

    // Turn there slowly, and make the axes orthogonal again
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
 * @brief Makes a CPU tired as it moves in a rally
 *
 * @details This lowers mStamina, and with it the speed in a match.
 */
void RPTnsPlayerMoveWalkBase::CalcTired() {
    if (RPTnsMain::GetInstance()->GetSequenceManager()->GetRule()->mState ==
        RPTnsRuleBase::EState_Play) {
        mStamina -= 0.001f * LenXZ(mVelocity);
        if (mStamina < 0.0f) {
            mStamina = 0.0f;
        }
    }
}

/**
 * @brief Reacts to the end of a point or a game in a match
 *
 * @param mode EMode_*: 0 after a game, to restore mStamina. 1 after a point, to
 * stop 30% of the way to the target
 */
void RPTnsPlayerMoveWalkBase::SetMode(int mode) {
    switch (mode) {
    case 0:
        mStamina = 1.0f;
        break;

    case 1:
        SetTargetRate(NULL, 0.3f);
        break;
    }
}
