#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCtrl.h>
#include <Pack/RPSports/RPTnsScene/RPTnsField.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSound.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSwing.h>

#include <nw4r/math.h>

#include <cmath>

/**
 * @brief Destructor
 */
RPTnsSwing::~RPTnsSwing() {}

/**
 * @brief Constructor
 */
RPTnsSwing::RPTnsSwing() {}

void RPTnsSwing::Reset() {
    mState = EState_None;
    mAngle = 0.0f;
    mHitAngle = 0.0f;
    mHitPitch = 0.0f;
    mHitReach = 12.5f;
    mRacketPos = RPUtlDirMath::VEC3_ZERO;
    mRacketDir = RPUtlDirMath::DIR_IDENTITY;
    mPitch = 0.0f;
    mTargetPitch = 0.0f;
    mRemotePitch = 0.0f;
    mIsMiss = FALSE;
    mSoundTime = 0;
    mHeightRate = 1.0f;
    mIsHitEnable = TRUE;
}

void RPTnsSwing::PreCalc() {
    f32 startAngle = 140.0f * RPUtlDirMath::DEG_TO_RAD;
    f32 endAngle = 10.0f * RPUtlDirMath::DEG_TO_RAD;
    mStartAngle = startAngle;
    mEndAngle = endAngle;

    if (mState == EState_None) {
        if (mAngle >= 0.0f) {
            mTargetPitch = mRemotePitch;
        } else {
            mTargetPitch = -mRemotePitch;
        }
    }

    if (mPitch >= mTargetPitch) {
        mPitch -= 0.05f;
        if (mPitch < mTargetPitch) {
            mPitch = mTargetPitch;
        }
    } else {
        mPitch += 0.05f;
        if (mPitch > mTargetPitch) {
            mPitch = mTargetPitch;
        }
    }

    mHeightRate = mpPlayer->GetFormation() ? 0.7f : 1.0f;
}

void RPTnsSwing::SubCalc() {
    Step();

    if (!mIsHitEnable) {
        return;
    }

    RPTnsPlayer* pLast;
    RPTnsBall* pBall = mpPlayer->GetBall();
    if (pBall == NULL) {
        return;
    }
    pLast = pBall->mpPlayer;
    if (pLast != NULL && pLast->GetTeam() == mpPlayer->GetTeam()) {
        return;
    }
    if (!mIsMiss && IsHit(&pBall->mPos)) {
        mpPlayer->Shot(pBall);
    }
}

void RPTnsSwing::Calc() {
    CalcRacket();

    if (--mSoundTime != 0) {
        return;
    }

    RPTnsSound* pSound = mpPlayer->mpSoundObject;
    if (mpPlayer->mCtrlKind == 1) {
        pSound->setRemoteFlag(mpPlayer->mpData->GetChannelMask());
        pSound->PlayRacket(11, mpPlayer->mIndex, mpPlayer->mpCtrl->mPower);
        pSound->PlayRacket(12, mpPlayer->mIndex, mpPlayer->mpCtrl->mPower);
    } else {
        pSound->PlayRacket(13, mpPlayer->mIndex, mpPlayer->mpCtrl->mPower);
    }
}

BOOL RPTnsSwing::Step() {
    switch (mState) {
    case EState_Forehand:
        mAngle -= 0.07f;
        if (mAngle < mEndAngle) {
            mAngle = mEndAngle;
            mState = EState_None;
            return TRUE;
        }
        break;

    case EState_Backhand:
        mAngle += 0.07f;
        if (mAngle > -mEndAngle) {
            mAngle = -mEndAngle;
            mState = EState_None;
            return TRUE;
        }
        break;

    case EState_Serve:
        if (mpPlayer->mpData->mHand != 0) {
            mAngle += 0.07f;
            if (mAngle > -mEndAngle) {
                mAngle = -mEndAngle;
                mState = EState_None;
                return TRUE;
            }
        } else {
            mAngle -= 0.07f;
            if (mAngle < mEndAngle) {
                mAngle = mEndAngle;
                mState = EState_None;
                return TRUE;
            }
        }
        break;

    case EState_None:
        if (mpPlayer->mState != RPTnsPlayer::EState_Serve &&
            mpPlayer->IsTurn()) {
            // Move the racket back for the next swing
            if (mpPlayer->GetMoveSide() == RPTnsPlayer::ESide_0) {
                mAngle += 0.02f;
                if (mAngle > mStartAngle) {
                    mAngle = mStartAngle;
                }
            } else {
                mAngle -= 0.02f;
                if (mAngle < -mStartAngle) {
                    mAngle = -mStartAngle;
                }
            }
        } else if (mAngle > 0.0f) {
            mAngle -= 0.02f;
            if (mAngle < 0.0f) {
                mAngle = 0.0f;
            }
        } else {
            mAngle += 0.02f;
            if (mAngle > 0.0f) {
                mAngle = 0.0f;
            }
        }

        mIsMiss = TRUE;
        break;
    }

    return FALSE;
}

