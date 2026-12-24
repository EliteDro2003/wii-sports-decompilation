#include <Pack/RPSports/RPBowScene/RPBowWaitPlayer.h>
#include <Pack/RPSports/RPBowScene/RPBowNPCMove.h>
#include <Pack/RPSports/RPBowScene/RPBowNpcIdleState.h>
#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPUtility/RPUtlRandom.h>
#include <cmath>

void RPBowIdleAnmReset(NpcIdleState* pIdleState, int param_2, int param_3);
NpcIdleStateSub* RPBowIdleAnmUpdate(NpcIdleState* pIdleState);
extern nw4r::math::VEC3 gBowWaitPlayerSeats[4];

// NOTE: No official symbols exist for this unit. Names are guesses.

// Whether the waiting players have a reflection on the floor. The Standard game
// sets it every frame, and clears it while it shows the results.
bool gBowWaitPlayerReflection;

RPBowWaitPlayer::~RPBowWaitPlayer() {}

/**
 * @brief Sets the two models and the player number
 */
void RPBowWaitPlayer::Init(RPSysKokeshi* realKokeshi,
                           RPSysKokeshi* reflectionKokeshi, int index) {
    mKokeshis[0] = realKokeshi;
    mKokeshis[1] = reflectionKokeshi;
    this->index = index;
}

/**
 * @brief Places the player behind the lane
 * @details The places have no effect: Draw replaces them by those of
 * gBowWaitPlayerSeats before it uses the position.
 */
void RPBowWaitPlayer::Reset() {
    const f32 seats[4][2] = {
        {0.0f, 55.0f},
        {0.0f, 61.0f},
        {0.0f, 68.0f},
        {-4.0f, 74.0f},
    };

    pos = nw4r::math::VEC3(-seats[index][0], 0.0f, seats[index][1]);
    rot = nw4r::math::VEC3(0.0f, 180.0f, 0.0f);
}

/**
 * @brief Hides the player and restarts the idle animation at a random frame,
 * at the start of a game
 */
void RPBowWaitPlayer::ResetIdle() {
    f32 frame = RPUtlRandom::getF32() *
                mKokeshis[0]->GetBodyModel()->GetModelAnm()->GetNumFrame(
                    RPGrpModelAnm::Anm_Chr, 0);

    for (int i = 0; i < 2; i++) {
        mKokeshis[i]->GetBodyModel()->GetModelAnm()->Start(
            RPGrpModelAnm::Anm_Chr, 0, frame);
    }

    isVisible = false;
    RPBowIdleAnmReset(&npcIdleState, 0, index);
    gBowWaitPlayerReflection = true;
}

/**
 * @brief Runs one frame of the idle behavior, poses the Mii and its reflection
 * and submits them for drawing
 */
