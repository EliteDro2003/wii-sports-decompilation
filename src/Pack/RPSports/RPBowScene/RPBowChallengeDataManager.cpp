#include <Pack/RPSports/RPBowScene/RPBowChallengeDataManager.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>
#include <Pack/RPSports/RPBowScene/RPBowPinsetter.h>

#include <cstring>

// NOTE: No official symbols exist for this unit. These are virtuals and
// helpers of a lane context variant. Names are guesses.

extern "C" void fn_803256C4(void* pLane, BowlingPhysicsData* pData);
extern "C" void fn_80327558(void* pLane);

// One saved obstacle record. It has the layout of ObstacleInstance (the gap
// at 0x424 is PhysicsBody's vtable pointer), but copying ObstacleInstance
// itself does not give the original code, so this copy uses stand-in types.
struct RPBowLaneRecordBlockA {
    u32 words[0x108];
};

struct RPBowLaneRecordBlockB {
    u32 words[0x3D];
};

// A word the record copy skips: its assignment does nothing
struct RPBowLaneRecordEmpty {
    u32 unused;

    RPBowLaneRecordEmpty& operator=(const RPBowLaneRecordEmpty&) { return *this; }
};

struct RPBowLaneRecord {
    u8 flag;                      // at 0x0
    RPBowLaneRecordBlockA blockA; // at 0x4
    RPBowLaneRecordEmpty gap;     // at 0x424 (not copied)
    RPBowLaneRecordBlockB blockB; // at 0x428
    u8 flag2;                     // at 0x51C
    f32 value;                    // at 0x520
};

// Two record buffers that can be copied into each other
struct RPBowLaneRecordStore {
    RPBowLaneRecord* pWork;  // at 0x0
    RPBowLaneRecord* pSaved; // at 0x4
};

struct RPBowLaneSlot {
    u8 _00[0x30];
    int index; // at 0x30
};

struct RPBowLaneVariant {
    u8 _00[0x8];
    RPBowLaneSlot* pSlot; // at 0x8
    u8 _0C[0x20BC];
    void* pSub;           // at 0x20C8
    u8 _20CC[0x4];
    bool flag;            // at 0x20D0
    u8 work[0x30];        // at 0x20D1
};

// Tuning values stored after the base lane context
struct RPBowLaneTuning {
    u8 _00[0x2080];
    f32 values[18]; // at 0x2080
};

// Builds a body's pose as a matrix
static inline nw4r::math::MTX34 GetBodyMtx(const PhysicsBody& rBody) {
    const PhysicsBodyState& st = rBody.state;
    return nw4r::math::MTX34(st.basisX.x, st.basisY.x, st.basisZ.x, st.position.x,
                             st.basisX.y, st.basisY.y, st.basisZ.y, st.position.y,
                             st.basisX.z, st.basisY.z, st.basisZ.z, st.position.z);
}

// The object the preview pin collides with. Only the used slots are known.
struct RPBowPinCollider {
    virtual void VF_0x08();
    virtual void VF_0x0C();
    virtual void VF_0x10();
    virtual void VF_0x14();
    virtual void VF_0x18();
    virtual void VF_0x1C();
    virtual void VF_0x20();
    virtual void Collide(PinPhysicsBody* pBody, BowlingPhysicsData* pData, int arg,
                         nw4r::math::MTX34* pMtx, nw4r::math::MTX34* pRestMtx,
                         nw4r::math::MTX34* pInvMtx, int arg2); // at 0x24
    virtual void VF_0x28();
    virtual void VF_0x2C();
    virtual void VF_0x30();
    virtual void Prepare(PinPhysicsBody* pBody, BowlingPhysicsData* pData); // at 0x34
};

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

static inline void SetupPreviewPin(PinPhysicsBody* pBody, BowlingPhysicsData* pData) {
    nw4r::math::VEC3 zero(0.0f, 0.0f, 0.0f);
    fn_8032A7E4(pBody, &zero, pData->field_8C, pData->field_90, &pData->field_184,
                &pData->field_1C4, &pData->field_158, pData->field_94, &pData->field_1A4);
}

