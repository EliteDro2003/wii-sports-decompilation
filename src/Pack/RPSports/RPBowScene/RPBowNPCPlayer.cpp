#include <Pack/RPSports/RPBowScene/RPBowNPCPlayer.h>
#include <Pack/RPSports/RPBowScene/RPBowNPCMove.h>

#include <Pack/RPKernel.h>
#include <Pack/RPUtility.h>

#include <cstring>

// TODO: Only the small methods are decompiled. Left: the large update
// fn_80332D14, UpdateNpcLane (its
// symbol name has a u8* parameter, but the code returns a VEC3 by value).

RPBowNPCMove::~RPBowNPCMove() {}

RPBowNPCPlayer::~RPBowNPCPlayer() {}

/**
 * @brief Stores the NPC's two models and creates its movement state
 */
void RPBowNPCPlayer::initNpcInstance(RPSysKokeshi* realKokeshi,
                                      RPSysKokeshi* reflectionKokeshi) {
    mpKokeshi[0] = realKokeshi;
    mpKokeshi[1] = reflectionKokeshi;
    movementState = new RPBowNPCMove();
    field_0x28 = 0.0f;
}

/**
 * @brief Stores the NPC's lane and seat
 * @details The first NPC on lane 1 starts with flag_51 set.
 */
void RPBowNPCPlayer::initNpcContext(int laneIdx, int npcIdx) {
    movementState->initNpcMovementState(laneIdx, npcIdx);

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
void RPBowNPCPlayer::initNpcBoundingBoxes(void* unkPtr) {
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
void RPBowNPCPlayer::resetNpcState() {
    std::memset(&actionState, 0, sizeof(NpcActionState));
    field_0x44 = 0;
    pos_0x10.z = 9999.0f;
}

/**
 * @brief Shows or hides the NPC's models
 */
void RPBowNPCPlayer::fn_80332C60(bool visible) {
    mpKokeshi[0]->GetBodyModel()->SetVisible(visible);
    mpKokeshi[0]->GetNigaoeModel()->SetVisible(visible);
    mpKokeshi[0]->GetLeftHandModel()->SetVisible(visible);
    mpKokeshi[0]->GetRightHandModel()->SetVisible(visible);
}

/**
 * @brief Sets the draw group of the NPC's models
 */
void RPBowNPCPlayer::fn_80332C2C(u8 group) {
    mpKokeshi[0]->GetBodyModel()->SetDrawGroup(group);
    mpKokeshi[0]->GetNigaoeModel()->SetDrawGroup(group);
    mpKokeshi[0]->GetLeftHandModel()->SetDrawGroup(group);
    mpKokeshi[0]->GetRightHandModel()->SetDrawGroup(group);
}

void RPBowNPCPlayer::fn_80332C24() {
    movementState->fn_80346568();
}

// Cleared and set when an NPC state is reset (read elsewhere)
extern u8 lbl_804BF9D8;
extern u8 lbl_804BF9D9;

void fn_8034CFC4(NpcIdleState* pIdleState, int param_2, int param_3);

/**
 * @brief Resets the NPC's action state and turns it to a random heading
 */
void RPBowNPCPlayer::fn_80334270() {
    std::memset(&actionState, 0, sizeof(NpcActionState));
    rot_0x1C.x = 0.0f;
    rot_0x1C.y = 40.0f * RPUtlRandom::getF32() + 180.0f - 20.0f;
    rot_0x1C.z = 0.0f;
    field_0x44 = 1;
    field_0x4C = -1;
    lbl_804BF9D8 = 0;
    fn_8034CFC4(&subStruct, laneIdx + 1, npcIdx);
    lbl_804BF9D9 = 1;
}

/**
 * @brief Gets the matrix of the ball in the NPC's right hand. While the NPC is
 * idle, the ball is parked far away.
 */
void CalculateNpcBallTransform(nw4r::math::MTX34* pOutMtx,
                               const RPBowNPCPlayer* pContext) {
    if (pContext->actionState.npcState == NPC_STATE_IDLE) {
        nw4r::math::MTX34 parked(1.0f, 0.0f, 0.0f, 0.0f,
                                 0.0f, 1.0f, 0.0f, 0.0f,
                                 0.0f, 0.0f, 1.0f, 9999.0f);
        *pOutMtx = parked;
        return;
    }

    EGG::Matrix34f handMtx;
    pContext->mpKokeshi[0]->GetRightHandJointMtx(&handMtx);

    nw4r::math::VEC3 trans(0.0f, -1.2f, 0.6f);
    nw4r::math::VEC3 rot(0.0f, 90.0f, 180.0f);

    nw4r::math::MTX34 rotMtx;
    nw4r::math::MTX34RotXYZDeg(&rotMtx, rot.x, rot.y, rot.z);

    nw4r::math::MTX34 mtx;
    PSMTXIdentity(mtx);
    PSMTXTransApply(mtx, mtx, trans.x, trans.y, trans.z);
    PSMTXConcat(mtx, rotMtx, mtx);
    PSMTXConcat(handMtx, mtx, mtx);
    *pOutMtx = mtx;
}
