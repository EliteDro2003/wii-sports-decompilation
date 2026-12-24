#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveNormal.h>

#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>

#include <cmath>
#include <cstring>

// In the player's own half: X is positive on the right, and the net is at
// Z = 0. The first four are start positions, for the baseline and for the net.
// The last two are the waiting positions there.
static nw4r::math::VEC3 sPositions[6] = {
    nw4r::math::VEC3(25.0f, 0.0f, 125.0f),
    nw4r::math::VEC3(-25.0f, 0.0f, 125.0f),
    nw4r::math::VEC3(25.0f, 0.0f, 25.0f),
    nw4r::math::VEC3(-25.0f, 0.0f, 25.0f),
    nw4r::math::VEC3(0.0f, 0.0f, 125.0f),
    nw4r::math::VEC3(0.0f, 0.0f, 25.0f),
};

/**
 * @brief Constructor
 */
RPTnsPlayerMoveNormal::RPTnsPlayerMoveNormal() {
    mpState = new u8[cStateNum * sizeof(RPTnsPlayerMoveNormal)];
}

/**
 * @brief Resets the state
 */
void RPTnsPlayerMoveNormal::OnReset() {
    RPTnsPlayerMoveWalkBase::OnReset();
}

/**
 * @brief Puts the player at the start position of a point
 */
void RPTnsPlayerMoveNormal::OnStartPoint() {
    RPTnsPlayerMoveWalkBase::OnStartPoint();

    RPTnsRuleBase* pRule =
        RPTnsMain::GetInstance()->GetSequenceManager()->GetRule();
    int server = pRule->mServerPosition;
    int side = pRule->mServeSide;

    int position = 0;
    if (server != mpPlayer->GetTeam()) {
        position = 2;
    }
    position += side;

    // Only the side counts here, so the teams stand the same way. The player at
    // the net stands on the other side than the partner at the baseline
    position = mpPlayer->GetFormation() ? 3 - (position & 1) : position & 1;

    mPos = sPositions[position];
    mWalkPos = mPos;
    SetTargets(mPos, 0.0f, cNoSide);
    mpTarget = &mTargets[0];
}

/**
 * @brief Copies this whole object to a buffer, before a simulated swing
 */
void RPTnsPlayerMoveNormal::SaveState() {
    std::memcpy(mpState, this, sizeof(RPTnsPlayerMoveNormal));
}

/**
 * @brief Copies this object back from the buffer, after a simulated swing
 */
void RPTnsPlayerMoveNormal::LoadState() {
    std::memcpy(this, mpState, sizeof(RPTnsPlayerMoveNormal));
}

/**
 * @brief Called when a player of the other team hits a ball
 */
void RPTnsPlayerMoveNormal::OnEnemyShot(RPTnsBall* pBall) {
    mIsReturn = FALSE;
    UpdateTargets(pBall);
}

/**
 * @brief Updates the walking speed
 *
 * @details The player stands still in a swing. In a rally, the player at the
 * net also goes back to the waiting position all the time, unless there is a
 * ball to hit that did not pass yet.
 */
void RPTnsPlayerMoveNormal::CalcWalkSpeed() {
    RPTnsBall* pBall = mpPlayer->GetBall();

    if (pBall != NULL) {
        nw4r::math::VEC3 pos;
        mpPlayer->Mirror(&pos, &pBall->GetPos());

        if (RPTnsMain::GetInstance()->GetSequenceManager()->GetRule()->mState ==
            RPTnsRuleBase::EState_Play) {
            if (!mpPlayer->IsTurn() ||
                pos.z - mpPlayer->GetPos()->z >= 12.5f) {
                if (mpPlayer->GetFormation()) {
                    StartReturn();
                }
            }
        }
    }

    if (mSwingTime <= 0 && !mIsStep) {
        if (mIsReturn) {
            mWalkSpeed = mpPlayer->GetFormation() ? 0.25f : 0.2f;
        } else {
            mWalkSpeed = 0.25f;
        }
    } else {
        mWalkSpeed = 0.0f;
    }

    mWalkSpeed *= (0.5f + 0.5f * mStamina) * mpPlayer->mAbility.walkSpeed;
}

/**
 * @brief Walks back to the waiting position
 *
 * @details The ability returnSpeed is not a speed: it is the part of the way
 * from the current target to the waiting position that the player walks. For
 * the player at the net this runs in many ball steps, so the parts add up.
 */
void RPTnsPlayerMoveNormal::StartReturn() {
    mIsReturn = TRUE;

    // Middle of the baseline
    nw4r::math::VEC3 from = mpTarget->pos;
    nw4r::math::VEC3 to;
    nw4r::math::VEC3Sub(&to, &sPositions[4], &from);
    nw4r::math::VEC3Scale(&to, &to, mpPlayer->mAbility.returnRate);
    nw4r::math::VEC3Add(&to, &to, &from);

    // SelectTarget takes the last target for the player at the net
    SetTargets(to, 0.0f, cNoSide);
    mTargets[cTargetNum - 1].pos = sPositions[5];
    mpTarget = &mTargets[0];

    if (mpPlayer->GetFormation()) {
        const nw4r::math::VEC3* pPos = mpPlayer->GetPartner()->GetPos();
        to = sPositions[5];

        // Stand between the partner and the side line that is further away from
        // the partner, 70% of the way to the line
        to.x = pPos->x >= 0.0f ? pPos->x + 0.7f * (-54.625f - pPos->x)
                               : pPos->x + 0.7f * (54.625f - pPos->x);

        // Step back up to 60 units when the partner is far to the side
        f32 x = pPos->x;
        x = __fabsf(x);
        if (x >= 40.0f) {
            f32 rate = (x - 40.0f) / 20.0f;
            if (rate > 1.0f) {
                rate = 1.0f;
            }
            to.z += 60.0f * rate;
        }

        nw4r::math::VEC3Sub(&to, &to, &from);
        nw4r::math::VEC3Scale(&to, &to, mpPlayer->mAbility.returnRate);
        nw4r::math::VEC3Add(&mTargets[cTargetNum - 1].pos, &to, &from);
    }
}

/**
 * @brief Called when the player swings
 *
 * @details The player at the net does not step to a serve, because only the
 * partner may return it (see RPTnsSwing::FindHit).
 */
void RPTnsPlayerMoveNormal::OnSwing() {
    if (mpPlayer->GetFormation()) {
        RPTnsBall* pBall = mpPlayer->GetBall();
        if (pBall != NULL && pBall->mState == RPTnsBall::EState_Serve) {
            return;
        }
    }

    StartSwing();
}