void RPTnsSwing::Start(int type) {
    switch (type) {
    case EState_Forehand:
        mAngle = mStartAngle;
        break;

    case EState_Backhand:
        mAngle = -mStartAngle;
        break;

    case EState_Serve:
        if (mpPlayer->mpData->mHand != 0) {
            mAngle = -mStartAngle;
        } else {
            mAngle = mStartAngle;
        }
        break;

    default:
        return;
    }

    mState = type;
    mIsMiss = TRUE;
    mSoundTime = 2;
    mIsHitEnable = TRUE;
}

BOOL RPTnsSwing::IsInArea(const nw4r::math::VEC3* pBallPos,
                          const nw4r::math::VEC3* pCenter, f32 angle, f32 min,
                          f32 max, f32 pitchRange, f32 angleRange) const {
    nw4r::math::VEC3 diff;
    diff.x = pBallPos->x - pCenter->x;
    diff.y = (pBallPos->y - pCenter->y) / mHeightRate;
    diff.z = pBallPos->z - pCenter->z;

    f32 lenSq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
    if (lenSq > max * max) {
        return FALSE;
    }
    if (lenSq < min * min) {
        return FALSE;
    }

    f32 absAngle;
    if (angle < 0.0f) {
        diff.x = -diff.x;
        absAngle = -angle;
    } else {
        absAngle = angle;
    }

    nw4r::math::VEC3 upper;
    upper.x = -nw4r::math::SinRad(pitchRange);
    upper.y = nw4r::math::CosRad(pitchRange);
    nw4r::math::VEC3 lower;
    lower.x = upper.x;
    lower.y = -upper.y;

    if (upper.x * diff.x + upper.y * diff.y > 0.0f &&
        lower.x * diff.x + lower.y * diff.y > 0.0f) {
        return FALSE;
    }

    f32 cos = diff.z / nw4r::math::FSqrt(lenSq);

    f32 angleMin = absAngle - angleRange;
    if (angleMin < 0.0f) {
        angleMin = 0.0f;
    }
    if (cos < -nw4r::math::CosRad(angleMin)) {
        return FALSE;
    }

    f32 angleMax = absAngle + angleRange;
    if (angleMax > NW4R_MATH_PI) {
        angleMax = NW4R_MATH_PI;
    }
    if (cos > -nw4r::math::CosRad(angleMax)) {
        return FALSE;
    }

    return TRUE;
}

/**
 * @brief Tests whether the net is between the ball and the player
 */
static inline BOOL IsBehindNet(const RPTnsPlayer* pPlayer,
                               const nw4r::math::VEC3* pBallPos) {
    nw4r::math::VEC3 pos;
    pPlayer->Mirror(&pos, pBallPos);

    if (pos.z >= 0.0f) {
        return FALSE;
    }
    if (pos.y >= 10.0f) {
        return FALSE;
    }
    if (pos.x >= 65.0f) {
        return FALSE;
    }
    if (pos.x <= -65.0f) {
        return FALSE;
    }

    f32 z = 40.0f * (pos.y - 10.0f) / 10.0f;
    return !(pos.z <= z);
}

