#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCtrl.h>
#include <Pack/RPSports/RPTnsScene/RPTnsField.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSound.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSwing.h>

#include <nw4r/math.h>

#include <cmath>

//! Height of the center of the swing above the feet
static const f32 CENTER_HEIGHT = 5.0f;
//! Distance from the center to the place on the racket that hits the ball,
//! outside of a swing
static const f32 REST_REACH = 12.5f;
//! Turn of the racket in a swing, in radians per ball step
static const f32 SWING_SPEED = 0.07f;
//! Turn of the racket between two swings, in radians per ball step
static const f32 REST_SPEED = 0.02f;

//! Swing sounds (SE_TR_RACKET_FURU of rp_Tns_sound.h). A human's swing uses the
//! first two, on the remote and on the TV
static const u32 SOUND_SWING_REMOTE = 11;
static const u32 SOUND_SWING_TV = 12;
static const u32 SOUND_SWING_CPU = 13;

/**
 * @brief Destructor
 */
RPTnsSwing::~RPTnsSwing() {}

/**
 * @brief Constructor
 */
RPTnsSwing::RPTnsSwing() {}

/**
 * @brief Points the racket at the net, without a swing
 */
void RPTnsSwing::Reset() {
    mState = EState_None;
    mAngle = 0.0f;
    mHitAngle = 0.0f;
    mHitPitch = 0.0f;
    mHitReach = REST_REACH;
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

/**
 * @brief Updates the pitch of the racket once per frame, before the ball steps
 *
 * @details Outside of a swing the pitch follows the remote.
 */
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

    // The player at the net cannot reach as high and as low
    mHeightRate = mpPlayer->GetFormation() ? 0.7f : 1.0f;
}

/**
 * @brief Moves the racket by one ball step and hits the ball
 *
 * @details It only hits a ball that FindHit found, and not one that the own
 * team hit last.
 */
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

/**
 * @brief Updates the racket once per frame, after the ball steps, and plays the
 * sound of the swing in the frame after its start
 */
void RPTnsSwing::Calc() {
    CalcRacket();

    if (--mSoundTime != 0) {
        return;
    }

    RPTnsSound* pSound = mpPlayer->mpSoundObject;
    if (mpPlayer->mCtrlKind == RPTnsPlayerManager::ECtrl_Player) {
        pSound->setRemoteFlag(mpPlayer->mpData->GetChannelMask());
        pSound->PlayRacket(SOUND_SWING_REMOTE, mpPlayer->mIndex,
                           mpPlayer->mpCtrl->mPower);
        pSound->PlayRacket(SOUND_SWING_TV, mpPlayer->mIndex,
                           mpPlayer->mpCtrl->mPower);
    } else {
        pSound->PlayRacket(SOUND_SWING_CPU, mpPlayer->mIndex,
                           mpPlayer->mpCtrl->mPower);
    }
}

/**
 * @brief Moves the racket by one ball step
 *
 * @details A swing goes from mStartAngle to mEndAngle, or mirrored for a
 * backhand and for the serve of a left-handed player. Between two swings the
 * racket goes back for the next one when it is the turn of the team, else to
 * the middle. A server also keeps it in the middle.
 *
 * @return Whether the swing ended. mState is then already EState_None
 */
BOOL RPTnsSwing::Step() {
    switch (mState) {
    case EState_Forehand:
        mAngle -= SWING_SPEED;
        if (mAngle < mEndAngle) {
            mAngle = mEndAngle;
            mState = EState_None;
            return TRUE;
        }
        break;

    case EState_Backhand:
        mAngle += SWING_SPEED;
        if (mAngle > -mEndAngle) {
            mAngle = -mEndAngle;
            mState = EState_None;
            return TRUE;
        }
        break;

    case EState_Serve:
        if (mpPlayer->mpData->mHand != 0) {
            mAngle += SWING_SPEED;
            if (mAngle > -mEndAngle) {
                mAngle = -mEndAngle;
                mState = EState_None;
                return TRUE;
            }
        } else {
            mAngle -= SWING_SPEED;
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
            if (mpPlayer->GetMoveSide() == RPTnsPlayer::ESide_Right) {
                mAngle += REST_SPEED;
                if (mAngle > mStartAngle) {
                    mAngle = mStartAngle;
                }
            } else {
                mAngle -= REST_SPEED;
                if (mAngle < -mStartAngle) {
                    mAngle = -mStartAngle;
                }
            }
        } else if (mAngle > 0.0f) {
            mAngle -= REST_SPEED;
            if (mAngle < 0.0f) {
                mAngle = 0.0f;
            }
        } else {
            mAngle += REST_SPEED;
            if (mAngle > 0.0f) {
                mAngle = 0.0f;
            }
        }

        mIsMiss = TRUE;
        break;
    }

    return FALSE;
}

/**
 * @brief Puts the racket at the start of a swing
 *
 * @details The swing misses until FindHit finds a ball for it.
 *
 * @param type EState. EState_None does nothing
 */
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

/**
 * @brief Tests whether a ball is in the area that a swing covers now
 *
 * @details The area is a part of a ball around the center, a little in front of
 * and behind the racket. For the player at the net it is flatter (mHeightRate).
 *
 * @param pBallPos Position of the ball, in the player's own half
 * @param pCenter Center of the swing
 * @param angle Angle of the racket, see mAngle
 * @param min Smallest distance
 * @param max Largest distance
 * @param pitchRange Largest angle of the ball from the side of the racket, seen
 * from behind the player. It must be 90 degrees or more. Above 90 the area goes
 * over to the other side, above and below the center
 * @param angleRange Largest difference from the angle of the racket
 */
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

    // Mirror a swing on the left side to the right
    f32 absAngle;
    if (angle < 0.0f) {
        diff.x = -diff.x;
        absAngle = -angle;
    } else {
        absAngle = angle;
    }

    // The part that is left out lies between two planes on the other side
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

    // Compare the angle from the direction of the net with that of the racket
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
 *
 * @details This is only so for a ball below 10 units that is close to the net:
 * within 40 units on the ground, and less the higher the ball is.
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