void RPBowWaitPlayer::Draw(nw4r::math::MTX34* /* pViewMtx */) {
    NpcIdleStateSub* pSub = RPBowIdleAnmUpdate(&npcIdleState);

    pos = gBowWaitPlayerSeats[index] + pSub->pos;

    // Turn a part of the way to the target angle, in the shorter direction
    f32 target = pSub->targetRotation;
    f32 speed = pSub->rotationSpeed;
    if ((f32)std::fabs(target - rot.y) >
        (f32)std::fabs(360.0f + target - rot.y)) {
        target += 360.0f;
    }
    if ((f32)std::fabs(target - rot.y) >
        (f32)std::fabs(target - 360.0f - rot.y)) {
        target -= 360.0f;
    }
    rot.y = speed * (target - rot.y) + rot.y;

    // The reflection is upside down below the floor
    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34Identity(&mtx);
    nw4r::math::MTX34Trans(&mtx, &pos, &mtx);

    nw4r::math::MTX34 rotMtx;
    nw4r::math::MTX34RotXYZDeg(&rotMtx, rot.x, rot.y, rot.z);
    nw4r::math::MTX34Mult(&mtx, &mtx, &rotMtx);

    nw4r::math::VEC3 scale(0.7f, 0.7f, 0.7f);
    nw4r::math::MTX34 mirrorMtx = mtx;
    mirrorMtx._10 *= -1.0f;
    mirrorMtx._11 *= -1.0f;
    mirrorMtx._12 *= -1.0f;
    mirrorMtx._13 *= -1.0f;

    for (int i = 0; i < 2; i++) {
        nw4r::math::MTX34 leftHandMtx;
        nw4r::math::MTX34 rightHandMtx;
        nw4r::math::MTX34 headMtx;

        if (mKokeshis[i]->GetBodyModel()->GetScnObj() != NULL) {
            mKokeshis[i]->GetBodyModel()->GetScnObj()->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL, i == 0 ? &mtx : &mirrorMtx);
        }
        mKokeshis[i]->GetBodyModel()->SetBaseScale(scale);
        mKokeshis[i]->GetBodyModel()->UpdateFrame();

        if (isVisible) {
            // The head and the hands follow the joints of the body
            mKokeshis[i]->GetBodyModel()->Calc();

            mKokeshis[i]->GetHeadJointMtx(
                reinterpret_cast<EGG::Matrix34f*>(&headMtx));
            mKokeshis[i]->GetLeftHandJointMtx(
                reinterpret_cast<EGG::Matrix34f*>(&leftHandMtx));
            mKokeshis[i]->GetRightHandJointMtx(
                reinterpret_cast<EGG::Matrix34f*>(&rightHandMtx));

            // The head of the reflection is also mirrored in X
            if (i != 0) {
                nw4r::math::MTX34 flipMtx(-1.0f, 0.0f, 0.0f, 0.0f,
                                          0.0f, 1.0f, 0.0f, 0.0f,
                                          0.0f, 0.0f, 1.0f, 0.0f);
                nw4r::math::MTX34Mult(&headMtx, &headMtx, &flipMtx);
            }

            if (mKokeshis[i]->GetHeadModel()->GetScnObj() != NULL) {
                mKokeshis[i]->GetHeadModel()->GetScnObj()->SetMtx(
                    nw4r::g3d::ScnObj::MTX_LOCAL, &headMtx);
            }
            mKokeshis[i]->GetHeadModel()->SetBaseScale(scale);
            mKokeshis[i]->GetHeadModel()->UpdateFrame();
            mKokeshis[i]->GetHeadModel()->Calc();

            if (mKokeshis[i]->GetLeftHandModel()->GetScnObj() != NULL) {
                mKokeshis[i]->GetLeftHandModel()->GetScnObj()->SetMtx(
                    nw4r::g3d::ScnObj::MTX_LOCAL, &leftHandMtx);
            }
            mKokeshis[i]->GetLeftHandModel()->SetBaseScale(scale);
            mKokeshis[i]->GetLeftHandModel()->UpdateFrame();
            mKokeshis[i]->GetLeftHandModel()->Calc();

            if (mKokeshis[i]->GetRightHandModel()->GetScnObj() != NULL) {
                mKokeshis[i]->GetRightHandModel()->GetScnObj()->SetMtx(
                    nw4r::g3d::ScnObj::MTX_LOCAL, &rightHandMtx);
            }
            mKokeshis[i]->GetRightHandModel()->SetBaseScale(scale);
            mKokeshis[i]->GetRightHandModel()->UpdateFrame();
            mKokeshis[i]->GetRightHandModel()->Calc();

            if (i != 1 || gBowWaitPlayerReflection) {
                mKokeshis[i]->GetBodyModel()->Entry();
                mKokeshis[i]->GetHeadModel()->Entry();
                mKokeshis[i]->GetLeftHandModel()->Entry();
                mKokeshis[i]->GetRightHandModel()->Entry();
            }
        }
    }
}

void RPBowWaitPlayer::Update() {}

// The place of each player
nw4r::math::VEC3 gBowWaitPlayerSeats[4] = {
    nw4r::math::VEC3(-4.5f, 0.0f, 53.0f),
    nw4r::math::VEC3(-3.0f, -0.5f, 60.0f),
    nw4r::math::VEC3(-0.7f, -1.0f, 70.0f),
    nw4r::math::VEC3(6.0f, -1.0f, 72.0f),
};
