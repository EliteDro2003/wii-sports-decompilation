#include <Pack/RPSports/RPBowScene/RPBowWaitPlayer.h>
#include <Pack/RPSports/RPBowScene/RPBowNPCMove.h>
#include <Pack/RPSports/RPBowScene/RPBowNpcIdleState.h>
#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPUtility/RPUtlRandom.h>
#include <cmath>

// TODO: The VEC3 table lbl_804BD270 lives in .bss, which is not in this
// unit's split yet. Its static initializer is the last function below.

void RPBowWaitPlayer::Update() {}

RPBowWaitPlayer::~RPBowWaitPlayer() {}

void fn_8034CFC4(NpcIdleState* pIdleState, int param_2, int param_3);

extern bool lbl_804BF9E0;

NpcIdleStateSub* fn_8034C95C(NpcIdleState* pIdleState);
extern nw4r::math::VEC3 lbl_804BD270[4];

/**
 * @brief Moves the NPC with its idle animation and poses its real and
 * mirrored models
 */
void RPBowWaitPlayer::Draw(nw4r::math::MTX34* /* pViewMtx */) {
    NpcIdleStateSub* pSub = fn_8034C95C(&npcIdleState);

    pos = lbl_804BD270[index] + pSub->pos;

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
            mKokeshis[i]->GetBodyModel()->Calc();

            mKokeshis[i]->GetHeadJointMtx(
                reinterpret_cast<EGG::Matrix34f*>(&headMtx));
            mKokeshis[i]->GetLeftHandJointMtx(
                reinterpret_cast<EGG::Matrix34f*>(&leftHandMtx));
            mKokeshis[i]->GetRightHandJointMtx(
                reinterpret_cast<EGG::Matrix34f*>(&rightHandMtx));

            if (i != 0) {
                nw4r::math::MTX34 flipMtx(-1.0f, 0.0f, 0.0f, 0.0f,
                                          0.0f, 1.0f, 0.0f, 0.0f,
                                          0.0f, 0.0f, 1.0f, 0.0f);
                nw4r::math::MTX34Mult(&headMtx, &headMtx, &flipMtx);
            }

            if (mKokeshis[i]->GetNigaoeModel()->GetScnObj() != NULL) {
                mKokeshis[i]->GetNigaoeModel()->GetScnObj()->SetMtx(
                    nw4r::g3d::ScnObj::MTX_LOCAL, &headMtx);
            }
            mKokeshis[i]->GetNigaoeModel()->SetBaseScale(scale);
            mKokeshis[i]->GetNigaoeModel()->UpdateFrame();
            mKokeshis[i]->GetNigaoeModel()->Calc();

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

            if (i != 1 || lbl_804BF9E0) {
                mKokeshis[i]->GetBodyModel()->Entry();
                mKokeshis[i]->GetNigaoeModel()->Entry();
                mKokeshis[i]->GetLeftHandModel()->Entry();
                mKokeshis[i]->GetRightHandModel()->Entry();
            }
        }
    }
}

/**
 * @brief Stores the NPC's two avatars and its seat index
 */
void RPBowWaitPlayer::init(RPSysKokeshi* realKokeshi,
                              RPSysKokeshi* reflectionKokeshi, int index) {
    mKokeshis[0] = realKokeshi;
    mKokeshis[1] = reflectionKokeshi;
    this->index = index;
}

/**
 * @brief Places the NPC at its seat behind the lane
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
 * @brief Hides the NPC and restarts its idle animation at a random frame
 */
void RPBowWaitPlayer::hideActiveBowler() {
    f32 frame = RPUtlRandom::getF32() *
                mKokeshis[0]->GetBodyModel()->GetModelAnm()->GetNumFrame(
                    RPGrpModelAnm::Anm_Chr, 0);

    for (int i = 0; i < 2; i++) {
        mKokeshis[i]->GetBodyModel()->GetModelAnm()->Start(
            RPGrpModelAnm::Anm_Chr, 0, frame);
    }

    isVisible = false;
    fn_8034CFC4(&npcIdleState, 0, index);
    lbl_804BF9E0 = true;
}

// One offset per seat, filled in by the static initializer
nw4r::math::VEC3 lbl_804BD270[4] = {
    nw4r::math::VEC3(-4.5f, 0.0f, 53.0f),
    nw4r::math::VEC3(-3.0f, -0.5f, 60.0f),
    nw4r::math::VEC3(-0.7f, -1.0f, 70.0f),
    nw4r::math::VEC3(6.0f, -1.0f, 72.0f),
};