/**
 * @brief Tests whether the racket can hit a ball in this ball step
 *
 * @details It hits a ball 5 to 25 units from the center and up to 4 degrees
 * from the racket, while the racket is up to 70 degrees from the side of the
 * player. It never hits a ball behind the net or close to a side wall.
 *
 * MATCH: Not const. With const, mAngle is loaded before the call.
 */
BOOL RPTnsSwing::IsHit(const nw4r::math::VEC3* pBallPos) {
    if (IsBehindNet(mpPlayer, pBallPos)) {
        return FALSE;
    }

    RPTnsField* pField = RPTnsMain::GetInstance()->GetObjManager()->mpField;
    if (pField != NULL && pField->IsNearSideWall(pBallPos)) {
        return FALSE;
    }

    const nw4r::math::VEC3* pPlayerPos = mpPlayer->GetPos();

    // Angle of the racket from the side of the player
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
    center.y = CENTER_HEIGHT + pPlayerPos->y;
    center.z = pPlayerPos->z;

    f32 angleRange = 4.0f * RPUtlDirMath::DEG_TO_RAD;
    f32 pitchRange = 120.0f * RPUtlDirMath::DEG_TO_RAD;
    return IsInArea(&ballPos, &center, mAngle, 5.0f, 25.0f, pitchRange,
                    angleRange);
}

/**
 * @brief Saves the state and the angle before a simulation. RestoreState goes
 * back to them
 */
void RPTnsSwing::SaveState() {
    mSavedAngle = mAngle;
    mSavedState = mState;
}

void RPTnsSwing::RestoreState() {
    mAngle = mSavedAngle;
    mState = mSavedState;
}

/**
 * @brief Tests whether a swing would hit the ball
 *
 * @details The CPUs use this to choose the moment for a swing. The player and
 * the ball are back in their old state at the end.
 *
 * @bug Start also sets mSoundTime, and that is not put back. When a CPU
 * simulated a swing in one frame and does not in the next, Calc plays the sound
 * of a swing in that next frame. The game reaches this when a point ends or the
 * partner hits the ball while a CPU waits for the right moment. It also does
 * when a CPU reacts to a fast ball two or more frames late: the sound then
 * plays twice.
 *
 * @param type Swing to test, EState
 * @param[out] pAngle Angle of the racket at the hit, in degrees (optional)
 * @param[out] pHitPos Position of the ball at the hit, in the player's own half
 * (optional)
 * @param[out] pPitch Pitch of the racket at the hit (optional). It needs
 * pHitPos
 * @param delay Ball steps before the swing starts
 * @return Ball that the swing would hit, or NULL. The out parameters are only
 * set for a hit
 */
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

    // Move the ball and the player up to the start of the swing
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

/**
 * @brief Finds the hit of the swing that just started
 *
 * @details It simulates the whole swing and keeps the angle, the pitch and the
 * reach at the hit, so that the racket meets the ball there. In a match, the
 * player at the net does not return a serve.
 *
 * @return Ball that the swing will hit, or NULL
 */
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

        // A miss: reach out in the middle of the swing. Step has already set
        // EState_None, so the angle of a backhand keeps the wrong sign. This
        // hardly shows, as the avatar fades mRacketPos out during a miss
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

/**
 * @brief Gets the pitch and the reach that put the racket on a position
 *
 * @param pPos Position, in the player's own half
 * @param[out] pPitch Pitch of the racket. The sign is turned for a swing on the
 * left side
 * @param[out] pReach Distance from the center of the swing
 */
void RPTnsSwing::CalcReach(const nw4r::math::VEC3* pPos, f32* pPitch,
                           f32* pReach) const {
    const nw4r::math::VEC3* pPlayerPos = mpPlayer->GetPos();

    nw4r::math::VEC3 center;
    center.x = pPlayerPos->x;
    center.y = CENTER_HEIGHT + pPlayerPos->y;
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

/**
 * @brief Updates the position and the orientation of the racket
 *
 * @details In a swing, the reach goes to that of the hit and back again. The
 * pitch normally stays, because FindHit also sets mPitch to that of the hit.
 */
void RPTnsSwing::CalcRacket() {
    f32 pitch;
    f32 reach;

    nw4r::math::VEC3& rPos = mRacketPos;
    RPUtlDir& rDir = mRacketDir;

    if (mState == EState_None) {
        pitch = mPitch;
        reach = REST_REACH;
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
            reach = t * (REST_REACH - mHitReach) + mHitReach;
        }
    }

    // Orientation: Y goes from the hand to the head of the racket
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

    // Position of the hand
    reach += -7.5f;
    const nw4r::math::VEC3* pPlayerPos = mpPlayer->GetPos();
    rPos.x = rDir.y.x * reach + pPlayerPos->x;
    rPos.y = rDir.y.y * reach + (CENTER_HEIGHT + pPlayerPos->y);
    rPos.z = rDir.y.z * reach + pPlayerPos->z;

    // From the player's own half to the court
    mpPlayer->Mirror(&rPos, &rPos);
    mpPlayer->Mirror(&rDir.x, &rDir.x);
    mpPlayer->Mirror(&rDir.y, &rDir.y);
    mpPlayer->Mirror(&rDir.z, &rDir.z);
}

/**
 * @brief Stops the racket from hitting a ball until the next swing starts
 */
void RPTnsSwing::DisableHit() {
    mIsHitEnable = FALSE;
}