BOOL RPTnsSwing::IsHit(const nw4r::math::VEC3* pBallPos) const {
    if (IsBehindNet(mpPlayer, pBallPos)) {
        return FALSE;
    }

    RPTnsField* pField = RPTnsMain::GetInstance()->GetObjManager()->mpField;
    if (pField != NULL && pField->IsNearSideWall(pBallPos)) {
        return FALSE;
    }

    const nw4r::math::VEC3* pPlayerPos = mpPlayer->GetPos();

    f32 angle;
    switch (mState) {
    case EState_Forehand:
        angle = mAngle - NW4R_MATH_PI / 2;
        break;

    case EState_Backhand:
        angle = NW4R_MATH_PI / 2 + mAngle;
        break;

    case EState_Serve:
        if (mpPlayer->mpData->mHand != 0) {
            angle = NW4R_MATH_PI / 2 + mAngle;
        } else {
            angle = mAngle - NW4R_MATH_PI / 2;
        }
        break;

    default:
        return FALSE;
    }

    f32 limit = 70.0f * RPUtlDirMath::DEG_TO_RAD;
    if (angle < -limit) {
        return FALSE;
    }
    if (angle > limit) {
        return FALSE;
    }

    nw4r::math::VEC3 ballPos;
    mpPlayer->Mirror(&ballPos, pBallPos);

    nw4r::math::VEC3 center;
    center.x = pPlayerPos->x;
    center.y = 5.0f + pPlayerPos->y;
    center.z = pPlayerPos->z;

    // TODO: Not matched. The original has DEG_TO_RAD in f1 and 4.0f in f3 here
    // and loads mAngle last; this swaps the two registers.
    // No effect: any order of the locals, angles written in the call, inline
    // helpers for the center, the degrees or mAngle, pointers and references to
    // mAngle and DEG_TO_RAD. Worse: *= for the angles, the center after the
    // angles or through its constructor, all of this in an inline function.
    f32 angleRange = 4.0f * RPUtlDirMath::DEG_TO_RAD;
    f32 pitchRange = 120.0f * RPUtlDirMath::DEG_TO_RAD;
    return IsInArea(&ballPos, &center, mAngle, 5.0f, 25.0f, pitchRange,
                    angleRange);
}

void RPTnsSwing::SaveState() {
    mSavedAngle = mAngle;
    mSavedState = mState;
}

void RPTnsSwing::RestoreState() {
    mAngle = mSavedAngle;
    mState = mSavedState;
}

RPTnsBall* RPTnsSwing::Simulate(int type, f32* pAngle,
                                nw4r::math::VEC3* pHitPos, f32* pPitch,
                                int delay) {
    RPTnsBall* pHit;
    RPTnsBall* pBall = mpPlayer->GetBall();
    if (pBall == NULL) {
        return NULL;
    }

    mpPlayer->SaveState();
    pBall->Save(NULL);

    while (--delay >= 0) {
        pBall->Step(FALSE);
        mpPlayer->MoveStep(0);
    }

    Start(type);
    mpPlayer->mpMove->OnSwing();

    while (TRUE) {
        pBall->Step(FALSE);
        mpPlayer->MoveStep(0);

        if (Step()) {
            pHit = NULL;
            break;
        }

        if (IsHit(&pBall->mPos)) {
            if (pAngle != NULL) {
                *pAngle = mAngle * RPUtlDirMath::RAD_TO_DEG;
            }
            if (pHitPos != NULL) {
                mpPlayer->Mirror(pHitPos, &pBall->mPos);
                if (pPitch != NULL) {
                    f32 reach;
                    CalcReach(pHitPos, pPitch, &reach);
                }
            }
            pHit = pBall;
            break;
        }
    }

    mpPlayer->RestoreState();
    pBall->Load(NULL);
    return pHit;
}

RPTnsBall* RPTnsSwing::FindHit() {
    RPTnsBall* pHit;
    RPTnsBall* pBall = mpPlayer->GetBall();
    if (pBall == NULL) {
        return NULL;
    }

    if (RPTnsConfig::GetInstance()->GetGameMode() ==
            RPTnsConfig::EGameMode_Vs &&
        mpPlayer->GetFormation() &&
        mpPlayer->GetBall()->mState == RPTnsBall::EState_Serve) {
        return NULL;
    }

    mpPlayer->SaveState();
    pBall->Save(NULL);

    f32 pitch = mState == EState_Serve ? NW4R_MATH_PI / 2 : 0.0f;

    while (TRUE) {
        pBall->Step(FALSE);
        mpPlayer->MoveStep(0);

        if (Step()) {
            mHitAngle = 0.5f * (mStartAngle + mEndAngle);
            if (mState == EState_Backhand) {
                mHitAngle = -mHitAngle;
            }
            mHitPitch = pitch;
            mHitReach = 25.0f;
            pHit = NULL;
            break;
        }

        if (IsHit(&pBall->mPos)) {
            nw4r::math::VEC3 pos;
            mpPlayer->Mirror(&pos, &pBall->mPos);
            mHitAngle = mAngle;
            CalcReach(&pos, &mHitPitch, &mHitReach);
            pHit = pBall;
            break;
        }
    }

    mpPlayer->RestoreState();
    pBall->Load(NULL);

    mPitch = mHitPitch;
    mTargetPitch = mHitPitch;
    if (pHit != NULL) {
        mIsMiss = FALSE;
    }

    return pHit;
}