// The manager with the flag that asks for a rebuild of the lane
struct RPBowObstacleMgr : public RPBowChallengeDataManager {
    bool needsReset; // at 0x14
};

// Header of the loaded obstacle data
struct RPBowObstacleFile {
    u8 _00[0x28];
    int unkOffset;  // at 0x28
    int dataOffset; // at 0x2C
};

extern "C" {

/**
 * @brief Takes the loaded obstacle data and allocates both record buffers
 */
void fn_80341390(RPBowObstacleMgr* pMgr, RPBowObstacleFile* pFile) {
    pMgr->unkPointers[1] = pFile;
    pMgr->unkPtr_0xC = reinterpret_cast<void*>(pFile->unkOffset + reinterpret_cast<u32>(pFile));
    pMgr->dataPtr = reinterpret_cast<ObstacleSet*>(pFile->dataOffset + reinterpret_cast<u32>(pFile));
    pMgr->needsReset = false;

    pMgr->obstacles = new ObstacleInstance[48];
    for (int i = 0; i < 48; i++) {
        pMgr->obstacles[i].active = 0;
    }

    pMgr->unkPointers[0] = new ObstacleInstance[48];
}

/**
 * @brief Saves the work buffer's records
 */
void fn_80340FEC(RPBowLaneRecordStore* pStore) {
    for (int i = 0; i < 48; i++) {
        pStore->pSaved[i] = pStore->pWork[i];
    }
}

/**
 * @brief Copies the saved records back into the work buffer
 */
void fn_80340C48(RPBowLaneRecordStore* pStore) {
    for (int i = 0; i < 48; i++) {
        pStore->pWork[i] = pStore->pSaved[i];
    }
}

/**
 * @brief Gets the byte offset of the current slot's record
 */
int fn_80340C34(RPBowLaneVariant* pLane) {
    return pLane->pSlot->index * 0x150 + 0x44;
}

} // extern "C"


/**
 * @brief Resets pin hit states based on obstacle data and mapping
 *
 * @param pPinBitfield[out] Array of pin bitfields to update
 * @param pMgr Obstacle manager instance
 * @param obstacleSetIdx Index of the active obstacle set
 * @param useDirectMapping Flag to bypass the mapping array and use direct indexing
 */
PinStatus UpdatePinHitState(RPBowChallengeDataManager* pMgr, u32 obstacleSetIdx, u32 useDirectMapping) {
    PinStatus pins;
    pins.pinBits[3] = 0;
    pins.pinBits[2] = 0;
    pins.pinBits[1] = 0;
    pins.pinBits[0] = 0;
    pins.pinCount = 10;

    const u32 pinMapping[10] = {0, 2, 1, 5, 4, 3, 9, 8, 7, 6};

    for (int i = 0; i < 10; i++) {
        u32 targetPin = useDirectMapping ? i : pinMapping[i];
        if (pMgr->dataPtr[obstacleSetIdx].pins[targetPin].hitTimer >= -1000.0f) {
            if (pMgr->dataPtr[obstacleSetIdx].pins[targetPin].unk_04 >= -1000.0f) {
                pins.pinBits[i / 30] |= (1 << (i % 30));
            }
        }
    }
    return pins;
}

/**
 * @brief Tests whether the ball has collided with any active obstacle
 *
 * @param obstacleSetIdx Index of the active obstacle set
 * @param pBall Position vector of the ball
 * @return 1 if a collision occurred, 0 otherwise
 */
u32 RPBowChallengeDataManager::checkObstacleCollision(u32 obstacleSetIdx, nw4r::math::VEC3* pBall) {
    for (int i = 0; i < 16; i++) {
        if (dataPtr[obstacleSetIdx].obstacles[i].scale > 0.000001f) {
            float threshold = dataPtr[obstacleSetIdx].obstacles[i].offsetZ;
            if (-pBall->z > threshold - 13.0f && -pBall->z < threshold + 4.0f) {
                return 1;
            }
        }
    }

    return 0;
}

/**
 * @brief Tests whether the ball has passed all obstacles in the current lane
 *
 * @param obstacleSetIdx Index of the active obstacle set
 * @param pBall Position vector of the ball
 * @return 1 if all active obstacles have been passed, 0 otherwise
 */
