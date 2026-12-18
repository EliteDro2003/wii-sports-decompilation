#include <Pack/RPSports/RPBowScene/bowling.h>

#include <Pack/RPKernel.h>

#include <cstring>

// TODO: Only the small methods are decompiled. Left: the large update
// fn_80332D14, CalculateNpcBallTransform, fn_80334270, UpdateNpcLane (its
// symbol name has a u8* parameter, but the code returns a VEC3 by value).

RPBowNpcMovementState::~RPBowNpcMovementState() {}

RPBowNpcContext::~RPBowNpcContext() {}

/**
 * @brief Stores the NPC's two models and creates its movement state
 */
void RPBowNpcContext::InitNpcInstance(RPSysKokeshi* realKokeshi,
                                      RPSysKokeshi* reflectionKokeshi) {
    mpKokeshi[0] = realKokeshi;
    mpKokeshi[1] = reflectionKokeshi;
    movementState = new RPBowNpcMovementState();
    field_0x28 = 0.0f;
}

/**
 * @brief Stores the NPC's lane and seat
 * @details The first NPC on lane 1 starts with flag_51 set.
 */
void RPBowNpcContext::InitNpcContext(int laneIdx, int npcIdx) {
    movementState->InitNpcMovementState(laneIdx, npcIdx);

    flag_51 = false;
    if (laneIdx == 1 && npcIdx == 0) {
        flag_51 = true;
    }

    this->laneIdx = laneIdx;
    this->npcIdx = npcIdx;
}

/**
 * @brief Creates bounding info for both NPC models
 */
void RPBowNpcContext::InitNpcBoundingBoxes(void* unkPtr) {
    for (int i = 0; i < 2; i++) {
        mpKokeshi[i]->GetBodyModel()->CreateBoundingInfo(1);
        mpKokeshi[i]->GetNigaoeModel()->CreateBoundingInfo(1);
        mpKokeshi[i]->GetLeftHandModel()->CreateBoundingInfo(1);
        mpKokeshi[i]->GetRightHandModel()->CreateBoundingInfo(1);
    }

    unkPtr_0xC = unkPtr;
}

/**
 * @brief Clears the NPC's action state
 */
void RPBowNpcContext::ResetNpcState() {
    std::memset(&actionState, 0, sizeof(NpcActionState));
    field_0x44 = 0;
    pos_0x10.z = 9999.0f;
}

/**
 * @brief Shows or hides the NPC's models
 */
void RPBowNpcContext::fn_80332C60(bool visible) {
    mpKokeshi[0]->GetBodyModel()->SetVisible(visible);
    mpKokeshi[0]->GetNigaoeModel()->SetVisible(visible);
    mpKokeshi[0]->GetLeftHandModel()->SetVisible(visible);
    mpKokeshi[0]->GetRightHandModel()->SetVisible(visible);
}

/**
 * @brief Sets the draw group of the NPC's models
 */
void RPBowNpcContext::fn_80332C2C(u8 group) {
    mpKokeshi[0]->GetBodyModel()->SetDrawGroup(group);
    mpKokeshi[0]->GetNigaoeModel()->SetDrawGroup(group);
    mpKokeshi[0]->GetLeftHandModel()->SetDrawGroup(group);
    mpKokeshi[0]->GetRightHandModel()->SetDrawGroup(group);
}

void RPBowNpcContext::fn_80332C24() {
    movementState->fn_80346568();
}
