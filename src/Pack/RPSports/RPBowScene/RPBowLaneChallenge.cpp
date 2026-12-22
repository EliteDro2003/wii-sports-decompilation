#include <Pack/RPSports/RPBowScene/RPBowChallengeDataManager.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneChallenge.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>
#include <Pack/RPSports/RPBowScene/RPBowPinsetter.h>

#include <cstring>

// NOTE: No official symbols exist for this unit. These are virtuals and
// helpers of a lane context variant. Names are guesses.
// TODO: Only the small functions are decompiled.

extern "C" void fn_803256C4(void* pLane, BowlingPhysicsData* pData);
extern "C" void fn_80340304(RPBowChallengeDataManager* pMgr);

// Builds a body's pose as a matrix
static inline nw4r::math::MTX34 GetBodyMtx(const PhysicsBody& rBody) {
    const PhysicsBodyState& st = rBody.state;
    return nw4r::math::MTX34(st.basisX.x, st.basisY.x, st.basisZ.x, st.position.x,
                             st.basisX.y, st.basisY.y, st.basisZ.y, st.position.y,
                             st.basisX.z, st.basisY.z, st.basisZ.z, st.position.z);
}

// Room for a pin body that is built by its out-of-line constructor
struct RPBowPinBodyStorage {
    u32 words[sizeof(PinPhysicsBody) / 4];
};

extern "C" void fn_8032A9C8(PinPhysicsBody* pBody);
extern "C" void fn_8032A7E4(PinPhysicsBody* pBody, const nw4r::math::VEC3* pPos,
                            f32 param168, f32 param16C, void* p258, void* p260,
                            void* p254, f32 param294, void* p25C);
extern "C" void fn_8032A404(PinPhysicsBody* pBody);
extern "C" void fn_8032A0BC(PinPhysicsBody* pBody, f32 step);
extern "C" void fn_80328C00(PhysicsBody* pBody);
extern "C" void fn_80340C48(RPBowChallengeDataManager* pMgr);
extern "C" void fn_80340FEC(RPBowChallengeDataManager* pMgr);

static inline void SetupPreviewPin(PinPhysicsBody* pBody, BowlingPhysicsData* pData) {
    nw4r::math::VEC3 zero(0.0f, 0.0f, 0.0f);
    fn_8032A7E4(pBody, &zero, pData->field_8C, pData->field_90, &pData->field_184,
                &pData->field_1C4, &pData->field_158, pData->field_94, &pData->field_1A4);
}

/**
 * @brief Sets up the pin setter and the lane's tuning values
 */
extern "C" void fn_80342D60(RPBowLaneChallenge* pLane, RPBowPinsetter* pPinSetter) {
    pLane->fn_80327858(2, 10, 0.0f, pPinSetter);

    pLane->field_0x2080 = 0.05f;
    pLane->field_0x2084 = 1.0f;
    pLane->field_0x2088 = 0.9f;
    pLane->field_0x208C = 0.9f;
    pLane->field_0x2090 = 8.0f;
    pLane->field_0x2094 = 0.5f;
    pLane->field_0x20B0 = 1.0f;
    pLane->field_0x20A8 = 0.05f;
    pLane->field_0x20B4 = 5.0f;
    pLane->field_0x20AC = 0.1f;
    pLane->field_0x2098 = 1.0f;
    pLane->field_0x20A0 = 0.8f;
    pLane->field_0x209C = 5.0f;
    pLane->field_0x20A4 = 0.2f;
    pLane->field_0x20B8 = 0.2f;
    pLane->field_0x20BC = 0.5f;
    pLane->field_0x20C0 = 0.6f;
    pLane->field_0x20C4 = 1.0f;
}

/**
 * @brief Saves the obstacles with a replay frame
 */
void RPBowLaneChallenge::VF_0x44() {
    fn_80340FEC(mpObstacleMgr);
}

/**
 * @brief Restores the obstacles of a replay frame
 */
void RPBowLaneChallenge::VF_0x48() {
    fn_80340C48(mpObstacleMgr);
}

/**
 * @brief Resets the lane, then clears the obstacle hit flags
 */
void RPBowLaneChallenge::VF_0x1C() {
    RPBowLane::VF_0x1C();
    field_0x20D0 = false;
    std::memset(mIsObstacleHit, 0, sizeof(mIsObstacleHit));
}

/**
 * @brief Runs the lane update with the global physics data
 */
extern "C" void fn_80342D00(void* pLane) {
    fn_803256C4(pLane, &gBowlingPhysicsData);
}

void RPBowLaneChallenge::VF_0x30(PinPhysicsBody*, nw4r::math::MTX34*) {}

/**
 * @brief Steps a copy of the ball against a collider and returns its pose
 *
 * TODO: Not matching yet. f0 and f1 are swapped around the first matrix and
 * the damping loads, and the -210 constant loads later than in the original.
 */
// The pin body that lives in the storage below
#define PREVIEW_PIN (reinterpret_cast<PinPhysicsBody*>(&storage))

extern "C" nw4r::math::MTX34 fn_803415D8(RPBowLane* pCollider, PhysicsBody* pBall) {
    RPBowPinBodyStorage storage;
    BowlingPhysicsData* pData = &gBowlingPhysicsData;

    fn_8032A9C8(PREVIEW_PIN);
    SetupPreviewPin(PREVIEW_PIN, pData);
    fn_8032A404(PREVIEW_PIN);
    PREVIEW_PIN->restMtx = GetBodyMtx(*pBall);
    *reinterpret_cast<s32*>(&PREVIEW_PIN->field_0x264) = 1;
    f32 angular = pData->field_78;
    f32 linear = pData->field_74;
    f32 radius = pData->field_7C;
    f32 response = pData->field_80;
    PREVIEW_PIN->state.linearDamping = linear;
    PREVIEW_PIN->state.angularDamping = angular;
    PREVIEW_PIN->state.interactionRadius = radius;
    PREVIEW_PIN->state.angularResponseScale = response;
    PREVIEW_PIN->state = pBall->state;

    if (pBall->state.position.z > -210.0f && pBall->state.position.y > -10.0f) {
        for (int i = 0; i < 4; i++) {
            fn_8032A0BC(PREVIEW_PIN, 1.0f);
            nw4r::math::MTX34 mtx = GetBodyMtx(*PREVIEW_PIN);
            nw4r::math::MTX34 restMtx = PREVIEW_PIN->restMtx;
            nw4r::math::MTX34 invMtx;
            PSMTXInverse(mtx, invMtx);
            pCollider->VF_0x34(PREVIEW_PIN, pData);
            pCollider->VF_0x24(PREVIEW_PIN, pData, NULL, &mtx, &restMtx, &invMtx, false);
            fn_80328C00(PREVIEW_PIN);
        }
    }

    pBall->state = PREVIEW_PIN->state;
    return GetBodyMtx(*pBall);
}

#undef PREVIEW_PIN

/**
 * @brief Runs the base update, then draws the obstacles
 */
extern "C" void fn_803415A4(RPBowLaneChallenge* pLane) {
    pLane->fn_80325154();
    fn_80340304(pLane->mpObstacleMgr);
}
