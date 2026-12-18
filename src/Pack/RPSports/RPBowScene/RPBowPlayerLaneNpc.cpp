#include <Pack/RPSports/RPBowScene/bowling.h>
#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPUtility/RPUtlRandom.h>

// TODO: UpdateModels (fn_80346E60) is not decompiled.
// TODO: The VEC3 table lbl_804BD270 lives in .bss, which is not in this
// unit's split yet. Its static initializer is the last function below.

RPBowPlayerLaneNpc::~RPBowPlayerLaneNpc() {}

void fn_8034CFC4(NpcIdleState* pIdleState, int param_2, int param_3);

extern bool lbl_804BF9E0;

/**
 * @brief Stores the NPC's two avatars and its seat index
 */
void RPBowPlayerLaneNpc::Init(RPSysKokeshi* realKokeshi,
                              RPSysKokeshi* reflectionKokeshi, int index) {
    mKokeshis[0] = realKokeshi;
    mKokeshis[1] = reflectionKokeshi;
    this->index = index;
}

/**
 * @brief Places the NPC at its seat behind the lane
 */
void RPBowPlayerLaneNpc::SetSeatPosition() {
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
void RPBowPlayerLaneNpc::HideActiveBowler() {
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
