#include <Pack/RPSports/RPBowScene/RPBowChallengeDataManager.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>
#include <Pack/RPSports/RPBowScene/RPBowPinsetter.h>

#include <cstring>

// NOTE: No official symbols exist for this unit. Names are guesses.

// Obstacles with a smaller scale are not used
static const f32 MIN_SCALE = 0.000001f;

// The parts of an ObstacleInstance. The gap at 0x424 is the vtable pointer of
// its PhysicsBody.
// MATCH: copying ObstacleInstance itself gives other code.
struct RPBowObstacleBlockA {
    u32 words[0x108];
};

struct RPBowObstacleBlockB {
    u32 words[0x3D];
};

// A word that the copy skips: its assignment does nothing
struct RPBowObstacleGap {
    u32 unused;

    RPBowObstacleGap& operator=(const RPBowObstacleGap&) {
        return *this;
    }
};

// An ObstacleInstance as a record to copy
struct RPBowObstacleRecord {
    u8 active;                    // at 0x0
    RPBowObstacleBlockA blockA;   // at 0x4
    RPBowObstacleGap gap;         // at 0x424 (not copied)
    RPBowObstacleBlockB blockB;   // at 0x428
    u8 bodyFlags;                 // at 0x51C
    f32 baseScale;                // at 0x520
};

// The start of RPBowChallengeDataManager, with the records
struct RPBowObstacleRecordStore {
    RPBowObstacleRecord* pWork;  // at 0x0
    RPBowObstacleRecord* pSaved; // at 0x4
};

// The manager with the flag that asks for a rebuild of the lane
struct RPBowObstacleMgr : public RPBowChallengeDataManager {
    bool needsReset; // at 0x14 (RPBowSequenceChallenge clears it, no code that
                     // sets it is known)
};

// The start of the data file. The stages follow it.
struct RPBowObstacleFile {
    u8 _00[0x28];
    int unkOffset;    // at 0x28
    int stagesOffset; // at 0x2C
    int stageNum;     // at 0x30
    u8 _34[0x10];
};

extern "C" {

/**
 * @brief Takes the data file and allocates the obstacles
 */
void RPBowChallengeDataManagerSetFile(RPBowObstacleMgr* pMgr,
                                      RPBowObstacleFile* pFile) {
    pMgr->pFile = pFile;
    pMgr->unkPtr_0xC = reinterpret_cast<void*>(pFile->unkOffset +
                                               reinterpret_cast<u32>(pFile));
    pMgr->stages = reinterpret_cast<ObstacleSet*>(
        pFile->stagesOffset + reinterpret_cast<u32>(pFile));
    pMgr->needsReset = false;

    pMgr->obstacles =
        new ObstacleInstance[RPBowChallengeDataManager::OBSTACLE_MAX];
    for (int i = 0; i < RPBowChallengeDataManager::OBSTACLE_MAX; i++) {
        pMgr->obstacles[i].active = 0;
    }

    pMgr->savedObstacles =
        new ObstacleInstance[RPBowChallengeDataManager::OBSTACLE_MAX];
}

/**
 * @brief Saves the obstacles, for the replay
 *
 * There is only one copy. Every replay frame that the lane saves replaces it.
 */
void RPBowChallengeDataManagerSaveObstacles(RPBowObstacleRecordStore* pStore) {
    for (int i = 0; i < RPBowChallengeDataManager::OBSTACLE_MAX; i++) {
        pStore->pSaved[i] = pStore->pWork[i];
    }
}

/**
 * @brief Restores the saved obstacles
 */
void RPBowChallengeDataManagerRestoreObstacles(
    RPBowObstacleRecordStore* pStore) {
    for (int i = 0; i < RPBowChallengeDataManager::OBSTACLE_MAX; i++) {
        pStore->pWork[i] = pStore->pSaved[i];
    }
}

/**
 * @brief Gets the size of the data file
 */
int RPBowChallengeDataManagerGetFileSize(RPBowObstacleMgr* pMgr) {
    return static_cast<RPBowObstacleFile*>(pMgr->pFile)->stageNum *
               sizeof(ObstacleSet) +
           sizeof(RPBowObstacleFile);
}

} // extern "C"

/**
 * @brief Gets the pins that stand at the start of a stage
 *
 * @param isRightHand Whether the player is right-handed. The pins are mirrored
 * for a left-handed player.
 */
