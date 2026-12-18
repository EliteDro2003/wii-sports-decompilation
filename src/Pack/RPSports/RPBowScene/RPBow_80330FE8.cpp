#include <Pack/RPSports/RPBowScene/bowling.h>
#include <Pack/RPUtility/RPUtlRandom.h>

// NOTE: No official symbols exist for this unit's helper. Names are guesses.

/**
 * @brief Gets a pin's world matrix, or identity if the pin does not exist
 */
static inline nw4r::math::MTX34 GetPinMatrix(const RPBowNpcManager* pMgr,
                                             int idx) {
    if (idx >= pMgr->mpLaneContext->pinCount) {
        nw4r::math::MTX34 m;
        PSMTXIdentity(m);
        return m;
    }

    const PhysicsBodyState& rState =
        pMgr->mpLaneContext->pPinManager->pPinBodies[idx]->state;

    return nw4r::math::MTX34(
        rState.basisX.x, rState.basisY.x, rState.basisZ.x, rState.position.x,
        rState.basisX.y, rState.basisY.y, rState.basisZ.y, rState.position.y,
        rState.basisX.z, rState.basisY.z, rState.basisZ.z, rState.position.z);
}

/**
 * @brief Computes an NPC's throw velocity
 * @details Aims at the frontmost standing pin, then adds random speed and a
 * random sideways spread. The spread is wider for a full rack or one pin.
 *
 * @param pOutVelocity Throw velocity
 * @param pMgr NPC manager of the lane
 * @param pBallPosition Ball position
 * @param pPinStatus Pins standing
 */
void CalculateNpcThrowVelocity(nw4r::math::VEC3* pOutVelocity,
                               const RPBowNpcManager* pMgr,
                               const nw4r::math::VEC3* pBallPosition,
                               const PinStatus* pPinStatus) {
    int target = 0;
    for (int i = 9; i >= 0; i--) {
        if (pPinStatus->pinBits[i / 30] & (1 << (i % 30))) {
            target = i;
        }
    }

    nw4r::math::VEC3 pinPos(GetPinMatrix(pMgr, target)._03,
                            GetPinMatrix(pMgr, target)._13,
                            GetPinMatrix(pMgr, target)._23);

    nw4r::math::VEC3 dir = pinPos - *pBallPosition;
    dir.y = 0.0f;
    PSVECNormalize(dir, dir);

    nw4r::math::VEC3 up(0.0f, 1.0f, 0.0f);
    nw4r::math::VEC3 side;
    PSVECCrossProduct(dir, up, side);

    nw4r::math::MTX34 rot(side.x, up.x, dir.x, 0.0f,
                          side.y, up.y, dir.y, 0.0f,
                          side.z, up.z, dir.z, 0.0f);

    f32 spread = 0.05f;
    if (pPinStatus->GetStandingPinCount() == 10) {
        spread = 0.06f;
    }
    if (pPinStatus->GetStandingPinCount() == 1) {
        spread = 0.08f;
    }

    nw4r::math::VEC3 vel;
    vel.z = 5.029318f + 3.0f * RPUtlRandom::getF32();
    vel.y = 1.130258f + 0.5f * RPUtlRandom::getF32();
    vel.x = spread * (2.0f * RPUtlRandom::getF32() - 1.0f);

    nw4r::math::VEC3TransformNormal(pOutVelocity, &rot, &vel);
}