u32 RPBowChallengeDataManager::checkObstaclePassed(u32 obstacleSetIdx, nw4r::math::VEC3* pBall) {
    for (int i = 0; i < 16; i++) {
        if (dataPtr[obstacleSetIdx].obstacles[i].scale > 0.000001f) {
            if (-dataPtr[obstacleSetIdx].obstacles[i].offsetZ < pBall->z) {
                return 0;
            }
        }
    }

    return 1;
}

/**
 * @brief Initializes obstacle positions and states for a lane
 *
 * @param obstacleSetIdx Index of the active obstacle set
 * @param isRightSide Flag indicating if the lane is on the right side
 * @param spawnZ Z-coordinate to spawn the obstacles
 */
void RPBowChallengeDataManager::resetLaneObstacles(u32 obstacleSetIdx, u32 isRightSide, f32 spawnZ) {
    for (int i = 0; i < 48; i++) {
        obstacles[i].active = 0;
    }

    for (int i = 0; i < 16; i++) {
        ObstacleDef* pObstacleDef = &dataPtr[obstacleSetIdx].obstacles[i];
        ObstacleInstance* pState = &obstacles[i];

        pState->active = 0;

        if (pObstacleDef->scale > 0.000001f) {
            pState->body.fn_80329088(10.0f, 0.5f, 1.0f, 0.0f);
            f32 posZ = -pObstacleDef->offsetZ;
            f32 adj = (isRightSide != 0) ? (pObstacleDef->offsetX) : (-pObstacleDef->offsetX);

            pState->body.state.position = nw4r::math::VEC3(spawnZ + adj, 0.0f, posZ);
            pState->baseScale = pObstacleDef->scale;
            pState->active = 1;
        }
    }
}

/**
 * @brief Represents a single collision triangle
 */
struct CollisionTriangle {
    // total size: 0x24
    nw4r::math::_VEC3 vertex[3];  // offset 0x0, size 0x24
};

/**
 * @brief Represents the geometric hull for an obstacle
 */
struct CollisionHull {
    // total size: 0x1B0
    CollisionTriangle triangles[12];  // offset 0x0, size 0x1B0
};

/**
 * @brief Updates collision geometry for all active obstacles
 */