void RPTnsSwing::CalcReach(const nw4r::math::VEC3* pPos, f32* pPitch,
                           f32* pReach) const {
    const nw4r::math::VEC3* pPlayerPos = mpPlayer->GetPos();

    nw4r::math::VEC3 center;
    center.x = pPlayerPos->x;
    center.y = 5.0f + pPlayerPos->y;
    center.z = pPlayerPos->z;

    nw4r::math::VEC3 diff;
    diff.x = pPos->x - center.x;
    diff.y = pPos->y - center.y;
    diff.z = pPos->z - center.z;

    f32 len = nw4r::math::FSqrt(diff.x * diff.x + diff.y * diff.y);
    f32 sin = 0.0f == len ? 0.0f : diff.y / len;
    if (sin > 1.0f) {
        sin = 1.0f;
    } else if (sin < -1.0f) {
        sin = -1.0f;
    }

    f32 pitch = std::asin(sin);
    if (mState == EState_Forehand ||
        (mState == EState_Serve && mpPlayer->mpData->mHand == 0)) {
        if (mAngle * diff.x >= 0.0f) {
            *pPitch = pitch;
        } else {
            *pPitch = NW4R_MATH_PI - pitch;
        }
    } else {
        if (mAngle * diff.x >= 0.0f) {
            *pPitch = -pitch;
        } else {
            *pPitch = -NW4R_MATH_PI + pitch;
        }
    }

    *pReach = nw4r::math::FSqrt(diff.x * diff.x + diff.y * diff.y +
                                diff.z * diff.z);
}

void RPTnsSwing::CalcRacket() {
    f32 pitch;
    f32 reach;

    nw4r::math::VEC3& rPos = mRacketPos;
    RPUtlDir& rDir = mRacketDir;

    if (mState == EState_None) {
        pitch = mPitch;
        reach = 12.5f;
    } else {
        f32 end;
        if (mState == EState_Backhand ||
            (mState == EState_Serve && mpPlayer->mpData->mHand != 0)) {
            if (mAngle > mHitAngle) {
                end = -mEndAngle;
            } else {
                end = -mStartAngle;
            }
        } else {
            if (mAngle > mHitAngle) {
                end = mStartAngle;
            } else {
                end = mEndAngle;
            }
        }

        f32 range = end - mHitAngle;
        if (0.0f == range) {
            pitch = mHitPitch;
            reach = mHitReach;
        } else {
            f32 t = (mAngle - mHitAngle) / range;
            pitch = t * (mPitch - mHitPitch) + mHitPitch;
            reach = t * (12.5f - mHitReach) + mHitReach;
        }
    }

    nw4r::math::VEC3 dir;
    dir.x = nw4r::math::SinRad(mAngle);
    dir.z = -nw4r::math::CosRad(mAngle);

    rDir.y.x = dir.x * nw4r::math::CosRad(pitch);
    rDir.y.y = dir.x * nw4r::math::SinRad(pitch);
    rDir.y.z = dir.z;

    rDir.z.x = 0.0f;
    rDir.z.y = 0.0f;
    rDir.z.z = mAngle >= 0.0f ? 1.0f : -1.0f;

    nw4r::math::VEC3Cross(&rDir.x, &rDir.y, &rDir.z);
    if (!RPUtlDirMath::Normalize(&rDir.x, rDir.x)) {
        rDir.x.x = rDir.x.z = 0.0f;
        rDir.x.y = 1.0f;
    }
    nw4r::math::VEC3Cross(&rDir.z, &rDir.x, &rDir.y);

    reach += -7.5f;
    const nw4r::math::VEC3* pPlayerPos = mpPlayer->GetPos();
    rPos.x = rDir.y.x * reach + pPlayerPos->x;
    rPos.y = rDir.y.y * reach + (5.0f + pPlayerPos->y);
    rPos.z = rDir.y.z * reach + pPlayerPos->z;

    mpPlayer->Mirror(&rPos, &rPos);
    mpPlayer->Mirror(&rDir.x, &rDir.x);
    mpPlayer->Mirror(&rDir.y, &rDir.y);
    mpPlayer->Mirror(&rDir.z, &rDir.z);
}

void RPTnsSwing::DisableHit() {
    mIsHitEnable = FALSE;
}