PinStatus GetStagePins(RPBowChallengeDataManager* pMgr, u32 stage,
                       u32 isRightHand) {
    PinStatus pins;
    pins.pinBits[3] = 0;
    pins.pinBits[2] = 0;
    pins.pinBits[1] = 0;
    pins.pinBits[0] = 0;
    pins.pinCount = ObstacleSet::PIN_NUM;

    // The pins with each row reversed
    const u32 mirroredPins[ObstacleSet::PIN_NUM] = {0, 2, 1, 5, 4,
                                                    3, 9, 8, 7, 6};

    for (int i = 0; i < ObstacleSet::PIN_NUM; i++) {
        u32 pin = isRightHand ? i : mirroredPins[i];
        if (pMgr->stages[stage].pins[pin].unk_00 >= -1000.0f) {
            if (pMgr->stages[stage].pins[pin].unk_04 >= -1000.0f) {
                pins.pinBits[i / 30] |= (1 << (i % 30));
            }
        }
    }
    return pins;
}

/**
 * @brief Tells whether the ball is close to an obstacle
 *
 * Only looks at the distance along the lane: from 13 before an obstacle to 4
 * behind it.
 */
u32 RPBowChallengeDataManager::isBallNearObstacle(u32 stage,
                                                  nw4r::math::VEC3* pBall) {
    for (int i = 0; i < ObstacleSet::OBSTACLE_NUM; i++) {
        if (stages[stage].obstacles[i].scale > MIN_SCALE) {
            float distance = stages[stage].obstacles[i].offsetZ;
            if (-pBall->z > distance - 13.0f && -pBall->z < distance + 4.0f) {
                return 1;
            }
        }
    }

    return 0;
}

/**
 * @brief Tells whether the ball has passed all obstacles of a stage
 */
u32 RPBowChallengeDataManager::hasBallPassedObstacles(
    u32 stage, nw4r::math::VEC3* pBall) {
    for (int i = 0; i < ObstacleSet::OBSTACLE_NUM; i++) {
        if (stages[stage].obstacles[i].scale > MIN_SCALE) {
            if (-stages[stage].obstacles[i].offsetZ < pBall->z) {
                return 0;
            }
        }
    }

    return 1;
}

/**
 * @brief Places the obstacles of a stage on the current lane
 *
 * Also removes the obstacles of the two other lanes.
 *
 * @param isRightHand Whether the player is right-handed. The stage is mirrored
 * for a left-handed player.
 * @param laneX Position of the lane
 */
void RPBowChallengeDataManager::resetLaneObstacles(u32 stage, u32 isRightHand,
                                                   f32 laneX) {
    for (int i = 0; i < OBSTACLE_MAX; i++) {
        obstacles[i].active = 0;
    }

    for (int i = 0; i < ObstacleSet::OBSTACLE_NUM; i++) {
        ObstacleDef* pObstacleDef = &stages[stage].obstacles[i];
        ObstacleInstance* pState = &obstacles[i];

        pState->active = 0;

        if (pObstacleDef->scale > MIN_SCALE) {
            pState->body.fn_80329088(10.0f, 0.5f, 1.0f, 0.0f);
            f32 posZ = -pObstacleDef->offsetZ;
            f32 offsetX = (isRightHand != 0) ? (pObstacleDef->offsetX)
                                             : (-pObstacleDef->offsetX);

            pState->body.state.position =
                nw4r::math::VEC3(laneX + offsetX, 0.0f, posZ);
            pState->baseScale = pObstacleDef->scale;
            pState->active = 1;
        }
    }
}

/**
 * @brief The corners of one triangle of a box
 */
struct CollisionTriangle {
    // total size: 0x24
    nw4r::math::_VEC3 vertex[3];  // offset 0x0, size 0x24
};

/**
 * @brief The triangles of a box
 */
struct CollisionHull {
    // total size: 0x1B0
    CollisionTriangle triangles[12];  // offset 0x0, size 0x1B0
};

/**
 * @brief Rebuilds the triangles of the active obstacles from their poses
 */