void RPBowChallengeDataManager::updateObstacleCollisionBounds() {
    f32 scaleY = 2.329f;
    f32 scaleZ = 0.408f;

    for (int i = 0; i < 48; i++) {
        ObstacleInstance* pObstacle = &obstacles[i];

        if (pObstacle->active != 0) {
            nw4r::math::MTX34 mtx1(
                pObstacle->body.state.basisX.x, pObstacle->body.state.basisY.x, pObstacle->body.state.basisZ.x, pObstacle->body.state.position.x,
                pObstacle->body.state.basisX.y, pObstacle->body.state.basisY.y, pObstacle->body.state.basisZ.y, pObstacle->body.state.position.y,
                pObstacle->body.state.basisX.z, pObstacle->body.state.basisY.z, pObstacle->body.state.basisZ.z, pObstacle->body.state.position.z
            );

            // Unscaled box, two triangles for each side
            CollisionHull shapeData = {{
                { { { -1.0f, -1.0f,  1.0f }, {  1.0f, -1.0f,  1.0f }, {  1.0f,  1.0f,  1.0f } } },
                { { { -1.0f, -1.0f,  1.0f }, {  1.0f,  1.0f,  1.0f }, { -1.0f,  1.0f,  1.0f } } },
                { { { -1.0f,  1.0f,  1.0f }, {  1.0f,  1.0f,  1.0f }, {  1.0f,  1.0f, -1.0f } } },
                { { { -1.0f,  1.0f,  1.0f }, {  1.0f,  1.0f, -1.0f }, { -1.0f,  1.0f, -1.0f } } },
                { { { -1.0f,  1.0f, -1.0f }, {  1.0f,  1.0f, -1.0f }, {  1.0f, -1.0f, -1.0f } } },
                { { { -1.0f,  1.0f, -1.0f }, {  1.0f, -1.0f, -1.0f }, { -1.0f, -1.0f, -1.0f } } },
                { { { -1.0f, -1.0f, -1.0f }, {  1.0f, -1.0f, -1.0f }, {  1.0f, -1.0f,  1.0f } } },
                { { { -1.0f, -1.0f, -1.0f }, {  1.0f, -1.0f,  1.0f }, { -1.0f, -1.0f,  1.0f } } },
                { { {  1.0f, -1.0f,  1.0f }, {  1.0f, -1.0f, -1.0f }, {  1.0f,  1.0f, -1.0f } } },
                { { {  1.0f, -1.0f,  1.0f }, {  1.0f,  1.0f, -1.0f }, {  1.0f,  1.0f,  1.0f } } },
                { { { -1.0f, -1.0f, -1.0f }, { -1.0f, -1.0f,  1.0f }, { -1.0f,  1.0f,  1.0f } } },
                { { { -1.0f, -1.0f, -1.0f }, { -1.0f,  1.0f,  1.0f }, { -1.0f,  1.0f, -1.0f } } }
            }};

            for (int j = 0; j < 12; j++) {
                CollisionTriangleState* pPart = &pObstacle->triangles[j];
                f32 scaleX = pObstacle->baseScale;

                pPart->vec[0] = nw4r::math::VEC3(
                    scaleX * shapeData.triangles[j].vertex[0].x,
                    scaleY * shapeData.triangles[j].vertex[0].y,
                    scaleZ * shapeData.triangles[j].vertex[0].z
                );

                pPart->vec[1] = nw4r::math::VEC3(
                    scaleX * shapeData.triangles[j].vertex[1].x,
                    scaleY * shapeData.triangles[j].vertex[1].y,
                    scaleZ * shapeData.triangles[j].vertex[1].z
                );

                pPart->vec[2] = nw4r::math::VEC3(
                    scaleX * shapeData.triangles[j].vertex[2].x,
                    scaleY * shapeData.triangles[j].vertex[2].y,
                    scaleZ * shapeData.triangles[j].vertex[2].z
                );

                // Transforms each vertex by the body matrix (in-place)
                nw4r::math::VEC3Transform(&pPart->vec[0], &mtx1, &pPart->vec[0]);
                nw4r::math::VEC3Transform(&pPart->vec[1], &mtx1, &pPart->vec[1]);
                nw4r::math::VEC3Transform(&pPart->vec[2], &mtx1, &pPart->vec[2]);

                // Computes all four differences before any cross product
                nw4r::math::VEC3 diff10 = pPart->vec[1] - pPart->vec[0];
                nw4r::math::VEC3 diff20 = pPart->vec[2] - pPart->vec[0];
                nw4r::math::VEC3 diff21 = pPart->vec[2] - pPart->vec[1];
                nw4r::math::VEC3 diff02 = pPart->vec[0] - pPart->vec[2];

                // Primary surface normal
                nw4r::math::VEC3Cross(&pPart->cross[0], &diff10, &diff20);
                nw4r::math::VEC3Normalize(&pPart->cross[0], &pPart->cross[0]);

                // Edge normals
                nw4r::math::VEC3Cross(&pPart->cross[1], &diff10, &pPart->cross[0]);
                nw4r::math::VEC3Cross(&pPart->cross[2], &diff21, &pPart->cross[0]);
                nw4r::math::VEC3Cross(&pPart->cross[3], &diff02, &pPart->cross[0]);

                nw4r::math::VEC3Normalize(&pPart->cross[1], &pPart->cross[1]);
                nw4r::math::VEC3Normalize(&pPart->cross[2], &pPart->cross[2]);
                nw4r::math::VEC3Normalize(&pPart->cross[3], &pPart->cross[3]);

                // Compute plane/edge bias
                nw4r::math::VEC3 diff01 = pPart->vec[0] - pPart->vec[1];
                pPart->edgeBias = -nw4r::math::VEC3Dot(&diff01, &pPart->cross[2]);
            }
        }
    }
}

/**
 * @brief Unknown empty function. It is emitted first in this unit, so it is
 * defined last; its only caller is in the next unit.
 */
extern "C" void fn_80340304() {
    ;
}
