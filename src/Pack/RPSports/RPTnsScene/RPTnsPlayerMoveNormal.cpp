#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveNormal.h>

#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>

#include <cmath>
#include <cstring>

// The first four are start positions, the last two are waiting positions
static nw4r::math::VEC3 sPositions[6] = {
    nw4r::math::VEC3(25.0f, 0.0f, 125.0f), nw4r::math::VEC3(-25.0f, 0.0f, 125.0f),
    nw4r::math::VEC3(25.0f, 0.0f, 25.0f),  nw4r::math::VEC3(-25.0f, 0.0f, 25.0f),
    nw4r::math::VEC3(0.0f, 0.0f, 125.0f),  nw4r::math::VEC3(0.0f, 0.0f, 25.0f),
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
    int side = pRule->unkC;
    int server = pRule->mServerPosition;

    int position = 0;
    if (server != mpPlayer->GetTeam()) {
        position = 2;
    }
    position += side;

    position = mpPlayer->GetFormation() ? 3 - (position & 1) : position & 1;

    mPos = sPositions[position];
    unk4C = mPos;
    SetTargets(mPos, 0.0f, 3);
}

/**
 * @brief Saves the state of this object
 */
void RPTnsPlayerMoveNormal::VF_0x2C() {
    std::memcpy(mpState, this, sizeof(RPTnsPlayerMoveNormal));
}

/**
 * @brief Loads the state of this object
 */
void RPTnsPlayerMoveNormal::VF_0x30() {
    std::memcpy(this, mpState, sizeof(RPTnsPlayerMoveNormal));
}

/**
 * @brief Called when a player of the other team hits a ball
 */
void RPTnsPlayerMoveNormal::OnEnemyShot(RPTnsBall* pBall) {
    unk300 = 0;
    UpdateTargets(pBall);
}

/**
 * @brief Updates the walking speed
 */
void RPTnsPlayerMoveNormal::VF_0x48() {
    RPTnsBall* pBall = mpPlayer->GetBall();

    if (pBall != NULL) {
        nw4r::math::VEC3 pos;
        mpPlayer->Mirror(&pos, &pBall->GetPos());

        if (RPTnsMain::GetInstance()->GetSequenceManager()->GetRule()->mState ==
            2) {
            if (!mpPlayer->IsTurn() ||
                pos.z - mpPlayer->GetPos()->z >= 12.5f) {
                if (mpPlayer->GetFormation()) {
                    VF_0x4C();
                }
            }
        }
    }

    if (unk2F8 <= 0 && unk304 == 0) {
        if (unk300 != 0) {
            if (mpPlayer->GetFormation()) {
                unk2E8 = 0.25f;
            } else {
                unk2E8 = 0.2f;
            }
        } else {
            unk2E8 = 0.25f;
        }
    } else {
        unk2E8 = 0.0f;
    }

    unk2E8 *= (0.5f + 0.5f * unk48) * mpPlayer->mAbility.walkSpeed;
}

/**
 * @brief Walks back to the waiting position
 */
void RPTnsPlayerMoveNormal::VF_0x4C() {
    unk300 = 1;

    nw4r::math::VEC3 from = mpTarget->pos;
    nw4r::math::VEC3 to;
    nw4r::math::VEC3Sub(&to, &sPositions[4], &from);
    nw4r::math::VEC3Scale(&to, &to, mpPlayer->mAbility.returnSpeed);
    nw4r::math::VEC3Add(&to, &to, &from);

    SetTargets(to, 0.0f, 3);
    mTargets[cTargetNum - 1].pos = sPositions[5];

    if (mpPlayer->GetFormation()) {
        const nw4r::math::VEC3* pPos = mpPlayer->GetPlayerXor2()->GetPos();
        to = sPositions[5];

        if (pPos->x >= 0.0f) {
            to.x = pPos->x + 0.7f * (-54.625f - pPos->x);
        } else {
            to.x = pPos->x + 0.7f * (54.625f - pPos->x);
        }

        f32 x = __fabsf(pPos->x);
        if (x >= 40.0f) {
            f32 rate = (x - 40.0f) / 20.0f;
            if (rate > 1.0f) {
                rate = 1.0f;
            }
            to.z += 60.0f * rate;
        }

        nw4r::math::VEC3Sub(&to, &to, &from);
        nw4r::math::VEC3Scale(&to, &to, mpPlayer->mAbility.returnSpeed);
        nw4r::math::VEC3Add(&mTargets[cTargetNum - 1].pos, &to, &from);
    }
}

/**
 * @brief Called when the player swings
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