void RPBowChallengeDataManager::updateObstacleCollisionBounds() {
    // Half of the height and of the thickness of every obstacle
    f32 scaleY = 2.329f;
    f32 scaleZ = 0.408f;

    for (int i = 0; i < OBSTACLE_MAX; i++) {
        ObstacleInstance* pObstacle = &obstacles[i];

        if (pObstacle->active != 0) {
            nw4r::math::MTX34 mtx1(
                pObstacle->body.state.basisX.x, pObstacle->body.state.basisY.x,
                pObstacle->body.state.basisZ.x,
                pObstacle->body.state.position.x,
                pObstacle->body.state.basisX.y, pObstacle->body.state.basisY.y,
                pObstacle->body.state.basisZ.y,
                pObstacle->body.state.position.y,
                pObstacle->body.state.basisX.z, pObstacle->body.state.basisY.z,
                pObstacle->body.state.basisZ.z,
                pObstacle->body.state.position.z
            );

            // Unscaled box, two triangles for each side
            CollisionHull shapeData = {{
                {{{-1.0f, -1.0f, 1.0f}, {1.0f, -1.0f, 1.0f},
                  {1.0f, 1.0f, 1.0f}}},
                {{{-1.0f, -1.0f, 1.0f}, {1.0f, 1.0f, 1.0f},
                  {-1.0f, 1.0f, 1.0f}}},
                {{{-1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f},
                  {1.0f, 1.0f, -1.0f}}},
                {{{-1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, -1.0f},
                  {-1.0f, 1.0f, -1.0f}}},
                {{{-1.0f, 1.0f, -1.0f}, {1.0f, 1.0f, -1.0f},
                  {1.0f, -1.0f, -1.0f}}},
                {{{-1.0f, 1.0f, -1.0f}, {1.0f, -1.0f, -1.0f},
                  {-1.0f, -1.0f, -1.0f}}},
                {{{-1.0f, -1.0f, -1.0f}, {1.0f, -1.0f, -1.0f},
                  {1.0f, -1.0f, 1.0f}}},
                {{{-1.0f, -1.0f, -1.0f}, {1.0f, -1.0f, 1.0f},
                  {-1.0f, -1.0f, 1.0f}}},
                {{{1.0f, -1.0f, 1.0f}, {1.0f, -1.0f, -1.0f},
                  {1.0f, 1.0f, -1.0f}}},
                {{{1.0f, -1.0f, 1.0f}, {1.0f, 1.0f, -1.0f},
                  {1.0f, 1.0f, 1.0f}}},
                {{{-1.0f, -1.0f, -1.0f}, {-1.0f, -1.0f, 1.0f},
                  {-1.0f, 1.0f, 1.0f}}},
                {{{-1.0f, -1.0f, -1.0f}, {-1.0f, 1.0f, 1.0f},
                  {-1.0f, 1.0f, -1.0f}}}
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

                // Place the triangle in the scene
                nw4r::math::VEC3Transform(&pPart->vec[0], &mtx1,
                                          &pPart->vec[0]);
                nw4r::math::VEC3Transform(&pPart->vec[1], &mtx1,
                                          &pPart->vec[1]);
                nw4r::math::VEC3Transform(&pPart->vec[2], &mtx1,
                                          &pPart->vec[2]);

                // The edges
                nw4r::math::VEC3 diff10 = pPart->vec[1] - pPart->vec[0];
                nw4r::math::VEC3 diff20 = pPart->vec[2] - pPart->vec[0];
                nw4r::math::VEC3 diff21 = pPart->vec[2] - pPart->vec[1];
                nw4r::math::VEC3 diff02 = pPart->vec[0] - pPart->vec[2];

                // Normal of the face
                nw4r::math::VEC3Cross(&pPart->cross[0], &diff10, &diff20);
                nw4r::math::VEC3Normalize(&pPart->cross[0], &pPart->cross[0]);

                // Normals of the edges
                nw4r::math::VEC3Cross(&pPart->cross[1], &diff10,
                                      &pPart->cross[0]);
                nw4r::math::VEC3Cross(&pPart->cross[2], &diff21,
                                      &pPart->cross[0]);
                nw4r::math::VEC3Cross(&pPart->cross[3], &diff02,
                                      &pPart->cross[0]);

                nw4r::math::VEC3Normalize(&pPart->cross[1], &pPart->cross[1]);
                nw4r::math::VEC3Normalize(&pPart->cross[2], &pPart->cross[2]);
                nw4r::math::VEC3Normalize(&pPart->cross[3], &pPart->cross[3]);

                // Distance from corner 0 to the opposite edge
                nw4r::math::VEC3 diff01 = pPart->vec[0] - pPart->vec[1];
                pPart->edgeBias =
                    -nw4r::math::VEC3Dot(&diff01, &pPart->cross[2]);
            }
        }
    }
}

/**
 * @brief Does nothing. RPBowLaneChallenge calls it after its debug drawing
 */
extern "C" void fn_80340304() {
    ;
}
